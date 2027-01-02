vector<ui::Layout::Box> widgetBoxes;
vector<Alert> badgeApps;
namespace companion {
int width=0,center=0,total=0,capacity=0,first=0,anchor=0;
bool dragging=false;
Button hover=EMPTY;
vector<ButtonArea> hits;
vector<TrayItem> icons;
vector<ui::Layout::Box> boxes;
bool side(){return ::displays::edge(true)%2==0;}
}
int draggingWidget=-1,dropSide=0,dropAt=0;
bool draggingPin=false;
#include "BarMotion.h"
Str zoneNow(int i){
    static map<Str,DYNAMIC_TIME_ZONE_INFORMATION> cache;
    if(!cache.contains(opt.zone[i])){
        DYNAMIC_TIME_ZONE_INFORMATION zone{};
        for(DWORD j=0;EnumDynamicTimeZoneInformation(j,&zone)==ERROR_SUCCESS;j++)
            if(opt.zone[i]==zone.TimeZoneKeyName){cache[opt.zone[i]]=zone;break;}
    }
    auto it=cache.find(opt.zone[i]);if(it==cache.end())return L"—";
    SYSTEMTIME utc{},here{};GetSystemTime(&utc);
    if(!SystemTimeToTzSpecificLocalTimeEx(&it->second,&utc,&here))return L"—";
    return timeText(here);
}
int widgetAt(int x){
    for(auto& b:widgetBoxes)if(x>=b.x&&x<b.x+b.w)return b.id;
    return -1;
}
void weatherIcon(Paint& p,float x,float y,float scale,const Str& conditions=::conditions,bool nightTime=false){
    UINT pigment=p.light?0x6886A1:0xE4EFFB;
    auto mark=[&](float a,float b,float w,float h,float r=1.f){
        p.box(x+scale*a,y+scale*b,w*scale,h*scale,r*scale,pigment);
    };
    if(nightTime&&conditions==L"Clear"){p.glyph(0xE708,x,y,16*scale,p.light?0x6455A6:0xF7DF9D);return;}
    if(conditions==L"Partly cloudy"||conditions==L"Cloudy"){
        pigment=0xFFB431;
        if(nightTime)p.glyph(0xE708,x-5*scale,y-6*scale,10*scale,0xE9CA85);
        else{mark(-8,-9,6,6,3);mark(-6,-12,1.5f,1.5f);mark(-11,-7,1.5f,1.5f);mark(-10,-11,1.5f,1.5f);}
    }
    if(conditions==L"Clear"){
        pigment=0xFFB421;
        mark(-4,-4,8,8,4);pigment=0xF78E18;
        for(int i=0;i<8;i++){
            float t=i*.785398f;mark(7*cosf(t)-1,7*sinf(t)-1,2,2);
        }
        return;
    }
    bool wet=conditions==L"Rain"||conditions==L"Drizzle"||conditions==L"Showers";
    bool snow=conditions.starts_with(L"Snow");
    bool storm=conditions==L"Thunderstorms",fog=conditions==L"Fog";
    if(!wet&&!snow&&!storm&&!fog)y+=2*scale;
    pigment=p.light?0x738BA6:0xD5E6F7;
    mark(-7.5f,-4,7,7,3.5f);mark(-4.5f,-7.5f,10.5f,10.5f,5.25f);
    mark(1.5f,-3,6,6,3);mark(-4,0,9,3);
    if(storm){pigment=0xFFBF40;mark(-1,3,2,3);mark(-1,5,4,1.5f);mark(1,5,2,4);}
    if(fog){mark(-5,4,11,1.5f);mark(-7,7,11,1.5f);}
    pigment=snow?0x81DDF9:0x339BFF;
    if(wet||snow)for(int i=-1;i<=1;i++)mark(i*4-1,4+abs(i)*.5f,2,snow?2:3.5f);
}
// Use the same typeface and metrics for the active title and its hit area.
int titleWidth(){
    if(foregroundTitle.empty())return 0;
    static Str last;static int width=0;
    if(last==foregroundTitle)return width;
    Ptr<IDWriteTextFormat> format;Ptr<IDWriteTextLayout> text;
    DWRITE_TEXT_METRICS m{};
    if(FAILED(dw->CreateTextFormat(style13::face(),style13::fonts(),DWRITE_FONT_WEIGHT_SEMI_BOLD,DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,12,L"en-US",&format))||
       FAILED(dw->CreateTextLayout(foregroundTitle.c_str(),UINT(foregroundTitle.size()),format.Get(),4096,30,&text))||
       FAILED(text->GetMetrics(&m)))return 152;
    last=foregroundTitle;width=clamp(int(ceil(m.width))+18,36,168);return width;
}
// Side bars use the same ordered zones and longitudinal button coordinates.
void sideBar(Paint& p,vector<TrayItem>& pinned,vector<TrayItem>& extra,array<int,ui::WidgetCount> sizes,bool second){
    auto& buttons=second?companion::hits : ::buttons;
    auto& slots=second?companion::icons : ::slots;
    auto& widgetBoxes=second?companion::boxes : ::widgetBoxes;
    auto layout=displays::layout(second);
    if(plusui::peek)for(int id:{int(ui::Wireless),int(ui::Monitor),int(ui::WifiButton),int(ui::BluetoothButton),int(ui::Volume),int(ui::Bell),int(ui::Controls),int(ui::Clock)})if(!layout.zone[id])layout.zone[id]=3;
    auto& trayCenter=second?companion::center : ::trayCenter;
    auto& trayTotal=second?companion::total : ::trayTotal;
    auto& trayCapacity=second?companion::capacity : ::trayCapacity;
    auto& trayFirst=second?companion::first : ::trayFirst;
    int barWidth=second?companion::width : ::barWidth;
    Button hot=second?companion::hover : ::hot;
    bool trayExpanded=::trayExpanded&&!(glide::preview(second)&&draggingPin);
    bool seconds=displays::seconds(second);
    p.glass(0,0,30,barWidth,0,tint());
    auto add=[&](Button id,int y,int h,wchar_t icon=0){
        buttons.push_back({id,float(y),float(h)});
        if(auto a=glide::glow(second,id,hot==id))p.box(2,y+1,26,h-2,7,white,.12f*a);
        if(icon)p.glyph(icon,15,y+h*.5f,15);
    };
    add(OPTIONS,2,34);
    if(recorder::active){add(STOPRECORD,38,34);recorder::indicator(p,15,55);}
    for(int i=0;i<3;i++)p.box(9+5*i,13+3*abs(i-1),3,12-5*abs(i-1),1.5,accent);
    for(int i=0;i<ui::WidgetCount;i++)if(sizes[i]&&i!=ui::Tray&&i!=ui::Badges)sizes[i]=32;
    sizes[ui::Clock]=seconds?63:45;if(sizes[ui::Music])sizes[ui::Music]=116;
    widgetBoxes=glide::arrange(p,layout,barWidth,sizes,second,true,trayExpanded);
    if(captureUI::active()&&none_of(widgetBoxes.begin(),widgetBoxes.end(),[](auto b){return b.id==ui::CaptureWidget;})){
        int t=recorder::active?72:38;add(CAPTUREBUTTON,t,34);captureUI::mark(p,15,t+17);
    }
    for(auto b:widgetBoxes){
        int y=b.x,h=b.w;glide::lifted(p,second,true,b.id,y,h);
        if(b.id==ui::WifiButton||b.id==ui::BluetoothButton){
            bool net=b.id==ui::WifiButton;add(net?NETWORKBUTTON:RADIOBUTTON,y,h);
            p.glyph(net?0xE701:0xE702,15,y+h/2,15,(net?wifi:bluetooth)==0?0x909797:white);continue;
        }
        if(b.id==ui::CaptureWidget){add(CAPTUREBUTTON,y,h);captureUI::mark(p,15,y+h/2);continue;}
        if(b.id==ui::Shelf){add(SHELFBUTTON,y,h);p.glyph(0xE8B7,15,y+h/2,16);continue;}
        if(b.id>=ui::NightLight){
            add(Button(int(REGISTRY0)+b.id-ui::NightLight),y,h);
            p.glyph(widgetSymbols[b.id],15,y+h/2,16);continue;
        }
        if(b.id>=ui::ToolCpu){
            int id=b.id-ui::ToolCpu;add(Button(UTILITY0+id),y,h);
            utility::barIcon(p,tiles::Cpu+id,15,y+h/2,0);continue;
        }
        switch(b.id){
        case ui::Tray:{
            trayCenter=y+14;add(ARROW,y,29,trayExpanded?0xE70E:0xE70D);
            int cap=max(0,h/29-1);
            if(trayExpanded&&!glide::sizing[second]&&cap<=int(pinned.size())&&!extra.empty()){
                extra.insert(extra.end(),pinned.begin(),pinned.end());pinned.clear();trayTotal=int(extra.size());
            }
            int fixed=min(cap,int(pinned.size()));trayCapacity=cap-fixed;
            trayFirst=clamp(trayFirst,0,max(0,trayTotal-trayCapacity));
            int pinY=y+h-fixed*29;
            auto put=[&](const TrayItem& t,bool pin){
                int pos=glide::slot(second,t.path,pin?exchange(pinY,pinY+29):y+29+29*int(slots.size()));add(Button(int(PIN0)+int(slots.size())),pos,29);
                slots.push_back(t);
                if(!paintLogo(p,t.snapshot,7,pos+6,16)){
                    if(t.unidentified())p.glyph(0xEA8F,15,pos+14,14);
                    else if(t.path.starts_with(L"uia:"))p.text(trayLabel::initial(t.name),0,pos,30,29,13,white,true);
                    else icon(p,t.path,7,pos+6,16);
                }
                if(badgeCount(t.path,t.name))paintBadge(p,22,pos+7,9);
            };
            if(trayExpanded||glide::sizing[second])for(int j=0;j<trayCapacity&&trayFirst+j<trayTotal;j++)put(extra[trayFirst+j],false);
            for(int j=0;j<fixed;++j)put(pinned[j],true);
            break;}
        case ui::Clock:{
            SYSTEMTIME t{};GetLocalTime(&t);add(CLOCK,y,h);
            p.text(to_wstring(t.wHour),0,y+5,30,17,13,white,true,true);
            p.text((t.wMinute<10?L"0":L"")+to_wstring(t.wMinute),0,y+22,30,17,13,white,true,true);
            if(seconds)p.text((t.wSecond<10?L"0":L"")+to_wstring(t.wSecond),0,y+39,30,17,12,dim,true);break;}
        case ui::Music:
            if(h<115){add(SONGTEXT,y,h-58,0xE8D6);add(PLAY,y+h-58,29,track.playing?0xE769:0xE768);add(NEXT,y+h-29,29,0xE893);break;}
            add(SONGTEXT,y,h-87);
            if(!opt.cover||!paintLogo(p,track.album,4,y+(h-87-22)/2,22))p.glyph(0xE8D6,15,y+(h-87)/2,15);
            add(PREVIOUS,y+h-87,29,0xE892);add(PLAY,y+h-58,29,track.playing?0xE769:0xE768);add(NEXT,y+h-29,29,0xE893);break;
        case ui::Badges:
            for(int j=0;j<min(int(badgeApps.size()),h/29);j++){
                add(Button(int(BADGE0)+j),y+29*j,29);
                paintLogo(p,packs::lookup(badgeApps[j].source,badgeApps[j].app,badgeApps[j].logo),6,y+29*j+5,18);paintBadge(p,22,y+29*j+6,8);
            }break;
        case ui::Foreground:add(FRONTAPP,y,h,0xE7C4);break;
        case ui::Bell:add(BELL,y,h,switches::state[1]==1?0xE7ED:0xEA8F);if(unread())paintBadge(p,22,y+7,8);break;
        case ui::Volume:{Channel a{};a.read();add(SOUND,y,h,a.muted?0xE74F:0xE767);break;}
        case ui::Controls:add(QUICK,y,h,0xE9E9);break;
        case ui::Picker:add(PICKCOLOR,y,h,0xEF3C);break;
        case ui::Desktops:add(TASKVIEW,y,h);p.text(desktops::index?to_wstring(desktops::index):L"⊞",0,y,30,h,13,white,true,true);break;
        case ui::PowerMenu:add(SESSIONMENU,y,h,0xE7E8);break;
        case ui::World:add(ZONES,y,h,0xE909);break;
        case ui::Power:add(POWER,y,h,0xE83F);break;
        case ui::Privacy:add(CAPTUREINFO,y,h,stats.mic?0xE720:0xE714);break;
        case ui::Monitor:add(PCSTATUS,y,h,0xE9D9);break;
        case ui::Weather:add(CLIMATE,y,h,0xE706);break;
        case ui::Limits:add(USAGE_BUTTON,y,h);ai::mark(p,15,y+h*.5f);break;
        case ui::Wireless:
            add(DEVICES,y,h);
            p.glyph(accessories.empty()?0xE702:deviceSymbol(accessories.front().name),15,y+9,13);
            if(!accessories.empty())p.text(accessories.front().value.substr(0,accessories.front().value.find(L' ')),0,y+15,30,16,10,white,true);
            break;
        }
    }
    glide::pinTarget(p,second,true);
}
bool minimalBar(){return !test&&style13::minimal&&opt.barEdge==ABE_TOP&&barWidth>=550;}
bool islandActive(){return (plusui::island||minimalBar())&&!barSide()&&barWidth>=550;}
namespace notch {
bool expanded[3]{};
float progress[3]{1,1,1};
motion::Value reveal[3],musicWidth;
int span=838;
bool split(){return plusui::island==3&&barWidth>=610;}
bool collapsed(int i){return !(i==1&&captureUI::active())&&split()&&design::visibility[i]&&!expanded[i];}
bool absent(int i){return !(i==1&&captureUI::active())&&split()&&design::visibility[i]==2;}
void update(){
    int desired=clamp(610+int(min<size_t>(track.title.size(),32))*7+(recorder::active?30:0)+(captureUI::island()?30:0),610,838);
    span=lround(musicWidth.display(float(min(desired,barWidth-4)),true,210));
    for(int i=0;i<3;i++)progress[i]=reveal[i].display(collapsed(i)?0.f:1.f,true,175);
}
// Two tangent quarter-ellipses meet at the inflection of each shoulder.
float inset(float t){
    t=clamp(t,0.f,1.f);
    float u=2*min(t,1-t);
    float k=sqrtf(u*(2-u));
    return 14*(t<=.5f?k:2-k);
}
int depth(int i){return !split()?30:absent(i)?0:4+lround(26*clamp(progress[i],0.f,1.f));}
float margin(int i,int width,float t){
    if(!split())return inset(t);
    return (width-min(74,width))*.5f*(1-progress[i])+inset(t)*progress[i];
}
}
int islandWidth(){return min(plusui::island==3?notch::span:744,barWidth-4);}
struct IslandParts {
    pair<int,int> items[3];
    int count;
    const auto* begin()const{return items;}
    const auto* end()const{return items+count;}
    auto operator[](int i)const{return items[i];}
};
IslandParts islandParts(){
    int span=islandWidth(),left=(barWidth-span)/2;
    if(notch::split()){
        int center=span-359;
        return {{{0,92},{clamp((barWidth-center)/2,96,barWidth-center-257),center},{barWidth-253,253}},3};
    }
    return {{{left,span}},1};
}
#include "IslandMask.h"
void morphPlay(Paint& p,float x,bool second){
    static motion::Value state[2];
    float k=state[second].display(track.playing?1.f:0.f,true,235);
    if(k==1){for(float off:{-4.f,1.f})p.box(x+off,9.5f,3,11,1,white);return;}
    Ptr<ID2D1Factory> f;p.dc->GetFactory(&f);
    for(int i=0;i<2;++i){
        float a=x-4+i*5,b=a+5-k*2;
        float left=5.5f-i*2.75f*(1-k),right=left-2.75f*(1-k);
        Ptr<ID2D1PathGeometry> path;Ptr<ID2D1GeometrySink> pen;
        check(f->CreatePathGeometry(&path));check(path->Open(&pen));
        pen->BeginFigure({a,15-left},D2D1_FIGURE_BEGIN_FILLED);pen->AddLine({b,15-right});
        pen->AddLine({b,15+right});pen->AddLine({a,15+left});
        pen->EndFigure(D2D1_FIGURE_END_CLOSED);check(pen->Close());p.dc->FillGeometry(path.Get(),p.ink(white));
    }
}
void renderBar(Paint& p,bool second){
    p.area=personal::Bar;p.barGlass=displays::style(second).glass;
    p.light=plusui::isLight(second);
    auto& buttons=second?companion::hits : ::buttons;
    auto& slots=second?companion::icons : ::slots;
    auto& widgetBoxes=second?companion::boxes : ::widgetBoxes;
    auto layout=displays::layout(second);
    if(plusui::peek)for(int id:{int(ui::Wireless),int(ui::Monitor),int(ui::WifiButton),int(ui::BluetoothButton),int(ui::Volume),int(ui::Bell),int(ui::Controls),int(ui::Clock)})if(!layout.zone[id])layout.zone[id]=3;
    auto& trayCenter=second?companion::center : ::trayCenter;
    auto& trayTotal=second?companion::total : ::trayTotal;
    auto& trayCapacity=second?companion::capacity : ::trayCapacity;
    auto& trayFirst=second?companion::first : ::trayFirst;
    int barWidth=second?companion::width : ::barWidth;
    Button hot=second?companion::hover : ::hot;
    bool trayExpanded=::trayExpanded&&!(glide::preview(second)&&draggingPin);
    bool seconds=displays::seconds(second);
    bool vertical=second?companion::side():barSide();
    (second?secondSong:songStrip).width=0;
    buttons.clear();slots.clear();badgeApps.clear();
    auto add=[&](Button id,float x,float width){
        buttons.push_back({id,x,width});
        if(auto a=glide::glow(second,id,hot==id))p.box(x+1,2,width-2,26,6,white,a*(id==FRONTAPP?.075f:.105f));
        return x+width/2;
    };
    if(!second&&minimalBar()&&!style13::expanded){
        widgetBoxes.clear();
        p.box(barWidth/2-57,0,114,4,2,night,.78f);p.box(barWidth/2-55,1,110,2,1,accent,.72f);
        if(captureUI::active()){
            p.box(barWidth/2-55,0,110,5,2,captureUI::state.record?0xff625c:0x45dfbb);
            add(CAPTUREBUTTON,barWidth/2-57,114);
        }
        return;
    }
    if(!second&&islandActive()){
        int span=islandWidth(),left=(barWidth-span)/2,x=left+9;
        widgetBoxes.clear();
        bool split=notch::split();
        auto parts=islandParts();int part=0;
        for(auto [origin,width]:parts)islandShape(p,origin,width,part++);
        if(split)x=parts[0].first+16;
        else if(plusui::island!=1)x+=6;
        auto slot=[&](int widget,Button id,int w){
            widgetBoxes.push_back({widget,x,w});auto c=add(id,x,w);x+=w;return c;
        };
        if(!split||!notch::collapsed(0)){
        p.glyph(0xE713,add(OPTIONS,x,29),15,14,dim);x+=29;
        Channel masterVolume{};masterVolume.read();
        p.glyph(masterVolume.muted?0xE74F:0xE767,slot(ui::Volume,SOUND,30),15,15,accent);
        }
        if(split)x=parts[1].first+16;
        if(!split||!notch::collapsed(1)){
        if(recorder::active){recorder::indicator(p,add(STOPRECORD,x,30),15);x+=30;}
        if(captureUI::island())captureUI::mark(p,slot(ui::CaptureWidget,CAPTUREBUTTON,30),15);
        int music=(split?parts[1].second-32-32-35-65-24:span-30-59-32-35-65-146-34-34-24)-(recorder::active?30:0)-(captureUI::island()?30:0);
        int start=x;
        slot(ui::Music,SONGTEXT,music);
        if(plusui::barLyrics&&!track.title.empty()){
            buttons.back().w=29;add(LYRICBUTTON,start+29,music-29);
        }
        if(!opt.cover||!paintLogo(p,track.album,start+5,6,18))p.glyph(0xE8D6,start+14,15,14,accent);
        if(!plusui::barLyrics||track.title.empty()){
            if(music>=172&&!track.title.empty()){
                buttons.back().w-=72;
                songStrip.start=start+29;songStrip.width=music-105;
                p.glyph(0xE892,add(PREVIOUS,x-72,24),15,11,dim);
                morphPlay(p,add(PLAY,x-48,24),second);
                p.glyph(0xE893,add(NEXT,x-24,24),15,11,dim);
            }else p.text(compact(track.title.empty()?L"Music":track.title,(music-31)/7),start+29,0,music-32,30,12,white);
        }
        p.glyph(0xE720,add(LYRICBUTTON,x,24),15,13,plusui::barLyrics?accent:dim);x+=24;
        if(plusui::barLyrics&&!track.title.empty()){

            p.text(compact(lyrics::line(),(music-31)/7),start+29,0,music-32,30,12,accent);
        }
        p.glyph(0xE70D,slot(ui::Tray,ARROW,32),15,13,dim);
        p.glyph(0xE9E9,slot(ui::Controls,QUICK,35),15,15,accent);
        weatherIcon(p,x+13,15,.83f,conditions,!outlook.hours.empty()&&outlook.hours.front().night);
        p.text(degrees.empty()?L"—":degrees,x+26,0,39,30,12,white,false,true);slot(ui::Weather,CLIMATE,65);
        }
        if(split){if(notch::collapsed(2))return;x=parts[2].first+18;}
        SYSTEMTIME st{};GetLocalTime(&st);Str now=dateText(st,L"ddd d MMM")+L"   "+timeText(st);
        if(seconds)now+=(st.wSecond<10?L":0":L":")+to_wstring(st.wSecond);
        p.text(now,x,0,146,30,12,white,true,true);slot(ui::Clock,CLOCK,146);
        p.glyph(0xEA8F,slot(ui::Bell,BELL,34),15,15,white);
        if(unread())paintBadge(p,x-10,8,8);
        p.glyph(0xE7E8,slot(ui::PowerMenu,SESSIONMENU,34),15,15,accent);
        return;
    }
    if(!vertical){
    p.glass(0,0,barWidth,30,0,tint());
    p.box(0,29,barWidth,1,0,white,.12f);
    add(OPTIONS,2,34);
    if(recorder::active){add(STOPRECORD,38,34);recorder::indicator(p,55,15);}
    for(int i=0;i<3;i++)p.box(12+i*5,9+abs(i-1)*3,3,12-abs(i-1)*5,1.5,accent);
    }
    SYSTEMTIME st;GetLocalTime(&st);
    vector<TrayItem> pinned,extra;
    for(auto& path:trayPins){
        auto it=find_if(tray.begin(),tray.end(),[&](auto& item){return item.path==path;});
        if(it!=tray.end())pinned.push_back(*it);
    }
    for(auto& t:tray)if(!pinnedTray(t.path))extra.push_back(t);
    trayTotal=(int)extra.size();
    for(auto& a:alerts){
        if(pendingAlert(a)&&none_of(badgeApps.begin(),badgeApps.end(),[&](auto& b){return b.app==a.app;}))badgeApps.push_back(a);
        if(badgeApps.size()>=4)break;
    }
    array<int,ui::WidgetCount> sizes{track.title.empty()?0:268,116,142,64*clamp(int(accessories.size()),1,4),36,opt.clockCount*65,
        (stats.mic?24:0)+(stats.camera?24:0),int(badgeApps.size())*29,
        29+29*(int(pinned.size())+(trayExpanded?(opt.fullTray?trayTotal:min(7,trayTotal)):0)),34,34,battery.level<0?0:65,136,34,titleWidth(),34,34,clamp(39+int(desktops::name.size())*7,92,188)};
    for(int i=ui::ToolCpu;i<ui::WidgetCount;i++)
        sizes[i]=i>ui::ToolGpu?33:i==ui::ToolTraffic?134:i==ui::ToolMemory?90:72;
    if(seconds)sizes[ui::Clock]=170;
    if(!vertical&&!displays::style(second).date)sizes[ui::Clock]=seconds?82:61;
    if(second&&sizes[ui::Music])sizes[ui::Music]=min(228,max(140,barWidth/2-96));
    glide::previewPins(second,barWidth,vertical,sizes,pinned,extra);
    if(vertical){sideBar(p,pinned,extra,sizes,second);return;}
    widgetBoxes=glide::arrange(p,layout,barWidth,sizes,second,false,trayExpanded);
    auto iconSize=opt.iconSize*.01f;
    if(captureUI::active()&&none_of(widgetBoxes.begin(),widgetBoxes.end(),[](auto b){return b.id==ui::CaptureWidget;})){
        int t=recorder::active?72:38;add(CAPTUREBUTTON,t,34);captureUI::mark(p,t+17,15);
    }
    for(auto box:widgetBoxes){
        int x=box.x,w=box.w;float c=x+w*.5f;glide::lifted(p,second,false,box.id,x,w);
        if(box.id==ui::WifiButton||box.id==ui::BluetoothButton){
            bool net=box.id==ui::WifiButton;add(net?NETWORKBUTTON:RADIOBUTTON,x,w);
            p.glyph(net?0xE701:0xE702,c,15,15*iconSize,(net?wifi:bluetooth)==0?0x909797:white);continue;
        }
        if(box.id==ui::CaptureWidget){add(CAPTUREBUTTON,x,w);captureUI::mark(p,c,15,iconSize);continue;}
        if(box.id==ui::Shelf){add(SHELFBUTTON,x,w);p.glyph(0xE8B7,c,15,16*iconSize);continue;}
        if(box.id>=ui::NightLight){
            add(Button(int(REGISTRY0)+box.id-ui::NightLight),x,w);
            p.glyph(widgetSymbols[box.id],c,15,16*iconSize);continue;
        }
        if(box.id>=ui::ToolCpu){
            int id=box.id-ui::ToolCpu;add(Button(UTILITY0+id),x,w);
            utility::barIcon(p,tiles::Cpu+id,x+16,15,w);continue;
        }
        switch(box.id){
        case ui::Foreground:{
            add(FRONTAPP,x,w);
            p.text(w>=titleWidth()&&w<168?foregroundTitle:compact(foregroundTitle,max(3,(w-14)/7)),x+8,0,w-14,30,12,white,false,true);
            break;}
        case ui::Music:{
            if(second||(style13::compactMusic&&!plusui::barLyrics)){
                int controls=x+w-78;
                p.box(x+1,2,w-2,26,10,white,.08f);
                p.box(x+1,2,w-2,26,10,track.tint,.115f);
                if(w>=113){
                    add(SONGTEXT,x,controls-x);
                    if(!opt.cover||!paintLogo(p,track.album,x+5,5,20))p.glyph(0xE8D6,x+15,15,13,dim);
                    if(w>=140){
                        auto& scrolling=second?secondSong:songStrip;scrolling.start=x+31;scrolling.width=controls-x-34;
                        if(test)p.text(compact(track.title,12),x+31,0,scrolling.width,30,12);
                    }
                }else controls=x+(w-78)/2;
                p.glyph(0xE892,add(PREVIOUS,controls,25),15,11,dim);
                morphPlay(p,add(PLAY,controls+25,26),second);
                p.glyph(0xE893,add(NEXT,controls+51,25),15,11,dim);
                break;
            }
            p.glyph(0xE892,add(PREVIOUS,x,29),15,13*iconSize);
            morphPlay(p,add(PLAY,x+29,29),second);
            p.glyph(0xE893,add(NEXT,x+58,29),15,13*iconSize);
            if(w>110){
                if(plusui::barLyrics&&w>=145){
                    add(SONGTEXT,x+87,26);
                    if(!opt.cover||!paintLogo(p,track.album,x+91,6,18))p.glyph(0xE8D6,x+100,15,13,accent);
                    add(LYRICBUTTON,x+113,w-113);
                    p.text(compact(lyrics::line(),max(1,(w-120)/7)),x+114,0,w-115,30,12,accent);
                    break;
                }
                add(SONGTEXT,x+87,w-87);int start=x+93;
                songBackdrop(p,start-6,w-87);
                songStrip.start=start;songStrip.width=x+w-start-4;
                if(test)p.text(compact(track.title,songStrip.width/7),start,0,songStrip.width,30,12,white);
            }
            break;}
        case ui::Weather:
            add(CLIMATE,x,w);weatherIcon(p,x+13,15,iconSize,conditions,!outlook.hours.empty()&&outlook.hours.front().night);
            p.text(degrees.empty()?L"Weather":degrees+(w>90?L"  "+compact(place.substr(0,place.find(L',')),8):L""),x+26,0,w-27,30,12);break;
        case ui::Monitor:
            add(PCSTATUS,x,w);p.text(w>=135?pcStatus():L"CPU "+percentText(stats.cpu),x,0,w,30,12,white,true);break;
        case ui::Wireless:case ui::Limits:{
            bool dev=box.id==ui::Wireless;add(dev?DEVICES:USAGE_BUTTON,x,w);
            if(!dev){ai::mark(p,x+w*.5f,15);break;}
            if(dev&&!accessories.empty()){
                for(int i=0;i<min(int(accessories.size()),max(1,w/64));i++){
                    auto& a=accessories[i];int left=x+64*i;bool cached=a.value.ends_with(L"Last");
                    p.glyph(deviceSymbol(a.name),left+12,15,15*iconSize,cached?dim:white);
                    p.text(a.value.starts_with(L"Unknown")?L"—":a.value.substr(0,a.value.find(L' ')),left+24,0,38,30,12,cached?dim:white);
                    if(cached)p.box(left+10,25,4,2,1,dim);
                }
            }else{p.glyph(dev?0xE702:0xE756,x+15,15,14*iconSize);p.text(L"—",x+27,0,w-28,30,12);}break;}
        case ui::World:
            add(ZONES,x,w);
            for(int i=0;i<min(opt.clockCount,max(1,w/65));i++){
                const Str& tag=opt.city[i].empty()?opt.zone[i]:opt.city[i];
                p.text(compact(tag,10),x+i*65,0,min(w,65),13,10,dim,true);
                p.text(zoneNow(i),x+i*65,11,min(w,65),18,13,white,true,true);
            }
            break;
        case ui::Privacy:
            add(CAPTUREINFO,x,w);
            if(stats.mic)p.glyph(0xE720,x+12,15,15,0x59E88B);
            if(stats.camera)p.glyph(0xE714,x+w-12,15,15,0xFF5365);break;
        case ui::Badges:{
            int count=min((int)badgeApps.size(),max(1,w/29));
            for(int i=0;i<count;i++){
                auto& a=badgeApps[i];int pos=x+i*29;
                add(Button(int(BADGE0)+i),pos,min(w,29));
                if(!paintLogo(p,packs::lookup(a.source,a.app,a.logo),pos+4,6,18))p.glyph(0xEA8F,pos+13,15,14);
                paintBadge(p,pos+21,8,9);
            }
            break;}
        case ui::Tray:{
            trayCenter=x+14;
            p.glyph(trayExpanded?0xE76C:0xE76B,add(ARROW,x,29),15,13);
            int cap=max(0,w/29-1),pinX=0;
            auto put=[&](const TrayItem& t,bool pin){
                float cx=add(Button(int(PIN0)+int(slots.size())),glide::slot(second,t.path,pin?exchange(pinX,pinX+29):x+29+29*int(slots.size())),29);
                slots.push_back(t);float s=16*iconSize;
                if(!paintLogo(p,t.snapshot,cx-s/2,15-s/2,s)){
                    if(t.unidentified())p.glyph(0xEA8F,cx,15,14);
                    else if(t.path.starts_with(L"uia:"))p.text(trayLabel::initial(t.name),cx-11,0,22,30,13,white,true,true);
                    else icon(p,t.path,cx-s/2,15-s/2,s);
                }
                int n=badgeCount(t.path,t.name);
                if(n)paintBadge(p,cx+7,8,9);
                if(pin&&trayExpanded)p.box(cx-3,26,6,2,1,accent);
            };
            if(trayExpanded&&!glide::sizing[second]&&cap<=int(pinned.size())&&cap<int(pinned.size()+extra.size())){
                extra.insert(extra.end(),pinned.begin(),pinned.end());pinned.clear();trayTotal=int(extra.size());
            }
            int fixed=min((int)pinned.size(),cap);
            trayCapacity=cap-fixed;
            trayFirst=clamp(trayFirst,0,max(0,trayTotal-trayCapacity));
            if(trayExpanded||glide::sizing[second]){
                int count=min(trayCapacity,trayTotal-trayFirst);
                if(count)p.box(x+29,2,count*29,26,8,white,.1f);
                for(int i=0;i<count;i++)put(extra[trayFirst+i],false);
            }
            pinX=x+w-29*fixed;
            for(int i=0;i<fixed;i++)put(pinned[i],true);
            for(int i=0;i<trayTotal;i++){
                if(trayExpanded&&i>=trayFirst&&i<trayFirst+trayCapacity)continue;
                if(badgeCount(extra[i].path,extra[i].name)){paintBadge(p,x+21,8,8);break;}
            }
            break;}
        case ui::Picker:p.glyph(0xEF3C,add(PICKCOLOR,x,w),15,16*iconSize);break;
        case ui::Desktops:
            add(TASKVIEW,x,w);p.glyph(0xE7F4,x+15,15,14);
            p.text(compact(desktops::name,(w-31)/7),x+29,0,w-32,30,12,white,false,true);break;
        case ui::PowerMenu:p.glyph(0xE7E8,add(SESSIONMENU,x,w),15,15*iconSize);break;
        case ui::Controls:
            add(QUICK,x,w);
            for(int i=0;i<2;i++){p.box(c-8,11+i*7,16,1,0,white);p.box(c-5+i*6,9+i*7,5,5,2.5,white);}
            break;
        case ui::Volume:{
            Channel a{};a.read();p.glyph(!master||a.muted||!a.volume?0xE74F:0xE767,add(SOUND,x,w),15,16*iconSize);break;}
        case ui::Power:{
            add(POWER,x,w);p.box(c-26,10,19,10,2,white,1,true);p.box(c-5,13,2,4,1,white,.8f);
            p.box(c-24,12,battery.level*.15f,6,1,white);p.text(to_wstring(battery.level)+L"%",c-2,0,34,30,12,white,true);break;}
        case ui::Clock:
            {
            Str clock=timeText(st);
            if(seconds&&w>=75)clock+=(st.wSecond<10?L":0":L":")+to_wstring(st.wSecond);
            if(displays::style(second).date&&w>=(seconds?155:126))clock=dateText(st,L"ddd d MMM")+L"  "+clock;
            add(CLOCK,x,w);p.text(clock,x,0,w,30,13,white,true,true);break;}
        case ui::Bell:
            p.glyph(switches::state[1]==1?0xE7ED:0xEA8F,add(BELL,x,w),15,15*iconSize);
            if(unread()){p.box(c+3,3,10,10,5,0xFF495E);p.box(c+3,3,10,10,5,night,1,true);}
            break;
        }
    }
    glide::pinTarget(p,second,false);
}
