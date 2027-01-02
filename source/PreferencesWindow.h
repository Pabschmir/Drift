namespace preferencesWindow {
Panel surface;
POINT pointer{-1,-1};
float scale=1;
constexpr auto section=L"SettingsPrimary";
int read(PCWSTR key,int def){return test?def:int(GetPrivateProfileIntW(section,key,def,settings.c_str()));}
void save(){
    if(test||!window||IsIconic(window)||IsZoomed(window))return;
    RECT r{};GetWindowRect(window,&r);
    auto put=[](PCWSTR key,int v){WritePrivateProfileStringW(section,key,to_wstring(v).c_str(),settings.c_str());};
    put(L"X",r.left);put(L"Y",r.top);put(L"Width",prefsW);put(L"Height",prefsH);
    if(sectionsUI::tabs(page).count)put(L"Subpage",sectionsUI::selected[page]);
    put(L"Page",page);put(L"Scroll",appearancePage::active()?0:pageScroll);if(appearancePage::active()){put(L"D2Scroll",pageScroll);put(L"D2Section",appearanceSection);}put(L"Nav",navScroll);put(L"Pinned",pinned);
    WritePrivateProfileStringW(section,L"Search",prefQuery.c_str(),settings.c_str());
}
void paint(){
    if(!window||!surface.target||IsIconic(window)||(!test&&!visible()))return;
    swap(pointer,motion::pointer);
    RECT client{};GetClientRect(window,&client);
    surface.draw(prefsWidth(),prefsHeight(),[](Paint& p){
        p.panelFrame(surface.width,surface.height,scale);
        p.area=personal::Settings;p.light=plusui::isLight(false);motion::paintingPrefs=true;settingsUI(p);motion::paintingPrefs=false;
    },scale/dpi,{client.right,client.bottom});
    swap(pointer,motion::pointer);
    check(comp->Commit());
}
struct Change {int id,value;unsigned generation;};
deque<Change> back,forward;
bool available(bool redo){return !activeSlider&&!(redo?forward:back).empty();}
void finish(){
    if(!activeSlider)return;
    auto s=sliderFor(activeSlider);
    if(s.field&&sliderStart!=*s.field){
        if(back.size()==64)back.pop_front();
        back.push_back({activeSlider,sliderStart,displays::generation});forward.clear();
    }
    finishPreference();
}
void history(bool redo){
    if(activeSlider)return;
    auto& from=redo?forward:back;
    if(from.empty())return;
    auto [id,v,generation]=from.back();from.pop_back();
    if((id==1||id==65)&&(generation!=displays::generation||(id==65&&displays::follows())))return;
    auto s=sliderFor(id);if(!s.field)return;
    (redo?back:forward).push_back({id,*s.field,generation});
    activeSlider=id;sliderStart=*s.field;*s.field=v;finishPreference();
}
void close(){
    captureUI::stopPreview();
    if(captureUI::games::expanded)captureUI::games::close();
    settingControl::focus=settingControl::pressed=-1;
    appearancePage::leave();
    if(window){finish();save();personal::wizard=-1;bindings::editing=-1;ShowWindow(window,SW_HIDE);if(!test&&!closing)PostMessageW(bar,REFRESH,0,0);settingsFrost.sync(window,false);if(!test)SetTimer(window,1,12000,nullptr);}
}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM key,LPARAM arg){
    outputs::Scope primaryContext(static_cast<outputs::Surface*>(nullptr));
    int x=int(GET_X_LPARAM(arg)/scale),y=int(GET_Y_LPARAM(arg)/scale);
    switch(msg){
    case WM_ACTIVATE:if(LOWORD(key)!=WA_INACTIVE&&page==0&&!test)signIn::inspect();break;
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
    case WM_GETMINMAXINFO:{
        MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&mi);
        auto info=reinterpret_cast<MINMAXINFO*>(arg);
        info->ptMaxPosition={mi.rcWork.left-mi.rcMonitor.left,mi.rcWork.top-mi.rcMonitor.top};
        info->ptMaxSize={mi.rcWork.right-mi.rcWork.left,mi.rcWork.bottom-mi.rcWork.top};
        info->ptMinTrackSize={min(info->ptMaxSize.x,LONG(820*scale)),min(info->ptMaxSize.y,LONG(580*scale))};return 0;}
    case WM_MOVE:if(w==window&&visible())settingsFrost.sync(w,false);break;
    case WM_DPICHANGED:{
        scale=HIWORD(key)/96.f;auto r=reinterpret_cast<RECT*>(arg);
        SetWindowPos(w,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOACTIVATE|SWP_NOZORDER);return 0;}
    case WM_SIZE:
        if(w==window)settingsFrost.sync(w,false);
        if(key!=SIZE_MINIMIZED){
            scale=GetDpiForWindow(w)/96.f;
            prefsW=max(658,int(LOWORD(arg)/scale));prefsH=clamp(int(HIWORD(arg)/scale),380,maxPrefsHeight);
            if(visible())paint();
        }return 0;
    case WM_PAINT:ValidateRect(w,nullptr);paint();return 0;
    case WM_TIMER:
        if(key==2){KillTimer(w,2);highlightRow=-1;paint();return 0;}
        if(key==1){
            KillTimer(w,1);
            if(!visible()&&surface.visual){
                surface.visual->SetContent(nullptr);surface.surface.Reset();
                surface.inkBrush.Reset();for(auto& brush:surface.glassBrushes)brush={};
                comp->Commit();
            }
        }return 0;
    case WM_KILLFOCUS:
        settingControl::pressed=-1;appearancePage::press=0;
        if(activeSlider)finish();
        if(visible())paint();
        break;
    case WM_CLOSE:close();return 0;
    case WM_PASTE:if(prefFocus){prefEdit::paste();paint();}return 0;
    case WM_CHAR:prefCharacter(wchar_t(key));return 0;
    case WM_SYSKEYDOWN:case WM_KEYDOWN:
        if(bindings::editing>=0){bindings::capture(UINT(key));paint();return 0;}
        if(msg==WM_SYSKEYDOWN)break;
        if(!prefFocus&&(GetKeyState(VK_CONTROL)&0x8000)&&(key=='Z'||key=='Y'))history(key=='Y');
        else if(!prefKey(key)&&key==VK_ESCAPE)close();
        return 0;
    case WM_MOUSEWHEEL:{
        POINT pt{GET_X_LPARAM(arg),GET_Y_LPARAM(arg)};ScreenToClient(w,&pt);
        prefEdit::scroll(pt.x<(181+sideExtra())*scale,GET_WHEEL_DELTA_WPARAM(key));paint();return 0;}
    case WM_RBUTTONUP:{
        if(appearancePage::active()){
            auto b=appearancePage::hit(x,y);
            if(b.w&&(b.kind==appearancePage::Field||b.kind==appearancePage::Reset)&&sliderFor(b.arg).field){b.kind=appearancePage::Reset;appearancePage::activate(b,x,false);paint();}
            return 0;
        }
        int i=settingsRowAt(x,y);
        if(i>=0&&i+pageScroll<int(rows.size())&&prefQuery.empty()&&personal::wizard<0){
            int id=rows[i+pageScroll].id;
            if(auto s=sliderFor(id);s.field){activeSlider=id;sliderStart=*s.field;*s.field=defaultSlider(id);finish();}
        }return 0;}
    case WM_LBUTTONDOWN:{
        bindings::editing=-1;
        int d=prefsWidth()-x;
        if(!appearancePage::active()&&y<54&&d>=50&&d<170){
            if(d<90){pinned=!pinned;SetWindowPos(w,pinned?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE);}
            else history(d>=130);
        }else settingsClick(x,y);
        if(visible())paint();return 0;}
    case WM_MOUSELEAVE:settingControl::pressed=-1;appearancePage::press=0;pointer={-1,-1};settingsHover=-1;motion::prefsFramePending=true;motion::request();return 0;
    case WM_MOUSEMOVE:{
        if(pointer.x<0){TRACKMOUSEEVENT event{sizeof(event),TME_LEAVE,w,0};TrackMouseEvent(&event);}
        auto prior=pointer;pointer={x,y};
        if(activeSlider)slidePreference(x-sliderOffset);
        else {
            if(appearancePage::active()&&x>=181+sideExtra()&&prior.x>=181+sideExtra()){
                if(appearancePage::hot(prior.x,prior.y)!=appearancePage::hot(x,y)){motion::prefsFramePending=true;motion::request();}
                return 0;
            }
            int next=settingsRowAt(x,y);
            auto zone=[](POINT v){return v.x<181+sideExtra()?navAt(v.y):v.x<201?-1:100+(v.x-201-sideExtra())%columnStep()/20;};
            if(settingsHover!=next||zone(prior)!=zone(pointer)||(displayUI::active()&&(displayUI::hit(prior.x,prior.y)!=displayUI::hit(x,y)||(next>=0&&(prior.y-contentTop())%rowPitch/(rowHeight/2)!=(y-contentTop())%rowPitch/(rowHeight/2))))){settingsHover=next;motion::prefsFramePending=true;motion::request();}
        }
        return 0;
    }
    case WM_CANCELMODE:case WM_CAPTURECHANGED:case WM_LBUTTONUP:{
        bool repaint=exchange(settingControl::pressed,-1)>=0;
        if(exchange(appearancePage::press,0))repaint=true;
        finish();if(repaint&&visible())paint();return 0;}
    }
    return DefWindowProcW(w,msg,key,arg);
}
void open(){
    if(!window){
        WNDCLASSW c{};c.style=CS_DBLCLKS;c.lpfnWndProc=proc;c.lpszClassName=L"DriftPreferences";c.hInstance=GetModuleHandleW(nullptr);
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
        int width=min(int(r.right-r.left),int(clamp(read(L"Width",1200),820,3200)*scale));
        int height=min(int(r.bottom-r.top),int(clamp(read(L"Height",800),580,maxPrefsHeight)*scale));
        pinned=read(L"Pinned",0)!=0;
        window=CreateWindowExW(WS_EX_APPWINDOW|WS_EX_NOREDIRECTIONBITMAP|(pinned?WS_EX_TOPMOST:0),c.lpszClassName,L"Drift Settings",
            WS_POPUP|WS_THICKFRAME|WS_SYSMENU|WS_MINIMIZEBOX|WS_MAXIMIZEBOX,clamp(pt.x,r.left,r.right-width),clamp(pt.y,r.top,r.bottom-height),
            width,height,nullptr,nullptr,c.hInstance,nullptr);
        if(!window)return;
        SendMessageW(window,WM_SETICON,ICON_BIG,LPARAM(c.hIcon));
        SendMessageW(window,WM_SETICON,ICON_SMALL,LPARAM(c.hIcon));
        const DWORD noBorder=0xfffffffe;
        DwmSetWindowAttribute(window,34,&noBorder,sizeof(noBorder));
        surface.attach(window);
        if(!page&&!explicitSettingsDestination){
            page=clamp(read(L"Page",0),0,pageCount-1);
            if(auto t=sectionsUI::tabs(page);t.count)sectionsUI::selected[page]=clamp(read(L"Subpage",0),0,t.count-1);
            wchar_t q[65]{};if(!test)GetPrivateProfileStringW(section,L"Search",L"",q,65,settings.c_str());
            prefQuery=q;if(!prefQuery.empty()){prefFocus=true;findSettings();}
            pageScroll=max(0,read(L"Scroll",0));if(appearancePage::active()){pageScroll=max(0,read(L"D2Scroll",0));appearanceSection=clamp(read(L"D2Section",0),0,5);}navScroll=max(0,read(L"Nav",0));
            revealNav();
        }
    }
    KillTimer(window,1);
    if(!test){if(!visible()||IsIconic(window)){ShowWindow(window,SW_RESTORE);PostMessageW(bar,REFRESH,0,0);}SetForegroundWindow(window);settingsFrost.sync(window,false);}
    paint();
}
}
