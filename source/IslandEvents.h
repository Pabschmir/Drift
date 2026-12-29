#pragma once
namespace islandEvents {
HWND window=nullptr;
Panel surface;
bool enabled=true,dropping=false;
int previousVolume=-1;
void hide(){
    KillTimer(bar,121);dropping=false;
    if(window)ShowWindow(window,SW_HIDE);
}
void stop(){hide();surface={};if(window)DestroyWindow(exchange(window,nullptr));}
void show(wchar_t glyph,Str title,Str detail,int percent=-1,bool drop=false){
    if(test||closing||!IsWindowVisible(bar)||fullscreen||(!drop&&plusui::conserve())||(!drop&&(!enabled||plusui::quiet()||panel!=NONE||dropping)))return;
    if(!window){
        window=CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP|WS_EX_NOACTIVATE|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT,
            L"STATIC",L"Drift activity",WS_POPUP|WS_DISABLED,0,0,1,1,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(!window)return;
        surface.attach(window);
    }
    dropping=drop;
    RECT r{};GetWindowRect(bar,&r);
    int w=px(342),h=px(66);
    bool bottomBar=opt.barEdge==ABE_BOTTOM;
    int x=(r.left+r.right-w)/2,y=bottomBar?r.top-h:r.bottom;
    if(minimalBar()&&!style13::expanded)y=r.top+bx(5);
    if(barSide()){x=opt.barEdge==ABE_LEFT?r.right:r.left-w;y=(r.top+r.bottom-h)/2;}
    surface.draw(342,66,[&](Paint& p){
        p.area=personal::Bar;p.light=plusui::isLight(false);
        p.glass(1,1,340,64,18,.96f);
        p.box(12,12,42,42,13,accent,.14f);p.glyph(glyph,33,33,20,accent);
        p.text(compact(title,34),66,7,262,24,14,white,false,true);
        p.text(compact(detail,42),66,28,262,22,12,dim);
        if(percent>=0){
            p.box(66,53,258,3,2,white,.16f);
            if(percent)p.box(66,53,258*clamp(percent,0,100)/100.f,3,2,accent);
        }
    });
    if(!IsWindowVisible(window)&&motion::enabled){
        Ptr<IDCompositionScaleTransform> zoom;check(comp->CreateScaleTransform(&zoom));
        zoom->SetCenterX(w*.5f);zoom->SetCenterY(bottomBar?float(h):0.f);
        zoom->SetScaleX(settle(personal::morph?.39f:.87f).Get());zoom->SetScaleY(settle(personal::morph?.12f:.45f).Get());
        surface.visual->SetTransform(zoom.Get());
    }
    check(comp->Commit());SetWindowPos(window,HWND_TOPMOST,x,y,w,h,SWP_NOACTIVATE|SWP_SHOWWINDOW);
    SetTimer(bar,121,drop?15000:2300,nullptr);
}
void audio(){
    if(!enabled||!master||plusui::conserve())return;
    Channel c;c.read();int v=c.muted?-2:int(lround(c.volume*100));
    if(exchange(previousVolume,v)!=v)show(c.muted?0xE74F:0xE767,L"Volume",c.muted?L"Muted":to_wstring(v)+L"%",max(0,v));
}
struct TrackChange {
    Str song,artist;
    bool notify(const Str& title,const Str& who,bool playing,bool enabled){
        if(!playing||title.empty()||(song==title&&artist==who))return false;
        bool changed=!song.empty()&&song!=title;
        song=title;artist=who;
        return enabled&&changed;
    }
};
void tick(){
    if(!enabled||fullscreen||plusui::conserve()){
        if(window&&IsWindowVisible(window)&&!dropping)hide();return;
    }
    static TrackChange now;
    if(now.notify(track.title,track.artist,track.playing,personal::songPopups))
        show(0xE8D6,track.title,track.artist.empty()?track.source:track.artist);
    static ULONGLONG timer=0;
    if(plusui::due!=timer){
        timer=plusui::due;
        if(timer&&!plusui::shutdownDue)show(0xE916,L"Timer started",to_wstring(plusui::timerLength/1000)+L" seconds",100);
    }
    static bool downloading=false;
    bool active=false;
    for(auto until:downloads::until)active|=GetTickCount64()<until;
    if(active&&!downloading)show(0xE896,L"Downloading",L"Open >transfers for live progress");
    downloading=active;
    static int prior=-1;
    int percent=-1;
    for(auto& s:sprites)percent=max(percent,s.progress);
    if(percent>=0&&(prior<0||percent/25!=prior/25))show(0xE896,L"Transfer progress",to_wstring(percent)+L"% complete",percent);
    prior=percent;
}
}
