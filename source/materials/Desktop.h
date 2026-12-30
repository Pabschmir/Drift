#pragma once
namespace liquid {
optics::Renderer engine;
constexpr UINT frameMessage=WM_APP+247;
atomic<bool> framePending{false};
struct Feed{
    winrt::event_token token{};
    int rate=0;
    live::Monitor monitor;
    ULONGLONG start=0;
    bool received=false;
    ~Feed(){
        try{if(token.value&&monitor.pool)monitor.pool.FrameArrived(token);}catch(...){}
        monitor.stop();
    }
};
map<HMONITOR,unique_ptr<Feed>> feeds;
struct Pane {
    HWND hwnd{};
    Panel* layer{};
    RECT rect{},lastRect{};
    unsigned lastChange=0;
    HMONITOR display{};
    optics::Renderer renderer;
    optics::Texture result;
    Ptr<IDCompositionSurface> destination;
    bool excluded=false,changed=false;
    void hide(){
        if(layer&&layer->liveLens){
            layer->optical->SetContent(nullptr);
            layer->liveLens=false;changed=true;
            RemovePropW(hwnd,L"Drift.LiveGlass");
        }
        if(excluded&&hwnd)SetWindowDisplayAffinity(hwnd,0);
        excluded=false;display=nullptr;
        if(destination){destination.Reset();renderer={};result={};}
    }
    void locate(HWND w,Panel& target,int area,bool visible){
        hwnd=w;layer=&target;
        if(!visible||personal::finish(area)!=personal::Liquid||!IsWindowVisible(w)||IsIconic(w)||!GetWindowRect(w,&rect)){
            hide();return;
        }
        if(w==dock){
            int inset=(opt.dockEdge==ABE_LEFT||opt.dockEdge==ABE_TOP)?dxp(1):dxp(28);
            if(dockSide()){rect.left+=inset;rect.right=rect.left+dxp(49);rect.top+=dxp(1);rect.bottom-=dxp(1);}
            else{rect.top+=inset;rect.bottom=rect.top+dxp(49);rect.left+=dxp(1);rect.right-=dxp(1);}
        }
        if(w==pop)InflateRect(&rect,-1,-1);
        auto screen=MonitorFromRect(&rect,MONITOR_DEFAULTTONULL);
        MONITORINFO info{sizeof(info)};
        RECT clipped{};
        if(!screen||!GetMonitorInfoW(screen,&info)||!IntersectRect(&clipped,&rect,&info.rcMonitor)||
           !EqualRect(&rect,&clipped)||rect.right-rect.left<3||rect.bottom-rect.top<3||
           int64_t(rect.right-rect.left)*(rect.bottom-rect.top)>4500000){hide();return;}
        if(display&&screen!=display)hide();
        display=screen;
        DWORD mode=0;
        if(!excluded){
            if(!SetWindowDisplayAffinity(w,live::Monitor::excluded)){hide();return;}
            excluded=true;
        }
        if(!GetWindowDisplayAffinity(w,&mode)||mode!=live::Monitor::excluded){hide();return;}
    }
    void draw(ID3D11Texture2D* frame,RECT screen,int level){
        const int w=rect.right-rect.left,h=rect.bottom-rect.top;
        if(!destination||renderer.width!=UINT(w)||renderer.height!=UINT(h)){
            renderer=engine;renderer.resize(gpu.Get(),w,h);
            result.make(gpu.Get(),w,h);
            check(comp->CreateSurface(w,h,DXGI_FORMAT_B8G8R8A8_UNORM,DXGI_ALPHA_MODE_PREMULTIPLIED,destination.ReleaseAndGetAddressOf()));
            check(layer->optical->SetContent(destination.Get()));
        }
        RECT origin{};GetWindowRect(hwnd,&origin);
        check(layer->optical->SetOffsetX(float(rect.left-origin.left)));
        check(layer->optical->SetOffsetY(float(rect.top-origin.top)));
        UINT x=rect.left-screen.left,y=rect.top-screen.top;
        D3D11_BOX box{x,y,0,x+UINT(w),y+UINT(h),1};
        auto ctx=renderer.ctx.Get();
        ctx->CopySubresourceRegion(renderer.input.tex.Get(),0,0,0,0,frame,0,&box);
        float factor=hwnd==dock?dpi*dockFactor():hwnd==bar?dpi*barFactor():companion::opened?companion::popupScale:dpi;
        auto p=preset();
        // Keep black and white foreground palettes readable on complex desktops.
        bool light=plusui::isLight(hwnd==pop&&companion::opened);
        if(!appearance::strength)p.tint=light?0xffffff:0;
        p.v[0]=100-(100-p.v[0])*(hwnd==pop?.52f:.76f);
        // Match the native backdrop. The lens radius can tighten these corners further.
        float classic=hwnd==dock?14.f:hwnd==bar?(islandActive()?14.f:0.f):
            panel==START_APPS||panel==FORECAST?21.f:panel==PREFS?19.f:17.f;
        p.v[12]=min(p.v[12],appearance::curve(classic));
        const float blank[4]{};
        ctx->ClearRenderTargetView(result.rtv.Get(),blank);
        renderer.prepare(nullptr,-1,0,p,optics::Liquid,level,factor,true);
        renderer.params.light[3]=(adaptive?4.f:2.f)+(light?1.f:0.f);
        if(hwnd==bar&&islandActive()){
            bool pill=plusui::island==1;
            renderer.params.pigment[3]=min(renderer.params.pigment[3],(pill?14.f:0.f)*factor);
            int index=0;
            for(auto [left,span]:islandParts())if(notch::depth(index++)>4)
                renderer.draw(result.rtv.Get(),left*factor,(pill?1:0)*factor,span*factor,(pill?28:30)*factor);
        }else renderer.draw(result.rtv.Get(),0,0,float(w),float(h));
        Ptr<IDXGISurface> surface;POINT offset{};
        check(destination->BeginDraw(nullptr,IID_PPV_ARGS(&surface),&offset));
        Ptr<ID3D11Texture2D> texture;
        HRESULT hr=surface.As(&texture);
        if(SUCCEEDED(hr))ctx->CopySubresourceRegion(texture.Get(),0,offset.x,offset.y,0,result.tex.Get(),0,nullptr);
        check(destination->EndDraw());check(hr);
        if(!layer->liveLens){
            layer->liveLens=true;changed=true;
            SetPropW(hwnd,L"Drift.LiveGlass",HANDLE(INT_PTR(level)));
        }
    }
} panes[3];
ULONGLONG retry=0;
bool stopping=false,busy=false;
int cadence=0;
void redraw(){
    bool any=false;
    for(auto& p:panes)if(exchange(p.changed,false)){
        any=true;
        if(p.hwnd==bar)drawBar();
        else if(p.hwnd==dock&&shelfWidth>0)shelf.draw(shelfWidth,78,shelfBackground,dockFactor());
        else if(p.hwnd==pop&&panel!=NONE)drawPanel();
    }
    if(any)syncGlass();
}
void clear(){
    feeds.clear();
    for(auto& p:panes)p.hide();
    active=false;
}
void close(){
    stopping=true;if(bar)KillTimer(bar,178);
    clear();engine={};
}
void interval(int ms){
    if(ms==cadence)return;
    cadence=ms;
    if(ms)SetTimer(bar,178,ms,nullptr);else KillTimer(bar,178);
}
unsigned revision=1;
bool permitted();
void tick(){
    if(test||stopping||closing||busy)return;
    busy=true;
    struct Guard{~Guard(){busy=false;}} guard;
    int level=health::guard.saving?min(quality,1):quality;
    bool commit=false;
    try{
        auto now=GetTickCount64();
        if(!quality||health::safe||fullscreen||plusui::conserve()||now<retry){
            if(!feeds.empty()||active){clear();redraw();check(comp->Commit());}
            interval(quality?500:0);
            if(!quality)status=L"Off";
            return;
        }
        bool hidden=islandActive()&&notch::split()&&notch::depth(0)<=4&&notch::depth(1)<=4&&notch::depth(2)<=4;
        panes[0].locate(bar,strip,personal::Bar,!hidden&&!(minimalBar()&&!style13::expanded)&&opt.opacity);
        panes[1].locate(dock,shelf,personal::Dock,!tucked&&!movingDock&&opt.opacity&&shelfWidth>0);
        panes[2].locate(pop,fly,panel==PREFS?personal::Settings:panel==START_APPS?personal::Launcher:personal::Panels,
            panel!=NONE&&!picker::active&&!adjustingPrefs);
        erase_if(feeds,[](auto& pair){
            for(auto& p:panes)if(p.display==pair.first&&p.hwnd==pair.second->monitor.window)return false;
            return true;
        });
        for(auto& p:panes)if(p.display&&!feeds.contains(p.display)){
            if(!permitted())throw E_ACCESSDENIED;
            if(!engine.ctx)engine.init(gpu.Get());
            auto f=make_unique<Feed>();f->start=now;f->monitor.start(p.hwnd,level,true);
            f->rate=level;
            f->token=f->monitor.pool.FrameArrived([target=bar](auto const&,auto const&){
                if(!framePending.exchange(true)&&!PostMessageW(target,frameMessage,0,0))framePending=false;
            });
            feeds.emplace(p.display,std::move(f));
        }
        for(auto& [display,feed]:feeds){
            if(level!=feed->rate){++revision;feed->monitor.rate(level);feed->rate=level;}
            if(feed->monitor.receive([&](ID3D11Texture2D* frame,live::cap::Direct3D11CaptureFrame const& captured,bool skipped){
                auto screen=feed->monitor.area;
                RECT dirty{};bool known=false;
                if(!skipped)try{
                    if(auto details=captured.try_as<live::cap::IDirect3D11CaptureFrame2>()){
                        auto regions=details.DirtyRegions();
                        if(regions&&regions.Size()&&regions.Size()<=64){
                            for(auto area:regions){
                                RECT region{screen.left+area.X,screen.top+area.Y,screen.left+area.X+area.Width,screen.top+area.Y+area.Height};
                                UnionRect(&dirty,&dirty,&region);
                            }
                            known=!IsRectEmpty(&dirty);
                        }
                    }
                }catch(...){known=false;}
                for(auto& p:panes)if(p.display==display){
                    RECT overlap{};
                    if(known&&p.destination&&p.lastChange==revision&&EqualRect(&p.lastRect,&p.rect)&&
                        !IntersectRect(&overlap,&dirty,&p.rect))continue;
                    p.draw(frame,screen,level);p.lastRect=p.rect;p.lastChange=revision;commit=true;
                }
            }))feed->received=true;
            if(!feed->received&&now-feed->start>3500)throw E_FAIL;
        }
        active=any_of(begin(panes),end(panes),[](auto& p){return p.layer&&p.layer->liveLens;});
        status=active?L"Active · "+modes[level]:feeds.empty()?L"Waiting for surface":L"Starting";
        for(auto& p:panes)commit|=p.changed;
        redraw();if(commit)check(comp->Commit());
        interval(feeds.empty()?250:500);
    }catch(...){
        HRESULT hr=E_FAIL;
        try{throw;}catch(HRESULT e){hr=e;}catch(const winrt::hresult_error& e){hr=e.code();}catch(...){}
        wchar_t text[48];swprintf_s(text,L"Fallback %08X",unsigned(hr));status=text;
        SetPropW(bar,L"Drift.GlassError",HANDLE(UINT_PTR(unsigned(hr))));
        clear();quality=0;granted=false;interval(0);
        try{redraw();comp->Commit();}catch(...){}
    }
}
namespace access=winrt::Windows::Security::Authorization::AppCapabilityAccess;
bool permitted(){
    try{return hasIdentity()&&access::AppCapability::Create(L"graphicsCaptureWithoutBorder").CheckAccess()==access::AppCapabilityAccessStatus::Allowed;}
    catch(...){return false;}
}
void request(int desired){
    unsigned generation=++requestGeneration;
    auto apply=[generation,desired](bool ok){
        if(generation!=requestGeneration||closing||stopping)return;
        granted=ok;quality=ok?desired:0;io(true);schedule();
        if(desired&&!ok)utility::tell(L"Borderless capture unavailable. Using native glass.");
        drawPanel();
    };
    if(!desired||permitted()){apply(desired!=0);return;}
    try{
        if(!hasIdentity()){apply(false);return;}
        auto op=live::cap::GraphicsCaptureAccess::RequestAccessAsync(live::cap::GraphicsCaptureAccessKind::Borderless);
        op.Completed([apply,to=bar](auto const& result,auto){
            bool ok=false;try{ok=result.GetResults()==access::AppCapabilityAccessStatus::Allowed;}catch(...){}
            post(to,[ok,apply]{apply(ok);});
        });
    }catch(...){apply(false);}
}
void schedule(){
    if(test||!bar||stopping)return;
    if(quality&&!granted){granted=permitted();if(!granted)quality=0;}
    ++revision;retry=0;RemovePropW(bar,L"Drift.GlassError");tick();
}
}
