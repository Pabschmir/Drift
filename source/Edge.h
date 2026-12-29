// The recovery process, not the UI, owns the Explorer visibility change.
HANDLE releaseShell=nullptr,guardProcess=nullptr;
// Separate user intent from guard lifetime. Exiting Drift restores Explorer
// without turning off the preference for the next sign-in.
bool wantTaskbar=false;
unsigned taskbarAttempts=0;
constexpr UINT taskbarRetry=99;
void retryTaskbar(){
    if(!test&&!closing&&wantTaskbar&&!replaceBar)
        SetTimer(bar,taskbarRetry,min(10000u,350u<<min(taskbarAttempts++,5u)),nullptr);
}
bool tucked=false;
HWND edge=nullptr,sideA=nullptr,sideB=nullptr;
// Empty dock row areas only exist while shown. No global input hook.
void dockSides(){
    if(!sideA||!sideB||test)return;
    if(tucked||fullscreen||closing||!sideGesture||!IsWindowVisible(dock)){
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
// Only the guard changes secondary taskbar visibility. Remember exactly which
// Explorer windows we hid so disabling replacement also works after hot-plug.
namespace secondaryBars {
set<HWND> hidden;
bool isExplorerBar(HWND w){
    wchar_t name[48]{};
    if(!GetClassNameW(w,name,size(name))||wcscmp(name,L"Shell_SecondaryTrayWnd"))return false;
    DWORD owner=0,shell=0;
    GetWindowThreadProcessId(w,&owner);
    GetWindowThreadProcessId(GetShellWindow(),&shell);
    return shell&&owner==shell;
}
void hide(HWND w){
    if(IsWindowVisible(w)&&isExplorerBar(w)&&ShowWindowAsync(w,SW_HIDE))hidden.insert(w);
}
void CALLBACK shown(HWINEVENTHOOK,DWORD,HWND w,LONG object,LONG child,DWORD,DWORD){
    if(w&&object==OBJID_WINDOW&&child==CHILDID_SELF)hide(w);
}
void scan(){
    erase_if(hidden,[](HWND w){return !isExplorerBar(w);});
    HWND w=nullptr;
    while((w=FindWindowExW(nullptr,w,L"Shell_SecondaryTrayWnd",nullptr)))hide(w);
}
void restore(){
    for(HWND w:hidden)if(isExplorerBar(w))ShowWindowAsync(w,SW_SHOWNOACTIVATE);
    hidden.clear();
}
}
int guardMain(DWORD pid){
    if(!pid)return 1;
    HANDLE parent=OpenProcess(SYNCHRONIZE,FALSE,pid);
    HANDLE done=OpenEventW(SYNCHRONIZE,FALSE,guardName(pid).c_str());
    HANDLE ready=OpenEventW(EVENT_MODIFY_STATE,FALSE,(guardName(pid)+L".Ready").c_str());
    HWND task=explorerTaskbar();
    if(!parent||!done||!ready||!task||WaitForSingleObject(parent,0)!=WAIT_TIMEOUT)return 2;
    bool visible=IsWindowVisible(task);
    APPBARDATA ab{sizeof(ab)};ab.hWnd=task;
    auto prior=SHAppBarMessage(ABM_GETSTATE,&ab);
    bool change=(prior&ABS_AUTOHIDE)==0;
    // Preserve the user's desired auto-hide state separately while Drift owns the taskbar.
    HANDLE autoHidePref=CreateEventW(nullptr,TRUE,!change,(guardName(pid)+L".AutoHide").c_str());
    auto apply=[&](HWND w){
        ab.hWnd=w;
        ab.lParam=SHAppBarMessage(ABM_GETSTATE,&ab)|ABS_AUTOHIDE;
        SHAppBarMessage(ABM_SETSTATE,&ab);
    };
    auto hook=SetWinEventHook(EVENT_OBJECT_SHOW,EVENT_OBJECT_SHOW,nullptr,secondaryBars::shown,
                              0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
    secondaryBars::scan();
    if(change)apply(task);
    ShowWindowAsync(task,SW_HIDE);
    SetEvent(ready);
    HANDLE events[]={parent,done};
    auto nextScan=GetTickCount64()+1250;
    for(;;){
        auto tick=GetTickCount64();
        DWORD result=MsgWaitForMultipleObjects(2,events,FALSE,tick>=nextScan?0:DWORD(nextScan-tick),QS_ALLINPUT);
        if(result!=WAIT_TIMEOUT&&result!=WAIT_OBJECT_0+2)break;
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE))DispatchMessageW(&msg);
        if(GetTickCount64()<nextScan)continue;
        nextScan=GetTickCount64()+1250;
        secondaryBars::scan();
        HWND now=explorerTaskbar();
        if(now&&now!=task){task=now;visible=true;apply(now);}
        if(now&&IsWindowVisible(now))ShowWindowAsync(now,SW_HIDE);
    }
    if(hook)UnhookWinEvent(hook);
    secondaryBars::restore();
    task=explorerTaskbar();ab.hWnd=task;
    if(task&&visible)ShowWindowAsync(task,SW_SHOWNOACTIVATE);
    if(autoHidePref){change=WaitForSingleObject(autoHidePref,0)!=WAIT_OBJECT_0;CloseHandle(autoHidePref);}
    if(change&&task){ab.lParam=SHAppBarMessage(ABM_GETSTATE,&ab)&~ABS_AUTOHIDE;SHAppBarMessage(ABM_SETSTATE,&ab);}
    return 0;
}
void restoreShell(){
    trayUpdates::stop();KillTimer(bar,17);replaceBar=false;
    if(releaseShell){SetEvent(releaseShell);CloseHandle(releaseShell);releaseShell=nullptr;}
    if(guardProcess){WaitForSingleObject(guardProcess,1500);CloseHandle(guardProcess);guardProcess=nullptr;}
}
void startReplacement(){
    if(test||closing||replaceBar||!wantTaskbar)return;
    if(!explorerTaskbar()){retryTaskbar();return;}
    DWORD pid=GetCurrentProcessId();auto name=guardName(pid);
    releaseShell=CreateEventW(nullptr,TRUE,FALSE,name.c_str());
    HANDLE ready=CreateEventW(nullptr,TRUE,FALSE,(name+L".Ready").c_str());
    wchar_t path[4096];GetModuleFileNameW(nullptr,path,size(path));
    Str command=L"\""+Str(path)+L"\" --guard "+to_wstring(pid);
    STARTUPINFOW si{sizeof(si)};si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
    PROCESS_INFORMATION pi{};
    if(ready&&releaseShell&&CreateProcessW(path,command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi)){
        CloseHandle(pi.hThread);guardProcess=pi.hProcess;
        HANDLE events[]={ready,guardProcess};
        replaceBar=WaitForMultipleObjects(2,events,FALSE,2200)==WAIT_OBJECT_0;
    }
    if(ready)CloseHandle(ready);if(replaceBar){trayUpdates::start();SetTimer(bar,17,3000,nullptr);}
    if(!replaceBar){restoreShell();controlHint=L"Waiting for Windows taskbar";retryTaskbar();}
    else{taskbarAttempts=0;KillTimer(bar,taskbarRetry);if(controlHint==L"Waiting for Windows taskbar")controlHint.clear();}
}
void swapShell(){
    if(health::safe)return;
    if(test)return;
    wantTaskbar=!wantTaskbar;
    WritePrivateProfileStringW(L"Layout",L"ReplaceTaskbar",wantTaskbar?L"1":L"0",settings.c_str());
    KillTimer(bar,taskbarRetry);taskbarAttempts=0;
    if(wantTaskbar)startReplacement();
    else restoreShell();
}
void loadTaskbarPreference(){
    bool once=GetPrivateProfileIntW(L"Layout",L"RestoreTaskbarReplacementOnce",0,settings.c_str())!=0;
    wantTaskbar=GetPrivateProfileIntW(L"Layout",L"ReplaceTaskbar",once,settings.c_str())!=0;
    if(once&&WritePrivateProfileStringW(L"Layout",L"ReplaceTaskbar",wantTaskbar?L"1":L"0",settings.c_str()))
        WritePrivateProfileStringW(L"Layout",L"RestoreTaskbarReplacementOnce",nullptr,settings.c_str());
    retryTaskbar();
}
void syncGlass();
void placeEdge(){
    if(test||!edge)return;
    if(!autoDock||fullscreen){ShowWindow(edge,SW_HIDE);return;}
    auto a=dockArea();
    if(!dockScreen::secondary&&opt.dockEdge==ABE_BOTTOM&&opt.barEdge!=ABE_BOTTOM)a.bottom=screenH;
    if(opt.dockEdge==ABE_LEFT)a.right=a.left+appearance::sensitivity;
    if(opt.dockEdge==ABE_RIGHT)a.left=a.right-appearance::sensitivity;
    if(opt.dockEdge==ABE_TOP)a.bottom=a.top+appearance::sensitivity;
    if(opt.dockEdge==ABE_BOTTOM)a.top=a.bottom-appearance::sensitivity;
    SetWindowPos(edge,HWND_TOPMOST,a.left,a.top,a.right-a.left,a.bottom-a.top,SWP_NOACTIVATE|SWP_SHOWWINDOW);
}
void reveal(){
    if(test||fullscreen||!autoDock)return;
    KillTimer(bar,11);
    if(tucked){
        tucked=false;
        dockSlide(dxp(56),true);comp->Commit();
        auto r=dockBounds(shelfWidth);
        SetWindowPos(dock,HWND_TOPMOST,r.left,r.top,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_SHOWWINDOW);
    }
    dockSides();SetTimer(bar,10,appearance::hideDelay,nullptr);
}
void checkEdge(){
    KillTimer(bar,10);
    if(!autoDock||fullscreen||tucked||test)return;
    POINT pt;GetCursorPos(&pt);
    RECT edgeRect{};GetWindowRect(edge,&edgeRect);
    bool trigger=PtInRect(&edgeRect,pt);
    ScreenToClient(dock,&pt);pt=logicalDock(pt);
    bool close=pt.y>=0&&pt.y<=dxp(85)&&(sideGesture||(pt.x>=-dxp(15)&&pt.x<=dxp(shelfWidth+15)));
    if(GetTickCount64()<attention::holdUntil||movingDock||previewOpen()||close||trigger||inMenu||IsWindowVisible(pop)){SetTimer(bar,10,appearance::hideDelay,nullptr);return;}
    hidePreview();tucked=true;syncGlass();dockSides();dockSlide(dxp(78),false);
    magnify(-1);comp->Commit();SetTimer(bar,11,UINT(ceil(motion::scaledDuration(100)))+10,nullptr);
}
void resetEdge(){
    if(test)return;
    KillTimer(bar,11);KillTimer(bar,10);
    tucked=false;dockSlide(0,false);comp->Commit();
    if(!fullscreen)ShowWindow(dock,SW_SHOWNOACTIVATE);
    syncGlass();dockSides();placeEdge();if(autoDock)SetTimer(bar,10,1300,nullptr);
}
