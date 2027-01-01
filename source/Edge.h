// The recovery process, not the UI, owns the Explorer visibility change.
HHOOK startHook=nullptr;
HANDLE guardProcess=nullptr;
bool recoveryBlocked=false,releasingShell=false;
unsigned guardExits=0;
LONG secondaryStatus=0;
// Separate user intent from guard lifetime. Exiting Drift restores Explorer
// without turning off the preference for the next sign-in.
bool wantTaskbar=false;
unsigned taskbarAttempts=0;
constexpr UINT taskbarRetry=99;
void retryTaskbar(){
    if(test||closing||!wantTaskbar||replaceBar)return;
    if(recoveryBlocked||taskbarAttempts>=8){
        shellStage(recoveryBlocked?"ui.retry.blocked":"ui.retry.exhausted");return;
    }
    auto delay=min(10000u,350u<<min(taskbarAttempts++,5u));
    if(SetTimer(bar,taskbarRetry,delay,nullptr))shellStage("ui.retry.ms",delay);
    else shellStage("ui.retry.timer.failed");
}
bool dockFullscreen=false;
bool tucked=false;
HWND edge=nullptr,sideA=nullptr,sideB=nullptr;
// Empty dock row areas only exist while shown. No global input hook.
void dockSides(){
    if(!sideA||!sideB||test)return;
    if(tucked||dockFullscreen||closing||!sideGesture||!IsWindowVisible(dock)){
        ShowWindow(sideA,SW_HIDE);ShowWindow(sideB,SW_HIDE);return;
    }
    RECT r{};GetWindowRect(dock,&r);
    auto side=[&](HWND w,int start,int end){
        if(end<=start){ShowWindow(w,SW_HIDE);return;}
        int across=opt.dockEdge==ABE_LEFT?r.left:opt.dockEdge==ABE_RIGHT?r.right-dxp(50):
            opt.dockEdge==ABE_TOP?r.top:r.bottom-dxp(50);
        bool v=dockSide();
        SetWindowPos(w,HWND_TOPMOST,v?across:start,v?start:across,v?dxp(50):end-start,v?end-start:dxp(50),SWP_NOACTIVATE|SWP_SHOWWINDOW);
    };
    side(sideA,dockSide()?dockArea().top:dockArea().left,(dockSide()?r.top:r.left)-dxp(15));
    side(sideB,(dockSide()?r.bottom:r.right)+dxp(15),dockSide()?dockArea().bottom:dockArea().right);
}
Str guardName(DWORD pid){return L"Local\\Drift.Shell."+to_wstring(pid);}
#include "ShellWait.h"
#include "GuardLink.h"
#include "ShellGuard.h"
constexpr auto guardLease=L"Local\\Drift.Shell.Owner.1";
int guardMain(DWORD pid){
    shellStage("guard.entry");
    shellGuard::Link link;
    if(!pid||!link.attach(guardLease,guardName(pid),pid)){
        shellStage(pid?"guard.attach.failed":"guard.argument.invalid");return 2;
    }
    int code=shellGuard::run(*link.state,link.parent,link.done,link.ready);
    shellStage("guard.exit",code);
    return code;
}
shellGuard::Link guardLink;
// Keep the session lease until the old writer has stopped AND restoration
// is verified. A timeout cannot transfer ownership or discard the journal.
constexpr UINT releaseTimer=181;
HANDLE endingGuard=nullptr;
bool releasePending=false;
unsigned releaseChecks=0,releaseHints=0;
void releaseHint(){
    // One extra check for a late Explorer return or resume after exhaustion.
    if(!test&&!closing&&releasePending&&releaseChecks>=6&&releaseHints<2){
        ++releaseHints;
        if(!SetTimer(bar,releaseTimer,350,nullptr))shellStage("ui.release.timer.failed");
    }
}
void scheduleRelease(){
    if(test||closing||!releasePending)return;
    if(releaseChecks>=6){shellStage("ui.release.exhausted");return;}
    unsigned delay=min(10000u,350u<<releaseChecks++);
    if(!SetTimer(bar,releaseTimer,delay,nullptr))shellStage("ui.release.timer.failed");
}
bool checkRelease(){
    KillTimer(bar,releaseTimer);
    if(!releasePending)return true;
    if(releasingShell||!guardLink.state)return false;
    if(endingGuard){
        if(WaitForSingleObject(endingGuard,0)!=WAIT_OBJECT_0)return false;
        CloseHandle(endingGuard);endingGuard=nullptr;
        shellStage("ui.release.exited");
    }
    auto& state=*guardLink.state;
    LONG result=shellGuard::read(state.finished);
    if(!result){
        // Unexpected death during the wait. Attempt the journal once only.
        result=shellGuard::restore(state)?1:-1;
        InterlockedExchange(&state.finished,result);
    }
    if(!shellGuard::verifyRelease(state))return false;
    guardLink.close();releasePending=false;
    recoveryBlocked=guardExits>=8;
    shellStage("ui.release.verified");
    return true;
}
void restoreShell(){
    if(releasingShell)return;
    if(releasePending){
        if(closing)checkRelease();
        return;
    }
    releasingShell=true;
    secondaryStatus=0;replaceBar=false;cancelTrayWork();trayUpdates::stop();KillTimer(bar,17);
    if(guardProcess){
        if(!SetEvent(guardLink.done))shellStage("ui.release.failed",GetLastError());
        DWORD wait=shellGuard::waitForGuard(1,&guardProcess,1500);
        bool safe=wait==WAIT_OBJECT_0;
        if(safe){
            DWORD code{};
            if(GetExitCodeProcess(guardProcess,&code))shellStage("ui.child.exit",code);
            else shellStage("ui.exit.query.failed",GetLastError());
            // Process termination is the handoff. Never race a slow guard.
            auto& state=*guardLink.state;
            LONG result=shellGuard::read(state.finished);
            safe=result?result==1:shellGuard::restore(state);
            if(!result){
                InterlockedExchange(&state.finished,safe?1:-1);
                shellStage(safe?"ui.recovered":"ui.recovery.rejected");
            }
        }else if(wait==WAIT_TIMEOUT)shellStage("ui.release.timeout");
        else shellStage("ui.release.wait.failed",GetLastError());
        if(safe)shellStage("ui.restore.confirmed");
        if(!safe){
            recoveryBlocked=true;
            if(!closing){
                releasePending=true;releaseHints=releaseChecks=0;
                if(wait!=WAIT_OBJECT_0)endingGuard=exchange(guardProcess,nullptr);
                scheduleRelease();
            }
            shellStage("ui.recovery.blocked");
        }
        if(guardProcess){CloseHandle(guardProcess);guardProcess=nullptr;}
    }
    if(!releasePending)guardLink.close();
    if(!closing)scanTray();
    releasingShell=false;
    shellStage("ui.inactive");
}
bool launchGuard(){
    DWORD pid=GetCurrentProcessId();
    wchar_t path[4096]{};
    DWORD length=GetModuleFileNameW(nullptr,path,size(path));
    if(!length||length>=size(path))return shellFailure("ui.path.failed",GetLastError());
    if(!guardLink.create(guardLease,guardName(pid),appbars::current))return false;
    Str command=L"\""+Str(path)+L"\" --guard "+to_wstring(pid);
    STARTUPINFOW si{sizeof(si)};si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
    PROCESS_INFORMATION pi{};
    if(!CreateProcessW(path,command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))
        return shellFailure("ui.launch.failed",GetLastError());
    CloseHandle(pi.hThread);guardProcess=pi.hProcess;
    InterlockedExchange(&guardLink.state->child,LONG(pi.dwProcessId));
    shellStage("ui.launched");
    HANDLE events[]={guardProcess,guardLink.ready};
    DWORD result=shellGuard::waitForGuard(2,events,2200);
    DWORD error=GetLastError();
    CloseHandle(guardLink.ready);guardLink.ready=nullptr;
    if(result==WAIT_OBJECT_0)return shellFailure("ui.child.early.exit");
    if(result==WAIT_TIMEOUT)return shellFailure("ui.ready.timeout");
    if(result!=WAIT_OBJECT_0+1)return shellFailure("ui.ready.wait.failed",error);
    shellStage("ui.ready");
    if(closing||!wantTaskbar)return shellFailure("ui.cancelled");
    appbars::refresh();
    if(appbars::current!=guardLink.state->launch)return shellFailure("ui.identity.changed");
    if(!appbars::settled())return shellFailure("ui.placement.lost");
    if(IsWindowVisible(appbars::current.task))return shellFailure("ui.primary.visible");
    if(WaitForSingleObject(guardProcess,0)!=WAIT_TIMEOUT)return shellFailure("ui.child.lost");
    if(!SetTimer(bar,17,3000,nullptr))return shellFailure("ui.watchdog.failed");
    return true;
}
void startReplacement(){
    if(test||closing||replaceBar||releasingShell||guardProcess||recoveryBlocked||releasePending||!wantTaskbar)return;
    appbars::refresh();
    if(!appbars::settled()){
        shellStage(appbars::available?"ui.placement.pending":"ui.shell.unavailable");
        appbars::schedule();return;
    }
    shellStage("ui.placed");
    cancelTrayWork();
    replaceBar=launchGuard();
    if(!replaceBar){
        restoreShell();controlHint=L"Waiting for Windows taskbar";retryTaskbar();
    }
    else{
        shellStage("ui.active");
        trayUpdates::start();scanTray();KillTimer(bar,taskbarRetry);
        if(controlHint==L"Waiting for Windows taskbar")controlHint.clear();
    }
}
void manualTaskbarRetry(){
    if(test||closing||health::safe||releasingShell)return;
    if(replaceBar){
        if(guardProcess&&guardLink.state&&WaitForSingleObject(guardProcess,0)==WAIT_TIMEOUT&&
           shellGuard::read(guardLink.state->secondaryPending)){
            InterlockedExchange(&guardLink.state->secondaryRetry,1);
            shellStage("ui.retry.secondary");
        }
        return;
    }
    if(guardProcess)return;
    shellStage("ui.retry.manual");
    releaseHints=releaseChecks=0;
    if(!checkRelease()){
        scheduleRelease();
        shellStage("ui.retry.unverified");
        MessageBoxW(bar,L"Windows has not confirmed taskbar restoration. Drift will keep the dock available. Check Startup.log for details.",L"Drift",MB_OK|MB_ICONWARNING);
        return;
    }
    KillTimer(bar,taskbarRetry);
    taskbarAttempts=guardExits=0;recoveryBlocked=false;
    appbars::cancel();appbars::attempts=0;
    if(wantTaskbar)retryTaskbar();
}
void swapShell(){
    if(health::safe)return;
    if(test)return;
    if(recoveryBlocked&&!wantTaskbar){
        manualTaskbarRetry();
        if(recoveryBlocked)return;
    }
    bool next=!wantTaskbar;
    if(!dockIntent::store(next)){
        // A user requesting native navigation must still be able to opt out now.
        if(!next){wantTaskbar=false;KillTimer(bar,taskbarRetry);restoreShell();}
        MessageBoxW(bar,next?L"Cannot save Drift.ini. Check folder permissions. Windows will keep its taskbar.":
            L"Replacement stopped for this session. Drift.ini could not be updated. Check permissions before restarting.",L"Drift",MB_OK|MB_ICONWARNING);
        return;
    }
    wantTaskbar=next;
    shellStage(wantTaskbar?"ui.requested":"ui.disabled");
    KillTimer(bar,taskbarRetry);taskbarAttempts=0;
    if(wantTaskbar){guardExits=0;startReplacement();}
    else restoreShell();
}
void loadTaskbarPreference(){
    wantTaskbar=dockIntent::load();
    shellStage(wantTaskbar?"ui.requested":"ui.disabled");
}
void syncGlass();
void placeEdge(){
    if(test||!edge)return;
    if(!autoDock||dockFullscreen){ShowWindow(edge,SW_HIDE);return;}
    auto a=dockArea();
    int depth=max(1,MulDiv(appearance::sensitivity,int(GetDpiForWindow(dock)),96));
    RECT strip=appbars::stripRect(a,opt.dockEdge,depth);
    // Keep a second narrow approach above the native taskbar while waiting
    // for replacement. The gap between the two strips stays click-through.
    if(!dockScreen::secondary&&opt.dockEdge==ABE_BOTTOM&&opt.barEdge!=ABE_BOTTOM){
        strip.bottom=screenH;
        if(!wantTaskbar||replaceBar||a.bottom>=screenH-depth)strip.top=screenH-depth;
    }
    int width=strip.right-strip.left,height=strip.bottom-strip.top;
    HRGN region=nullptr;
    if(opt.dockEdge==ABE_BOTTOM&&height>depth){
        region=CreateRectRgn(0,0,width,depth);
        auto outer=CreateRectRgn(0,height-depth,width,height);
        bool valid=region&&outer&&CombineRgn(region,region,outer,RGN_OR)!=ERROR;
        if(outer)DeleteObject(outer);
        if(!valid){if(region)DeleteObject(region);region=nullptr;height=depth;}
    }
    if(!SetWindowRgn(edge,region,FALSE)){
        if(region)DeleteObject(region);
        ShowWindow(edge,SW_HIDE);shellTrace(L"Drift: dock edge region failed\n");return;
    }
    if(!SetWindowPos(edge,HWND_TOPMOST,strip.left,strip.top,width,height,SWP_NOACTIVATE|SWP_SHOWWINDOW)){
        ShowWindow(edge,SW_HIDE);shellTrace(L"Drift: dock edge placement failed\n");
    }
}
void reveal(){
    if(test||dockFullscreen||!autoDock)return;
    KillTimer(bar,11);
    if(tucked||!IsWindowVisible(dock)){
        auto r=dockBounds(shelfWidth);
        if(!SetWindowPos(dock,HWND_TOPMOST,r.left,r.top,r.right-r.left,r.bottom-r.top,
                         SWP_NOACTIVATE|SWP_SHOWWINDOW)||!IsWindowVisible(dock)){
            shellTrace(L"Drift: dock reveal failed\n");return;
        }
        tucked=false;dockSlide(dxp(56),true);comp->Commit();syncGlass();
        shellTrace(L"Drift: dock revealed\n");
    }
    dockSides();SetTimer(bar,10,appearance::hideDelay,nullptr);
}
void checkEdge(){
    KillTimer(bar,10);
    if(!autoDock||dockFullscreen||tucked||test||!IsWindowVisible(edge))return;
    POINT pt;GetCursorPos(&pt);
    RECT edgeRect{};GetWindowRect(edge,&edgeRect);
    bool trigger=PtInRect(&edgeRect,pt)&&WindowFromPoint(pt)==edge;
    ScreenToClient(dock,&pt);pt=logicalDock(pt);
    bool close=pt.y>=0&&pt.y<=dxp(85)&&(sideGesture||(pt.x>=-dxp(15)&&pt.x<=dxp(shelfWidth+15)));
    if(GetTickCount64()<attention::holdUntil||movingDock||previewOpen()||close||trigger||inMenu||IsWindowVisible(pop)){SetTimer(bar,10,appearance::hideDelay,nullptr);return;}
    shellTrace(L"Drift: dock tucked\n");
    hidePreview();tucked=true;syncGlass();dockSides();dockSlide(dxp(78),false);
    magnify(-1);comp->Commit();SetTimer(bar,11,UINT(ceil(motion::scaledDuration(100)))+10,nullptr);
}
void resetEdge(){
    if(test)return;
    KillTimer(bar,11);KillTimer(bar,10);
    tucked=false;dockSlide(0,false);comp->Commit();
    ShowWindow(dock,dockFullscreen?SW_HIDE:SW_SHOWNOACTIVATE);
    shellTrace(dockFullscreen?L"Drift: dock fullscreen hold\n":L"Drift: dock reset visible\n");
    syncGlass();dockSides();placeEdge();if(autoDock)SetTimer(bar,10,1300,nullptr);
}
