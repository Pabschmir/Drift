#pragma once
// UI thread only. Retain the last covering app on each output across focus
// changes to *other* outputs. Never follow a stale or recycled HWND.
namespace navigation {
struct Owner {HWND window{};DWORD pid{};};
map<HMONITOR,Owner> games;
HMONITOR startMonitor{},requested{};
float startScale=0;
bool wasTucked=false;
bool covers(RECT r,RECT screen,bool maximized,bool caption){
    return !(maximized&&caption)&&r.left<=screen.left&&r.top<=screen.top&&
           r.right>=screen.right&&r.bottom>=screen.bottom;
}
bool eligible(Owner owner,RECT screen){
    HWND w=owner.window;
    DWORD pid=0,cloak=0;RECT r{};
    if(!w||!GetWindowThreadProcessId(w,&pid)||pid!=owner.pid||pid==GetCurrentProcessId()||
       w==GetShellWindow()||w==GetDesktopWindow()||!IsWindowVisible(w)||IsIconic(w)||
       !GetWindowRect(w,&r)||!covers(r,screen,IsZoomed(w),(GetWindowLongPtrW(w,GWL_STYLE)&WS_CAPTION)==WS_CAPTION))return false;
    if(SUCCEEDED(DwmGetWindowAttribute(w,DWMWA_CLOAKED,&cloak,sizeof cloak))&&cloak)return false;
    wchar_t name[96]{};
    return GetClassNameW(w,name,96)&&wcscmp(name,L"WorkerW")&&wcscmp(name,L"Progman")&&
        wcscmp(name,L"Shell_TrayWnd")&&wcscmp(name,L"Shell_SecondaryTrayWnd");
}
HMONITOR primary(){return MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY);}
void sample(){
    HWND fg=GetForegroundWindow();DWORD pid=0;
    if(fg)GetWindowThreadProcessId(fg,&pid);
    HMONITOR active=fg&&pid&&pid!=GetCurrentProcessId()?MonitorFromWindow(fg,MONITOR_DEFAULTTONULL):nullptr;
    for(auto i=games.begin();i!=games.end();){
        MONITORINFO m{sizeof m};
        if(!GetMonitorInfoW(i->first,&m)||!eligible(i->second,m.rcMonitor)||
           MonitorFromWindow(i->second.window,MONITOR_DEFAULTTONULL)!=i->first)i=games.erase(i);
        else ++i;
    }
    if(!active)return;
    MONITORINFO m{sizeof m};
    if(GetMonitorInfoW(active,&m)&&eligible({fg,pid},m.rcMonitor))games[active]={fg,pid};
    else games.erase(active);
}
bool hidden(HMONITOR screen,bool hide=true,bool reveal=true){
    return hide&&games.contains(screen)&&!(reveal&&startMonitor==screen);
}
void raise(HWND window){
    if(window)SetWindowPos(window,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW);
}
void finish();
}
