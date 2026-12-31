#pragma once
// The companion owns only its surface and layout. Both bars use the same
// media session, inbox and clock, with one interactive flyout at a time.
namespace companion {
HWND window=nullptr;
Panel surface;
HMONITOR display=nullptr;
RECT bounds{},monitor{};
bool invoking=false;
float scale=1,popupScale=1,basePopupScale=1;
int edge=-1;
void unregisterBar(){
    appbars::secondBar.release(window);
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
    if(opt.secondBar&&displays::connected.size()>1)next=displays::connected[1].handle;
    MONITORINFO info{sizeof(info)};
    if(!next||!GetMonitorInfoW(next,&info)||(info.dwFlags&MONITORINFOF_PRIMARY)){detach();return;}
    if(display!=next||!EqualRect(&monitor,&info.rcMonitor)){
        detach();display=next;monitor=info.rcMonitor;
        // Move first so Windows supplies this screen's effective DPI.
        SetWindowPos(window,nullptr,monitor.left,monitor.top,1,1,SWP_NOACTIVATE|SWP_NOZORDER);
    }
    popupScale=max(1u,GetDpiForWindow(window))/96.f;
    popupScale=min(popupScale,min((monitor.right-monitor.left-8)/344.f,(monitor.bottom-monitor.top-90)/544.f));
    basePopupScale=popupScale;
    scale=GetDpiForWindow(window)/96.f*displays::sizeOf(true)*.01f;
    scale=clamp(scale,.5f,max(.5f,(monitor.right-monitor.left)/270.f));
    int h=lround(30*scale);
    edge=displays::edge(true);
    bounds=appbars::secondBar.place(window,monitor,edge,h);
    int cx=bounds.right-bounds.left,cy=bounds.bottom-bounds.top;
    width=int(ceil((side()?cy:cx)/scale));
    if(!SetWindowPos(window,HWND_TOPMOST,bounds.left,bounds.top,cx,cy,SWP_NOACTIVATE))
        appbars::secondBar.placed=false;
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
float popupFit(int w,int h,float preferred){
    float width=float(monitor.right-monitor.left-6),height=float(monitor.bottom-monitor.top-6);
    if(side())width-=bounds.right-bounds.left+12;else height-=bounds.bottom-bounds.top+12;
    return max(.1f,min({preferred,width/max(1,w),height/max(1,h)}));
}
void fitPopup(int w,int h){
    if(display&&!test)popupScale=popupFit(w,h,basePopupScale);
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
