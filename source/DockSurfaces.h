#pragma once
namespace outputs {
// Existing dock functions consume a current UI-thread context. Bind the
// appropriate context for one dispatch, including nested Win32 callbacks.
// Never swap the shell, bar, shared caches, process inventory or settings path.
struct Surface {
    Str key;
    Profile* profile{};
    HWND host{},trigger{},window{},stripWindow{},left{},right{},foreground{},raise{};
    HMONITOR monitor{};
    Panel canvas;
    vector<Item> entries;
    vector<Sprite> tiles;
    int span=0,hot=-1,drop=-1,folder=0,alignment=1,edgeSide=ABE_BOTTOM;
    bool hidden=false,covered=false,automatic=true,external=true;
    bool custom=false,privateLayout=false,restore=false,registered=false;
    float scale=1,fit=1,ratio=1;
    RECT work{},screen{};
    Frost frost;
    glass::Rounded clip;
    ShelfPress press;
    bool dragging=false;
    Look look;
    themeUI::Style style;
    themeUI::Gradient brush;
    void exchange(){
        swap(window,dock);swap(stripWindow,edge);swap(left,sideA);swap(right,sideB);
        swap(canvas,shelf);swap(tiles,sprites);swap(entries,items);
        swap(span,shelfWidth);swap(hot,hover);swap(drop,hoverDrop);swap(folder,activeFolder);
        swap(foreground,active);swap(raise,raiseTarget);swap(press,dockPress);swap(dragging,movingDock);
        swap(hidden,tucked);swap(covered,dockFullscreen);swap(automatic,autoDock);
        swap(edgeSide,opt.dockEdge);swap(alignment,alignDock);
        swap(external,dockScreen::secondary);swap(work,dockScreen::other);swap(screen,dockScreen::physical);
        swap(ratio,dockDpiRatio);swap(scale,dpi);swap(fit,dockFit);swap(frost,dockFrost);swap(clip,glass::rounded);
        if(custom){look.exchange();swap(style,themeUI::current.layers[personal::Dock]);}
        if(privateLayout)profile->layout.exchange();
    }
    void configure(const displays::Screen& d,RECT area){
        monitor=d.handle;screen=d.rect;work=area;scale=d.percent*.01f;
        automatic=profile->automatic;alignment=profile->alignment;edgeSide=profile->edge;
        custom=!profile->match;look=profile->look;
        style={};brush.clear();
        privateLayout=profile->mode==Independent;
    }
    void create(){
        auto make=[&](DWORD flags){
            auto h=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TOPMOST|flags,cls,L"Drift dock",
                WS_POPUP,screen.left,screen.top,1,1,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
            if(!h)throw HRESULT_FROM_WIN32(GetLastError());
            return h;
        };
        window=host=make(WS_EX_NOREDIRECTIONBITMAP);
        stripWindow=trigger=make(WS_EX_LAYERED);
        SetLayeredWindowAttributes(trigger,0,1,LWA_ALPHA);
        canvas.attach(host);
    }
    ~Surface(){
        clip.reset();frost.destroy();
        if(registered){RevokeDragDrop(host);RevokeDragDrop(trigger);}
        if(trigger)DestroyWindow(trigger);
        if(host)DestroyWindow(host);
    }
};
map<Str,unique_ptr<Surface>> surfaces;
void tintDock(Paint& p){
    if(!bound||!bound->custom||treatment::opaqueOnly)return;
    const auto& look=current->look;
    constexpr UINT end[]={0,0x549bea,0xec8258,0x3db694};
    themeUI::Style l;
    l.mode=2;l.n=2;l.intensity=look.opacity*45/100;
    l.stops[0]={0,D2D1::ColorF(UINT(look.tint))};
    l.stops[1]={1,D2D1::ColorF(look.gradient?end[look.gradient]:UINT(look.tint))};
    float radius=appearance::curve(14);
    bound->brush.draw(p.dc,l,D2D1::RoundedRect({1,28,float(shelfWidth-1),77},radius,radius),false);
}
bool hasExtras(){return !surfaces.empty();}
HMONITOR monitor(){return bound?bound->monitor:mainMonitor;}
void collectArt(vector<IconKey>& missing,vector<Str>& links,bool files){
    if(bound)return;
    auto add=[&](const IconKey& key){
        if(key.first.empty()||key.first.starts_with(L"drift:"))return;
        if(find(missing.begin(),missing.end(),key)==missing.end())missing.push_back(key);
    };
    for(auto& [key,s]:surfaces){
        for(auto& item:s->entries)if(item.kind==APP)add(appIconKey(item));
        if(!s->privateLayout)continue;
        for(auto& group:s->profile->layout.groups)for(auto& path:group.apps)add({path,nullptr});
        for(auto& pin:s->profile->layout.shortcuts)if(dockKey(pin).ends_with(L".lnk")&&(files||!shortcutKeys.contains(pin)))links.push_back(pin);
    }
}
void eachVisible(void (*paint)()){
    if(bound||test||closing)return;
    for(auto& [key,s]:surfaces)if(!s->hidden&&!s->covered&&IsWindowVisible(s->host)){
        Scope scope(s.get());paint();
    }
}
void redrawArt(const vector<IconKey>& changed){
    for(auto& [key,s]:surfaces){
        Scope scope(s.get());
        if(!dockFullscreen)repaintIcons(changed);
    }
}
bool dirtyLayout=false;
void changed(){
    if(!test&&!closing&&hasExtras()&&!dirtyLayout)dirtyLayout=PostMessageW(bar,WM_APP+287,0,0);
}
void persistActive(){
    if(!bound||local())return;
    Profile* profile=current;
    bool independent=separate();
    Scope primary(static_cast<Surface*>(nullptr));
    if(independent)save(*profile);else saveLayout();
    changed();
}
void bind(Surface* next){
    if(bound==next)return;
    if(bound)bound->exchange();
    bound=next;current=next?next->profile:nullptr;
    if(bound)bound->exchange();
}
Surface* owner(HWND w){
    if(!w)return nullptr;
    if(w==pop)w=panelOwner;
    if(w==preview||w==tip)w=previewOwner;
    if(!w)return nullptr;
    for(auto& [key,s]:surfaces)if(s&&(w==s->host||w==s->trigger))return s.get();
    return nullptr;
}
void registerSurfaces(){
    if(!shellDropReady)return;
    for(auto& [key,s]:surfaces)if(!s->registered){
        for(HWND w:{s->host,s->trigger}){
            auto target=new DockTarget(w);
            if(FAILED(RegisterDragDrop(w,target)))shellStage("dock.drop.failed");
            target->Release();
        }
        s->registered=true;
    }
}
void detach(Surface& s){
    Scope scope(&s);
    if(panelOwner==dock){hidePanel();panelOwner=nullptr;}
    if(previewOwner==dock){hidePreview();previewOwner=nullptr;}
    if(GetCapture()==dock)ReleaseCapture();
    ShowWindow(edge,SW_HIDE);ShowWindow(dock,SW_HIDE);
}
void closeAll(){
    if(bound)return;
    while(!surfaces.empty()){
        auto i=surfaces.begin();detach(*i->second);auto old=std::move(i->second);surfaces.erase(i);
    }
}
bool covered(const Surface& s){
    return navigation::hidden(s.monitor,s.profile->hide,s.profile->reveal);
}
void refreshAll(bool force){
    if(test||bound||closing)return;
    bool changedArt=force;
    for(auto& [key,s]:surfaces)try{
        Scope scope(s.get());
        bool next=covered(*s);
        bool change=next!=dockFullscreen;
        dockFullscreen=next;
        if(!next){
            auto prior=revision;
            rebuild(force||change);
            if(prior!=revision)changedArt=true;
        }
        if(change){if(next&&previewOwner==dock)hidePreview();resetEdge();}
    }catch(...){shellStage("dock.refresh.failed");}
    if(changedArt)refreshIcons();
}
void start(bool opening){
    Scope primary(static_cast<Surface*>(nullptr));
    for(auto& [key,s]:surfaces){
        Scope scope(s.get());
        if(!s->profile->reveal)continue;
        if(opening){
            if(s->monitor!=navigation::startMonitor)continue;
            s->restore=tucked;
            if(dockFullscreen){dockFullscreen=false;rebuild();resetEdge();}
            if(tucked)reveal();
            navigation::raise(dock);
        }else{
            if(covered(*s)!=dockFullscreen){dockFullscreen=covered(*s);resetEdge();}
            if(s->restore&&autoDock){tucked=true;ShowWindow(dock,SW_HIDE);syncGlass();}
            s->restore=false;
        }
    }
}
void reconcile(){
    if(test||bound||closing)return;
    mainMonitor=dockMonitor();
    alignDock=mainProfile.alignment;
    set<Str> desired;
    for(auto& d:displays::connected){
        if(d.handle==mainMonitor||d.key.empty()||health::safe)continue;
        MONITORINFO m{sizeof m};
        if(!GetMonitorInfoW(d.handle,&m)||IsRectEmpty(&m.rcWork)||!EqualRect(&m.rcMonitor,&d.rect))continue;
        auto& p=profiles[d.key];
        if(p.enabled)desired.insert(d.key);
    }
    for(auto i=surfaces.begin();i!=surfaces.end();){
        if(desired.contains(i->first)){++i;continue;}
        detach(*i->second);auto old=std::move(i->second);i=surfaces.erase(i);
    }
    for(auto& d:displays::connected){
        if(!desired.contains(d.key))continue;
        MONITORINFO info{sizeof info};
        if(!GetMonitorInfoW(d.handle,&info)||IsRectEmpty(&info.rcWork))continue;
        try{
            if(!surfaces.contains(d.key)){
                auto s=make_unique<Surface>();s->key=d.key;s->profile=&profiles.at(d.key);
                s->configure(d,info.rcWork);s->create();surfaces.emplace(d.key,std::move(s));
            }
            auto& s=*surfaces.at(d.key);
            auto area=info.rcWork;
            // Reservations may already be reflected in rcWork. Intersect once.
            RECT overlap{};
            if(d.primary&&IntersectRect(&overlap,&area,&desktopArea))area=overlap;
            if(d.handle==companion::display&&!IsRectEmpty(&companion::bounds)){
                auto r=companion::bounds;
                switch(companion::edge){
                case ABE_TOP:area.top=max(area.top,r.bottom);break;
                case ABE_BOTTOM:area.bottom=min(area.bottom,r.top);break;
                case ABE_LEFT:area.left=max(area.left,r.right);break;
                case ABE_RIGHT:area.right=min(area.right,r.left);break;
                }
            }
            if(IsRectEmpty(&area))throw E_FAIL;
            if(s.privateLayout!=(s.profile->mode==Independent)||s.monitor!=d.handle||s.dragging){
                detach(s);s.press={};s.dragging=false;s.folder=0;
            }
            s.configure(d,area);
            Scope scope(&s);
            dockFullscreen=covered(s);
            rebuild(true);resetEdge();
        }catch(...){
            shellStage("dock.create.failed");
            if(auto i=surfaces.find(d.key);i!=surfaces.end()){
                detach(*i->second);auto old=std::move(i->second);surfaces.erase(i);
            }
        }
    }
    registerSurfaces();
    if(hasExtras())refreshIcons();
}
}
