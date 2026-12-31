#pragma once
namespace secondaryBars {
bool isExplorerBar(HWND w){
    wchar_t name[48]{};
    if(!GetClassNameW(w,name,size(name))||wcscmp(name,L"Shell_SecondaryTrayWnd"))return false;
    DWORD pid=appbars::owner(GetShellWindow());
    return pid&&appbars::owner(w)==pid;
}
bool dirty=false;
HWND primaryTask=nullptr;
void CALLBACK shown(HWINEVENTHOOK,DWORD,HWND w,LONG object,LONG child,DWORD,DWORD){
    if(w&&object==OBJID_WINDOW&&child==CHILDID_SELF&&
       (w==primaryTask||isExplorerBar(w)))dirty=true;
}
}
namespace shellGuard {
using appbars::Identity;
bool sameProcess(const Identity& a,const Identity& b){
    return a.pid==b.pid&&a.low==b.low&&a.high==b.high;
}
// A requested preference carries the last sampled bit. A subsequent
// observable change supersedes it. Equal values cannot reveal intent.
constexpr LONG sampledOn=16,sealed=32;
bool desired(LONG value){
    switch(value&~(sampledOn|sealed)){
        case originalOn:case externalOn:case userOn:return true;
        default:return false;
    }
}
void observe(Journal& s,bool on){
    LONG prior=read(s.preference);
    if((prior&~(sampledOn|sealed))==forcing||bool(prior&sampledOn)==on)return;
    LONG next=on?externalOn|sampledOn:externalOff;
    InterlockedCompareExchange(&s.preference,next|(prior&sealed),prior);
}
bool autoHidden(HWND task){
    APPBARDATA ab{sizeof(ab)};ab.hWnd=task;
    return (SHAppBarMessage(ABM_GETSTATE,&ab)&ABS_AUTOHIDE)!=0;
}
bool toggle(Journal& s,bool& on){
    auto id=appbars::probe();
    if(id.task)observe(s,autoHidden(id.task));
    for(int i=0;i<4;++i){
        LONG prior=read(s.preference);
        if(prior&sealed)return false;
        on=!desired(prior);
        LONG next=(prior&sampledOn)|(on?userOn:userOff);
        if(InterlockedCompareExchange(&s.preference,next,prior)==prior)return true;
    }
    return false;
}
bool change(const Identity& id,bool on,Journal* claim=nullptr){
    APPBARDATA ab{sizeof(ab)};ab.hWnd=id.task;
    auto flags=SHAppBarMessage(ABM_GETSTATE,&ab);
    if(appbars::probe()!=id)return shellFailure("autohide.identity");
    if(bool(flags&ABS_AUTOHIDE)==on){
        if(claim)InterlockedExchange(&claim->preference,externalOn|sampledOn);
        return true;
    }
    if(claim)InterlockedExchange(&claim->preference,forcing);
    ab.lParam=on?flags|ABS_AUTOHIDE:flags&~ABS_AUTOHIDE;
    if(!SHAppBarMessage(ABM_SETSTATE,&ab))return shellFailure("autohide.set.failed");
    for(int i=0;i<=12;++i){
        if(i)Sleep(15);
        if(appbars::probe()!=id)return shellFailure("autohide.readback.identity");
        if(autoHidden(id.task)==on){
            if(claim)InterlockedExchange(&claim->preference,forced|sampledOn);
            return true;
        }
    }
    return shellFailure("autohide.readback.timeout");
}
bool current(Window& record,const Identity& id,bool primary){
    return primary?record.hwnd==id.task:
        secondaryBars::isExplorerBar(record.hwnd)&&appbars::owner(record.hwnd)==id.pid;
}
bool hide(Window& record,HWND w,const Identity& id,bool primary,bool* posted){
    if(!IsWindowVisible(w))return true;
    if(record.stage==hiding)return true;
    if(!posted)return shellFailure("guard.visibility.unstable",primary);
    record.hwnd=w;
    if(!current(record,id,primary)||appbars::probe()!=id)return shellFailure("guard.hide.owner");
    // Publish before posting. A dead writer may have queued the operation.
    InterlockedExchange(&record.stage,hiding);
    if(ShowWindowAsync(w,SW_HIDE)){*posted=true;return true;}
    InterlockedExchange(&record.stage,untouched);
    return shellFailure(primary?"guard.hide.primary.rejected":"guard.hide.secondary.rejected");
}
bool cover(Journal& s,const Identity& id,bool* posted){
    if(!sameProcess(id,s.owner))for(auto& w:s.others)w={};
    if(id.task!=s.owner.task||!sameProcess(id,s.owner))s.primary={};
    s.owner=id;secondaryBars::primaryTask=id.task;
    for(auto& w:s.others)if(w.hwnd&&!current(w,id,false))w={};
    int count=0;
    for(HWND w=nullptr;(w=FindWindowExW(nullptr,w,L"Shell_SecondaryTrayWnd",nullptr));){
        if(++count>128)return shellFailure("guard.enumeration.limit");
        if(!secondaryBars::isExplorerBar(w)||!IsWindowVisible(w))continue;
        Window* slot=nullptr;
        for(auto& candidate:s.others){
            if(candidate.hwnd==w){slot=&candidate;break;}
            if(!candidate.hwnd&&!slot)slot=&candidate;
        }
        if(!slot)return shellFailure("guard.journal.full");
        if(!hide(*slot,w,id,false,posted))return false;
    }
    return hide(s.primary,id.task,id,true,posted);
}
bool cancelled(HANDLE parent,HANDLE done){
    return WaitForSingleObject(parent,0)!=WAIT_TIMEOUT||WaitForSingleObject(done,0)!=WAIT_TIMEOUT;
}
// One batch for the whole transition. Only a confirmed hide may be reissued.
// Restoration reads back the journal only, even after the parent is gone.
bool settle(Journal& s,const Identity& id,HANDLE parent=nullptr,HANDLE done=nullptr,bool startup=false,bool independent=false){
    const bool restoring=!parent;
    bool quiet=false;
    // At the last readback allow the existing 15 ms confirmation, never
    // another write. A permanently reappearing taskbar must still fail.
    // If Explorer stalls, only the independent guard can keep its lease
    // beyond the UI handoff. No additional polling in the active desktop.
    const bool extended=restoring&&independent;
    const int limit=restoring?52:16;
    const auto deadline=GetTickCount64()+(extended?10000:780);
    for(int i=0;extended||i<=limit+1;++i){
        if(i)Sleep(restoring||quiet?15:35);
        if(!restoring&&cancelled(parent,done))return shellFailure("guard.cover.cancelled");
        if(appbars::probe()!=id)return shellFailure(restoring?"restore.identity":"guard.cover.identity");
        bool posted=false;
        if(!restoring&&!cover(s,id,i<16?&posted:nullptr))return false;
        if(posted&&appbars::probe()!=id)return shellFailure("guard.post.identity");
        if(posted&&startup)shellStage("guard.hide.posted",i);
        DWORD pending=0;
        auto check=[&](Window& w,bool primary){
            if(w.stage==untouched)return;
            if(!current(w,id,primary)){pending|=4;return;}
            bool visible=IsWindowVisible(w.hwnd)!=0;
            if(restoring&&w.stage==hiding){
                // A visible window can still have an earlier hide in flight.
                // Only compensate again after an observed late transition.
                if(visible){pending|=primary?1:2;return;}
                if(appbars::probe()!=id||!current(w,id,primary)){pending|=4;return;}
                InterlockedExchange(&w.stage,showing);
                if(!ShowWindowAsync(w.hwnd,SW_SHOWNOACTIVATE)){
                    shellStage("restore.late.rejected",primary);pending|=4;return;
                }
                shellStage("restore.late.compensated",primary);
                pending|=primary?1:2;return;
            }
            if(visible!=restoring){pending|=primary?1:2;return;}
            InterlockedExchange(&w.stage,restoring?untouched:hidden);
        };
        check(s.primary,true);
        for(auto& w:s.others)check(w,false);
        if(!pending&&(!startup||(quiet&&!posted)))return true;
        if(restoring&&(pending&4))return shellFailure("restore.window.changed",pending);
        if(extended&&i==limit)shellStage("restore.slow",pending);
        if(pending&&(extended?GetTickCount64()>=deadline:i>=limit))
            return shellFailure(restoring?"restore.visibility.timeout":"guard.visibility.timeout",pending);
        quiet=!pending;
    }
    return false;
}
bool restore(Journal& s,bool independent=false){
    if(!read(s.started))return true;
    InterlockedOr(&s.preference,sealed);
    Identity id{};
    for(int i=0;i<=10;++i){
        if(i)Sleep(75);
        id=appbars::probe();
        if(id.task)break;
    }
    if(!id.task)return shellFailure("restore.no.shell");
    bool ok=true;
    if(sameProcess(id,s.owner)){
        auto show=[&](Window& w,bool primary){
            if(w.stage==untouched)return;
            if(!current(w,id,primary)){w={};return;}
            if(appbars::probe()!=id){shellStage("restore.show.identity");ok=false;return;}
            // Compensate a potentially queued hide. An already visible window
            // cannot prove that the earlier request will never arrive.
            bool visible=IsWindowVisible(w.hwnd)!=0;
            if(visible&&w.stage==hidden){w={};return;}
            if(visible&&w.stage==hiding)shellStage("restore.late.hide",primary);
            else InterlockedExchange(&w.stage,showing);
            if(!ShowWindowAsync(w.hwnd,SW_SHOWNOACTIVATE)){
                if(appbars::probe()!=id||!current(w,id,primary)||
                   !ShowWindowAsync(w.hwnd,SW_SHOWNOACTIVATE)){shellStage("restore.show.rejected",primary);ok=false;}
            }
        };
        show(s.primary,true);
        for(auto& w:s.others)show(w,false);
        if(!settle(s,id,nullptr,nullptr,false,independent))ok=false;
    }
    if(appbars::probe()!=id)return shellFailure("restore.shell.changed");
    bool on=autoHidden(id.task);
    observe(s,on);
    LONG value=read(s.preference);
    if((value&~(sampledOn|sealed))==forcing&&!on){shellStage("restore.late.preference");ok=false;}
    if(on!=desired(value)&&!change(id,desired(value)))return shellFailure("restore.preference.rejected");
    if(appbars::probe()!=id)return shellFailure("restore.final.identity");
    return ok;
}
bool initialize(Journal& s,HANDLE parent,HANDLE done){
    auto id=appbars::probe();
    if(!id.task||id!=s.launch)return shellFailure("guard.launch.identity");
    if(cancelled(parent,done))return shellFailure("guard.launch.cancelled");
    bool on=autoHidden(id.task);
    shellStage("guard.initial.autohide",on);
    s.preference=on?originalOn|sampledOn:originalOff;
    InterlockedExchange(&s.started,1);
    if(!on&&!change(id,true,&s))return shellFailure("guard.autohide.unconfirmed");
    if(!settle(s,id,parent,done,true))return false;
    if(!autoHidden(id.task))return shellFailure("guard.autohide.lost");
    if(appbars::probe()!=id)return shellFailure("guard.ready.identity");
    if(cancelled(parent,done))return shellFailure("guard.ready.cancelled");
    return true;
}
int run(Journal& s,HANDLE parent,HANDLE done,HANDLE ready){
    if(cancelled(parent,done)){shellStage("guard.entry.cancelled");return 2;}
    secondaryBars::dirty=false;
    auto hook=SetWinEventHook(EVENT_OBJECT_SHOW,EVENT_OBJECT_SHOW,nullptr,secondaryBars::shown,
                              0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
    bool active=false;
    if(!hook)shellStage("guard.hook.failed");
    else if(initialize(s,parent,done)){
        active=SetEvent(ready);
        shellStage(active?"guard.ready":"guard.ready.signal.failed",active?0:GetLastError());
    }
    HANDLE events[]={parent,done};
    auto nextScan=GetTickCount64()+1250;
    int missing=0;
    while(active){
        auto tick=GetTickCount64();
        DWORD result=MsgWaitForMultipleObjects(2,events,FALSE,tick>=nextScan?0:DWORD(nextScan-tick),QS_ALLINPUT);
        if(result==WAIT_OBJECT_0||result==WAIT_OBJECT_0+1){
            shellStage(result==WAIT_OBJECT_0?"guard.parent.exit":"guard.release");break;
        }
        if(result!=WAIT_TIMEOUT&&result!=WAIT_OBJECT_0+2){shellStage("guard.wait.failed",GetLastError());active=false;break;}
        MSG msg{};
        for(int n=0;n<64&&PeekMessageW(&msg,nullptr,0,0,PM_REMOVE);++n)DispatchMessageW(&msg);
        if(GetTickCount64()<nextScan&&!secondaryBars::dirty)continue;
        secondaryBars::dirty=false;
        if(cancelled(parent,done))break;
        auto id=appbars::probe();
        if(!id.task){
            nextScan=GetTickCount64()+250;
            if(++missing>=6){shellStage("guard.shell.lost");active=false;}
            continue;
        }
        missing=0;nextScan=GetTickCount64()+1250;
        observe(s,autoHidden(id.task));
        active=settle(s,id,parent,done);
    }
    if(hook)UnhookWinEvent(hook);
    shellStage("restore.begin",read(s.started));
    bool restored=restore(s,true);
    InterlockedExchange(&s.finished,restored?1:-1);
    shellStage(restored?"restore.confirmed":"restore.rejected");
    return !restored?3:active?0:2;
}
}
