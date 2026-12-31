#pragma once
// The dock backdrop is clipped on the compositor visual itself. An HWND region
// alone can leave the rectangular accent effect visible outside the corners.
namespace glass {
namespace compui=winrt::Windows::UI::Composition;
struct DesktopInterop:IUnknown{
    virtual HRESULT STDMETHODCALLTYPE CreateDesktopWindowTarget(HWND,BOOL,void**)=0;
};
struct DispatchOptions {DWORD size;int thread,apartment;};
struct __declspec(uuid("0657AF73-53FD-47CF-84FF-C8492D2A80A3")) SourceInterop:IUnknown{
    virtual HRESULT STDMETHODCALLTYPE GetGeometry(ID2D1Geometry**)=0;
    virtual HRESULT STDMETHODCALLTYPE TryGetGeometryUsingFactory(ID2D1Factory*,ID2D1Geometry**)=0;
};
}
namespace winrt::impl {
template<> inline constexpr guid guid_v<glass::SourceInterop>{0x0657af73,0x53fd,0x47cf,{0x84,0xff,0xc8,0x49,0x2d,0x2a,0x80,0xa3}};
}
namespace glass {
struct Source:winrt::implements<Source,winrt::Windows::Graphics::IGeometrySource2D,SourceInterop>{
    Ptr<ID2D1Geometry> path;
    Source(ID2D1Geometry* p):path(p){}
    HRESULT STDMETHODCALLTYPE GetGeometry(ID2D1Geometry** out) noexcept override{return path.CopyTo(out);}
    HRESULT STDMETHODCALLTYPE TryGetGeometryUsingFactory(ID2D1Factory* factory,ID2D1Geometry** out) noexcept override{
        Ptr<ID2D1Factory> own;path->GetFactory(&own);*out=nullptr;
        return factory==own.Get()?GetGeometry(out):S_OK;
    }
};
struct Rounded {
    Ptr<ID2D1Geometry> applied;
    compui::CompositionPathGeometry custom{nullptr};
    winrt::Windows::System::DispatcherQueueController queue{nullptr};
    compui::Compositor compositor{nullptr};
    compui::Desktop::DesktopWindowTarget target{nullptr};
    compui::SpriteVisual surface{nullptr};
    compui::CompositionRoundedRectangleGeometry outline{nullptr};
    bool apply(HWND hwnd,int width,int height,float radius,ID2D1Geometry* mask=nullptr,int blur=appearance::blur)try{
        if(!surface){
            BOOL enable=TRUE;
            if(FAILED(DwmSetWindowAttribute(hwnd,17,&enable,sizeof(enable))))return false;
            if(!winrt::Windows::System::DispatcherQueue::GetForCurrentThread()&&!queue){
                static HMODULE core=LoadLibraryExW(L"CoreMessaging.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
                auto create=core?reinterpret_cast<HRESULT(WINAPI*)(DispatchOptions,void**)>(GetProcAddress(core,"CreateDispatcherQueueController")):nullptr;
                if(!create||FAILED(create({sizeof(DispatchOptions),2,2},winrt::put_abi(queue))))return false;
            }
            compositor=compui::Compositor();
            constexpr GUID desktop{0x29e691fa,0x4567,0x4dca,{0xb3,0x19,0xd0,0xf2,0x07,0xeb,0x68,0x07}};
            Ptr<DesktopInterop> interop;
            winrt::check_hresult(winrt::get_unknown(compositor)->QueryInterface(desktop,reinterpret_cast<void**>(interop.GetAddressOf())));
            winrt::check_hresult(interop->CreateDesktopWindowTarget(hwnd,TRUE,winrt::put_abi(target)));
            outline=compositor.CreateRoundedRectangleGeometry();
            auto visual=compositor.CreateSpriteVisual();
            visual.Brush(compositor.CreateHostBackdropBrush());
            visual.Clip(compositor.CreateGeometricClip(outline));
            target.Root(visual);surface=visual;
        }
        if(mask!=applied.Get()){
            if(mask){
                auto path=compui::CompositionPath(winrt::make<Source>(mask));
                if(!custom)custom=compositor.CreatePathGeometry();
                custom.Path(path);
                if(!applied)surface.Clip(compositor.CreateGeometricClip(custom));
            }else surface.Clip(compositor.CreateGeometricClip(outline));
            applied=mask;
        }
        float w=float(width),h=float(height);
        surface.Opacity(blur*.01f);
        surface.Size({w,h});outline.Size({w,h});outline.CornerRadius({radius,radius});
        return true;
    }catch(...){return false;}
    void reset(){
        if(target)try{target.Root(nullptr);}catch(...){}
        custom=nullptr;applied.Reset();surface=nullptr;outline=nullptr;target=nullptr;compositor=nullptr;queue=nullptr;
    }
} rounded;
}
