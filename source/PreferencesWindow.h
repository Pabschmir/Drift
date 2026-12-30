namespace preferencesWindow {
Panel surface;
POINT pointer{-1,-1};
float scale=1;
constexpr auto section=L"SettingsPrimary";
int read(PCWSTR key,int def){return test?def:int(GetPrivateProfileIntW(section,key,def,settings.c_str()));}
void save(){
    if(test||!window||IsIconic(window))return;
    RECT r{};GetWindowRect(window,&r);
    auto put=[](PCWSTR key,int v){WritePrivateProfileStringW(section,key,to_wstring(v).c_str(),settings.c_str());};
    put(L"X",r.left);put(L"Y",r.top);put(L"Width",prefsW);put(L"Height",prefsH);
    put(L"Page",page);put(L"Scroll",pageScroll);put(L"Nav",navScroll);put(L"Pinned",pinned);
    WritePrivateProfileStringW(section,L"Search",prefQuery.c_str(),settings.c_str());
}
void paint(){
    if(!window||!surface.target||IsIconic(window)||(!test&&!visible()))return;
    swap(pointer,motion::pointer);
    surface.draw(prefsWidth(),prefsHeight(),[](Paint& p){
        p.area=personal::Settings;p.light=plusui::isLight(false);motion::paintingPrefs=true;settingsUI(p);motion::paintingPrefs=false;
    },scale/dpi);
    swap(pointer,motion::pointer);
    check(comp->Commit());
}
struct Change {int id,value;};
deque<Change> back,forward;
void finish(){
    if(!activeSlider)return;
    auto s=sliderFor(activeSlider);
    if(s.field&&sliderStart!=*s.field){
        if(back.size()==64)back.pop_front();
        back.push_back({activeSlider,sliderStart});forward.clear();
    }
    finishPreference();
}
void history(bool redo){
    if(activeSlider)return;
    auto& from=redo?forward:back;
    if(from.empty())return;
    auto [id,v]=from.back();from.pop_back();
    auto s=sliderFor(id);if(!s.field)return;
    (redo?back:forward).push_back({id,*s.field});
    activeSlider=id;sliderStart=*s.field;*s.field=v;finishPreference();
}
void close(){
    if(window){finish();save();personal::wizard=-1;bindings::editing=-1;ShowWindow(window,SW_HIDE);if(!test)SetTimer(window,1,12000,nullptr);}
}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM key,LPARAM arg){
    int x=int(GET_X_LPARAM(arg)/scale),y=int(GET_Y_LPARAM(arg)/scale);
    switch(msg){
    case WM_NCCALCSIZE:return 0;
    case WM_NCHITTEST:{
        POINT pt{GET_X_LPARAM(arg),GET_Y_LPARAM(arg)};ScreenToClient(w,&pt);
        RECT r{};GetClientRect(w,&r);int edge=int(7*scale);
        bool l=pt.x<edge,b=pt.y>=r.bottom-edge,t=pt.y<edge,a=pt.x>=r.right-edge;
        if(l)return t?HTTOPLEFT:b?HTBOTTOMLEFT:HTLEFT;
        if(a)return t?HTTOPRIGHT:b?HTBOTTOMRIGHT:HTRIGHT;
        if(t||b)return t?HTTOP:HTBOTTOM;
        return pt.y<44*scale&&pt.x<r.right-170*scale?HTCAPTION:HTCLIENT;
    }
    case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO*>(arg)->ptMinTrackSize={LONG(658*scale),LONG(380*scale)};return 0;
    case WM_DPICHANGED:{
        scale=HIWORD(key)/96.f;auto r=reinterpret_cast<RECT*>(arg);
        SetWindowPos(w,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOACTIVATE|SWP_NOZORDER);return 0;}
    case WM_SIZE:
        if(key!=SIZE_MINIMIZED){
            scale=GetDpiForWindow(w)/96.f;
            prefsW=max(658,int(LOWORD(arg)/scale));prefsH=clamp(int(HIWORD(arg)/scale),380,maxPrefsHeight);
            if(visible())paint();
        }return 0;
    case WM_PAINT:ValidateRect(w,nullptr);paint();return 0;
    case WM_TIMER:
        if(key==1){
            KillTimer(w,1);
            if(!visible()&&surface.visual){
                surface.visual->SetContent(nullptr);surface.surface.Reset();
                surface.inkBrush.Reset();for(auto& brush:surface.glassBrushes)brush={};
                comp->Commit();
            }
        }return 0;
    case WM_CLOSE:close();return 0;
    case WM_CHAR:prefCharacter(wchar_t(key));return 0;
    case WM_SYSKEYDOWN:case WM_KEYDOWN:
        if(bindings::editing>=0){bindings::capture(UINT(key));paint();return 0;}
        if(msg==WM_SYSKEYDOWN)break;
        if((GetKeyState(VK_CONTROL)&0x8000)&&(key=='Z'||key=='Y'))history(key=='Y');
        else if(!prefKey(key)&&key==VK_ESCAPE)close();
        return 0;
    case WM_MOUSEWHEEL:{
        POINT pt{GET_X_LPARAM(arg),GET_Y_LPARAM(arg)};ScreenToClient(w,&pt);
        int step=GET_WHEEL_DELTA_WPARAM(key)>0?1:-1;
        if(pt.x<181*scale)navScroll=clamp(navScroll-step*72,0,navLimit());else pageScroll-=step*2*columns();
        settingsHover=-1;paint();return 0;}
    case WM_RBUTTONUP:{
        int i=settingsRowAt(x,y);
        if(i>=0&&i+pageScroll<int(rows.size())&&prefQuery.empty()&&personal::wizard<0){
            int id=rows[i+pageScroll].id;
            if(auto s=sliderFor(id);s.field){activeSlider=id;sliderStart=*s.field;*s.field=defaultSlider(id);finish();}
        }return 0;}
    case WM_LBUTTONDOWN:{
        bindings::editing=-1;
        int d=prefsWidth()-x;
        if(y<54&&d>=50&&d<170){
            if(d<90){pinned=!pinned;SetWindowPos(w,pinned?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE);}
            else history(d>=130);
        }else settingsClick(x,y);
        if(visible())paint();return 0;}
    case WM_MOUSELEAVE:pointer={-1,-1};settingsHover=-1;motion::prefsFramePending=true;motion::request();return 0;
    case WM_MOUSEMOVE:
        if(pointer.x<0){TRACKMOUSEEVENT event{sizeof(event),TME_LEAVE,w,0};TrackMouseEvent(&event);}
        pointer={x,y};
        if(activeSlider)slidePreference(x-sliderOffset);
        else {
            int next=settingsRowAt(x,y);
            if(settingsHover!=next||next>=0){settingsHover=next;motion::prefsFramePending=true;motion::request();}
        }
        return 0;
    case WM_CANCELMODE:case WM_CAPTURECHANGED:case WM_LBUTTONUP:finish();return 0;
    }
    return DefWindowProcW(w,msg,key,arg);
}
void open(){
    if(!window){
        WNDCLASSW c{};c.lpfnWndProc=proc;c.lpszClassName=L"DriftPreferences";c.hInstance=GetModuleHandleW(nullptr);
        c.hIcon=LoadIconW(c.hInstance,MAKEINTRESOURCEW(101));c.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&c);
        POINT pt{read(L"X",100),read(L"Y",100)};
        MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&mi);
        auto r=mi.rcWork;scale=dpi;
        using GetScale=HRESULT (WINAPI*)(HMONITOR,int,UINT*,UINT*);
        if(auto lib=LoadLibraryExW(L"shcore.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32)){
            auto get=reinterpret_cast<GetScale>(GetProcAddress(lib,"GetDpiForMonitor"));
            UINT dx=96,dy=96;
            if(get&&SUCCEEDED(get(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),0,&dx,&dy)))scale=dx/96.f;
            FreeLibrary(lib);
        }
        int width=min(int(r.right-r.left),int(clamp(read(L"Width",858),658,3200)*scale));
        int height=min(int(r.bottom-r.top),int(clamp(read(L"Height",780),380,maxPrefsHeight)*scale));
        pinned=read(L"Pinned",0)!=0;
        window=CreateWindowExW(WS_EX_APPWINDOW|WS_EX_NOREDIRECTIONBITMAP|(pinned?WS_EX_TOPMOST:0),c.lpszClassName,L"Drift Settings",
            WS_POPUP|WS_THICKFRAME|WS_SYSMENU|WS_MINIMIZEBOX,clamp(pt.x,r.left,r.right-width),clamp(pt.y,r.top,r.bottom-height),
            width,height,nullptr,nullptr,c.hInstance,nullptr);
        if(!window)return;
        SendMessageW(window,WM_SETICON,ICON_BIG,LPARAM(c.hIcon));
        SendMessageW(window,WM_SETICON,ICON_SMALL,LPARAM(c.hIcon));
        const DWORD noBorder=0xfffffffe;
        DwmSetWindowAttribute(window,34,&noBorder,sizeof(noBorder));
        surface.attach(window);
        if(!page){
            page=clamp(read(L"Page",0),0,pageCount-1);
            wchar_t q[65]{};if(!test)GetPrivateProfileStringW(section,L"Search",L"",q,65,settings.c_str());
            prefQuery=q;if(!prefQuery.empty())findSettings();
            pageScroll=max(0,read(L"Scroll",0));navScroll=max(0,read(L"Nav",0));
        }
    }
    KillTimer(window,1);
    if(!test){if(!visible()||IsIconic(window))ShowWindow(window,SW_RESTORE);SetForegroundWindow(window);}
    paint();
}
}
