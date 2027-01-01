// Drift | native Windows desktop prototype
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <winsock2.h>
#include <windows.h>
#include <wincred.h>
#include <fstream>
#include <exdisp.h>
#include "qr/quirc.h"
#include "qr/qrcodegen.hpp"
#include <sstream>
#include "WebView2.h"
#include "BrowserIds.h"
#include <functional>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <netioapi.h>
#include <ctime>
#include <setupapi.h>
#include <cfgmgr32.h>
#include <pdh.h>
#include <winhttp.h>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Data.Xml.Dom.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <d3d11.h>
#include <d2d1_1.h>
#include <dcomp.h>
#include <dwrite.h>
#include <dwrite_3.h>
#include <commdlg.h>
#include <wincodec.h>
#include <mmdeviceapi.h>
#include <devicetopology.h>
#include <audiopolicy.h>
#include <audioclient.h>
#include <psapi.h>
#include <endpointvolume.h>
#include <wrl/client.h>
#include <algorithm>
#include <string>
#include <vector>
#include <cmath>
#include <cstdio>
#include <utility>
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <deque>
#include <random>
#include <memory>
#include <set>
#include <tlhelp32.h>
#include <uiautomation.h>
#include <shlobj.h>
#include <propsys.h>
#include <propvarutil.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.ApplicationModel.DataTransfer.h>
#include <winrt/Windows.Graphics.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.UI.Composition.h>
#include <winrt/Windows.UI.Composition.Desktop.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.Notifications.h>
#include <winrt/Windows.UI.Notifications.Management.h>
#include <winrt/Windows.Media.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Devices.Radios.h>
#include <winrt/Windows.Devices.Enumeration.h>
#include <winrt/Windows.Devices.Bluetooth.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Networking.Connectivity.h>
#include <wlanapi.h>
#include <map>
using namespace std;
using Microsoft::WRL::ComPtr;
template<class T> using Ptr=ComPtr<T>;
using Str=wstring;
const wchar_t* cls=L"Drift.NativePreview.01";
constexpr UINT REFRESH=WM_APP+1, APPBAR=WM_APP+2, AUDIO=WM_APP+3;
float dpi=1;
int px(float x){return lround(x*dpi);}
int barWidth,screenW,screenH,top,bottom,zoom=150;
bool test=false,placing=false,closing=false,inMenu=false,fullscreen=false,centerClock=false,lowDock=false;
HWND bar,dock,pop;
Str settings;
#include "ShellTrace.h"
#include "Health.h"
#include "DockIntent.h"
void check(HRESULT h){if(FAILED(h))throw h;}
Ptr<ID3D11Device> gpu;
Ptr<ID2D1Device> d2;
Ptr<IDCompositionDesktopDevice> comp;
Ptr<IDWriteFactory> dw;
#include "Style13.h"
#include "Design.h"
Ptr<IWICImagingFactory> wic;
void initGraphics(){
    auto create=[](D3D_DRIVER_TYPE type){return D3D11CreateDevice(nullptr,type,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&gpu,nullptr,nullptr);};
    if(FAILED(create(D3D_DRIVER_TYPE_HARDWARE)))check(create(D3D_DRIVER_TYPE_WARP));
    Ptr<IDXGIDevice> dx; check(gpu.As(&dx));
    Ptr<ID2D1Factory1> factory; check(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf())); check(factory->CreateDevice(dx.Get(),&d2));
    check(DCompositionCreateDevice2(d2.Get(),IID_PPV_ARGS(&comp)));
    check(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(dw.GetAddressOf())));
    check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic)));
}
constexpr UINT white=0xFAFAFA,dim=0xC3C3C3,accent=0xF3F3F3,slate=0x2B2B2B,night=0x161616;
#include "Options.h"
#include "Appearance.h"
#include "Personal.h"
#include "ThemeTokens.h"
#include "materials/Treatment.h"
struct GlassGradient {
    D2D1_GRADIENT_STOP previous[4]{};
    Ptr<ID2D1LinearGradientBrush> brush;
    ID2D1LinearGradientBrush* get(ID2D1DeviceContext* dc,const D2D1_GRADIENT_STOP* stops,UINT count,D2D1_POINT_2F a,D2D1_POINT_2F b){
        if(!brush||memcmp(previous,stops,count*sizeof(*stops))){
            Ptr<ID2D1GradientStopCollection> colors;
            check(dc->CreateGradientStopCollection(stops,count,&colors));
            brush.Reset();
            check(dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(a,b),colors.Get(),&brush));
            memcpy(previous,stops,count*sizeof(*stops));
        }else{brush->SetStartPoint(a);brush->SetEndPoint(b);}
        return brush.Get();
    }
};
namespace glass {
// Inset in physical pixels, shared with the HWND backdrop and lens crop.
int inset(float scale){return max(1L,lround(scale));}
RECT panelRect(RECT bounds,float scale){
    int i=inset(scale);InflateRect(&bounds,-i,-i);return bounds;
}
D2D1_ROUNDED_RECT innerStroke(D2D1_ROUNDED_RECT shape){
    auto& b=shape.rect;
    b.left+=.5f;b.top+=.5f;b.right-=.5f;b.bottom-=.5f;
    shape.radiusX=shape.radiusY=max(0.f,shape.radiusX-.5f);
    return shape;
}
}
struct Paint{
    GlassGradient local[2],*gradients=local;
    ID2D1DeviceContext* dc;
    Ptr<ID2D1SolidColorBrush> brush;
    Paint(ID2D1DeviceContext* p,ID2D1SolidColorBrush* cached=nullptr):dc(p){if(cached)brush=cached;else check(dc->CreateSolidColorBrush(D2D1::ColorF(0u),&brush));}
    bool liveLens=false,solidSymbols=false;
    bool light=false,joined=false,monochrome=false;
    int area=personal::Panels,component=-1,barGlass=-1;
    float surfaceOpacity=1,elementOpacity=1;
    ID2D1Brush* ink(UINT c,float alpha=1){
        if(c&0x1000000)c&=0xffffff;
        else if(themeUI::active()&&c==white&&!appearance::useText)c=themeUI::get(themeUI::Text);
        else if(themeUI::active()&&c==dim)c=themeUI::get(themeUI::Muted);
        else if(themeUI::active()&&c==accent&&(themeUI::preview||(appearance::color==6&&UINT(appearance::custom)==themeUI::get(themeUI::Accent))))c=themeUI::get(themeUI::Accent);
        else if(c==accent){
            c=appearance::shade(light,appearance::color);
            if(personal::wallpaper&&personal::sampled)c=appearance::legible(appearance::blend(c,personal::hue,personal::intensity),light);
        }
        else if(appearance::useText&&c==white)c=appearance::legible(appearance::foreground,light);
        else if(light&&(c==white||c==dim||c==night||c==slate||c==0x222222||c==0x191919||c==0x090909))c^=0xffffff;
        brush->SetColor(D2D1::ColorF(c,alpha*elementOpacity));return brush.Get();}
    void box(float x,float y,float w,float h,float r,UINT c,float a=1,bool outline=false){
        auto shape=D2D1::RoundedRect(D2D1::RectF(x,y,x+w,y+h),r,r);
        if(outline)dc->DrawRoundedRectangle(shape,ink(c,a),1);
        else dc->FillRoundedRectangle(shape,ink(c,a));
    }
    D2D1_RECT_F frame{};
    void panelFrame(int width,int height,float scale){
        auto b=glass::panelRect({0,0,width,height},scale);
        frame={b.left/scale,b.top/scale,b.right/scale,b.bottom/scale};
    }
    void glass(float x,float y,float w,float h,float r,float opacity){
        if(x==1&&y==1&&frame.right>0){
            x=frame.left;y=frame.top;w=frame.right-x;h=frame.bottom-y;
        }
        if(w<1||h<1)return;
        const float supplied=opacity;
        int target=component<0?area:component;
        if(area==personal::Bar||area==personal::Dock||(x<=2&&y<=2)){
            if(themeUI::active()){
                auto& layer=themeUI::layer(target);
                if(layer.opacity>=0)opacity=layer.opacity*.01f;
            }
        }else target=-1;
        r=min({appearance::curve(r),w*.5f,h*.5f});
        auto shape=D2D1::RoundedRect({x,y,x+w,y+h},r,r);
        treatment::Group group;
        themeUI::Overlay overlay{dc,target,shape};
        if(liveLens&&(area==personal::Bar||area==personal::Dock||(x<=2&&y<=2)))return;
        if(joined&&x<=1&&y<=1&&w>=340)return;
        namespace a=appearance;
        auto surface=treatment::resolve(area,target,area==personal::Bar?barGlass:-1);
        int finish=surface.finish;
        bool liquid=finish==personal::Liquid;
        bool optical=surface.kind!=treatment::Reference;
        auto& style=treatment::profile(surface.kind);
        bool plane=target>=0&&(liquid||finish==personal::Default);
        if(plane){
            opacity=treatment::alpha(target)*((area==personal::Bar||area==personal::Dock)?supplied:1.f);
            if(opacity<=0){overlay.target=-1;return;}
            // Group only the material, never glyphs, controls or type.
            if(opacity<1&&themeUI::active()&&themeUI::layer(target).mode){
                group.begin(dc,shape.rect,opacity);overlay.grouped=true;opacity=1;
            }
        }else if(opacity<=0&&finish!=personal::Solid&&finish!=personal::Matte)return;
        UINT base=themeUI::active()?themeUI::get(themeUI::Glass):personal::tint(a::surface(light));
        // Opaque finishes have no desktop contribution, including at low coverage.
        if(finish==personal::Solid||finish==personal::Matte){
            if(themeUI::active())base=themeUI::get(themeUI::Base);
            else if(finish==personal::Matte)base=light?0xf4f4f4:0x040404;
            box(x,y,w,h,r,0x1000000|base);
            return;
        }
        if(finish==personal::Clear){
            box(x,y,w,h,r,0x1000000|base,.36f*opacity*surfaceOpacity);
            return;
        }
        if(finish==personal::Smoked||finish==personal::Frost){
            bool smoke=finish==personal::Smoked;
            UINT tint=smoke?(light?0xe3e2df:0x100f0e):(light?0xf7f9fc:0x353940);
            float density=clamp(opacity*a::coverage*.01f,.32f,1.f);
            box(x,y,w,h,r,a::blend(base,tint,86),surfaceOpacity*density*(smoke?.91f:.75f));
            if(r&&a::edge)dc->DrawRoundedRectangle(glass::innerStroke(shape),ink(0xffffff,a::edge*.006f*surfaceOpacity),1);
            return;
        }
        bool satin=finish==personal::Satin;
        if(satin){
            base=a::blend(base,light?0xe6e6e6:0x18191b,80);
            opacity=1.f;
        }else if(liquid){
            if(!plane)opacity=clamp(opacity*a::coverage*.007f,.36f,.61f);
            if(!themeUI::active())base=a::blend(light?0xf5f5f5:0x101010,personal::tint(a::base),a::strength);
        }else if(!plane)opacity*=a::coverage*.01f;
        if(!satin)opacity*=surfaceOpacity;
        if(!satin&&r&&a::shadow&&h>2){float shadow=a::shadow*.003f*opacity*(optical?style.shadow:1);box(x,y+1,w,h-1,min(r,(h-1)*.5f),themeUI::active()?themeUI::get(themeUI::Shadow):0,shadow);
            if(plane)opacity=(opacity-shadow)/(1-shadow);
        }
        // Keep profile depth in colour and rim response, independent of transmission.
        int lift=satin?4:liquid?8:light?22:9,shade=light?6:14;
        if(optical){
            lift=lround(3+style.specular*14);shade=lround(2+style.specular*14);
            if(surface.kind==treatment::Liquid&&plane){
                // Keep the core neutral. Put the reflected light into the curved lip.
                lift=3;shade=5;
            }
            if(surface.kind==treatment::Soft)base=a::blend(base,light?0xffffff:0xb9bbc0,6);
        }
        D2D1_GRADIENT_STOP stops[]={
            {0,D2D1::ColorF(a::blend(base,0xffffff,lift),opacity)},
            {liquid?.32f:.54f,D2D1::ColorF(base,opacity)},
            {1,D2D1::ColorF(a::blend(base,0,shade),opacity)}};
        auto fade=gradients[0].get(dc,stops,3,{x+w*.42f,y},{x+w*.58f,y+h});
        dc->FillRoundedRectangle(shape,fade);
        if(liquid&&a::edge){
            float a1=min(1.f,a::edge*.031f);
            D2D1_GRADIENT_STOP rim[]={{0,D2D1::ColorF(0xffffff,a1)},{.33f,D2D1::ColorF(0xffffff,a1*.27f)},
                {.72f,D2D1::ColorF(0xffffff,a1*.13f)},{1,D2D1::ColorF(0xffffff,a1*.65f)}};
            auto line=gradients[1].get(dc,rim,4,{x,y},{x+w*.65f,y+h});
            if(optical){
                // One consistent upper-left source even on very wide panels.
                float m=min(w,h),size=clamp(m/84.f,0.f,1.f);
                // Keep D3.1's centreline. Thinner glints stay within its antialias footprint.
                bool lens=surface.kind==treatment::Liquid&&plane;
                float weight=lens?.89f:clamp(style.rim*(.75f+.25f*size),.48f,.66f);
                auto inner=glass::innerStroke(shape);
                if(lens&&m>=12.f){
                    // Native HostBackdrop cannot sample a displaced pixel. Shape the
                    // inner return with the same cached brush and inset geometry.
                    float band=clamp(m*.065f,1.6f,4.2f);
                    float strength=min(1.f,a::edge/16.f)*min(1.f,opacity*5);
                    auto inset=[&](float d){
                        float arc=max(0.f,r-d);
                        return D2D1::RoundedRect({x+d,y+d,x+w-d,y+h-d},arc,arc);
                    };
                    dc->DrawRoundedRectangle(inset(1+band*.5f),ink(0x1000000,.125f*strength),band);
                    line->SetStartPoint({x+w*.64f,y+h});
                    line->SetEndPoint({x+w*.36f,y});
                    line->SetOpacity(.24f*min(1.f,opacity*5));
                    dc->DrawRoundedRectangle(inset(1+band*.76f),line,band*.52f);
                }
                line->SetStartPoint({x+w*.5f-m*.31f,y});
                line->SetEndPoint({x+w*.5f+m*.31f,y+h});
                line->SetOpacity(style.rimGain*(light?.87f:1.f)*(lens?min(1.f,opacity*5):1.f));
                dc->DrawRoundedRectangle(inner,line,weight);
                line->SetOpacity(1.f);
            }else dc->DrawRoundedRectangle(glass::innerStroke(shape),line,1.f);
        }else if(r>0)dc->DrawRoundedRectangle(glass::innerStroke(shape),ink(themeUI::active()?themeUI::get(themeUI::Border):0xffffff,a::edge*(satin?.002f:.01f)*opacity),1);
    }
    void text(const Str& str,float x,float y,float w,float h,float size=13,UINT col=white,bool mid=false,bool bold=false,bool icon=false,bool right=false,bool wrap=false){
        if(str.empty()||w<=0||h<=0)return;
        const bool trim=!icon&&(area==personal::Settings||component==11);
        using Key=tuple<float,bool,bool,bool,bool,Str,int,int,int,bool,bool>;
        static map<Key,Ptr<IDWriteTextFormat>> formats;
        using LayoutKey=tuple<Key,float,float,Str>;
        static map<LayoutKey,Ptr<IDWriteTextLayout>> layouts;
        LayoutKey key{{size,mid,bold,icon,right,style13::family,design::weight,design::tracking,design::leading,trim,wrap},w,h,str};
        static deque<decltype(layouts)::iterator> insertionOrder;
        auto it=layouts.find(key);
        if(it==layouts.end()){
            // A layout hit needs no format lookup. Evict only on insertion.
            const auto& style=get<0>(key);
            auto fmt=formats.find(style);
            if(fmt==formats.end()){
                Ptr<IDWriteTextFormat> f;
                check(dw->CreateTextFormat(icon?L"Segoe Fluent Icons":style13::face(),icon?nullptr:style13::fonts(),bold?DWRITE_FONT_WEIGHT(design::weight):DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,size,L"en-US",&f));
                f->SetWordWrapping(wrap?DWRITE_WORD_WRAPPING_WRAP:DWRITE_WORD_WRAPPING_NO_WRAP);
                f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                if(right)f->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
                else if(mid)f->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                if(trim){
                    DWRITE_TRIMMING rule{DWRITE_TRIMMING_GRANULARITY_CHARACTER,0,0};
                    Ptr<IDWriteInlineObject> dots;
                    if(SUCCEEDED(dw->CreateEllipsisTrimmingSign(f.Get(),&dots)))f->SetTrimming(&rule,dots.Get());
                }
                while(formats.size()>=(health::guard.saving?96u:192u))formats.erase(formats.begin());
                fmt=formats.emplace(style,std::move(f)).first;
            }
            Ptr<IDWriteTextLayout> line;
            check(dw->CreateTextLayout(str.c_str(),UINT(str.size()),fmt->second.Get(),w,h,&line));
            if(!icon){
                if(bold&&style13::family==L"Onest"){
                    Ptr<IDWriteTextLayout4> variable;
                    DWRITE_FONT_AXIS_VALUE axis{DWRITE_FONT_AXIS_TAG_WEIGHT,float(design::weight)};
                    if(SUCCEEDED(line.As(&variable)))variable->SetFontAxisValues(&axis,1,{0,UINT(str.size())});
                }
                if(design::tracking){
                    Ptr<IDWriteTextLayout1> spaced;
                    if(SUCCEEDED(line.As(&spaced)))spaced->SetCharacterSpacing(0,design::tracking*.05f,0,{0,UINT(str.size())});
                }
                if(design::leading!=100)line->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM,size*1.25f*design::leading/100,size*.96f);
            }
            // Evict one old entry instead of flushing the entire text cache at capacity.
            while(layouts.size()>=(health::guard.saving?192u:512u)){
                layouts.erase(insertionOrder.front());insertionOrder.pop_front();
            }
            it=layouts.emplace(std::move(key),std::move(line)).first;
            insertionOrder.push_back(it);
        }
        dc->DrawTextLayout({x,y},it->second.Get(),ink(col),D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    void aimMark(float x,float y,float size,UINT color=white){
        float r=size*.35f;
        dc->DrawEllipse(D2D1::Ellipse({x,y},r,r),ink(color),1.35f);
        for(float d:{-1.f,1.f}){
            dc->DrawLine({x+r*.62f*d,y},{x+size*.5f*d,y},ink(color),1.3f);
            dc->DrawLine({x,y+r*.62f*d},{x,y+size*.5f*d},ink(color),1.3f);
        }
        dc->FillEllipse(D2D1::Ellipse({x,y},1.1f,1.1f),ink(color));
    }
    void glyph(wchar_t c,float x,float y,float size=16,UINT color=white){
        if(themeUI::active()&&color==white&&!appearance::useIcons)color=themeUI::get(themeUI::Icon);
        if(appearance::useIcons&&(color==white||color==dim))color=appearance::legible(appearance::icons,light);
        if(design::draw(dc,ink(color),c,x,y,size,solidSymbols))return;
        text(Str(1,c),x-size,y-size,size*2,size*2,size,color,true,false,true);
    }
    void image(HICON ico,float x,float y,float size){
        if(!ico)return;
        Ptr<IWICBitmapSource> src; Ptr<IWICBitmap> bmp; Ptr<ID2D1Bitmap> data;
        if(SUCCEEDED(wic->CreateBitmapFromHICON(ico,&bmp))&&
           SUCCEEDED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA,bmp.Get(),&src))&&
           SUCCEEDED(dc->CreateBitmapFromWicBitmap(src.Get(),nullptr,&data))){
            dc->DrawBitmap(data.Get(),D2D1::RectF(x,y,x+size,y+size),1,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        }else glyph(0xECAA,x+size/2,y+size/2,size*.8f,accent);
    }
};
#ifdef DRIFT_MATERIAL_LAB
#include "materials/Lab.h"
#else
#include "materials/LiveOptions.h"
struct Layer{
    GlassGradient glassBrushes[2];
    Ptr<ID2D1SolidColorBrush> inkBrush;
    bool liveLens=false;
    Ptr<IDCompositionVisual2> visual;
    Ptr<IDCompositionSurface> surface;
    int width=0,height=0;
    void init(){check(comp->CreateVisual(&visual));}
    template<class F> void draw(float w,float h,F render,float factor=1,SIZE client={}){
        int nw=ceil(w*dpi*factor),nh=ceil(h*dpi*factor);
        if(client.cx>0&&client.cy>0){nw=client.cx;nh=client.cy;}
        if(!surface||nw!=width||nh!=height){
            check(comp->CreateSurface(nw,nh,DXGI_FORMAT_B8G8R8A8_UNORM,DXGI_ALPHA_MODE_PREMULTIPLIED,&surface));
            check(visual->SetContent(surface.Get()));width=nw;height=nh;
        }
        Ptr<ID2D1DeviceContext> dc;POINT pt{};
        check(surface->BeginDraw(nullptr,IID_PPV_ARGS(&dc),&pt));
        dc->SetDpi(96,96);
        dc->SetTransform(D2D1::Matrix3x2F(dpi*factor,0,0,dpi*factor,(float)pt.x,(float)pt.y));
        dc->Clear(D2D1::ColorF(0u,0.f));dc->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        Paint p(dc.Get(),inkBrush.Get());if(!inkBrush)inkBrush=p.brush;p.gradients=glassBrushes;p.liveLens=liveLens;render(p);
        check(surface->EndDraw());
    }
};
struct Panel: Layer{
    Ptr<IDCompositionTarget> target;
    Ptr<IDCompositionVisual2> root,optical;
    void attach(HWND hwnd){
        init();check(comp->CreateTargetForHwnd(hwnd,hwnd!=pop,&target));
        check(comp->CreateVisual(&root));check(comp->CreateVisual(&optical));
        check(root->AddVisual(optical.Get(),FALSE,nullptr));
        check(root->AddVisual(visual.Get(),TRUE,optical.Get()));
        check(target->SetRoot(root.Get()));
    }
} strip,shelf,fly,tooltip;
HWND tip=nullptr;
Str processPath(DWORD pid){
    HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!h)return {};
    wchar_t name[2048];DWORD n=size(name);
    Str result=QueryFullProcessImageNameW(h,0,name,&n)?name:L"";CloseHandle(h);return result;
}
Str label(Str path){
    Str s=PathFindFileNameW(path.c_str());auto pos=s.rfind(L'.');if(pos!=Str::npos)s.resize(pos);
    if(!_wcsicmp(s.c_str(),L"calc"))return L"Calculator";
    if(!_wcsicmp(s.c_str(),L"cmd"))return L"Terminal";
    if(!_wcsicmp(s.c_str(),L"Taskmgr"))return L"Task Mgr";
    if(!s.empty())s[0]=towupper(s[0]);return s;
}
#include "Preferences.h"
#include "Experience.h"
#include "ShellArt.h"
#include "Motion.h"
#include "Mixer.h"
namespace translation {void open(Str value={});}
namespace sticky {void open(int id=0,Str query={});void create(Str initial);void load();void tick();void shutdown();}
#include "Navigation.h"
bool dockFullscreen=false;
#include "Dock.h"
#include "AppBars.h"
#include "Services.h"
#include "Edge.h"
#include "System.h"
#include "ShellControls.h"
#include "Panels.h"
#include "Host.h"
#endif
