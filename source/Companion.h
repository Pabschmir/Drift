#pragma once
// The companion owns only its surface and layout. Both bars use the same
// media session, inbox and clock, with one interactive flyout at a time.
namespace companion {
HWND window=nullptr;
Panel surface;
HMONITOR display=nullptr;
RECT bounds{},monitor{};
bool registered=false,invoking=false;
float scale=1,popupScale=1;
int edge=-1;
BOOL CALLBACK findDisplay(HMONITOR h,HDC,LPRECT,LPARAM data){
    MONITORINFO info{sizeof(info)};
    if(GetMonitorInfoW(h,&info)&&!(info.dwFlags&MONITORINFOF_PRIMARY)){
        *reinterpret_cast<HMONITOR*>(data)=h;
        return FALSE;
    }
    return TRUE;
}
void unregisterBar(){
    if(registered){
        registered=false;
        APPBARDATA ab{sizeof(ab)};ab.hWnd=window;SHAppBarMessage(ABM_REMOVE,&ab);
    }
}
void detach(){
    if(!window)return;
    if(opened)hidePanel();
    unregisterBar();
    display=nullptr;hover=EMPTY;hits.clear();bounds={};
    ShowWindow(window,SW_HIDE);
}
void visibility(){
    if(!display)return;
    HWND fg=GetForegroundWindow();RECT r{};
    bool full=fg&&fg!=pop&&fg!=GetDesktopWindow()&&fg!=GetShellWindow()&&!IsZoomed(fg)&&
        GetWindowRect(fg,&r)&&r.left<=monitor.left&&r.top<=monitor.top&&r.right>=monitor.right&&r.bottom>=monitor.bottom;
    if(full){
        wchar_t name[64]{};GetClassNameW(fg,name,64);
        if(!wcscmp(name,L"Progman")||!wcscmp(name,L"WorkerW"))full=false;
    }
    if(full&&IsWindowVisible(window))ShowWindow(window,SW_HIDE);
    if(!full&&!IsWindowVisible(window))ShowWindow(window,SW_SHOWNOACTIVATE);
}
void place(){
    if(!window||test)return;
    HMONITOR next=nullptr;
    if(opt.secondBar)EnumDisplayMonitors(nullptr,nullptr,findDisplay,reinterpret_cast<LPARAM>(&next));
    MONITORINFO info{sizeof(info)};
    if(!next||!GetMonitorInfoW(next,&info)){detach();return;}
    if(display!=next||!EqualRect(&monitor,&info.rcMonitor)){
        detach();display=next;monitor=info.rcMonitor;
        // Move first so Windows supplies this screen's effective DPI.
        SetWindowPos(window,nullptr,monitor.left,monitor.top,1,1,SWP_NOACTIVATE|SWP_NOZORDER);
    }
    popupScale=max(1u,GetDpiForWindow(window))/96.f;
    popupScale=min(popupScale,min((monitor.right-monitor.left-8)/344.f,(monitor.bottom-monitor.top-90)/544.f));
    scale=GetDpiForWindow(window)/96.f*opt.secondSize*.01f;
    scale=clamp(scale,.5f,max(.5f,(monitor.right-monitor.left)/270.f));
    int h=lround(30*scale);
    if(edge!=opt.secondEdge){unregisterBar();edge=opt.secondEdge;bounds={};}
    APPBARDATA ab{sizeof(ab)};ab.hWnd=window;ab.uCallbackMessage=APPBAR;ab.uEdge=edge;
    if(!registered)registered=SHAppBarMessage(ABM_NEW,&ab)!=0;
    auto sizeEdge=[&]{
        if(edge==ABE_TOP)ab.rc.bottom=ab.rc.top+h;
        if(edge==ABE_BOTTOM)ab.rc.top=ab.rc.bottom-h;
        if(edge==ABE_LEFT)ab.rc.right=ab.rc.left+h;
        if(edge==ABE_RIGHT)ab.rc.left=ab.rc.right-h;
    };
    ab.rc=monitor;sizeEdge();
    if(registered){
        SHAppBarMessage(ABM_QUERYPOS,&ab);sizeEdge();
        if(!EqualRect(&bounds,&ab.rc))SHAppBarMessage(ABM_SETPOS,&ab);
    }
    bounds=ab.rc;
    int cx=bounds.right-bounds.left,cy=bounds.bottom-bounds.top;
    width=int(ceil((side()?cy:cx)/scale));
    SetWindowPos(window,HWND_TOPMOST,bounds.left,bounds.top,cx,cy,SWP_NOACTIVATE);
    visibility();
}
Button hit(int x){
    for(auto& a:hits)if(x>=a.x&&x<a.x+a.w)return a.id;
    return EMPTY;
}
void draw(){
    if(display)surface.draw(side()?30:width,side()?width:30,[](Paint& p){renderBar(p,true);},scale/dpi);
    secondSong.update(!display,surface,scale/dpi);
}
RECT popupBounds(int w,int h){
    int pw=lround(w*popupScale),ph=lround(h*popupScale);
    int x=bounds.left+lround(anchor*scale)-pw/2,y=bounds.top+lround(anchor*scale)-ph/2;
    int gap=lround(6*popupScale);
    if(side())x=edge==ABE_LEFT?bounds.right+gap:bounds.left-gap-pw;
    else y=edge==ABE_TOP?bounds.bottom+gap:bounds.top-gap-ph;
    x=clamp(x,int(monitor.left)+2,max(int(monitor.left)+2,int(monitor.right)-pw-2));
    y=clamp(y,int(monitor.top)+2,max(int(monitor.top)+2,int(monitor.bottom)-ph-2));
    return {x,y,x+pw,y+ph};
}
}
