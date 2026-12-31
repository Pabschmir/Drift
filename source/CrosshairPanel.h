#pragma once
// The flyout owns its location for this process. It never changes the aim monitor.
namespace aimPanel {
struct Placement {POINT origin{};float scale=1;};
Placement fit(RECT area,POINT point,POINT grab,float scale){
    const LONG w=max(1L,area.right-area.left),h=max(1L,area.bottom-area.top);
    scale=min(scale,min(w/float(popWidth),h/float(crosshair::height)));
    return {{clamp(point.x-lround(grab.x*scale),area.left,area.right-lround(popWidth*scale)),
             clamp(point.y-lround(grab.y*scale),area.top,area.bottom-lround(crosshair::height*scale))},scale};
}
Placement location,prior;
bool moved=false,dragging=false,hadPosition=false;
POINT grab{},start{};
HMONITOR last=nullptr;
float factor=1;
float scale(float normal){return panel==RETICLE?location.scale:normal;}
bool locate(POINT point,POINT offset){
    auto monitor=MonitorFromPoint(point,MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{sizeof(mi)};
    if(!GetMonitorInfoW(monitor,&mi))return false;
    if(monitor!=last){
        factor=dpi;last=monitor;
        if(auto dll=LoadLibraryExW(L"shcore.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32)){
            using Query=HRESULT(WINAPI*)(HMONITOR,int,UINT*,UINT*);
            auto query=reinterpret_cast<Query>(GetProcAddress(dll,"GetDpiForMonitor"));
            UINT dx=96,dy=96;
            if(query&&SUCCEEDED(query(monitor,0,&dx,&dy))&&dx)factor=dx/96.f;
            FreeLibrary(dll);
        }
    }
    location=fit(mi.rcWork,point,offset,factor);
    SetWindowPos(pop,HWND_TOPMOST,location.origin.x,location.origin.y,lround(popWidth*location.scale),
                 lround(crosshair::height*location.scale),SWP_NOACTIVATE);
    return true;
}
void place(POINT anchor){
    last=nullptr;
    if(!locate(moved?location.origin:anchor,{}))location.scale=dpi;
}
void stop(bool cancel=false){
    if(!dragging)return;
    dragging=false;
    if(GetCapture()==pop)ReleaseCapture();
    if(cancel){
        location=prior;moved=hadPosition;popHeight=0;drawPanel();
    }
}
bool handle(UINT msg,WPARAM key,int x,int y){
    if(msg==WM_LBUTTONDOWN&&y<46&&x<125){
        if(!GetCursorPos(&start))return true;
        grab={x,y};prior=location;hadPosition=moved;
        SetCapture(pop);dragging=GetCapture()==pop;return true;
    }
    if(dragging){
        if(msg==WM_MOUSEMOVE){
            POINT pt{};
            if(GetCursorPos(&pt)&&(pt.x!=start.x||pt.y!=start.y)){
                float old=location.scale;
                if(locate(pt,grab)){
                    bool repaint=!moved||old!=location.scale;
                    moved=true;start=pt;
                    if(repaint)drawPanel();
                }
            }
            return true;
        }
        if(msg==WM_LBUTTONUP||msg==WM_CANCELMODE||msg==WM_CAPTURECHANGED||(msg==WM_KEYDOWN&&key==VK_ESCAPE)){
            stop(msg==WM_KEYDOWN||msg==WM_CANCELMODE);return true;
        }
    }
    if((msg==WM_LBUTTONDOWN&&x>=214&&x<328&&y>=92&&y<129&&moved)||(msg==WM_KEYDOWN&&key==VK_HOME)){
        stop();moved=false;popHeight=0;drawPanel();return true;
    }
    if(msg==WM_DISPLAYCHANGE||(msg==WM_SETTINGCHANGE&&key==SPI_SETWORKAREA)){
        last=nullptr;popHeight=0;drawPanel();
    }
    return false;
}
}