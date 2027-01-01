#pragma once
namespace resultsView {
Ptr<ICoreWebView2Controller> controller;
Ptr<ICoreWebView2> view;
bool active=false,creating=false,failed=false,ready=false;
Str address,movie,mediaUrl;
Str playerUrl(){return mediaUrl+L"/player";}
constexpr char playerHtml[]=R"html(<!doctype html>
<meta charset="utf-8">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; media-src 'self'; style-src 'unsafe-inline'; script-src 'unsafe-inline'">
<style>
html,body{margin:0;width:100%;height:100%;background:#141518;color:#e4e6ed;font:15px 'Segoe UI',sans-serif;overflow:hidden}
video{width:100%;height:100%;object-fit:contain}
p{text-align:center;margin:0;position:absolute;inset:45% 15% auto;line-height:1.6}
</style>
<video controls autoplay muted playsinline preload="auto" controlslist="nodownload nofullscreen" disablepictureinpicture></video>
<p hidden></p>
<output hidden style="position:absolute;top:6%;left:50%;transform:translateX(-50%);background:#141518dc;padding:7px 14px;border-radius:20px;pointer-events:none"></output>
<script>
const v=document.querySelector('video'),hint=document.querySelector('p')
const badge=document.querySelector('output')
let hideBadge
window.previewKey=(key,repeat=false)=>{
 if(v.error)return false
 let label
 switch(key){
 case 'KeyM':
   if(repeat)return true
   v.muted=!v.muted
   break
 case 'ArrowLeft':case 'ArrowRight':
   if(!Number.isFinite(v.duration))return true
   const before=v.currentTime
   v.currentTime=Math.max(0,Math.min(v.duration,before+(key==='ArrowRight'?5:-5)))
   label=Math.floor(v.currentTime/60)+':'+String(Math.floor(v.currentTime%60)).padStart(2,'0')
   break
 case 'ArrowUp':case 'ArrowDown':
   v.volume=Math.max(0,Math.min(100,Math.round(v.volume*100)+(key==='ArrowUp'?5:-5)))/100
   if(key==='ArrowUp')v.muted=false
   break
 case 'Space':
   if(!repeat){if(v.paused)v.play().catch(()=>{});else v.pause()}
   return true
 default:return false
 }
 badge.textContent=label||((v.muted?'Muted · ':'Volume ')+Math.round(v.volume*100)+'%')
 badge.hidden=false
 clearTimeout(hideBadge)
 hideBadge=setTimeout(()=>badge.hidden=true,750)
 return true
}
window.addEventListener('keydown',e=>{
 if(!e.ctrlKey&&!e.altKey&&!e.metaKey&&window.previewKey(e.code,e.repeat)){
   e.preventDefault()
   e.stopImmediatePropagation()
 }
},true)
v.onerror=()=>{
 v.hidden=true;hint.hidden=false
 hint.textContent='This video could not be played here. Choose Open in app to use your video player.'
}
v.src=location.pathname.slice(0,-7)
v.addEventListener('loadeddata',()=>{v.play().catch(()=>{})},{once:true})
</script>)html";
// When the launcher owns focus, forward only media keys to the same player handler.
void videoKey(WORD vk){
    if(!active||movie.empty()||!view)return;
    const wchar_t* code=nullptr;
    switch(vk){
        case 'M':code=L"KeyM";break;
        case VK_SPACE:code=L"Space";break;
        case VK_LEFT:code=L"ArrowLeft";break;
        case VK_RIGHT:code=L"ArrowRight";break;
        case VK_UP:code=L"ArrowUp";break;
        case VK_DOWN:code=L"ArrowDown";break;
        default:return;
    }
    view->ExecuteScript((Str(L"window.previewKey?.('")+code+L"')").c_str(),nullptr);
}
Ptr<ICoreWebView2Environment> environment;
Str videoMime(const Str& path){
    auto ext=lower(PathFindExtensionW(path.c_str()));
    if(ext==L".mp4"||ext==L".m4v")return L"video/mp4";
    if(ext==L".webm")return L"video/webm";
    if(ext==L".mkv")return L"video/x-matroska";
    if(ext==L".mov")return L"video/quicktime";
    if(ext==L".ogv")return L"video/ogg";
    if(ext==L".wmv")return L"video/x-ms-wmv";
    if(ext==L".mpg"||ext==L".mpeg")return L"video/mpeg";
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
    Str url=raw;CoTaskMemFree(raw);
    auto respond=[&](IStream* body,int status,PCWSTR reason,Str headers){
        Ptr<ICoreWebView2WebResourceResponse> response;
        if(SUCCEEDED(environment->CreateWebResourceResponse(body,status,reason,headers.c_str(),&response)))
            args->put_Response(response.Get());
    };
    if(url==playerUrl()){
        Ptr<IStream> html;
        html.Attach(SHCreateMemStream(reinterpret_cast<const BYTE*>(playerHtml),sizeof(playerHtml)-1));
        respond(html.Get(),200,L"OK",L"Content-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\n");
        return;
    }
    if(url!=mediaUrl){respond(nullptr,404,L"Not Found",L"");return;}
    Ptr<IStream> stream;STATSTG stat{};
    if(FAILED(SHCreateStreamOnFileEx(movie.c_str(),STGM_READ|STGM_SHARE_DENY_NONE,0,FALSE,nullptr,&stream))||
       FAILED(stream->Stat(&stat,STATFLAG_NONAME))||!stat.cbSize.QuadPart){respond(nullptr,404,L"Not Found",L"");return;}
    Str headers=L"Cache-Control: no-store\r\nAccept-Ranges: bytes\r\nContent-Type: "+videoMime(movie)+L"\r\n";
    Ptr<ICoreWebView2HttpRequestHeaders> requestHeaders;
    raw=nullptr;Str range;
    if(SUCCEEDED(req->get_Headers(&requestHeaders))&&SUCCEEDED(requestHeaders->GetHeader(L"Range",&raw))&&raw){
        range=raw;CoTaskMemFree(raw);
    }
    ULONGLONG size=stat.cbSize.QuadPart,first=0,last=size-1;
    if(!range.empty()){
        if(!boundsFor(range,size,first,last)){
            respond(nullptr,416,L"Range Not Satisfiable",L"Content-Range: bytes */"+to_wstring(size)+L"\r\n");return;
        }
        LARGE_INTEGER pos{};pos.QuadPart=first;
        vector<BYTE> bytes(size_t(last-first+1));ULONG got=0;
        if(FAILED(stream->Seek(pos,STREAM_SEEK_SET,nullptr))||FAILED(stream->Read(bytes.data(),ULONG(bytes.size()),&got))||got!=bytes.size())return;
        stream.Reset();stream.Attach(SHCreateMemStream(bytes.data(),got));if(!stream)return;
        headers+=L"Content-Range: bytes "+to_wstring(first)+L"-"+to_wstring(last)+L"/"+to_wstring(size)+L"\r\n";
    }
    headers+=L"Content-Length: "+to_wstring(last-first+1)+L"\r\n";
    respond(stream.Get(),range.empty()?200:206,range.empty()?L"OK":L"Partial Content",headers);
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
        view.Reset();controller.Reset();environment.Reset();movie.clear();mediaUrl.clear();
    }
    if(controller&&!test&&!closing)SetTimer(pop,98,20000,nullptr);
}
void shutdown(){
    hide();if(!test)KillTimer(pop,98);if(controller)controller->Close();
    view.Reset();controller.Reset();environment.Reset();
}
void show(){
    if(!active||!controller||!view||closing)return;
    RECT bounds{startDisplay::pixels(14),startDisplay::pixels(header+79),
                startDisplay::pixels(width()-14),startDisplay::pixels(height()-footer-8)};
    controller->put_Bounds(bounds);controller->put_IsVisible(TRUE);
    controller->put_ZoomFactor(.90);
    if(!movie.empty()){
        // Give the player and this one file a shared local origin. No filename enters the HTML.
        if(FAILED(view->Navigate(playerUrl().c_str()))){failed=true;controller->put_IsVisible(FALSE);}
    }
    else if(test&&GetEnvironmentVariableW(L"DRIFT_CHECK_GOOGLE",nullptr,0))view->Navigate(L"https://www.google.com/search?q=unit+conversion");
    else if(test)view->NavigateToString(L"<html><body>Drift browser test</body></html>");
    else if(FAILED(view->Navigate(address.c_str()))){failed=true;controller->put_IsVisible(FALSE);}
}
void onFail(){
    failed=true;creating=false;
    if(controller)controller->Close();
    view.Reset();controller.Reset();environment.Reset();
    if(active&&!test)drawPanel();
}
void setup(ICoreWebView2Controller* c){
    // Closing the flyout during creation must not strand a hidden controller.
    if(!active||closing){if(c)c->Close();creating=false;environment.Reset();return;}
    if(!c){onFail();return;}
    controller=c;creating=false;
    Ptr<ICoreWebView2Controller2> surface;
    if(SUCCEEDED(controller.As(&surface)))surface->put_DefaultBackgroundColor({255,20,21,24});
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
            if(test&&movie.empty())return;
            LPWSTR raw=nullptr;if(FAILED(args->get_Uri(&raw))||!raw){args->put_Cancel(TRUE);return;}
            Str url=raw;CoTaskMemFree(raw);
            if(!movie.empty()){if(url!=playerUrl())args->put_Cancel(TRUE);return;}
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
            else if(active&&!movie.empty())post(bar,[file=mediaUrl]{
                if(active&&mediaUrl==file&&!ready){
                    failed=true;if(controller)controller->put_IsVisible(FALSE);
                    if(!test)drawPanel();
                }
            });
        });
    view->add_NavigationCompleted(complete.Get(),&token);
    auto keys=handler<ICoreWebView2AcceleratorKeyPressedEventHandler,ICoreWebView2Controller*,ICoreWebView2AcceleratorKeyPressedEventArgs*>(
        [](auto,auto args){
            UINT vk=0;args->get_VirtualKey(&vk);
            COREWEBVIEW2_KEY_EVENT_KIND kind{};args->get_KeyEventKind(&kind);
            if((vk==VK_ESCAPE||(vk==VK_BACK&&!movie.empty()))&&active){
                args->put_Handled(TRUE);
                if(kind==COREWEBVIEW2_KEY_EVENT_KIND_KEY_DOWN)post(bar,[file=mediaUrl]{
                    if(active&&file==mediaUrl){hide();SetFocus(pop);drawPanel();}
                });
            }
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
            if(!active||closing){creating=false;return;}
            if(FAILED(hr)||!e){onFail();return;}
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
