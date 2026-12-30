#include "Renderer.h"
#include "Monitor.h"
#include <chrono>
namespace lab {
constexpr int W=1120,H=448,F=790;
constexpr PCWSTR scenes[]={L"Grid",L"Checker",L"Wallpaper",L"Light",L"Dark",L"Moving"};
constexpr PCWSTR materials[]={L"Liquid glass",L"Matte",L"Satin",L"Frosted",L"Smoked",L"Clear"};
constexpr PCWSTR fields[]={L"Opacity",L"Background blur",L"Refraction",L"Lens thickness",L"Edge curvature",L"Saturation",L"Luminosity",L"Specular",L"Reflection width",L"Dispersion",L"Noise",L"Shadow softness",L"Corner radius",L"Fresnel",L"Caustic",L"Light angle"};
constexpr float maximum[]={100,60,30,40,100,200,200,100,8,3,3,64,48,100,100,360};
constexpr PCWSTR unit[]={L"%",L" px",L" px",L" px",L"%",L"%",L"%",L"%",L" px",L" px",L"%",L" px",L" px",L"%",L"%",L"°"};
constexpr PCWSTR qualities[]={L"Lite",L"Balanced",L"Full"};
int pattern=0,material=0,quality=2,drag=-1;
float scale=1;
optics::Preset presets[6];
optics::Renderer renderer;
live::Monitor monitor;
Ptr<IDXGISwapChain> chain;
Ptr<ID3D11Texture2D> target;
Ptr<ID3D11RenderTargetView> view;
Ptr<ID2D1DeviceContext> dc;
Ptr<ID2D1Bitmap1> bitmap;
unique_ptr<Paint> paint;
bool interactive=false,hardware=false,paused=false,dirty=true,occluded=false;
ULONGLONG lastFrame=0;
Str status=L"G   Grid check     /     Drag to adjust     /     Right-click to reset";
void initialize(HWND hwnd){
    initGraphics();design::init();
    copy(begin(optics::defaults),end(optics::defaults),presets);
    Ptr<IDXGIDevice> dx;check(gpu.As(&dx));
    Ptr<IDXGIAdapter> adapter;check(dx->GetAdapter(&adapter));
    DXGI_ADAPTER_DESC ad{};check(adapter->GetDesc(&ad));
    hardware=ad.VendorId!=0x1414;
    if(!hardware&&hwnd){quality=0;status=L"Software adapter   /   Lite fallback";}
    renderer.init(gpu.Get());
    check(d2->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE,&dc));
    paint=make_unique<Paint>(dc.Get());
    dc->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    if(hwnd){
        Ptr<IDXGIFactory> factory;check(adapter->GetParent(IID_PPV_ARGS(&factory)));
        DXGI_SWAP_CHAIN_DESC desc{};
        desc.BufferDesc.Width=W;desc.BufferDesc.Height=F;desc.BufferDesc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.SampleDesc.Count=1;desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount=2;desc.OutputWindow=hwnd;desc.Windowed=TRUE;desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        check(factory->CreateSwapChain(gpu.Get(),&desc,&chain));factory->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER);
    }else{
        fprintf(stdout,"Adapter vendor %04x, device %04x, %s\n",ad.VendorId,ad.DeviceId,hardware?"hardware":"software");
    }
}
void resize(int w,int h){
    dc->SetTarget(nullptr);bitmap.Reset();view.Reset();target.Reset();
    if(chain){
        check(chain->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0));
        check(chain->GetBuffer(0,IID_PPV_ARGS(&target)));
    }else{
        D3D11_TEXTURE2D_DESC desc{UINT(w),UINT(h),1,1,DXGI_FORMAT_B8G8R8A8_UNORM,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_RENDER_TARGET,0,0};
        check(gpu->CreateTexture2D(&desc,nullptr,&target));
    }
    scale=float(w)/W;
    renderer.resize(gpu.Get(),w,int(H*scale));
    check(gpu->CreateRenderTargetView(target.Get(),nullptr,&view));
    Ptr<IDXGISurface> surface;check(target.As(&surface));
    auto props=D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET|D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE),96,96);
    check(dc->CreateBitmapFromDxgiSurface(surface.Get(),&props,&bitmap));
    dc->SetTarget(bitmap.Get());dc->SetDpi(96,96);
    dc->SetTransform(D2D1::Matrix3x2F::Scale(scale,scale));
}
bool enabled(int i){
    if(i==11||i==12)return true;
    if(material==optics::Matte)return false;
    if(material==optics::Satin)return i==6||i==7||i==15;
    if(!quality&&(i==1||i==2||i==9))return false;
    return i!=9||quality==2;
}
void controls(Paint& p){
    p.box(0,H-1,W,F-H+2,0,0x10151e);
    auto button=[&](float x,float y,float w,Str label,bool selected){
        p.box(x,y,w,31,8,selected?0xb2f2e5:0x202b3a);
        p.text(label,x,y,w,30,13,selected?0x0c2326:0xd8e2ed,true,true);
    };
    for(int i=0;i<6;i++)button(24+114*i,465,108,materials[i],i==material);
    for(int i=0;i<6;i++)button(24+114*i,503,108,scenes[i],!monitor.session&&i==pattern);
    for(int i=0;i<3;i++)button(745+i*117,465,112,qualities[i],i==quality);
    button(745,503,112,monitor.session?L"Stop live":L"Live desktop",bool(monitor.session));
    button(862,503,112,L"Tint",false);
    p.box(877,513,11,11,4,presets[material].tint);
    button(979,503,112,L"Reset",false);
    for(int i=0;i<16;i++){
        float x=27+i/4*272,y=551+i%4*49;
        bool active=enabled(i);
        float value=presets[material].v[i];
        wchar_t text[32];swprintf_s(text,i>=8&&i<=10?L"%.2f%ls":L"%.0f%ls",value,unit[i]);
        p.text(fields[i],x,y,167,20,13,active?0xe3ebf4:0x647083);
        p.text(active?text:L"—",x+168,y,78,20,13,active?0x92e9db:0x637386,false,true,false,true);
        p.box(x,y+29,246,3,1.5,0x354154);
        if(active){
            float k=value/maximum[i]*246;
            p.box(x,y+29,k,3,1.5,0x73d8c9);
            p.box(x+k-5,y+25,10,10,5,0xe2fff7);
        }
    }
    p.text(L"DRIFT   /   MATERIAL LAB",26,748,250,30,12,0x9eaec5,false,true);
    p.text(status,290,748,802,30,13,0xadbed2,false,false,false,true);
}
void render(float time,bool foreground=true){
    auto& p=*paint;
    renderer.prepare(target.Get(),monitor.session?-1:pattern,time,presets[material],material,quality,scale);
    for(int i=0;i<2;i++)renderer.draw(view.Get(),(73+i*560)*scale,108*scale,414*scale,244*scale,i);
    if(!foreground)return;
    // Rasterize the sample once per scale. The two panels must have identical glyph coverage.
    static Ptr<ID2D1Bitmap1> marks;
    static float lastScale=0;
    if(!marks||lastScale!=scale){
        auto desc=D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET,D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
        check(dc->CreateBitmap(D2D1::SizeU(UINT(ceil(328*scale)),UINT(ceil(100*scale))),nullptr,0,&desc,marks.ReleaseAndGetAddressOf()));
        D2D1::Matrix3x2F prior;dc->GetTransform(&prior);
        dc->SetTarget(marks.Get());dc->BeginDraw();dc->Clear(D2D1::ColorF(0,0.f));
        dc->SetTransform(D2D1::Matrix3x2F::Translation(-116,-180)*prior);
        p.box(119,183,321,95,24,0x071422,.68);
        p.box(139,203,55,55,27.5,0xb6f6ea);
        p.glyph(0xe701,166.5f,230.5f,26,0x102e36);
        p.text(L"Wi-Fi",211,198,140,34,22,0xffffff,false,true);
        p.text(L"Home network",211,232,160,23,15,0xdcecf7);
        p.box(365,217,52,28,14,0x0b7afb);
        p.box(392,220,22,22,11,0xffffff);

        check(dc->EndDraw());dc->SetTransform(prior);dc->SetTarget(bitmap.Get());
        lastScale=scale;
    }
    dc->BeginDraw();
    p.box(559,0,2,H,0,0x0e1720,.74);
    for(int i=0;i<2;i++){
        float x=560*i;
        p.box(x+22,22,181,31,15.5,0x081321,.93);
        p.box(x+36,34,7,7,3.5,i&&quality&&material!=1&&material!=2?0x70eed3:0xa6b3c2);
        bool bends=material!=optics::Matte&&material!=optics::Satin&&quality&&presets[material].v[2]>0&&presets[material].v[3]>0;
        p.text(i&&bends?L"REFRACTION   ON":L"REFRACTION   OFF",x+51,22,144,31,12,0xe4effb,false,true);
        dc->DrawBitmap(marks.Get(),D2D1::RectF(x+116,180,x+444,280));
        p.box(x+22,394,213,32,9,0x081321,.88);
        p.text(Str(materials[material])+L"   /   "+(monitor.session?L"Desktop":scenes[pattern]),x+35,394,194,32,13,0xe1ecfa,false,true);
    }
    if(interactive||(!chain&&bitmap->GetPixelSize().height==F))controls(p);
    check(dc->EndDraw());
}
#include "Validation.h"
#include "Window.h"
}
int WINAPI wWinMain(HINSTANCE app,HINSTANCE,PWSTR args,int){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    bool batch=!wcscmp(args,L"--validate");
    lab::liveTest=!wcscmp(args,L"--test-monitor");
    if(lab::liveTest){_wfreopen(L"live-check.txt",L"w",stdout);_wfreopen(L"live-errors.txt",L"w",stderr);}
    if(batch){_wfreopen(L"metrics.txt",L"w",stdout);_wfreopen(L"lab-errors.txt",L"w",stderr);}
    try{
        if(batch){lab::initialize(nullptr);lab::resize(lab::W,lab::H);lab::validate();}
        else return lab::run(app);
    }catch(...){
        HRESULT hr=E_FAIL;
        try{throw;}catch(HRESULT e){hr=e;}catch(const winrt::hresult_error& e){hr=e.code();}catch(...){}
        if(batch||lab::liveTest)fprintf(stderr,"Renderer failure 0x%08x\n",unsigned(hr));
        else MessageBoxW(nullptr,L"Graphics initialization failed. Check Direct3D 11 support.",L"Drift Material Lab",MB_ICONERROR);
        return 1;
    }
    return 0;
}
