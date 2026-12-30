#pragma once
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Security.Authorization.AppCapabilityAccess.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
namespace live {
namespace cap=winrt::Windows::Graphics::Capture;
namespace dx=winrt::Windows::Graphics::DirectX;
struct ItemInterop:IUnknown{
    virtual HRESULT STDMETHODCALLTYPE CreateForWindow(HWND,REFIID,void**)=0;
    virtual HRESULT STDMETHODCALLTYPE CreateForMonitor(HMONITOR,REFIID,void**)=0;
};
struct SurfaceAccess:IUnknown{virtual HRESULT STDMETHODCALLTYPE GetInterface(REFIID,void**)=0;};
extern "C" HRESULT WINAPI CreateDirect3D11DeviceFromDXGIDevice(IDXGIDevice*,IInspectable**);
struct Monitor {
    HWND window=nullptr;
    RECT area{};
    cap::Direct3D11CaptureFramePool pool{nullptr};
    cap::GraphicsCaptureSession session{nullptr};
    static constexpr DWORD excluded=0x11;
    bool allowed()const{
        DWORD mode=0;
        return window&&GetWindowDisplayAffinity(window,&mode)&&mode==excluded;
    }
    void stop(){
        try{if(session)session.Close();}catch(...){}
        try{if(pool)pool.Close();}catch(...){}
        session=nullptr;pool=nullptr;
        // Keep exclusion until the window is destroyed. Never expose a stale frame.
        window=nullptr;
    }
    void rate(int quality){
        if(session)try{
            if(auto limits=session.try_as<cap::IGraphicsCaptureSession5>())
                limits.MinUpdateInterval(std::chrono::milliseconds(quality==2?16:50));
        }catch(...){ /* Older Windows builds still use the UI frame timer. */ }
    }
    void start(HWND hwnd,int quality=2,bool borderless=false){
        if(!cap::GraphicsCaptureSession::IsSupported())throw E_NOTIMPL;
        window=hwnd;
        if(!SetWindowDisplayAffinity(hwnd,excluded)||!allowed())throw E_ACCESSDENIED;
        HMONITOR monitor=MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST);
        MONITORINFO info{sizeof(info)};
        if(!GetMonitorInfoW(monitor,&info))throw E_FAIL;
        area=info.rcMonitor;
        constexpr GUID iid{0x3628e81b,0x3cac,0x4c60,{0xb7,0xf4,0x23,0xce,0x0e,0x0c,0x33,0x56}};
        auto factory=winrt::get_activation_factory<cap::GraphicsCaptureItem>();
        Ptr<ItemInterop> interop;
        check(winrt::get_unknown(factory)->QueryInterface(iid,(void**)interop.GetAddressOf()));
        cap::GraphicsCaptureItem item{nullptr};
        check(interop->CreateForMonitor(monitor,winrt::guid_of<cap::IGraphicsCaptureItem>(),winrt::put_abi(item)));
        Ptr<IDXGIDevice> adapter;check(gpu.As(&adapter));
        dx::Direct3D11::IDirect3DDevice device{nullptr};
        check(CreateDirect3D11DeviceFromDXGIDevice(adapter.Get(),reinterpret_cast<IInspectable**>(winrt::put_abi(device))));
        pool=cap::Direct3D11CaptureFramePool::CreateFreeThreaded(device,dx::DirectXPixelFormat::B8G8R8A8UIntNormalized,2,item.Size());
        session=pool.CreateCaptureSession(item);
        if(borderless){
            session.IsBorderRequired(false);
            if(session.IsBorderRequired()){stop();throw E_ACCESSDENIED;}
        }
        session.IsCursorCaptureEnabled(false);
        rate(quality);session.StartCapture();
    }
    template<typename Consumer> bool receive(Consumer consume){
        if(!allowed())throw E_ACCESSDENIED;
        auto captured=pool.TryGetNextFrame();
        if(!captured)return false;
        // The pool has two slots. Bound work even if the producer is faster.
        bool skipped=false;
        if(auto latest=pool.TryGetNextFrame()){captured.Close();captured=std::move(latest);skipped=true;}
        auto size=captured.ContentSize();
        if(size.Width!=area.right-area.left||size.Height!=area.bottom-area.top)throw E_BOUNDS;
        constexpr GUID accessId{0xa9b3d012,0x3df2,0x4ee3,{0xb8,0xd1,0x86,0x95,0xf4,0x57,0xd3,0xc1}};
        Ptr<SurfaceAccess> access;
        check(winrt::get_unknown(captured.Surface())->QueryInterface(accessId,(void**)access.GetAddressOf()));
        Ptr<ID3D11Texture2D> texture;
        check(access->GetInterface(IID_PPV_ARGS(&texture)));
        if constexpr(std::is_invocable_v<Consumer,ID3D11Texture2D*,cap::Direct3D11CaptureFrame const&,bool>)
            consume(texture.Get(),captured,skipped);
        else consume(texture.Get());
        captured.Close();return true;
    }
    bool frame(optics::Renderer& renderer){
        if(!allowed())throw E_ACCESSDENIED;
        POINT origin{};if(!ClientToScreen(window,&origin))throw E_FAIL;
        long x=origin.x-area.left,y=origin.y-area.top;
        if(x<0||y<0||x+long(renderer.width)>area.right-area.left||y+long(renderer.height)>area.bottom-area.top)throw E_BOUNDS;
        return receive([&](ID3D11Texture2D* texture){
            D3D11_BOX crop{UINT(x),UINT(y),0,UINT(x)+renderer.width,UINT(y)+renderer.height,1};
            renderer.ctx->CopySubresourceRegion(renderer.input.tex.Get(),0,0,0,0,texture,0,&crop);
        });
    }
};
}
