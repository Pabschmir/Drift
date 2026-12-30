// All HWND and immediate-context operations stay on the UI thread.
bool ready=false,waiting=false;
ULONGLONG started=0;
void stopLive(HWND hwnd,PCWSTR message){
    monitor.stop();renderer.previous=-2;
    const float black[4]{0,0,0,1};
    for(auto tex:{&renderer.input,&renderer.temp,&renderer.soft})if(tex->rtv)renderer.ctx->ClearRenderTargetView(tex->rtv.Get(),black);
    waiting=false;status=message;dirty=true;
    if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);
}
void schedule(HWND hwnd){
    KillTimer(hwnd,1);
    if(ready&&IsWindowVisible(hwnd)&&!IsIconic(hwnd)&&(monitor.session||(!paused&&pattern==5)))
        SetTimer(hwnd,1,occluded?500:quality==2?33:quality==1?50:100,nullptr);
}
void update(HWND hwnd){
    if(!ready||IsIconic(hwnd)||!IsWindowVisible(hwnd))return;
    if(occluded&&chain->Present(0,DXGI_PRESENT_TEST)==DXGI_STATUS_OCCLUDED)return;
    if(occluded){occluded=false;schedule(hwnd);dirty=true;}
    if(monitor.session){
        try{
            if(monitor.frame(renderer)){waiting=false;dirty=true;lastFrame=GetTickCount64();}
            if(waiting&&GetTickCount64()-lastFrame>3000)stopLive(hwnd,L"Desktop unavailable   /   Capture stopped");
            if(waiting)return;
        }catch(...){stopLive(hwnd,L"Capture stopped   /   Keep the preview on one display");}
    }
    if(!dirty&&(pattern!=5||paused||monitor.session))return;
    // Back off when repeated rendering misses the selected frame budget.
    auto beginFrame=GetTickCount64();
    render(float((GetTickCount64()-started)%160000)/1000);
    dirty=false;
    HRESULT result=chain->Present(1,0);
    if(result==DXGI_STATUS_OCCLUDED){
        occluded=true;
        if(monitor.session)stopLive(hwnd,L"Capture stopped while hidden");
        schedule(hwnd);
    }else check(result);
    static int misses=0;
    misses=GetTickCount64()-beginFrame>(quality==2?40u:65u)?misses+1:0;
    if(misses>=6&&quality){
        --quality;misses=0;dirty=true;
        if(!quality&&monitor.session)stopLive(hwnd,L"Lite fallback   /   Capture stopped");
        else{monitor.rate(quality);status=L"Reduced quality after sustained slow frames";}
        schedule(hwnd);
    }
}
void adjust(int x){
    if(drag<0)return;
    float fraction=clamp((x-(27+drag/4*272))/246.f,0.f,1.f);
    float step=drag>=8&&drag<=10?.05f:1.f;
    presets[material].v[drag]=roundf(fraction*maximum[drag]/step)*step;
    dirty=true;
}
void select(HWND hwnd,int x,int y,bool reset){
    if(y>=465&&y<534){
        bool top=y<501;
        if(x>=24&&x<708){
            int i=(x-24)/114;
            if(top)material=i;
            else{
                if(monitor.session)stopLive(hwnd,L"Desktop capture stopped");
                pattern=i;paused=false;started=GetTickCount64();
            }
        }else if(x>=745&&x<1096){
            int i=(x-745)/117;
            if(top){
                quality=i;monitor.rate(quality);
                if(!quality&&monitor.session)stopLive(hwnd,L"Lite   /   Desktop capture off");
            }else if(i==0){
                if(monitor.session)stopLive(hwnd,L"Desktop capture stopped");
                else if(!quality||!hardware)status=L"Live requires hardware and Balanced or Full";
                else if(MessageBoxW(hwnd,L"Use Windows Graphics Capture on this display? The lab samples the area behind the preview on the GPU. No desktop frames are saved. Press Esc to stop.",L"Live desktop preview",MB_YESNO|MB_DEFBUTTON2|MB_ICONINFORMATION)==IDYES){
                    try{
                        monitor.start(hwnd,quality);lastFrame=GetTickCount64();waiting=true;
                        status=L"Live desktop   /   Esc stops capture   /   Moving the window stops capture";
                    }catch(...){stopLive(hwnd,L"Live unavailable   /   Using generated scene");}
                }
            }else if(i==1&&material!=optics::Matte){
                static COLORREF custom[16]{};
                UINT& c=presets[material].tint;
                CHOOSECOLORW picker{sizeof(picker)};picker.hwndOwner=hwnd;
                picker.rgbResult=RGB(c>>16,c>>8,c);picker.lpCustColors=custom;picker.Flags=CC_FULLOPEN|CC_RGBINIT;
                if(ChooseColorW(&picker))c=RGB(GetBValue(picker.rgbResult),GetGValue(picker.rgbResult),GetRValue(picker.rgbResult));
            }else if(i==2)presets[material]=optics::defaults[material];
        }
    }else if(x>=19&&x<1107&&y>=546&&y<742){
        int i=((x-19)/272)*4+(y-546)/49;
        if(enabled(i)){
            if(reset)presets[material].v[i]=optics::defaults[material].v[i];
            else{drag=i;SetCapture(hwnd);adjust(x);}
        }
    }
    dirty=true;schedule(hwnd);InvalidateRect(hwnd,nullptr,FALSE);
}
RECT fit(HMONITOR screen,UINT dpiValue){
    MONITORINFO info{sizeof(info)};GetMonitorInfoW(screen,&info);
    auto a=info.rcWork;
    float factor=min({dpiValue/96.f,(a.right-a.left-40.f)/W,(a.bottom-a.top-78.f)/F});
    RECT r{0,0,LONG(W*factor),LONG(F*factor)};
    AdjustWindowRectExForDpi(&r,WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,FALSE,0,dpiValue);
    OffsetRect(&r,a.left+(a.right-a.left-r.right-r.left)/2,a.top+(a.bottom-a.top-r.bottom-r.top)/2);
    return r;
}
LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp)try{
    switch(msg){
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT paintInfo{};BeginPaint(hwnd,&paintInfo);EndPaint(hwnd,&paintInfo);
        dirty=true;update(hwnd);return 0;}
    case WM_TIMER:if(wp==1)update(hwnd);return 0;
    case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:
        select(hwnd,int(GET_X_LPARAM(lp)/scale),int(GET_Y_LPARAM(lp)/scale),msg==WM_RBUTTONDOWN);return 0;
    case WM_MOUSEMOVE:
        if(drag>=0){adjust(int(GET_X_LPARAM(lp)/scale));InvalidateRect(hwnd,nullptr,FALSE);}return 0;
    case WM_LBUTTONUP:case WM_CAPTURECHANGED:
        drag=-1;if(GetCapture()==hwnd)ReleaseCapture();return 0;
    case WM_KEYDOWN:
        if(wp=='G'){
            if(monitor.session)stopLive(hwnd,L"Desktop capture stopped");
            material=0;quality=2;pattern=0;presets[0]=optics::defaults[0];presets[0].v[1]=0;
            status=L"Grid check   /   Zero blur   /   Left off, right on";
            dirty=true;InvalidateRect(hwnd,nullptr,FALSE);
        }
        if(wp==VK_ESCAPE&&monitor.session)stopLive(hwnd,L"Desktop capture stopped");
        if(wp==VK_SPACE&&pattern==5&&!monitor.session){
            static ULONGLONG pauseTime=0;
            if(paused)started+=GetTickCount64()-pauseTime;else pauseTime=GetTickCount64();
            paused=!paused;
        }
        schedule(hwnd);return 0;
    case WM_DISPLAYCHANGE:case WM_ENTERSIZEMOVE:case WM_POWERBROADCAST:
        if(monitor.session){stopLive(hwnd,L"Capture stopped   /   Choose Live desktop to resume");schedule(hwnd);}
        break;
    case WM_DPICHANGED:{
        auto r=fit(MonitorFromRect((RECT*)lp,MONITOR_DEFAULTTONEAREST),LOWORD(wp));
        SetWindowPos(hwnd,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);return 0;}
    case WM_SHOWWINDOW:case WM_SIZE:
        if(ready){
            if(monitor.session)stopLive(hwnd,L"Capture stopped   /   Window changed");
            if(msg==WM_SIZE&&wp!=SIZE_MINIMIZED&&LOWORD(lp)&&HIWORD(lp))resize(LOWORD(lp),HIWORD(lp));
            schedule(hwnd);dirty=true;
        }break;
    case WM_DESTROY:monitor.stop();PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}catch(...){monitor.stop();ready=false;PostQuitMessage(1);return 0;}
#include "MonitorTest.h"
int run(HINSTANCE instance){
    interactive=true;
    WNDCLASSW wc{};wc.hInstance=instance;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    wc.lpfnWndProc=proc;wc.lpszClassName=L"Drift.MaterialLab";wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));
    if(!RegisterClassW(&wc))throw E_FAIL;
    auto r=fit(MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY),GetDpiForSystem());
    HWND hwnd=CreateWindowW(wc.lpszClassName,L"Drift  /  Material Lab",WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,
        r.left,r.top,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);
    if(!hwnd)throw E_FAIL;
    initialize(hwnd);GetClientRect(hwnd,&r);resize(r.right,r.bottom);
    started=GetTickCount64();ready=true;ShowWindow(hwnd,SW_SHOW);UpdateWindow(hwnd);
    if(liveTest&&MessageBoxW(hwnd,L"Check desktop capture against two test colors? No images are saved.",L"Drift monitor test",MB_YESNO|MB_DEFBUTTON2)==IDYES)return testMonitor(hwnd);
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    return int(msg.wParam);
}
