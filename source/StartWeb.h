#pragma once
namespace resultsView {
Ptr<ICoreWebView2Controller> controller;
Ptr<ICoreWebView2> view;
bool active=false,creating=false,failed=false,ready=false;
Str address,movie,mediaUrl;
Ptr<ICoreWebView2Environment> environment;
Str videoMime(const Str& path){
    auto ext=lower(PathFindExtensionW(path.c_str()));
    if(ext==L".mp4"||ext==L".m4v")return L"video/mp4";
    if(ext==L".webm")return L"video/webm";
    if(ext==L".mkv")return L"video/x-matroska";
    if(ext==L".mov")return L"video/quicktime";
    if(ext==L".ogv")return L"video/ogg";
    if(ext==L".avi")return L"video/x-msvideo";
    return {};
}
// Limit a browser range request to a small working set, even for large videos.
bool boundsFor(const Str& range,ULONGLONG size,ULONGLONG& first,ULONGLONG& last){
    if(!size||!range.starts_with(L"bytes="))return false;
    wchar_t* end=nullptr;auto start=range.c_str()+6;
    first=wcstoull(start,&end,10);
    if(start==end||*end!=L'-'||first>=size)return false;
    last=min(size-1,first+2097151ULL);
    if(end[1]){
        auto tail=end+1;auto n=wcstoull(tail,&end,10);
        if(end==tail||*end||n<first)return false;
        last=min(last,n);
    }
    return true;
}
void serve(ICoreWebView2WebResourceRequestedEventArgs* args){
    if(!environment||!active||movie.empty())return;
    Ptr<ICoreWebView2WebResourceRequest> req;LPWSTR raw=nullptr;
    if(FAILED(args->get_Request(&req))||FAILED(req->get_Uri(&raw))||!raw)return;
    bool allowed=mediaUrl==raw;CoTaskMemFree(raw);if(!allowed)return;
    Ptr<IStream> stream;STATSTG stat{};
    if(FAILED(SHCreateStreamOnFileEx(movie.c_str(),STGM_READ|STGM_SHARE_DENY_NONE,0,FALSE,nullptr,&stream))||
       FAILED(stream->Stat(&stat,STATFLAG_NONAME))||!stat.cbSize.QuadPart)return;
    Str headers=L"Cache-Control: no-store\r\nAccept-Ranges: bytes\r\nContent-Type: "+videoMime(movie)+L"\r\n";
    Ptr<ICoreWebView2HttpRequestHeaders> requestHeaders;
    raw=nullptr;Str range;
    if(SUCCEEDED(req->get_Headers(&requestHeaders))&&SUCCEEDED(requestHeaders->GetHeader(L"Range",&raw))&&raw){
        range=raw;CoTaskMemFree(raw);
    }
    ULONGLONG size=stat.cbSize.QuadPart,first=0,last=size-1;
    if(!range.empty()){
        if(!boundsFor(range,size,first,last))return;
        LARGE_INTEGER pos{};pos.QuadPart=first;
        vector<BYTE> bytes(size_t(last-first+1));ULONG got=0;
        if(FAILED(stream->Seek(pos,STREAM_SEEK_SET,nullptr))||FAILED(stream->Read(bytes.data(),ULONG(bytes.size()),&got))||got!=bytes.size())return;
        stream.Reset();stream.Attach(SHCreateMemStream(bytes.data(),got));if(!stream)return;
        headers+=L"Content-Range: bytes "+to_wstring(first)+L"-"+to_wstring(last)+L"/"+to_wstring(size)+L"\r\n";
    }
    headers+=L"Content-Length: "+to_wstring(last-first+1)+L"\r\n";
    Ptr<ICoreWebView2WebResourceResponse> response;
    if(SUCCEEDED(environment->CreateWebResourceResponse(stream.Get(),range.empty()?200:206,range.empty()?L"OK":L"Partial Content",headers.c_str(),&response)))
        args->put_Response(response.Get());
}
template<class I,class A,class B> struct Callback final:I{
    std::atomic<ULONG> refs{1};
    std::function<void(A,B)> work;
    explicit Callback(std::function<void(A,B)> fn):work(std::move(fn)){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid,void** out)override{
        if(!out)return E_POINTER;
        *out=nullptr;if(riid!=__uuidof(IUnknown)&&riid!=__uuidof(I))return E_NOINTERFACE;
        *out=static_cast<I*>(this);AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release()override{auto value=--refs;if(!value)delete this;return value;}
    HRESULT STDMETHODCALLTYPE Invoke(A a,B b)override{try{work(a,b);return S_OK;}catch(...){return E_FAIL;}}
};
template<class I,class A,class B> Ptr<I> handler(std::function<void(A,B)> fn){
    Ptr<I> h;h.Attach(new Callback<I,A,B>(std::move(fn)));return h;
}
void hide(){
    active=false;
    if(controller)controller->put_IsVisible(FALSE);
    if(view)view->Stop();
    if(!movie.empty()){
        if(controller)controller->Close();
        view.Reset();controller.Reset();movie.clear();mediaUrl.clear();
    }
    if(controller&&!test&&!closing)SetTimer(pop,98,20000,nullptr);
}
void shutdown(){
    hide();if(!test)KillTimer(pop,98);if(controller)controller->Close();
    view.Reset();controller.Reset();environment.Reset();
}
void show(){
    if(!active||!controller||!view||closing)return;
    RECT bounds{px(14),px(header+79),px(width()-14),px(height()-footer-8)};
    controller->put_Bounds(bounds);controller->put_IsVisible(TRUE);
    controller->put_ZoomFactor(.90);
    if(!movie.empty()){
        Str html=LR"(<html><body style="margin:0;background:#111;color:#eee;font:15px Segoe UI;display:grid;place-items:center">
<video style="width:100%;height:100%;max-height:100vh" controls autoplay muted playsinline controlslist="nodownload nofullscreen" disablepictureinpicture
onerror="this.hidden=true;document.querySelector('p').hidden=false" src=")"+mediaUrl+LR"("></video>
<p hidden>Unsupported video or missing file. Try Open in app.</p></body></html>)";
        if(FAILED(view->NavigateToString(html.c_str()))){failed=true;controller->put_IsVisible(FALSE);}
    }
    else if(test&&GetEnvironmentVariableW(L"DRIFT_CHECK_GOOGLE",nullptr,0))view->Navigate(L"https://www.google.com/search?q=unit+conversion");
    else if(test)view->NavigateToString(L"<html><body>Drift browser test</body></html>");
    else if(FAILED(view->Navigate(address.c_str()))){failed=true;controller->put_IsVisible(FALSE);}
}
void onFail(){
    failed=true;creating=false;
    if(active&&!test)drawPanel();
}
void setup(ICoreWebView2Controller* c){
    if(closing||!c){onFail();return;}
    controller=c;creating=false;
    if(FAILED(c->get_CoreWebView2(view.GetAddressOf()))||!view){onFail();return;}
    Ptr<ICoreWebView2Settings> options;
    if(SUCCEEDED(view->get_Settings(&options))){
        options->put_IsWebMessageEnabled(FALSE);
        options->put_AreHostObjectsAllowed(FALSE);
        options->put_AreDefaultContextMenusEnabled(FALSE);
    }
    EventRegistrationToken token{};
    auto resource=handler<ICoreWebView2WebResourceRequestedEventHandler,ICoreWebView2*,ICoreWebView2WebResourceRequestedEventArgs*>(
        [](auto,auto args){serve(args);});
    view->AddWebResourceRequestedFilter(L"https://drift-video.invalid/*",COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL);
    view->add_WebResourceRequested(resource.Get(),&token);
    auto navigation=handler<ICoreWebView2NavigationStartingEventHandler,ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs*>(
        [](auto,auto args){
            if(test)return;
            LPWSTR raw=nullptr;if(FAILED(args->get_Uri(&raw))||!raw){args->put_Cancel(TRUE);return;}
            Str url=raw;CoTaskMemFree(raw);
            if(!movie.empty()){if(url!=L"about:blank")args->put_Cancel(TRUE);return;}
            if(url.starts_with(L"https://www.google.com/")||url.starts_with(L"https://consent.google.com/"))return;
            args->put_Cancel(TRUE);
            BOOL initiated=FALSE;args->get_IsUserInitiated(&initiated);
            if(active&&initiated&&!site(url).empty())post(bar,[url]{if(active){hidePanel();browserTab(url);}});
        });
    view->add_NavigationStarting(navigation.Get(),&token);
    auto popup=handler<ICoreWebView2NewWindowRequestedEventHandler,ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs*>(
        [](auto,auto args){
            args->put_Handled(TRUE);
            LPWSTR raw=nullptr;if(FAILED(args->get_Uri(&raw))||!raw)return;
            Str url=raw;CoTaskMemFree(raw);BOOL initiated=FALSE;args->get_IsUserInitiated(&initiated);
            if(active&&initiated&&!site(url).empty())post(bar,[url]{if(active){hidePanel();browserTab(url);}});
        });
    view->add_NewWindowRequested(popup.Get(),&token);
    auto complete=handler<ICoreWebView2NavigationCompletedEventHandler,ICoreWebView2*,ICoreWebView2NavigationCompletedEventArgs*>(
        [](auto,auto args){
            BOOL ok=FALSE;args->get_IsSuccess(&ok);
            if(ok)ready=true;
        });
    view->add_NavigationCompleted(complete.Get(),&token);
    auto keys=handler<ICoreWebView2AcceleratorKeyPressedEventHandler,ICoreWebView2Controller*,ICoreWebView2AcceleratorKeyPressedEventArgs*>(
        [](auto,auto args){
            UINT vk=0;args->get_VirtualKey(&vk);
            if(vk==VK_ESCAPE&&active){args->put_Handled(TRUE);post(bar,[]{if(active){hide();SetFocus(pop);drawPanel();}});}
        });
    controller->add_AcceleratorKeyPressed(keys.Get(),&token);
    if(active)show();else hide();
}
void open(Str file={}){
    if(!file.empty()&&videoMime(file).empty())return;
    if(file.empty()&&!test&&(term().empty()||webAddress(query).empty()))return;
    if(!test)KillTimer(pop,98);
    if(!file.empty()){
        if(view)shutdown();
        GUID id{};wchar_t key[40]{};
        if(FAILED(CoCreateGuid(&id))||!StringFromGUID2(id,key,40))return;
        movie=file;mediaUrl=L"https://drift-video.invalid/"+lower(Str(key+1,36));
        address.clear();
    }else{address=webAddress(query);remember();}
    active=true;failed=false;ready=false;
    if(!test)drawPanel();
    if(view){show();return;}
    if(creating)return;
    creating=true;
    wchar_t exe[4096]{},local[MAX_PATH]{};
    GetModuleFileNameW(nullptr,exe,4096);PathRemoveFileSpecW(exe);
    static HMODULE dll=LoadLibraryExW((Str(exe)+L"\\WebView2Loader.dll").c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto create=dll?reinterpret_cast<decltype(&CreateCoreWebView2EnvironmentWithOptions)>(GetProcAddress(dll,"CreateCoreWebView2EnvironmentWithOptions")):nullptr;
    if(!create||FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,0,local))){onFail();return;}
    auto env=handler<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler,HRESULT,ICoreWebView2Environment*>(
        [](HRESULT hr,auto e){
            if(FAILED(hr)||!e||closing){onFail();return;}
            environment=e;
            auto done=handler<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,HRESULT,ICoreWebView2Controller*>(
                [](HRESULT hr,auto c){if(FAILED(hr))onFail();else setup(c);});
            if(FAILED(e->CreateCoreWebView2Controller(pop,done.Get())))onFail();
        });
    if(FAILED(create(nullptr,(Str(local)+(test?L"\\Drift\\SearchTest":L"\\Drift\\SearchView")).c_str(),nullptr,env.Get())))onFail();
}
void paint(Paint& p){
    p.glyph(0xE72B,38,40,17,white);
    p.text(movie.empty()?Str(L"Google Search"):compact(PathFindFileNameW(movie.c_str()),max(6,(width()-290)/10)),66,12,width()-290,54,18,white,false,true);
    p.box(width()-179,21,120,37,11,white,.10f);
    p.text(movie.empty()?L"Open in Zen":L"Open in app",width()-179,21,120,37,13,white,true,true);
    p.glyph(0xE711,width()-34,40,14,dim);
    p.text(!movie.empty()?(failed?L"Video unavailable. Try Open in app.":L"Loading video…"):failed?L"Google could not load. Open in Zen to continue.":L"Loading results…",16,90,width()-32,60,15,dim,true);
}
void click(int x,int y){
    if(y>=79)return;
    if(x>=width()-56)hidePanel();
    else if(x>=width()-180){auto url=address,file=movie;hidePanel();if(file.empty())browserTab(url);else run(file);}
    else{hide();SetFocus(pop);drawPanel();}
}
}
