namespace companion {extern bool opened;extern RECT monitor;extern float popupScale;}
namespace center {
using namespace tiles;
bool editing=false,moved=false,gallery=false;
bool dirty=false;
void saveNow(){
    if(!dirty)return;
    KillTimer(bar,94);dirty=false;if(!test)opt.profile(true);
}
void scheduleSave(){
    if(test)return;
    dirty=true;if(!SetTimer(bar,94,320,nullptr))saveNow();
}
int beforeGallery=0;
ULONGLONG addedAt=0;int addedId=-1;
int scroll=0,held=-1,hovered=-1,target=-1;
POINT start{},pos{};
motion::Value dx[Count],dy[Count],widths[Count];
bool shortScreen(){
    return companion::opened?(companion::monitor.bottom-companion::monitor.top)/companion::popupScale<535:
        (desktopArea.bottom-desktopArea.top)/dpi<445;
}
bool draggingVolume=false;
motion::Value audioLevel;
bool compactHeader(){return shortScreen()||(!companion::opened&&(desktopArea.bottom-desktopArea.top)/dpi<540);}
int header(){return editing?93:compactHeader()?100:177;}
float level=0;BOOL muted=FALSE;bool ready=false;
void readVolume(){
    ready=master&&SUCCEEDED(master->GetMasterVolumeLevelScalar(&level))&&SUCCEEDED(master->GetMute(&muted));
}
void volumeAt(int x){
    if(!master)return;
    float v=clamp((x-59)/208.f,0.f,1.f);
    if(SUCCEEDED(master->SetMasterVolumeLevelScalar(v,nullptr)))level=v;
    BOOL off=FALSE;if(v>0&&SUCCEEDED(master->GetMute(&off))&&off)master->SetMute(FALSE,nullptr);
    motion::request();
}
void soundStrip(Paint& p){
    if(test)readVolume();
    float value=level;BOOL off=muted;bool available=ready;
    p.box(16,51,312,38,12,white,.076f);
    p.glyph(off?0xE74F:0xE767,37,70,16,available&&!off?white:dim);
    float fill=audioLevel.display(value,false,85);
    p.box(59,68,208,4,2,white,.15f);
    if(available){
        if(draggingVolume)fill=value;
        if(fill>.01f)p.box(59,68,208*fill,4,2,off?dim:accent);
        p.box(53+208*fill,64,12,12,6,white);
    }
    p.text(available?to_wstring(lround(value*100))+L"%":L"—",272,51,50,38,12,dim,true);
    if(compactHeader())return;
    for(int i=0;i<2;i++){
        int x=16+i*160;
        p.box(x,97,152,32,10,white,.066f);
        p.glyph(i?0xE720:0xE7F5,x+16,113,13,dim);
        p.text(compact(portName(i),16),x+30,97,100,32,11);
        p.glyph(0xE70D,x+137,113,10,dim);
    }
    const Str labels[]={utility::muted?L"Mic off":L"Mic on",L"Mixer",L"Focus",L"Gaming"};
    for(int i=0;i<4;i++){
        bool on=i==0?utility::muted:i==2?plusui::focusing:i==3&&plusui::game;
        int x=16+i*80;p.box(x,137,72,31,10,on?accent:white,on?.2f:.065f);
        p.text(labels[i],x,137,72,31,12,on?accent:white,true,true);
    }
}
void soundClick(int x,int y){
    if(x<16||x>=328)return;
    if(y>=51&&y<89){
        if(x<53&&master){BOOL off=FALSE;if(SUCCEEDED(master->GetMute(&off)))master->SetMute(!off,nullptr);}
        else if(x>=53&&x<=273&&master){draggingVolume=true;SetCapture(pop);volumeAt(x);}
        else showPanel(MIX);
    }else if(!compactHeader()&&y>=97&&y<129){
        int flow=x>=176;enumeratePorts();auto list=ports[flow];vector<Str> names;
        for(auto& entry:list)names.push_back(entry.name);
        if(names.empty()){utility::tell(L"No connected audio devices.");return;}
        int choice=choose(names,portName(flow));
        if(choice>=0){
            if(!setDefaultPort(flow,list[choice].id))utility::tell(L"Windows couldn’t switch audio devices.");
            if(!flow)bindOutput();
            enumeratePorts();utility::microphone(false);drawBar();
        }
    }else if(!compactHeader()&&y>=137&&y<168){
        switch((x-16)/80){
            case 0:utility::microphone(true);break;
            case 1:showPanel(MIX);return;
            case 2:hidePanel();floating::open(FOCUSVIEW);return;
            case 3:plusui::toggleGame();break;
        }
    }
    drawPanel();
}
Grid grid(){return Grid(opt.center,shortScreen(),!editing,gallery);}
int height(){
    int available=companion::opened?int((companion::monitor.bottom-companion::monitor.top)/companion::popupScale)-92:
        int((desktopArea.bottom-desktopArea.top)/dpi)-24;
    int limit=max(260,available);
    int used=header()+grid().total+16;
    if(opt.center.order.empty())used=max(used,160);
    return min(limit,editing?680:used);
}
int frozen(const Grid& g){
    if(editing||g.total<=height()-header()-16)return 0;
    // Leave space for at least one complete scrolling row even on short displays.
    int limit=height()-header()-104,cut=0;
    for(auto b:g.cells)if(b.y<=limit&&b.y<=g.fixed)cut=max(cut,b.y);
    return cut;
}
int localY(int y){
    auto g=grid();int row=y-header();
    return row+(row>=frozen(g)?scroll:0);
}
int extent(){return max(0,grid().total+header()+16-height());}
int hit(int x,int y){
    return y<header()||y>=height()-12?-1:grid().hit(x,localY(y));
}
void hover(int id){
    if(hovered==id)return;
    hovered=id;KillTimer(pop,62);hideTip();
    if(!gallery&&id>=Picker&&held<0)SetTimer(pop,62,365,nullptr);
}
void tipText(){
    KillTimer(pop,62);
    if(panel!=CENTER||hovered<Picker||held>=0)return;
    POINT pt{};GetCursorPos(&pt);
    MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&mi);
    int w=202,x=clamp(int(pt.x)-px(w)/2,int(mi.rcWork.left)+3,int(mi.rcWork.right)-px(w)-3);
    int y=pt.y+px(19);if(y+px(32)>mi.rcWork.bottom)y=pt.y-px(40);
    tooltip.draw(w,32,[&](Paint& p){
        p.glass(1,1,w-2,30,9,.93f);
        p.text(utility::hint(hovered),5,0,w-10,32,12,white,true);
    });
    check(comp->Commit());SetWindowPos(tip,HWND_TOPMOST,x,y,px(w),px(32),SWP_NOACTIVATE|SWP_SHOWWINDOW);
}
void reset(){
    draggingVolume=false;audioLevel={};
    hover(-1);KillTimer(pop,96);addedId=-1;KillTimer(pop,63);held=target=-1;editing=moved=gallery=false;scroll=0;
    for(int i=0;i<Count;i++)dx[i]=dy[i]=widths[i]={};
}
void brightnessPaint(Paint& p,int y,int h){
    int cy=y+h/2,value=lightDraft>=0?lightDraft:light;
    p.box(16,y,312,h,12,white,.066f);
    p.glyph(0xE706,38,cy,17,dim);
    p.box(60,cy-9,211,18,9,white,value<0?.09f:.19f);
    if(value>=0){
        float end=60+211*motion::brightnessValue.display(value,false,lightDraft>=0?55:160)/100.f;
        if(value)p.box(60,cy-9,max(10.f,end-60),18,9,accent);

    }
    p.text(value>=0?to_wstring(value)+L"%":lightBusy?L"…":L"N/A",277,y,46,h,12,dim,true);
}
void modes(Paint& p,int power){
    p.text(L"Power",19,power-29,68,30,13,white,false,true);
    Str status=!powerStatus.empty()?powerStatus:!controlHint.empty()?controlHint:
        battery.mode<0?L"Mode unavailable":battery.plugged?L"Plugged in":L"On battery";
    p.text(compact(status,35),86,power-29,239,30,12,dim,false,false,false,true);
    p.box(16,power,312,36,10,white,.055f);
    const wchar_t* labels[]={L"Power saving",L"Balanced",L"Performance"};
    for(int i=0;i<3;i++){
        int x=19+102*i;bool selected=battery.mode==i;
        if(!i&&battery.mode>=0)p.box(motion::powerMode.display(19+102*battery.mode),power+3,102,30,8,accent,.18f);
        p.text(labels[i],x,power+3,102,30,12,selected?white:dim,true,selected);
    }

}
Str metric(int id,int width){
    switch(id){
        case Cpu:return percentText(stats.cpu);
        case Ram:return percentText(stats.ram);
        case Memory:return stats.memory;
        case Disk:return percentText(stats.storage);
        case Traffic:return width>152?stats.network:stats.speed;
        case Gpu:return percentText(stats.gpuLoad);
        default:return {};
    }
}
void tile(Paint& p,Box b){
    auto [id,x,y,w,h]=b;int cy=y+h/2;
    if(id==Brightness){brightnessPaint(p,y,h);return;}
    if(id==Mode){modes(p,y+29);return;}
    float glow=.075f*motion::hover(id,x,y,w,h);
    if(id==Net||id==Blue){
        bool bt=id==Blue,wlan=wifi!=0&&!networks.current.empty(),linked=bluetooth!=0&&!connectedBluetooth.empty();
        bool offline=linkState==LinkState::Local||linkState==LinkState::Offline;
        bool on=bt?linked||bluetooth==1:!offline&&(wired||wlan||wifi==1);
        Str title=bt?L"Bluetooth":wired?L"Ethernet":offline&&!wlan?L"Network":L"Wi-Fi";
        Str detail=bt?(linked?connectedBluetooth:radioLabel(bluetooth)):
            offline?(linkState==LinkState::Local?L"No internet":L"Offline"):
            wired?(linkState==LinkState::Checking?L"Checking…":L"Connected"):wlan?networks.current:radioLabel(wifi);
        p.box(x,y,w,h,12,white,.07f+glow);
        p.box(x+10,cy-15,30,30,15,on?accent:white,on?.97f:.10f);
        p.glyph(bt?0xE702:offline?0xE774:wired?0xE839:0xE701,x+25,cy,14,on?night:dim);
        if(!bt&&offline)p.box(x+30,cy+5,9,9,4.5,0xFF785E);
        p.text(title,x+49,cy-21,w-54,22,13,white,false,true);
        p.text(compact(detail,w==152?15:40),x+49,cy,w-54,21,11.5f,dim);return;
    }
    if(id==Night||id==Quiet){
        int i=id==Quiet;bool on=switches::state[i]==1;
        p.box(x,y,w,h,12,white,.07f+glow);
        p.box(x+8,cy-13,26,26,13,on?accent:white,on?.98f:.10f);
        p.glyph(i?(on?0xE7ED:0xEA8F):(on?0xE708:0xE706),x+21,cy,14,on?night:dim);
        p.text(names[id],x+40,cy-19,w-42,21,13,white,false,true);
        p.text(switches::label(i),x+40,cy,w-43,18,11,on?white:dim);return;
    }
    bool small=w<100;
    int cx=x+(small?w/2:25),iy=cy;
    bool lit=utility::lit(id);
    auto color=id==Eject&&!ejectItem.eject?0x939397:lit?accent:white;
    p.box(x,y,w,h,12,white,.07f+glow);
    if(id>=Cpu&&id<=Gpu){
        auto value=metric(id,w);
        utility::meter(p,id,small?cx:x+31,small?cy-10:cy,h<60?14:19,false);
        if(small)p.text(value,x+1,cy+(h<60?4:10),w-2,21,value.size()>10?9:value.size()>8?10:11,white,true,true);
        else{
            p.text(names[id],x+61,cy-21,w-65,21,12,dim,false,true);
            p.text(value,x+61,cy,w-65,22,13,white,false,true);
        }
        return;
    }
    if(small&&h>=48){
        iy=cy-8;if(lit)color=night;
        p.box(cx-14,iy-14,28,28,14,lit?accent:white,lit?.95f:.09f);
        const wchar_t* label=id==Shot?L"Capture":id==Reticle?L"Aim":id==Notes?L"Notes":id==Picker?L"Color":id==Record?L"Record":id==Clip?L"Clipboard":id==Eject?L"Eject":id==Topmost?L"Pin":id==Translate?L"Translate":names[id];
        p.text(compact(label,11),x+1,cy+9,w-2,16,10,dim,true);
    }
    if(id==Eject){
        for(int k=0;k<7;k++)p.box(cx-k-1,iy-6+k,2*k+2,1.2f,.5f,color);
        p.box(cx-7,iy+4,14,2,1,color);
    }else if(id==Record){
        if(recorder::active)recorder::indicator(p,cx,iy);
        else{p.box(cx-9,iy-9,18,18,9,white,.9f,true);p.box(cx-6,iy-6,12,12,6,0xFF5865);}
    }else if(id==Picker)p.glyph(0xEF3C,cx,iy,16,color);
    else if(id==Reticle)p.aimMark(cx,iy,18,color);
    else p.glyph(utility::glyph(id),cx,iy,16,color);
    if(!small)p.text(names[id],x+44,cy-12,w-46,24,13,color,false,true);
}
void toggleGallery(){
    hover(-1);
    if(!gallery){beforeGallery=scroll;gallery=true;scroll=0;}
    else{gallery=false;scroll=min(beforeGallery,extent());}
    for(int i=0;i<Count;i++)dx[i]=dy[i]=widths[i]={};
    drawPanel();
}
void galleryTile(Paint& p,Box b){
    int id=b.id,x=b.x,y=b.y,cx=x+49,cy=y+30;
    float glow=motion::hover(id,x,y,b.w,b.h);
    p.box(x,y,b.w,b.h,14,white,.088f+.086f*glow);
    p.box(x+.5f,y+.5f,b.w-1,b.h-1,14,white,.08f,true);
    p.glyph(0xE710,x+b.w-13,y+13,10,utility::mint);
    if(id>=Cpu&&id<=Gpu)utility::meter(p,id,cx,cy,16,false);
    else{
        constexpr wchar_t icons[]={0xE701,0xE702,0xE708,0xE7ED,0xE706,0xE945,0xEF3C,0xF847,0xE7C8};
        if(id==Eject){
            for(int k=0;k<7;k++)p.box(cx-k-1,cy-6+k,2*k+2,1.2f,.5f,white);
            p.box(cx-7,cy+4,14,2,1,white);
        }else if(id==Reticle)p.aimMark(cx,cy,21);
        else p.glyph(id<Cpu?icons[id]:utility::glyph(id),cx,cy,20,white);
    }
    Str name=id==Net?L"Network":id==Mode?L"Power":id==Record?L"Record":names[id];
    p.text(name,x+2,y+46,b.w-4,21,name.size()>12?10:11,white,true,true);
}
bool outside(){return pos.x<0||pos.x>=344||pos.y<0||pos.y>=height();}
void paint(Paint& p){
    if(gallery){
        p.glyph(0xE72B,30,27,16,white);
        p.text(L"Add widgets",52,8,166,38,18,white,false,true);
        p.box(219,12,69,30,15,white,.15f);p.text(L"Done",219,12,69,30,13,white,true,true);
        p.glyph(0xE711,315,27,13,dim);
        bool recent=addedId>=0&&GetTickCount64()-addedAt<1250;
        p.text(recent?Str(names[addedId])+L" added":L"Select a widget to add it to Control Center",19,48,310,28,13,recent?utility::mint:dim);
        auto list=grid();
        if(list.cells.empty()){
            p.glyph(0xE73E,172,179,28,utility::mint);
            p.text(L"All widgets added",16,204,312,32,16,white,true,true);
        }
        scroll=clamp(scroll,0,extent());
        p.dc->PushAxisAlignedClip(D2D1::RectF(8,header(),336,height()-12),D2D1_ANTIALIAS_MODE_ALIASED);
        for(auto b:list.cells){
            b.x=lround(dx[b.id].display(b.x));b.y=lround(dy[b.id].display(b.y))+header()-scroll;
            if(b.y+b.h>header()&&b.y<height()-12)galleryTile(p,b);
        }
        p.dc->PopAxisAlignedClip();
        if(int n=extent()){
            int a=height()-header()-12,t=max(20,a*a/(a+n));
            p.box(335,header()+scroll*(a-t)/n,3,t,1.5,white,.32f);
        }
        return;
    }
    p.text(editing?L"Edit controls":L"Control Center",19,8,200,38,18,white,false,true);
    if(editing){
        p.box(219,12,69,30,15,white,.15f);p.text(L"Done",219,12,69,30,13,white,true,true);
        p.box(16,49,86,32,10,white,.1f);p.text(opt.center.order.size()==Count?L"All added":L"+ Add",16,49,86,32,13,opt.center.order.size()==Count?dim:white,true,true);
        p.text(moved?L"Drag outside to remove":L"Drag to move · Click to edit",108,49,162,32,11,dim,true);
        p.text(L"Reset",275,49,53,32,12,dim,true);
    }else{p.glyph(0xE70F,230,27,15,dim);p.glyph(0xE713,273,27,16,dim);}
    p.glyph(0xE711,315,27,13,dim);
    if(!editing)soundStrip(p);
    auto cfg=opt.center;
    if(moved&&!outside()&&target>=0)cfg.move(held,target);
    if(cfg.order.empty())p.text(editing?L"Choose Add to browse widgets":L"Click the pencil to add widgets",16,header()+10,312,48,14,dim,true);
    Grid g(cfg,shortScreen(),!editing);int end=height()-12;
    scroll=clamp(scroll,0,extent());
    int cut=frozen(g);
    for(int pass=0;pass<2;pass++){
        if(!pass&&!cut)continue;
        p.dc->PushAxisAlignedClip(D2D1::RectF(8,header()+(pass?cut:0),336,pass?end:header()+cut),D2D1_ANTIALIAS_MODE_ALIASED);
        for(auto b:g.cells){
            int i=b.id;if((b.y>=cut)!=bool(pass))continue;
            if(editing){b.x=lround(dx[i].display(b.x));b.y=lround(dy[i].display(b.y));b.w=lround(widths[i].display(b.w));}
            b.y+=header()-(pass?scroll:0);
            if(b.y+b.h<header()||b.y>end)continue;
            if(moved&&i==held){
                p.box(b.x,b.y,b.w,b.h,12,accent,.15f);p.box(b.x+1,b.y+1,b.w-2,b.h-2,12,accent,.8f,true);
            }else{
                tile(p,b);
                if(editing){
                    p.box(b.x+1,b.y+1,b.w-2,b.h-2,12,white,.24f,true);
                    if(cfg.pinned[i])p.glyph(0xE718,b.x+11,b.y+10,10,utility::mint);
                    p.box(b.x+b.w-20,b.y+1,19,19,9.5f,night,.94f);
                    p.glyph(0xE711,b.x+b.w-10,b.y+10,9,white);
                }
            }
        }
        p.dc->PopAxisAlignedClip();
    }
    if(int limit=extent()){
        int available=end-header()-cut,thumb=max(20,available*available/(available+limit));
        p.box(335,header()+cut+scroll*(available-thumb)/limit,3,thumb,1.5,white,.32f);
    }
    if(moved&&held>=0){
        int x=clamp(int(pos.x)-70,10,194),y=clamp(int(pos.y)-20,39,end-40);
        p.box(x,y,140,40,12,0x48484C,.98f);p.box(x,y,140,40,12,white,.36f,true);
        p.text(outside()?L"Release to remove":names[held],x,y,140,40,13,outside()?0xFFB5AA:white,true,true);
    }
}
void removeTile(int id){
    auto& order=opt.center.order;
    int at=int(find(order.begin(),order.end(),id)-order.begin());
    if(at>=int(order.size()))return;
    plusui::push([id,at]{
        auto& list=opt.center.order;
        if(!opt.center.has(id)){
            list.insert(list.begin()+min(at,int(list.size())),id);
            opt.center.sortPins();scheduleSave();
        }
    });
    erase(order,id);
}
void change(int id){
    vector<Str> options;vector<int> sizes;Str current;
    auto offer=[&](int width,Str label){
        options.push_back(label);sizes.push_back(width);
        if(width==opt.center.span[id])current=label;
    };
    if(id>=Picker)offer(1,L"Small · ¼ row");
    if(id!=Brightness&&id!=Mode){offer(2,L"Medium · ½ row");offer(4,L"Large · Full row");}
    if(id!=Brightness)offer(-1,opt.center.pinned[id]?L"Unpin from top":L"Pin to top");
    if(opt.center.order.size()>1)offer(0,L"Remove");
    if(options.empty())return;
    int pick=choose(options,current);if(pick<0)return;
    if(sizes[pick]==-1){opt.center.pinned[id]=!opt.center.pinned[id];opt.center.sortPins();scroll=0;}
    else if(sizes[pick])opt.center.resize(id,sizes[pick]);else removeTile(id);
    scheduleSave();
}
void move(int x,int y){
    pos={x,y};
    if(!moved&&abs(x-start.x)+abs(y-start.y)<6)return;
    moved=true;
    auto g=grid();int nearest=INT_MAX,index=0;
    // Target the original slots so the moving neighbors cannot flip the drop position.
    for(auto b:g.cells){
        int distance=abs(x-clamp(x,b.x,b.x+b.w))+abs(y-header()+scroll-clamp(y-header()+scroll,b.y,b.y+b.h));
        if(distance<nearest){nearest=distance;target=index;}
        ++index;
    }
    motion::request();
}
void tick(){
    if(!moved||outside())return;
    int next=clamp(scroll+(pos.y<header()+16?-14:pos.y>height()-30?14:0),0,extent());
    if(scroll!=next){scroll=next;move(pos.x,pos.y);}
}
void finish(bool cancel){
    int id=held;held=-1;KillTimer(pop,63);
    if(GetCapture()==pop)ReleaseCapture();
    if(!cancel){
        if(moved&&outside()){removeTile(id);scheduleSave();}
        else if(moved&&target>=0&&target<int(opt.center.order.size())){
            if(id!=Brightness)opt.center.pinned[id]=opt.center.pinned[opt.center.order[target]];
            opt.center.move(id,target);opt.center.sortPins();scheduleSave();
        }
        else change(id);
    }
    moved=false;drawPanel();
}
void editClick(int x,int y,int id){
    if(gallery){
        if(y<48&&(x<52||x>=210)){toggleGallery();return;}
        if(id>=0&&!opt.center.has(id)){
            opt.center.order.push_back(id);opt.center.sortPins();scheduleSave();
            addedId=id;addedAt=GetTickCount64();if(!test)SetTimer(pop,96,1260,nullptr);
            beforeGallery=opt.center.pinned[id]?0:INT_MAX;
            hover(-1);drawPanel();
        }
        return;
    }
    if(y<48){
        if(x>=210){reset();drawPanel();}
    }else if(y<85){
        if(x<106)toggleGallery();
        else if(x>=270){opt.center=Config{};scroll=0;scheduleSave();drawPanel();}
    }else if(id>=0){
        auto current=grid();
        for(auto b:current.cells)if(b.id==id&&x>=b.x+b.w-22&&y-header()+scroll<b.y+22){
            hover(-1);removeTile(id);scheduleSave();drawPanel();return;
        }
        hover(-1);held=id;start={x,y};SetCapture(pop);SetTimer(pop,63,38,nullptr);
    }
}
}
int centerHeight(){return center::height();}
void centerUI(Paint& p){center::paint(p);}
void lightAt(int x){lightDraft=clamp(int(lround((x-60)*100.f/211)),0,100);drawPanel();}
void centerClick(int x,int y){
    using namespace tiles;
    int id=center::hit(x,y);center::hover(-1);
    if(center::editing){center::editClick(x,y,id);return;}
    if(y<48){
        if(x>=251&&x<291)openPrefs(0);
        else if(x>=206&&x<251){center::editing=true;center::scroll=0;drawPanel();}
        return;
    }
    if(y<center::header()){center::soundClick(x,y);return;}
    switch(id){
        case Picker:picker::start();break;
        case Record:navigatePanel(RECORDING);break;
        case Eject:
            if(ejectItem.eject){auto item=ejectItem;hidePanel();activateTray(item);}
            else{controlHint=L"No removable devices found";powerStatus.clear();scanTray();drawPanel();}
            break;
        case Mode:{
            int row=center::localY(y)-center::grid().top(Mode);
            if(x>=19&&x<325&&row>=29&&row<65){powerInfo((x-19)/102);drawPanel();drawBar();}
            break;
        }
        case Brightness:
            if(light>=0&&!lightBusy&&x>=52&&x<280){SetCapture(pop);lightAt(x);}
            else if(light<0&&!lightBusy){hidePanel();run(L"ms-settings:display");}
            break;
        case Net:if(wired){hidePanel();run(L"ms-settings:network-ethernet");}else navigatePanel(WIFI_LIST);break;
        case Blue:navigatePanel(BT_LIST);break;
        case Night:case Quiet:systemSwitch(id==Quiet);break;
        default:if(id>=Cpu)utility::perform(id);
    }
}
