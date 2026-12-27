#pragma once
namespace resultsView {
Ptr<ICoreWebView2Controller> controller;
Ptr<ICoreWebView2> view;
bool active=false,creating=false,failed=false,ready=false;
Str address;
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
    if(controller&&!test&&!closing)SetTimer(pop,98,20000,nullptr);
}
void shutdown(){
    hide();if(!test)KillTimer(pop,98);if(controller)controller->Close();
    view.Reset();controller.Reset();
}
void show(){
    if(!active||!controller||!view||closing)return;
    RECT bounds{px(14),px(header+79),px(width()-14),px(height()-footer-8)};
    controller->put_Bounds(bounds);controller->put_IsVisible(TRUE);
    controller->put_ZoomFactor(.90);
    if(test&&GetEnvironmentVariableW(L"DRIFT_CHECK_GOOGLE",nullptr,0))view->Navigate(L"https://www.google.com/search?q=unit+conversion");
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
    auto navigation=handler<ICoreWebView2NavigationStartingEventHandler,ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs*>(
        [](auto,auto args){
            if(test)return;
            LPWSTR raw=nullptr;if(FAILED(args->get_Uri(&raw))||!raw){args->put_Cancel(TRUE);return;}
            Str url=raw;CoTaskMemFree(raw);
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
void open(){
    if(!test&&(term().empty()||webAddress(query).empty()))return;
    if(!test)KillTimer(pop,98);
    address=webAddress(query);remember();active=true;failed=false;ready=false;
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
            auto done=handler<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,HRESULT,ICoreWebView2Controller*>(
                [](HRESULT hr,auto c){if(FAILED(hr))onFail();else setup(c);});
            if(FAILED(e->CreateCoreWebView2Controller(pop,done.Get())))onFail();
        });
    if(FAILED(create(nullptr,(Str(local)+(test?L"\\Drift\\SearchTest":L"\\Drift\\SearchView")).c_str(),nullptr,env.Get())))onFail();
}
void paint(Paint& p){
    p.glyph(0xE72B,38,40,17,white);
    p.text(L"Google Search",66,12,width()-290,54,18,white,false,true);
    p.box(width()-179,21,120,37,11,white,.10f);
    p.text(L"Open in Zen",width()-179,21,120,37,13,white,true,true);
    p.glyph(0xE711,width()-34,40,14,dim);
    p.text(failed?L"Google could not load. Open in Zen to continue.":L"Loading results…",16,90,width()-32,60,15,dim,true);
}
void click(int x,int y){
    if(y>=79)return;
    if(x>=width()-56)hidePanel();
    else if(x>=width()-180){auto url=address;hidePanel();browserTab(url);}
    else{hide();SetFocus(pop);drawPanel();}
}
}
