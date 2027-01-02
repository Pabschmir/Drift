#pragma once
namespace captureUI {
bool borderAllowed(){return !test&&liquid::permitted();}
void setBorder(bool on){
    static unsigned serial=0;
    auto apply=[request=++serial,on](bool allowed){
        if(request!=serial||closing)return;
        borderless=allowed;
        if(active()&&!stopping()&&!state.tail){
            state.borderStatus=allowed?L"Requesting…":L"Windows default";
            state.job->enqueue(allowed?"BORDERLESS 1":"BORDERLESS 0");
        }
        prefs(true);redraw();
        if(on&&!allowed)notice(L"Windows border stays on",L"Borderless capture needs Windows permission and a registered app.");
    };
    if(!on){apply(false);return;}
    if(borderAllowed()){apply(true);return;}
    try{
        if(!hasIdentity()){apply(false);return;}
        auto request=live::cap::GraphicsCaptureAccess::RequestAccessAsync(live::cap::GraphicsCaptureAccessKind::Borderless);
        request.Completed([apply,to=bar](auto const& result,auto){
            bool ok=false;
            try{ok=result.GetResults()==liquid::access::AppCapabilityAccessStatus::Allowed;}catch(...){}
            post(to,[apply,ok]{apply(ok);});
        });
    }catch(...){apply(false);}
}
namespace badge {
constexpr int width=136,height=30;
HWND window=nullptr;
Panel surface;
Str key,last;
int position=2,x=500,y=9500;
bool dragging=false;
RECT bounds{};
POINT delta{};
SIZE size{};
const vector<Str> names={L"Top left",L"Top right",L"Bottom left",L"Bottom right",L"Custom · drag"};
const displays::Screen* selected(){
    auto handle=active()?state.display:(flash!=Flash::None?flashMonitor:nullptr);
    for(auto& d:displays::connected)if(handle?handle==d.handle:(screen.empty()?d.primary:screen==d.key))return &d;
    if(active()||flash!=Flash::None)for(auto& d:displays::connected)if(d.primary)return &d;
    return nullptr;
}
void placement(const Str& file,const Str& display,bool write,int& corner,int& u,int& v){
    if(file.empty()||display.empty())return;
    auto section=L"CaptureBadge."+display;
    auto field=[&](PCWSTR name,int& v,int def,int hi){
        if(write)WritePrivateProfileStringW(section.c_str(),name,to_wstring(v).c_str(),file.c_str());
        else v=clamp(int(GetPrivateProfileIntW(section.c_str(),name,def,file.c_str())),0,hi);
    };
    field(L"Corner",corner,2,4);field(L"X",u,500,10000);field(L"Y",v,9500,10000);
}
void store(bool write){
    if(!test)placement(settings,key,write,position,x,y);
}
void load(const displays::Screen& d){
    if(d.key!=key){
        if(dragging&&GetCapture()==window)ReleaseCapture();
        key=d.key;position=2;x=500;y=9500;store(false);
    }
}
POINT anchor(RECT r,SIZE s,int corner,int u,int v){
    int dx=max(0,int(r.right-r.left-s.cx)),dy=max(0,int(r.bottom-r.top-s.cy));
    int margin=max(6,int(s.cy*0.4));
    return {r.left+(corner==4?MulDiv(u,dx,10000):(corner&1?max(0,dx-margin):min(dx,margin))),
            r.top+(corner==4?MulDiv(v,dy,10000):(corner&2?max(0,dy-margin):min(dy,margin)))};
}
void dragTo(RECT area,SIZE box,POINT grab,POINT pointer,int& u,int& v){
    int dx=max(1,int(area.right-area.left-box.cx)),dy=max(1,int(area.bottom-area.top-box.cy));
    u=clamp(MulDiv(pointer.x-grab.x-area.left,10000,dx),0,10000);
    v=clamp(MulDiv(pointer.y-grab.y-area.top,10000,dy),0,10000);
}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM a,LPARAM b){
    if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    if(msg==WM_LBUTTONDOWN){
        dragging=true;delta={GET_X_LPARAM(b),GET_Y_LPARAM(b)};SetCapture(w);return 0;
    }
    if(msg==WM_MOUSEMOVE&&dragging){
        POINT p{};GetCursorPos(&p);position=4;
        dragTo(bounds,size,delta,p,x,y);
        p=anchor(bounds,size,4,x,y);
        SetWindowPos(w,HWND_TOPMOST,p.x,p.y,0,0,SWP_NOSIZE|SWP_NOACTIVATE);return 0;
    }
    if((msg==WM_LBUTTONUP||msg==WM_CAPTURECHANGED)&&dragging){
        dragging=false;store(true);if(GetCapture()==w)ReleaseCapture();return 0;
    }
    if(msg==WM_CLOSE)return 0;
    return DefWindowProcW(w,msg,a,b);
}
void release(){
    if(window){surface={};DestroyWindow(exchange(window,nullptr));last.clear();dragging=false;}
}
Str label(){
    if(stopping())return L"Stopping";
    if(flash==Flash::Error||!state.error.empty())return L"Capture error";
    if(state.saves||state.saveQueued)return state.record?L"Rec + save":L"Saving";
    if(flash==Flash::Saved)return state.record?L"Rec · saved":L"Clip saved";
    if(!active())return {};
    if(state.record||(!state.ready&&!state.ring))return L"Recording";
    if(state.tail)return L"Game ended";
    if(armed())return showReady?L"Replay ready":state.mic?L"Mic active":L"";
    return state.ready?L"Buffering":L"Starting";
}
void render(Paint& p,const Str& title,const Str& mic,bool rec,bool saving){
    appearancePage::Colors c(p);
    bool error=title==L"Capture error";
    bool audio=mic==L"Active"||mic==L"Muted"||mic==L"Starting";
    auto tint=rec||error?appearancePage::readable(themeUI::active()?themeUI::literal(themeUI::Error):0xff635b,c.card,3):
        saving?appearancePage::readable(0xffbd44,c.card,3):c.mark;
    p.box(0,0,width,height,15,c.card,c.hc?1.f:.86f);
    p.box(1,1,width-2,height-2,14,c.ink,.16f,true);
    if(error||title==L"Clip saved")p.glyph(error?0xE7BA:0xE73E,15,15,13,error?tint:c.ink);
    else p.box(11,11,8,8,4,tint);
    p.text(title,26,0,audio?86:104,height,12,c.ink,false,true);
    if(audio)p.glyph(mic==L"Active"?0xE720:0xE74F,119,15,13,c.ink);
}
}
Str badgeLabel(){auto d=badge::selected();if(!d)return L"Disconnected";badge::load(*d);return badge::names[badge::position];}
void placeBadge(int n){
    if(auto d=badge::selected()){
        badge::load(*d);badge::position=n;
        if(n!=4){badge::x=500;badge::y=9500;}
        badge::store(true);badge::release();syncBadge();
    }
}
void syncBadge()try{
    namespace b=badge;
    auto d=b::selected();
    auto title=b::label();
    if(test||closing||(!active()&&flash==Flash::None)||title.empty()||!d){b::release();return;}
    b::load(*d);
    float scale=clamp(d->percent/100.f,.75f,4.f);
    MONITORINFO info{sizeof(info)};
    b::bounds=GetMonitorInfoW(d->handle,&info)?info.rcWork:d->rect;
    b::size={LONG(ceil(b::width*scale)),LONG(ceil(b::height*scale))};
    if(!b::window){
        WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpfnWndProc=b::proc;
        wc.lpszClassName=L"Drift.Capture.Status";wc.hCursor=LoadCursorW(nullptr,IDC_SIZEALL);RegisterClassW(&wc);
        auto flags=WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_NOREDIRECTIONBITMAP;
        b::window=CreateWindowExW(flags,wc.lpszClassName,L"Drift Capture",WS_POPUP,0,0,1,1,nullptr,nullptr,wc.hInstance,nullptr);
        if(!b::window)return;
        SetWindowDisplayAffinity(b::window,0x11); // WDA_EXCLUDEFROMCAPTURE when supported.
        b::surface.attach(b::window);
    }
    bool saving=state.saves||state.saveQueued;
    Str mic=state.micStatus;
    auto id=title+mic+d->key+to_wstring(d->percent)+to_wstring(plusui::isLight(false))+
        to_wstring(themeUI::active()?themeUI::literal(themeUI::Error):0)+to_wstring(displays::generation);
    if(b::last!=id){
        b::surface.draw(b::width,b::height,[&](Paint& p){
            p.light=plusui::isLight(false);b::render(p,title,mic,state.record,saving);
        },scale/dpi,b::size);
        check(comp->Commit());b::last=id;
    }
    if(!b::dragging){
        auto point=b::anchor(b::bounds,b::size,b::position,b::x,b::y);
        SetWindowPos(b::window,HWND_TOPMOST,point.x,point.y,b::size.cx,b::size.cy,SWP_NOACTIVATE|SWP_SHOWWINDOW);
    }
}catch(...){badge::release();}
}
