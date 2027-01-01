#pragma once
namespace sticky {
namespace json=winrt::Windows::Data::Json;
using Val=json::JsonValue;
struct Deadline {int id;Str when,label,alarm;};
map<int,JObject> all;
vector<Deadline> dates;
bool loaded=false;
int nextId=9;
fs::path home(){return fs::path(settings).parent_path()/L"Quick Notes";}
Str path(int id){return (home()/(to_wstring(id)+L".json")).wstring();}
Str text(JObject o,PCWSTR name){return o.GetNamedString(name,L"").c_str();}
void put(JObject o,PCWSTR key,Str value){o.SetNamedValue(key,Val::CreateStringValue(value));}
Str now(){
    SYSTEMTIME t;GetLocalTime(&t);return dateKey(t,true);
}
Str title(JObject note){
    auto s=text(note,L"title");
    if(s.empty()){s=text(note,L"plain");s=s.substr(0,s.find_first_of(L"\r\n"));}
    return s.empty()?Str(L"Untitled note"):compact(s,70);
}
bool store(int id,JObject note){
    auto data=winrt::to_string(note.Stringify());
    if(data.size()>16*1024*1024)return false;
    error_code ec;fs::create_directories(home(),ec);
    if(ec||!recorder::saveFile(path(id),data,true))return false;
    all.insert_or_assign(id,note);return true;
}
void indexDates(){
    dates.clear();
    for(auto& [id,note]:all)try{
        if(note.GetNamedBoolean(L"trash",false)||note.GetNamedBoolean(L"done",false))continue;
        auto add=[&](JObject obj,Str label){
            auto when=text(obj,L"due");
            if(when.size()!=12||when.find_first_not_of(L"0123456789")!=Str::npos)return;
            auto alarm=text(obj,L"alarm");if(alarm.size()!=12)alarm=when;
            dates.push_back({id,when,label,alarm});
        };
        add(note,title(note));
        if(note.HasKey(L"tasks"))for(auto x:note.GetNamedArray(L"tasks")){
            auto task=x.GetObject();add(task,compact(text(task,L"label"),80));
        }
    }catch(...){}
    stable_sort(dates.begin(),dates.end(),[](auto& a,auto& b){return a.when<b.when;});
}
JObject colors(){
    try{return JObject::Parse(utf16(localBytes((home()/L"colors.json").wstring(),8192)));}catch(...){return JObject{};}
}
void load(){
    if(loaded||settings.empty())return;
    loaded=true;
    error_code ec;
    for(auto& item:fs::directory_iterator(home(),ec)){
        auto stem=item.path().stem().wstring();
        if(item.path().extension()!=L".json"||stem.empty()||stem.size()>8||stem.find_first_not_of(L"0123456789")!=Str::npos)continue;
        int id=_wtoi(stem.c_str());if(id<1)continue;
        nextId=max(nextId,id+1);
        try{all.emplace(id,JObject::Parse(utf16(localBytes(path(id),16*1024*1024))));}catch(...){}
    }
    for(int id=1;id<=8;id++){
        if(all.contains(id)||PathFileExistsW(path(id).c_str()))continue;
        auto file=fs::path(settings).parent_path()/(id==1?Str(L"Drift-notes.txt"):L"Drift-notes-"+to_wstring(id)+L".txt");
        auto plain=utf16(localBytes(file.wstring(),4*1024*1024));if(plain.empty())continue;
        JObject note;put(note,L"plain",plain);put(note,L"created",now());put(note,L"updated",now());
        store(id,note);
    }
    indexDates();
}
bool hasDates(){return !dates.empty();}
void tick(){
    if(test||closing||fullscreen||plusui::quiet()||noticeOpen||!opt.banners||!toast||IsWindowVisible(toast))return;
    auto stamp=now();
    for(auto& d:dates){
        if(d.alarm>stamp)continue;
        auto due=d.when<=stamp?d.when:d.alarm;
        auto name=to_wstring(d.id)+L"-"+due+L"-"+to_wstring(std::hash<Str>{}(d.label));
        if(GetPrivateProfileIntW(L"NoteReminders",name.c_str(),0,settings.c_str()))continue;
        Str when=d.when.substr(0,4)+L"-"+d.when.substr(4,2)+L"-"+d.when.substr(6,2)+L"  "+d.when.substr(8,2)+L":"+d.when.substr(10);
        banner({0,0,L"Quick Notes",L"drift.note."+to_wstring(d.id),d.label,L"Due "+when+L"  ·  Open reminder"});
        if(IsWindowVisible(toast))WritePrivateProfileStringW(L"NoteReminders",name.c_str(),L"1",settings.c_str());
        break;
    }
}
using namespace launcher::resultsView;
struct Page;
map<int,shared_ptr<Page>> windows;
void refreshList();
void create(Str initial={});
void open(int id,Str query);
void closePage(int id);
Ptr<ICoreWebView2Environment> runtime;
struct Page:enable_shared_from_this<Page>{
    int id;
    HWND window=nullptr;
    Ptr<ICoreWebView2Controller> host;
    Ptr<ICoreWebView2> browser;
    Str search;
    bool ready=false,presented=false,blocked=false,flushing=false;
    explicit Page(int key):id(key){}
    virtual ~Page()=default;
    bool embedded=false;
    virtual void prepare(Str&){}
    virtual void finish(){}
    void send(JObject obj){
        if(browser&&ready)browser->PostWebMessageAsJson(obj.Stringify().c_str());
    }
    void present(){
        if(presented||!window||!host)return;
        presented=true;
        host->put_IsVisible(TRUE);
        if(!test){
            ShowWindow(window,SW_SHOW);
            SetForegroundWindow(window);
            host->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
        }
    }
    virtual void render(){
        if(!ready)return;
        JObject out;
        out.SetNamedValue(L"id",Val::CreateNumberValue(id));
        put(out,L"today",now());put(out,L"search",search);search.clear();
        wchar_t color[10];swprintf_s(color,L"#%06x",appearance::surface(plusui::isLight(false)));put(out,L"theme",color);
        if(id){
            out.SetNamedValue(L"options",colors());
            out.SetNamedValue(L"note",all.at(id));
            out.SetNamedValue(L"pinned",Val::CreateBooleanValue((GetWindowLongPtrW(window,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0));
        }else{
            json::JsonArray summaries;
            for(auto& [key,n]:all)try{
                JObject row;row.SetNamedValue(L"id",Val::CreateNumberValue(key));
                put(row,L"title",title(n));put(row,L"plain",compact(text(n,L"plain"),260));
                for(auto field:{L"created",L"updated",L"color",L"due"})put(row,field,text(n,field));
                for(auto field:{L"done",L"trash",L"pinned"})row.SetNamedValue(field,Val::CreateBooleanValue(n.GetNamedBoolean(field,false)));
                for(auto& d:dates)if(d.id==key){put(row,L"due",d.when);break;}
                summaries.Append(row);
            }catch(...){}
            out.SetNamedValue(L"rows",summaries);
        }
        send(out);
    }
    virtual void message(Str raw){
        if(!window||closing)return;
        auto input=JObject::Parse(raw);
        auto op=text(input,L"op");
        if(op==L"ready"){ready=true;render();return;}
        if(!ready)return;
        if(id>0&&op==L"movePaper"){
            int h=int(input.GetNamedNumber(L"edge",0));
            if(h>=0&&h<=8&&(GetAsyncKeyState(VK_LBUTTON)&0x8000)){
                ReleaseCapture();PostMessageW(window,WM_SYSCOMMAND,h?SC_SIZE+h:SC_MOVE+HTCAPTION,GetMessagePos());
            }
            return;
        }
        if(op==L"present"){present();return;}
        if(op==L"options"&&id){
            auto bytes=winrt::to_string(input.GetNamedObject(L"options").Stringify());
            if(bytes.size()<=8192)recorder::saveFile((home()/L"colors.json").wstring(),bytes,true);
            return;
        }
        if(op==L"trash"&&!id){
            int target=int(input.GetNamedNumber(L"id"));
            if(!all.contains(target))return;
            bool trash=input.GetNamedBoolean(L"trash");
            auto flag=Val::CreateBooleanValue(trash);
            // Let a live editor commit its latest text before moving the note.
            if(windows.contains(target)&&windows.at(target)->ready){
                JObject request;request.SetNamedValue(L"trash",flag);
                windows.at(target)->send(request);return;
            }
            auto copy=JObject::Parse(all.at(target).Stringify());
            copy.SetNamedValue(L"trash",flag);put(copy,L"updated",now());
            if(!store(target,copy)){
                JObject error;error.SetNamedValue(L"failed",Val::CreateBooleanValue(true));send(error);return;
            }
            if(trash)closePage(target);
            indexDates();refreshList();
            if(panel==CALENDAR)drawPanel();
            return;
        }
        if(op==L"save"&&id){
            auto n=input.GetNamedObject(L"note");
            blocked=!store(id,n);
            if(input.GetNamedBoolean(L"flush",false))flushing=false;
            JObject ack;put(ack,L"saved",blocked?L"error":L"ok");send(ack);
            if(blocked)return;
            SetWindowTextW(window,title(n).c_str());
            indexDates();refreshList();
            if(panel==CALENDAR)drawPanel();
            if(input.GetNamedBoolean(L"close",false))closePage(id);
        }else if(op==L"close"&&!blocked)closePage(id);
        else if(op==L"new")create();
        else if(op==L"list")open(0,{});
        else if(op==L"open"&&!id){
            int target=int(input.GetNamedNumber(L"id"));if(all.contains(target))open(target,{});
        }else if(op==L"pin"&&id){
            bool top=input.GetNamedBoolean(L"on");
            SetWindowPos(window,top?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        }else if(op==L"duplicate"&&id){
            auto copy=JObject::Parse(all.at(id).Stringify());
            put(copy,L"title",title(copy)+L" (copy)");put(copy,L"created",now());put(copy,L"updated",now());
            int key=nextId++;
            if(store(key,copy)){indexDates();refreshList();open(key,{});}
        }
    }
    void fail(){
        if(!window)return;
        MessageBoxW(window,L"This window needs Microsoft Edge WebView2.",L"Drift",MB_OK);
        closePage(id);
    }
    void attach(ICoreWebView2Controller* c){
        if(!window){if(c)c->Close();return;}
        if(!c||FAILED(c->get_CoreWebView2(&browser))){fail();return;}
        host=c;
        // Keep the blank navigation off screen until the first data-backed render.
        if(id>=0||id<=-3)host->put_IsVisible(FALSE);
        Ptr<ICoreWebView2Controller2> surface;
        if(SUCCEEDED(host.As(&surface)))surface->put_DefaultBackgroundColor({255,32,33,34});
        RECT r{};GetClientRect(window,&r);host->put_Bounds(r);
        Ptr<ICoreWebView2Settings> prefs;
        if(SUCCEEDED(browser->get_Settings(&prefs))){
            prefs->put_IsWebMessageEnabled(TRUE);prefs->put_AreHostObjectsAllowed(FALSE);prefs->put_AreDevToolsEnabled(FALSE);
            prefs->put_AreDefaultContextMenusEnabled(FALSE);
        }
        EventRegistrationToken token{};
        auto nav=handler<ICoreWebView2NavigationStartingEventHandler,ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs*>(
            [initial=true](auto,auto args)mutable{
                // NavigateToString can report a data URI. Only the embedded first document may load.
                if(!initial)args->put_Cancel(TRUE);
                initial=false;
            });
        browser->add_NavigationStarting(nav.Get(),&token);
        auto popup=handler<ICoreWebView2NewWindowRequestedEventHandler,ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs*>(
            [](auto,auto args){args->put_Handled(TRUE);});
        browser->add_NewWindowRequested(popup.Get(),&token);
        auto events=handler<ICoreWebView2WebMessageReceivedEventHandler,ICoreWebView2*,ICoreWebView2WebMessageReceivedEventArgs*>(
            [weak=weak_from_this()](auto,auto args){
                LPWSTR raw=nullptr;if(FAILED(args->get_WebMessageAsJson(&raw))||!raw)return;
                Str data=raw;CoTaskMemFree(raw);
                post(bar,[weak,data=std::move(data)]{if(auto page=weak.lock())try{page->message(data);}catch(...){page->blocked=true;}});
            });
        browser->add_WebMessageReceived(events.Get(),&token);
        auto res=FindResourceW(nullptr,MAKEINTRESOURCEW(id==-5?133:id<=-3?130:id==-2?122:id<0?121:120),RT_RCDATA);
        if(!res){fail();return;}
        Str html=utf16(string((char*)LockResource(LoadResource(nullptr,res)),SizeofResource(nullptr,res)));
        prepare(html);
        if(FAILED(browser->NavigateToString(html.c_str())))fail();
    }
    void controllerFor(){
        if(!window)return;
        auto done=handler<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,HRESULT,ICoreWebView2Controller*>(
            [self=shared_from_this()](HRESULT,auto c){self->attach(c);});
        if(FAILED(runtime->CreateCoreWebView2Controller(window,done.Get())))fail();
    }
    Str key(){if(id==-5)return L"ThemeStudio";if(id<=-3)return id==-4?L"PdfTools":L"ImageTools";if(id==-2)return L"Console";if(id<0)return L"Translate";return L"QuickNote-"+to_wstring(id);}
    virtual void saveBounds(){
        if(test||!window||IsIconic(window)||IsZoomed(window))return;
        RECT r;GetWindowRect(window,&r);
        auto field=[&](PCWSTR name,int value){WritePrivateProfileStringW(key().c_str(),name,to_wstring(value).c_str(),settings.c_str());};
        field(L"X",r.left);field(L"Y",r.top);field(L"W",r.right-r.left);field(L"H",r.bottom-r.top);
    }
    static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM wp,LPARAM lp){
        auto p=(Page*)GetWindowLongPtrW(w,GWLP_USERDATA);
        if(m==WM_NCCREATE){p=(Page*)((CREATESTRUCTW*)lp)->lpCreateParams;SetWindowLongPtrW(w,GWLP_USERDATA,LONG_PTR(p));}
        if(!p)return DefWindowProcW(w,m,wp,lp);
        if(!test&&!closing){
            if(m==WM_ACTIVATE&&LOWORD(wp)!=WA_INACTIVE)shelfui::remember(recentWindows,w);
            if(m==WM_NCDESTROY)erase(recentWindows,w);
            if(m==WM_SHOWWINDOW||m==WM_ACTIVATE||m==WM_SIZE||m==WM_NCDESTROY)PostMessage(bar,REFRESH,0,0);
        }
        if(p->id>0&&m==WM_NCCALCSIZE)return 0;
        if(m==WM_GETMINMAXINFO){reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize={px(p->id?375:285),px(300)};return 0;}
        if(m==WM_SIZE&&p->host){RECT r{};GetClientRect(w,&r);p->host->put_Bounds(r);return 0;}
        if(m==WM_MOVE&&p->host)p->host->NotifyParentWindowPositionChanged();
        if(m==WM_EXITSIZEMOVE)p->saveBounds();
        if(m==WM_SETFOCUS&&p->host)p->host->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
        if(m==WM_CLOSE){
            if(p->id>0&&p->browser&&p->ready)p->browser->PostWebMessageAsString(L"close");
            else closePage(p->id);
            return 0;
        }
        if(m==WM_NCDESTROY)SetWindowLongPtrW(w,GWLP_USERDATA,0);
        return DefWindowProcW(w,m,wp,lp);
    }
    void start(){
        auto instance=GetModuleHandleW(nullptr);
        WNDCLASSW wc{};wc.lpszClassName=id==-5?L"Drift.Themes":id<=-3?L"Drift.FileTools":id==-2?L"Drift.Console":id<0?L"Drift.Translate":L"Drift.Sticky";wc.hInstance=instance;wc.lpfnWndProc=proc;
        static auto matte=CreateSolidBrush(RGB(32,33,34));
        wc.hbrBackground=matte;
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));RegisterClassW(&wc);
        auto field=[&](PCWSTR name,int value){return test?value:int(GetPrivateProfileIntW(key().c_str(),name,value,settings.c_str()));};
        POINT pt{};GetCursorPos(&pt);
        int x=field(L"X",pt.x-px(id<0?360:id?60:350)),y=field(L"Y",pt.y-px(90));
        MONITORINFO info{sizeof(info)};GetMonitorInfoW(MonitorFromPoint({x,y},MONITOR_DEFAULTTONEAREST),&info);
        RECT r=info.rcWork;
        int w=min(int(r.right-r.left),max(px(id?375:285),field(L"W",px(id==-5?1080:id<0?756:id?470:342))));
        int h=min(int(r.bottom-r.top),max(px(300),field(L"H",px(id==-5?760:id<=-3?510:id<0?370:id?440:540))));
        bool pinned=id<0?field(L"Pinned",0)!=0:id&&all.at(id).GetNamedBoolean(L"pinned",false);
        if(embedded){
            RECT client{};GetClientRect(pop,&client);
            int pad=startDisplay::pixels(8);
            window=CreateWindowExW(0,wc.lpszClassName,L"Drift terminal",WS_CHILD|WS_CLIPCHILDREN,
                pad,pad,max(1L,client.right-2*pad),max(1L,client.bottom-2*pad),pop,nullptr,instance,this);
        }else window=CreateWindowExW(WS_EX_APPWINDOW|(pinned?WS_EX_TOPMOST:0),wc.lpszClassName,id==-5?L"Drift  ·  Themes & colours":id==-4?L"PDF tools":id==-3?L"Image tools":id==-2?L"Drift terminal":id<0?L"Translate":id?title(all.at(id)).c_str():L"Quick Notes",
            (id>0?WS_POPUP|WS_THICKFRAME|WS_SYSMENU|WS_MINIMIZEBOX:WS_OVERLAPPEDWINDOW)|WS_CLIPCHILDREN,clamp<int>(x,r.left,r.right-w),clamp<int>(y,r.top,r.bottom-h),w,h,nullptr,nullptr,instance,this);
        if(!window){windows.erase(id);return;}
        if(id>0){DWORD round=2;DwmSetWindowAttribute(window,33,&round,sizeof(round));}
        BOOL dark=TRUE;DwmSetWindowAttribute(window,20,&dark,sizeof(dark));
        if(!test&&id<0&&id>=-2){ShowWindow(window,SW_SHOW);if(embedded)SetFocus(window);}
        if(runtime){controllerFor();return;}
        static bool creating=false;
        if(exchange(creating,true))return;
        static auto dll=LoadLibraryExW((fs::path(appPath()).parent_path()/L"WebView2Loader.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        auto createEnv=dll?reinterpret_cast<decltype(&CreateCoreWebView2EnvironmentWithOptions)>(GetProcAddress(dll,"CreateCoreWebView2EnvironmentWithOptions")):nullptr;
        auto done=handler<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler,HRESULT,ICoreWebView2Environment*>(
            [](HRESULT hr,auto e){
                creating=false;
                if(SUCCEEDED(hr)&&e)runtime=e;
                auto waiting=windows;
                for(auto& [key,page]:waiting)if(page->window&&!page->host){
                    if(runtime)page->controllerFor();else page->fail();
                }
            });
        auto dir=expandPath(test?L"%LOCALAPPDATA%\\Drift\\NotesTest":L"%LOCALAPPDATA%\\Drift\\NoteView");
        if(!createEnv||FAILED(createEnv(nullptr,dir.c_str(),nullptr,done.Get()))){creating=false;fail();}
    }
};
void refreshList(){if(windows.contains(0))windows.at(0)->render();}
void closePage(int id){
    if(!windows.contains(id))return;
    auto p=windows.at(id);if(!p->embedded)p->saveBounds();windows.erase(id);p->finish();
    if(p->host)p->host->Close();
    p->browser.Reset();p->host.Reset();
    if(p->window)DestroyWindow(p->window);
    p->window=nullptr;
}
void flush(){
    for(auto& [id,page]:windows)if(id>0&&page->ready&&page->browser){
        page->flushing=true;page->browser->PostWebMessageAsString(L"flush");
    }
}
bool canUpdate(){
    for(auto& [id,page]:windows)if(id>0&&(page->blocked||page->flushing))return false;
    return true;
}
void rememberWindows(){
    Str ids;
    for(auto& [id,page]:windows){if(id<0)continue;ids+=to_wstring(id)+L",";page->saveBounds();}
    WritePrivateProfileStringW(L"Updates",L"ReopenNotes",ids.c_str(),settings.c_str());
}
void reopen(){
    wchar_t ids[4096]{};
    if(!GetPrivateProfileStringW(L"Updates",L"ReopenNotes",L"",ids,4096,settings.c_str()))return;
    WritePrivateProfileStringW(L"Updates",L"ReopenNotes",nullptr,settings.c_str());
    wchar_t* ctx=nullptr;
    for(auto part=wcstok_s(ids,L",",&ctx);part;part=wcstok_s(nullptr,L",",&ctx)){
        int key=_wtoi(part);
        if(!key||all.contains(key))open(key,{});
    }
}
void shutdown(){
    while(!windows.empty())closePage(windows.begin()->first);
    runtime.Reset();
}
void open(int id,Str query){
    load();
    if(id&&!all.contains(id)){
        if(id<1||id>8||PathFileExistsW(path(id).c_str()))return;
        JObject n;put(n,L"created",now());put(n,L"updated",now());if(!store(id,n))return;
    }
    if(windows.contains(id)){
        auto p=windows.at(id);
        if(!id){p->search=query;p->render();}
        if(!test&&p->presented){if(IsIconic(p->window))ShowWindow(p->window,SW_RESTORE);SetForegroundWindow(p->window);}return;
    }
    auto p=make_shared<Page>(id);windows[id]=p;p->search=query;p->start();
}
void create(Str initial){
    load();int key=nextId++;
    JObject n;put(n,L"created",now());put(n,L"updated",now());put(n,L"plain",initial);
    put(n,L"color",colors().GetNamedString(L"color",L"#FFF2AD").c_str());
    if(!store(key,n)){if(!test)utility::tell(L"Could not create a note. Check storage and permissions.");return;}
    refreshList();open(key,{});
}
}
