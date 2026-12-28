#pragma once
// The dock backdrop is clipped on the compositor visual itself. An HWND region
// alone can leave the rectangular accent effect visible outside the corners.
namespace glass {
namespace compui=winrt::Windows::UI::Composition;
struct DesktopInterop:IUnknown{
    virtual HRESULT STDMETHODCALLTYPE CreateDesktopWindowTarget(HWND,BOOL,void**)=0;
};
struct DispatchOptions {DWORD size;int thread,apartment;};
struct Rounded {
    winrt::Windows::System::DispatcherQueueController queue{nullptr};
    compui::Compositor compositor{nullptr};
    compui::Desktop::DesktopWindowTarget target{nullptr};
    compui::SpriteVisual surface{nullptr};
    compui::CompositionRoundedRectangleGeometry outline{nullptr};
    bool apply(HWND hwnd,int width,int height,float radius)try{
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
        float w=float(width),h=float(height);
        surface.Opacity(appearance::blur*.01f);
        surface.Size({w,h});outline.Size({w,h});outline.CornerRadius({radius,radius});
        return true;
    }catch(...){return false;}
    void reset(){
        if(target)try{target.Root(nullptr);}catch(...){}
        surface=nullptr;outline=nullptr;target=nullptr;compositor=nullptr;queue=nullptr;
    }
} rounded;
}
