#pragma once
// UI-thread ownership of the two appbar HWNDs. A shell broadcast is a hint,
// never an acknowledgement that Explorer forgot a previous registration.
namespace appbars {
struct Identity {
    HWND desktop{},task{};
    DWORD pid{},low{},high{};
    bool operator==(const Identity&)const=default;
};
Identity current;
bool available=false;
unsigned generation=0;

DWORD owner(HWND w){
    DWORD pid=0;
    if(w)GetWindowThreadProcessId(w,&pid);
    return pid;
}
Identity probe(){
    HWND desktop=GetShellWindow(),task=nullptr;
    DWORD pid=owner(desktop);
    if(!pid){shellStage("probe.desktop.missing");return {};}
    // A hidden tray relay has the same class. Reject ambiguous matches.
    for(HWND w=nullptr;(w=FindWindowExW(nullptr,w,L"Shell_TrayWnd",nullptr));){
        if(owner(w)!=pid)continue;
        if(task){shellStage("probe.primary.ambiguous");return {};}
        task=w;
    }
    if(!task){shellStage("probe.primary.missing");return {};}
    HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!process){shellStage("probe.process.failed",GetLastError());return {};}
    FILETIME born{},end{},kernel{},user{};
    bool ok=GetProcessTimes(process,&born,&end,&kernel,&user)!=0;
    if(!ok)shellStage("probe.birth.failed",GetLastError());
    CloseHandle(process);
    if(!ok)return {};
    if(desktop!=GetShellWindow()||owner(desktop)!=pid||owner(task)!=pid){
        shellStage("probe.owner.changed");return {};
    }
    return {desktop,task,pid,born.dwLowDateTime,born.dwHighDateTime};
}

RECT stripRect(RECT r,int edge,int size){
    if(edge==ABE_LEFT)r.right=r.left+size;
    if(edge==ABE_RIGHT)r.left=r.right-size;
    if(edge==ABE_TOP)r.bottom=r.top+size;
    if(edge==ABE_BOTTOM)r.top=r.bottom-size;
    return r;
}
struct Reservation {
    bool requested=false,registered=false,removing=false,placed=false;
    int edge=-1;
    RECT applied{};
    bool pending()const{return removing||(requested&&!placed);}
    void invalidate(bool newProcess){
        placed=false;
        if(newProcess)registered=removing=false; // previous Explorer's ledger ended
        else if(registered)removing=true;
    }
    bool remove(HWND w){
        placed=false;
        if(!registered&&!removing)return true;
        removing=true;
        APPBARDATA ab{sizeof(ab)};ab.hWnd=w;
        if(!available||!SHAppBarMessage(ABM_REMOVE,&ab))return shellFailure("appbar.remove",w==bar);
        registered=removing=false;
        return true;
    }
    void release(HWND w){
        requested=false;
        remove(w);
    }
    RECT place(HWND w,RECT monitor,int side,int size){
        requested=true;
        RECT fallback=stripRect(monitor,side,size);
        if(!available){placed=false;return fallback;}
        if((removing||edge!=side)&&!remove(w))return fallback;
        edge=side;
        APPBARDATA ab{sizeof(ab)};ab.hWnd=w;ab.uCallbackMessage=APPBAR;ab.uEdge=side;
        if(!registered){
            if(!SHAppBarMessage(ABM_NEW,&ab)){
                // Failure also means "already registered". Reconcile our own
                // HWND before another NEW, without claiming success.
                removing=true;
                shellStage("appbar.register",w==bar);
                return fallback;
            }
            registered=true;
        }
        ab.rc=fallback;
        if(!SHAppBarMessage(ABM_QUERYPOS,&ab)){shellStage("appbar.query",w==bar);placed=false;return fallback;}
        ab.rc=stripRect(ab.rc,side,size);
        if(ab.rc.left>=ab.rc.right||ab.rc.top>=ab.rc.bottom){shellStage("appbar.bounds",w==bar);placed=false;return fallback;}
        if(placed&&EqualRect(&applied,&ab.rc))return applied;
        placed=false;
        if(!SHAppBarMessage(ABM_SETPOS,&ab)||ab.rc.left>=ab.rc.right||ab.rc.top>=ab.rc.bottom){
            shellStage("appbar.set",w==bar);
            return fallback;
        }
        placed=true;
        return applied=ab.rc;
    }
} mainBar,secondBar;

constexpr UINT retry=179;
unsigned attempts=0;
bool armed=false;
void cancel(){
    if(armed)KillTimer(bar,retry);
    armed=false;
}
void refresh(){
    auto next=probe();
    available=next.task!=nullptr;
    if(!available){mainBar.placed=secondBar.placed=false;return;}
    if(current==next)return;
    bool replaced=current.pid!=next.pid||current.low!=next.low||current.high!=next.high;
    mainBar.invalidate(replaced);secondBar.invalidate(replaced);
    current=next;++generation;
    attempts=0;
}
bool settled(){
    return available&&mainBar.requested&&mainBar.placed&&!secondBar.pending();
}
void schedule(){
    if(closing||test||armed||attempts>=5)return;
    armed=SetTimer(bar,retry,300u<<attempts,nullptr)!=0;
    if(!armed)OutputDebugStringW(L"Drift: appbar retry timer unavailable.\n");
    ++attempts;
}
bool finish(){
    // Shell calls can dispatch messages. Confirm that both placements still
    // belong to the observed generation before allowing replacement.
    if(settled())refresh();
    if(!settled()){schedule();return false;}
    cancel();attempts=0;
    return true;
}
// One final attempt while the HWND still exists. Do not wait on a timer
// or claim an unacknowledged release when shutting down.
void finalRelease(Reservation& item,HWND w){
    if(!item.removing)return;
    refresh();
    if(!item.remove(w))OutputDebugStringW(L"Drift: appbar release unconfirmed at shutdown.\n");
}
}
