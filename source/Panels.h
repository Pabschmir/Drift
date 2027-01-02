enum PanelType{NONE,MIX,CALENDAR,TOOLS,CENTER,ENERGY,INBOX,TRAY,WIFI_LIST,COMMANDS,PREFS,PLAYER,BT_LIST,POWER_LIST,RECORDING,START_APPS,FORECAST,RETICLE,COUNTDOWN,SPEEDVIEW,QRVIEW,LYRICVIEW,SHELFVIEW,FOCUSVIEW,GAMEVIEW,VISUALVIEW,DEVICEVIEW,AIUSAGE,CAPTURE_VIEW};
#include "StartDisplay.h"
PanelType panel=NONE;
bool centerChild=false;
namespace studio {void startFocus(int);}
namespace floating {void manage();void refreshTheme();void open(PanelType);void updatePlayer();bool hasPlayer();bool visiblePlayer();bool visibleLyrics();}
int dockWidget=-1;
namespace captureUI {void action(int);void recordRoute();bool viaOBS();}
enum Button:int{EMPTY,OPTIONS,PREVIOUS,PLAY,NEXT,QUICK,SOUND,POWER,CLOCK,BELL,ARROW,SONGTEXT,CLIMATE,PCSTATUS,DEVICES,USAGE_BUTTON,ZONES,CAPTUREINFO,FRONTAPP,EJECTDEV,PICKCOLOR,SESSIONMENU,TASKVIEW,STOPRECORD,NETWORKBUTTON,RADIOBUTTON,LYRICBUTTON,SHELFBUTTON,CAPTUREBUTTON,UTILITY0,REGISTRY0=UTILITY0+(tiles::Count-tiles::Cpu),BADGE0=REGISTRY0+int(ui::WidgetCount)-int(ui::NightLight),BADGE1,BADGE2,BADGE3,PIN0,PIN1,PIN2,PIN3,PIN4};
struct ButtonArea{Button id;float x,w;};
vector<ButtonArea> buttons;
Button hot=EMPTY;
int folderMenu=-1;
int monthDelta=0,popHeight=0,toolHover=-1;
constexpr int popWidth=344,barHeight=30;
enum class MenuOrigin { Dock, DesktopBar };
void menu(int index=-1,int tool=-1,MenuOrigin origin=MenuOrigin::Dock);
void pickTarget(int);
void hidePanel(bool switching=false);
void showPanel(PanelType type,int widget,bool navigation=false,HMONITOR startOn=nullptr);
// Only explicit child links and Back buttons share a horizontal transition.
constexpr int panelDirection(PanelType from,PanelType to,bool navigation){
    if(!navigation)return 0;
    auto detail=[](PanelType p){return p==WIFI_LIST||p==BT_LIST||p==RECORDING;};
    if(from==CENTER&&detail(to))return 1;
    if(detail(from)&&to==CENTER)return -1;
    return 0;
}
static_assert(panelDirection(PLAYER,START_APPS,true)==0 && panelDirection(CENTER,WIFI_LIST,false)==0);
static_assert(panelDirection(CENTER,BT_LIST,true)==1 && panelDirection(RECORDING,CENTER,true)==-1);
void navigatePanel(PanelType type){showPanel(type,-1,true);}
void showPanel(PanelType type){showPanel(type,-1);}
void openPrefs(int);
void openWidget(int index){widgets::invoke(index,true);}
#include "Desktops.h"
namespace utility {Str hint(int);}
#include "PopupExtras.h"
void openPrefs(int page=0);
#include "Bluetooth.h"
#include "QuickTools.h"
int choose(const vector<Str>&,Str);
#include "Recorder.h"
#include "ColorWheel.h"
#include "Crosshair.h"
#include "CrosshairPanel.h"
#include "Utilities.h"
#include "Extras.h"
#include "Start.h"
#include "Sticky.h"
#include "ToolPages.h"
#include "Translate.h"
#include "Flyouts.h"
#include "Folders.h"
bool center::renamePage(Str& name){
    NameDialog d{name,true,L"Page name"};
    if(!inputName(d)||d.text.empty())return false;
    name=d.text.substr(0,32);return true;
}
Str lyrics::askForSong(Str text){
    NameDialog d{text,true,L"LRCLIB · Artist - Song title"};
    return inputName(d)?d.text:Str{};
}
Str launcher::pagePrompt(Str existing){
    NameDialog data{existing,!existing.empty(),existing.empty()?L"New page":L"Rename page"};
    return inputName(data)?data.text:Str{};
}
Str launcher::folderPrompt(Str existing){
    NameDialog data{existing,!existing.empty(),existing.empty()?L"New Start folder":L"Rename Start folder"};
    return inputName(data)?data.text:Str{};
}
#include "Settings.h"
#include "CapturePanel.h"
#include "AppleCalendarUI.h"
#include "Player.h"
namespace companion{bool opened=false;}
ULONGLONG folderOpened=0;
motion::Value shortcutHover[12],folderMenuHover[2];
bool folderClosing=false;
void hidePanel(bool switching){
    if(panel==CAPTURE_VIEW){captureUI::state.pending=false;captureUI::keyboardFocus=-1;}
    if(panel==RETICLE)aimPanel::stop();
    if(panel==TRAY)cancelTrayDiscovery();
    if(panel==PREFS){
        bindings::editing=-1;
        personal::wizard=-1;
        adjustingPrefs=false;
        SetWindowLongPtrW(pop,GWL_STYLE,GetWindowLongPtrW(pop,GWL_STYLE)&~LONG_PTR(WS_THICKFRAME));
        prefsW=prefsH=0;
    }
    bool retreat=panel==TOOLS&&!switching&&!closing&&motion::enabled&&!test&&IsWindowVisible(pop);
    if(folderClosing){KillTimer(pop,95);folderClosing=false;}
    center::reset();motion::reset();folderMenu=-1;companion::opened=false;
    if(panel==PLAYER)mini::stop();
    if(panel==START_APPS){desk::endInline();launcher::resultsView::hide();KillTimer(pop,89);launcher::historyOpen=false;launcher::dragPin={};KillTimer(pop,91);launcher::origins.clear();launcher::motionStart=0;KillTimer(pop,87);launcher::hub::reset();launcher::unified::reset();launcher::cancelFiles();++launcher::generation;launcher::suggestions.clear();}
    hideTip();hidePreview();KillTimer(pop,29);
    bool collapse=panel==TRAY&&!closing;
    noticeOpen=false;
    panel=NONE;lightDraft=-1;drag=-1;toolHover=-1;audio.clear();KillTimer(pop,2);KillTimer(pop,30);expanded=-1;pressedWifi=-1;
    if(GetCapture()==pop)ReleaseCapture();if(retreat){
        Ptr<IDCompositionScaleTransform> scale;
        check(comp->CreateScaleTransform(&scale));
        scale->SetCenterX(fly.width*.5f);scale->SetCenterY(opt.dockEdge==ABE_TOP?0.f:float(fly.height));
        auto ease=tween(1.f,.92f,.105f);
        scale->SetScaleX(ease.Get());scale->SetScaleY(ease.Get());
        fly.visual->SetTransform(scale.Get());
        fly.visual->SetOffsetY(tween(0.f,float(px(opt.dockEdge==ABE_TOP?-7:7)),.105f).Get());
        check(comp->Commit());folderClosing=SetTimer(pop,95,UINT(ceil(motion::scaledDuration(105))),nullptr)!=0;
    }
    if(!switching&&!folderClosing)ShowWindow(pop,SW_HIDE);if(collapse)drawBar();
    outputs::panelOwner=nullptr;
    if(navigation::startMonitor)navigation::finish();
}
void sendKey(WORD key,bool win=false){
    if(test)return;
    INPUT inputs[4]{};int n=0;
    auto put=[&](WORD vk,DWORD flags){auto& i=inputs[n++];i.type=INPUT_KEYBOARD;i.ki.wVk=vk;i.ki.dwFlags=flags;};
    if(win)put(VK_LWIN,0);put(key,0);put(key,KEYEVENTF_KEYUP);if(win)put(VK_LWIN,KEYEVENTF_KEYUP);
    SendInput(n,inputs,sizeof(INPUT));
}
Str dateText(SYSTEMTIME st,const wchar_t* pattern){
    wchar_t buf[128]={};GetDateFormatEx(L"en-GB",0,&st,pattern,buf,size(buf),nullptr);return buf;
}
Str timeText(SYSTEMTIME st){
    wchar_t buf[32]={};swprintf_s(buf,L"%02d:%02d",st.wHour,st.wMinute);return buf;
}
#include "NowPlaying.h"
#include "Bar.h"
void paintBar(Paint& p){
    bool clip=islandActive()&&!(minimalBar()&&!style13::expanded);
    if(clip)p.dc->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(),islands::logical.get(islands::current(),1)),nullptr);
    renderBar(p,false);
    if(clip)p.dc->PopLayer();
}
#include "Companion.h"
int settingsRoom(){
    if(companion::opened)return int((companion::monitor.bottom-companion::monitor.top-12)/companion::popupScale)-42;
    return int((screenH-top-barHeightPx())/dpi)-26;
}
int trayIconCenter(const TrayItem& item){
    if(item.eject)for(const auto& b:buttons)if(b.id==EJECTDEV)return int(b.x+b.w/2);
    for(const auto& b:buttons){
        int i=slotIndex(b.id);
        if(i>=0&&slots[i].path==item.path)return int(b.x+b.w/2);
    }
    return trayCenter;
}
Button hitBar(int x){for(auto b:buttons)if(x>=b.x&&x<b.x+b.w)return b.id;return EMPTY;}
void updateNotches();
void redrawTrayPanel(){if(panel==TRAY||panel==CENTER)drawPanel();}
void drawBar(){
    outputs::Scope primary(static_cast<outputs::Surface*>(nullptr));
    if(!test&&islandActive())updateNotches();
    if(!fullscreen||test){
        strip.draw(barSide()?barHeight:barWidth,barSide()?barWidth:barHeight,paintBar,barFactor());songStrip.update(false);
    }else if(!companion::display)return;
    companion::draw();check(comp->Commit());
}
void drawSelectedBar(bool second){
    if(test)return;
    if(!second&&displays::follows()){drawBar();return;}
    if(second){if(!companion::display)return;companion::draw();}
    else if(!fullscreen){
        if(islandActive())updateNotches();
        strip.draw(barSide()?barHeight:barWidth,barSide()?barWidth:barHeight,paintBar,barFactor());
        songStrip.update(false);
    }
    check(comp->Commit());
}
Str agendaDay;
int chosenDay=0,agendaScroll=0;
vector<ui::Event> appointments;
vector<int> appointmentNote;
void monthClick(int x,int y,bool repaint=true){
    if(popHeight>360&&y>=359&&y<359+26*max(1,(popHeight-372)/26)){
        int i=agendaScroll+(y-359)/26;
        if(i>=0&&i<int(appointmentNote.size())&&appointmentNote[i]){int key=appointmentNote[i];if(repaint)hidePanel();sticky::open(key);}
        else if(i>=0&&i<int(appointments.size())&&!appointments[i].calendarKey.empty())
            post(bar,[ev=appointments[i]]{agenda::edit(ev);});
        return;
    }
    if(y<78){openPrefs(3);return;}
    if(!agenda::calendars.empty()&&y>=80&&y<123&&x>=214&&x<255){
        post(bar,[day=agendaDay]{agenda::edit({day,L""});});return;
    }
    if(y<123){monthDelta=x<250?0:clamp(monthDelta+(x<296?-1:1),-1200,1200);chosenDay=agendaScroll=0;}
    else if(y>=152&&y<344&&x>=18&&x<326){
        SYSTEMTIME now;GetLocalTime(&now);
        int offset=now.wYear*12+now.wMonth-1+monthDelta;
        now.wYear=offset/12;now.wMonth=offset%12+1;now.wDay=1;
        FILETIME ft{};if(!SystemTimeToFileTime(&now,&ft)||!FileTimeToSystemTime(&ft,&now))return;
        int d=1+(y-152)/32*7+(x-18)/44-(now.wDayOfWeek+6)%7;
        now.wDay=d;if(d>0&&SystemTimeToFileTime(&now,&ft)){chosenDay=d;agendaScroll=0;}
    }
    if(repaint)drawPanel();
}
void calendar(Paint& p){
    SYSTEMTIME today,first;GetLocalTime(&today);first=today;
    first.wDay=1;
    int offset=today.wYear*12+today.wMonth-1+monthDelta;
    first.wYear=offset/12;first.wMonth=offset%12+1;
    FILETIME ft;SystemTimeToFileTime(&first,&ft);FileTimeToSystemTime(&ft,&first);
    p.text(dateText(first,L"MMMM yyyy"),20,82,205,39,18,white,false,true);
    if(!agenda::calendars.empty())p.glyph(0xE710,234,102,15);
    p.glyph(0xE76B,277,102,13);p.glyph(0xE76C,315,102,13);
    const wchar_t* days[]={L"Mo",L"Tu",L"We",L"Th",L"Fr",L"Sa",L"Su"};
    for(int i=0;i<7;i++)p.text(days[i],18+44*i,123,44,26,12,dim,true);
    int count=31;SYSTEMTIME last=first;
    while(count>27){last.wDay=count;if(SystemTimeToFileTime(&last,&ft))break;--count;}
    int selectedDay=chosenDay>0?min(count,chosenDay):monthDelta?1:today.wDay;
    appointments.clear();appointmentNote.clear();
    for(int d=1;d<=count;d++){
        int n=(first.wDayOfWeek+6)%7+d-1;
        float x=18+44*(n%7),y=152+32*(n/7);bool on=d==selectedDay;
        auto date=first;date.wDay=d;auto key=dateKey(date);if(on)agendaDay=key;
        auto it=lower_bound(schedule.begin(),schedule.end(),key,[](auto& e,auto& k){return e.start<k;});
        auto holiday=holidayDates.find(key);
        if(on&&holiday!=holidayDates.end())appointments.push_back({key,holiday->second});
        if(it!=schedule.end()&&it->start.starts_with(key)){
            p.box(x+(holiday!=holidayDates.end()?24:20),y+28,4,4,2,dim);
            if(on)for(;it!=schedule.end()&&it->start.starts_with(key);++it)appointments.push_back(*it);
        }
        bool due=false;
        for(auto& row:sticky::dates)if(row.when.starts_with(key)){
            due=true;
            if(on){
                appointmentNote.resize(appointments.size());
                appointmentNote.push_back(row.id);
                appointments.push_back({row.when,L"✎ "+row.label});
            }
        }
        if(due)p.box(x+29,y+28,4,4,2,0x8bd8ad);
        bool special=holiday!=holidayDates.end();
        if(on)p.box(x+8,y,28,28,14,accent);
        if(special)p.box(x+17,y+28,5,4,2,0xFFAC74);
        p.text(to_wstring(d),x,y,44,28,13,on?night:special?0xFFAC74:white,true,on||special);
    }
    p.box(18,76,308,1,0,white,.1f);
    int step=312/opt.clockCount;
    for(int i=0;i<opt.clockCount;i++){
        float x=20+step*i;
        p.text(compact(opt.city[i],step/8),x,8,step-8,22,12,dim);
        p.text(zoneNow(i),x,28,step-8,34,22,white,false,true);
    }
    if(popHeight>360){
        p.box(18,350,308,1,0,white,.12f);
        if(appointments.empty())p.text(L"No events for this day",18,361,308,35,13,dim,true);
        int countRows=max(1,(popHeight-372)/26);
        agendaScroll=clamp(agendaScroll,0,max(0,(int)appointments.size()-countRows));
        for(int i=0;i<countRows&&i+agendaScroll<(int)appointments.size();i++){
            auto& e=appointments[agendaScroll+i];int y=359+i*26;
            bool special=e.start.size()==8&&holidayDates.contains(e.start)&&holidayDates.at(e.start)==e.title;
            p.text(special?L"Holiday":e.start.size()>8?e.start.substr(8,2)+L":"+e.start.substr(10,2):L"All day",20,y,60,26,12,special?0xFFAC74:dim);
            bool cloud=!e.calendarKey.empty();
            p.text(compact(e.title,cloud?30:35),82,y,cloud?220:239,26,13,white);
            if(cloud)p.box(312,y+9,8,8,4,e.color);
        }
    }
}
#include "Stacks.h"
Str shortcutName(int i){
    if(!validGroup(activeFolder)||i<0||i>=int(stacks::paths().size()))return {};
    if(stacks::linked())return PathFindFileNameW(stacks::paths()[i].c_str());
    auto& path=folderApps()[i];auto& names=folders[activeFolder].aliases;
    return names.contains(path)?names.at(path):dockName(path);
}
void folderHint(){
    if(test||!tip||panel!=TOOLS||toolHover<0||toolHover>=int(stacks::paths().size()))return;
    auto text=shortcutName(toolHover);
    Ptr<IDWriteTextFormat> fmt;Ptr<IDWriteTextLayout> line;DWRITE_TEXT_METRICS m{};
    if(FAILED(dw->CreateTextFormat(L"Segoe UI",nullptr,DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,12,L"en-US",&fmt))||
        FAILED(dw->CreateTextLayout(text.c_str(),UINT(text.size()),fmt.Get(),4096,30,&line))||FAILED(line->GetMetrics(&m)))return;
    int width=min(int(screenW/dpi)-8,int(ceil(m.width))+26);
    POINT pt{};GetCursorPos(&pt);
    int x=clamp(int(pt.x)-px(width)/2,2,max(2,screenW-px(width)-2));
    int y=pt.y+px(20);if(y+px(32)>bottom)y=pt.y-px(40);
    tooltip.draw(width,32,[&](Paint& p){
        p.glass(1,1,width-2,30,9,.93f);
        p.text(text,6,0,width-12,32,12,white,true);
    });
    check(comp->Commit());
    SetWindowPos(tip,HWND_TOPMOST,x,y,px(width),px(32),SWP_NOACTIVATE|SWP_SHOWWINDOW);
}
int toolIndex(int x,int y){
    for(int i=0;i<int(stacks::paths().size());i++){auto r=stacks::cell(i);if(PtInRect(&r,{x,y}))return i;}return -1;
}
RECT shortcutMenuBox(){
    int x=folderMenu%4<2?143:12,y=clamp(int(stacks::cell(folderMenu).top),6,max(6,popHeight-87));
    return {x,y,x+189,y+78};
}
void folder(Paint& p){
    if(!validGroup(activeFolder))return;
    p.text(audioLabel(folders[activeFolder].name,17),20,9,187,36,17,white,false,true);
    p.glyph(0xE8FD,230,28,16,accent);
    p.glyph(0xE70F,270,28,15,dim);
    if(!stacks::linked()&&folderApps().size()<12)p.glyph(0xE710,315,28,16,accent);
    if(stacks::paths().empty())p.text(stacks::loading?L"Reading folder…":stacks::linked()?L"No items available":L"Use + to add an app",10,53,324,35,14,dim,true);
    for(int i=0;i<(int)stacks::paths().size();i++){
        float x=12+80*(i%4),y=53+78*(i/4);
        float t=motion::enabled&&folderOpened?clamp((float(GetTickCount64()-folderOpened)-motion::scaledDuration(i*10.f))/motion::scaledDuration(180.f),0.f,1.f):1.f;
        float lift=shortcutHover[i].display(i==toolHover?1.f:0.f,false,115);
        if(t<1){motion::request();y+=10*(1-t)*(1-t)*(opt.dockEdge==ABE_TOP?-1:1);}
        if(stacks::mode()){
            auto r=stacks::cell(i);int a=r.left,b=r.top;
            p.box(a,b,r.right-a,32,9,white,.042f+.10f*lift);
            paintFolderIcon(p,stacks::paths()[i],a+9,b+5,22);
            p.text(compact(shortcutName(i),stacks::mode()==2?28:37),a+40,b,r.right-a-47,32,13,white);continue;
        }
        p.box(x+2,y,76,72,12,white,.105f*lift);
        float size=36+3*lift-6*(1-t)*(1-t);
        paintFolderIcon(p,stacks::paths()[i],x+40-size/2,y+25-size/2-lift,size);
        Str s=shortcutName(i);if(s.size()>10)s=s.substr(0,8)+L"…";
        p.text(s,x+1,y+45,78,24,12,white,true);
    }
    if(folderMenu>=0){
        auto r=shortcutMenuBox();int x=r.left,y=r.top;
        p.glass(x,y,189,78,13,1.f);
        for(int j=0;j<2;j++){
            auto m=motion::pointer;
            bool over=m.x>=x&&m.x<x+189&&m.y>=y+39*j&&m.y<y+39*(j+1);
            p.box(x+4,y+4+j*37,181,33,9,j?0xFF7373:white,folderMenuHover[j].display(over?.14f:0.f));
        }
        p.glyph(0xE70F,x+21,y+21,14);p.text(L"Rename shortcut…",x+40,y+3,145,36,13);
        p.box(x+12,y+39,165,1,0,white,.09f);
        p.glyph(0xE74D,x+21,y+58,14,0xFFA7A7);p.text(L"Remove from folder",x+40,y+40,145,35,13,0xFFB4AE);
    }
}
#include "WeatherPanel.h"
#include "AIUsage.h"
#include "Floating.h"
void invalidateForecast(){
    auto& f=floating::forecast;
    if(f.win&&IsWindowVisible(f.win)&&!f.collapsed)f.paint();
}
namespace agenda {void redraw(){drawPanel();if(floating::dates.win)floating::dates.paint();}}
int panelTarget(int area){return panel==CENTER?10:panel==INBOX?11:area;}
float panelRadius(){
    switch(panel){
    case PREFS:return 20;
    case START_APPS:case FORECAST:return 21;
    case CAPTURE_VIEW:case AIUSAGE:case CENTER:case POWER_LIST:return 19;
    default:return 17;
    }
}
void paintPanel(Paint& p){
    p.component=panelTarget(p.area);
    bool secondary=companion::opened||(panel==START_APPS&&companion::display&&navigation::startMonitor==companion::display);
    p.light=plusui::isLight(secondary)&&(panel==START_APPS||panel==PREFS||panel==CENTER||panel==CALENDAR||panel==MIX||panel==RETICLE||panel==FORECAST||panel==AIUSAGE||panel==CAPTURE_VIEW||panel==POWER_LIST);
    if(panel==RETICLE){
        crosshair::paint(p);
        if(aimPanel::moved){
            p.box(214,94,110,30,9,0x1ffffff,.12f);
            p.text(L"Reset position",214,94,110,30,12,0x1ffffff,true,true);
        }
        return;
    }
    if(panel==AIUSAGE){ai::paint(p,true);return;}
    if(panel==FORECAST){forecastPanel(p);return;}
    if(panel==PLAYER){mini::paint(p);return;}
    if(panel==PREFS){settingsUI(p);return;}
    if(panel==START_APPS){launcher::paint(p);return;}
    p.glass(1,1,342,popHeight-2,panelRadius(),clamp(tint(),.82f,.93f));

    if(panel==MIX)mixer(p);else if(panel==CALENDAR)calendar(p);else if(panel==TOOLS)folder(p);
    else if(panel==CENTER)centerUI(p);else if(panel==ENERGY)powerUI(p);
    else if(panel==INBOX)inboxUI(p);else if(panel==TRAY)trayUI(p);
    else if(panel==CAPTURE_VIEW)captureUI::paint(p);
    else if(panel==RECORDING)recorder::paint(p);else if(panel==POWER_LIST)powerMenu::paint(p);else if(panel==BT_LIST)blue::paint(p);
    else if(panel==WIFI_LIST)wifiUI(p);else if(panel==COMMANDS)commandUI(p);
}
void repaintIcons(const vector<IconKey>& changed){
    auto dirty=[&](const IconKey& key){return find(changed.begin(),changed.end(),key)!=changed.end();};
    auto folderDirty=[&](const Str& path){return dirty({path,nullptr})||dirty(folderIconKey(path));};
    bool painted=false;
    for(size_t i=0;i<items.size()&&i<sprites.size();++i){
        auto& it=items[i];
        bool redraw=it.kind==APP&&dirty(appIconKey(it));
        if(it.kind==FOLDER&&validGroup(it.group)){
            auto& paths=folders[it.group].apps;
            redraw=any_of(paths.begin(),paths.begin()+min(size_t(4),paths.size()),folderDirty);
        }
        if(!redraw)continue;
        sprites[i].draw(tileWidth(it),70,[&](Paint& p){paintItem(p,it);},dockFactor());
        painted=true;
    }
    if(painted)check(comp->Commit());
    if(panel==TOOLS&&validGroup(activeFolder)&&any_of(stacks::paths().begin(),stacks::paths().end(),folderDirty))drawPanel();
}
namespace prefsFrame {
PCWSTR section(){return companion::opened?L"SettingsSecondary":L"SettingsPrimary";}
float scale(){return companion::opened?companion::popupScale:dpi;}
int read(PCWSTR k,int fallback){
    return test?fallback:int(GetPrivateProfileIntW(section(),k,fallback,settings.c_str()));
}
void init(){
    SetWindowLongPtrW(pop,GWL_STYLE,GetWindowLongPtrW(pop,GWL_STYLE)|WS_THICKFRAME);
    int room=companion::opened?int((companion::monitor.right-companion::monitor.left-8)/scale()):int(screenW/dpi)-8;
    prefsW=clamp(read(L"Width",808),658,clamp(room,658,3840));
    prefsH=clamp(read(L"Height",852),380,clamp(settingsRoom(),380,maxPrefsHeight));
}
void save(){
    if(test)return;
    RECT r{};GetWindowRect(pop,&r);
    auto put=[](PCWSTR k,int value){WritePrivateProfileStringW(section(),k,to_wstring(value).c_str(),settings.c_str());};
    put(L"X",r.left);put(L"Y",r.top);put(L"Width",prefsWidth());put(L"Height",prefsHeight());
}
void position(int x,int y,int width,int height){
    if(companion::opened){
        auto rect=companion::popupBounds(width,height);x=rect.left;y=rect.top;
    }
    int w=lround(width*scale()),h=lround(height*scale());
    x=read(L"X",x);y=read(L"Y",y);
    MONITORINFO mi{sizeof(mi)};
    GetMonitorInfoW(MonitorFromPoint({x+w/2,y+h/2},MONITOR_DEFAULTTONEAREST),&mi);
    auto area=mi.rcWork;
    x=clamp(x,int(area.left),max(int(area.left),int(area.right)-w));
    y=clamp(y,int(area.top),max(int(area.top),int(area.bottom)-h));
    SetWindowPos(pop,HWND_TOPMOST,x,y,w,h,SWP_NOACTIVATE|SWP_FRAMECHANGED);
}
}
void renderPanel(bool commit){
    outputs::Scope context(outputs::panelOwner);
    if(panel==NONE)return;
    int width=panel==START_APPS?launcher::width():panel==PREFS?prefsWidth():popWidth;
    int h=panel==AIUSAGE?294:panel==PLAYER?mini::playerHeight(false):panel==PREFS?prefsHeight():extraHeight()?extraHeight():panel==MIX?mixerH():panel==CALENDAR?((opt.calendar.empty()&&agenda::calendars.empty()&&!opt.holidays&&!sticky::hasDates())?360:clamp((int)((screenH-top-barHeightPx())/dpi)-12,400,476)):stacks::height();
    if(h!=popHeight){
        if(companion::opened&&panel!=RETICLE&&panel!=PREFS)companion::fitPopup(width,h);
        popHeight=h;
        int x=screenW-px(popWidth+8),y=top+barHeightPx()+px(6);
        if(panel==START_APPS){
            x=launcher::originX(width);y=launcher::originY(h);
        }else if(panel==PREFS){x=(screenW-px(width))/2;y=max(y,(screenH-px(h))/2);}
        else if(panel==COMMANDS){
            x=menuPoint.x-px(14);
            bool fromDock=menuPoint.y>screenH/2;
            int request=fromDock?int(menuPoint.y)-px(h+3):int(menuPoint.y);
            y=clamp(request,top+barHeightPx()+px(4),max(top+barHeightPx()+px(4),screenH-px(h+8)));
        }else if(dockWidget>=0||panel==TOOLS){
            auto folderIt=find_if(items.begin(),items.end(),[](const Item& i){return dockWidget>=0?i.path==widgetPins[dockWidget].path:panel==START_APPS?i.path==startTarget:i.kind==FOLDER&&i.group==activeFolder;});
            // A dock may lose its last item while a widget or folder is open.
            float along=folderIt==items.end()?shelfWidth*.5f:slot(int(folderIt-items.begin()));
            auto anchor=byDock(dxp(along),px(width),px(h));x=anchor.x;y=anchor.y;
        }else{
            int id=panel==POWER_LIST?ui::PowerMenu:panel==PLAYER?ui::Music:panel==MIX?ui::Volume:panel==CALENDAR?ui::Clock:panel==ENERGY?ui::Power:
                panel==WIFI_LIST?ui::WifiButton:panel==BT_LIST?ui::BluetoothButton:panel==RETICLE?ui::ToolReticle:panel==CAPTURE_VIEW?ui::CaptureWidget:panel==AIUSAGE?ui::Limits:panel==FORECAST?ui::Weather:panel==INBOX?ui::Bell:panel==TRAY?ui::Tray:ui::Controls;
            for(auto& box:widgetBoxes)if(box.id==id){
                auto anchor=byBar(bx(box.x+box.w/2),px(width),px(h));x=anchor.x;y=anchor.y;
            }
        }
        if(panel==START_APPS){
            SetWindowPos(pop,HWND_TOPMOST,x,y,startDisplay::pixels(width),startDisplay::pixels(h),SWP_NOACTIVATE);
        }else if(panel==RETICLE){
            POINT anchor{x,y};
            if(companion::opened){auto r=companion::popupBounds(width,h);anchor={r.left,r.top};}
            aimPanel::place(anchor);
        }else if(panel==PREFS)prefsFrame::position(x,y,width,h);
        else if(dockScreen::secondary&&(dockWidget>=0||panel==TOOLS)){
            SetWindowPos(pop,HWND_TOPMOST,x,y,px(width),px(h),SWP_NOACTIVATE);
        }else if(panel==COMMANDS&&dockScreen::secondary&&PtInRect(&dockScreen::other,menuPoint)){
            auto a=dockArea();
            auto left=clamp<LONG>(menuPoint.x-px(14),a.left,max(a.left,a.right-px(width)));
            auto above=menuPoint.y+px(h)>a.bottom?menuPoint.y-px(h):menuPoint.y;
            SetWindowPos(pop,HWND_TOPMOST,left,max(a.top,above),px(width),px(h),SWP_NOACTIVATE);
        }else if(companion::opened){
            auto r=companion::popupBounds(width,h);
            SetWindowPos(pop,HWND_TOPMOST,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOACTIVATE);
        }else SetWindowPos(pop,HWND_TOPMOST,clamp(x,0,max(0,screenW-px(width))),y,px(width),px(h),SWP_NOACTIVATE);
    }
    float units=aimPanel::scale(companion::opened?companion::popupScale:startDisplay::scale());
    fly.draw(width,h,[=](Paint& p){
        p.panelFrame(lround(width*units),lround(h*units),units);
        p.area=panel==PREFS?personal::Settings:panel==START_APPS?personal::Launcher:personal::Panels;paintPanel(p);motion::ripple(p);},units/dpi);
    playerSong.start=151;playerSong.width=panel==PLAYER?177:0;
    playerSong.update(false,fly,companion::opened?companion::popupScale/dpi:1.f,true);
    if(commit)check(comp->Commit());
}
void drawPanel(){
    renderPanel(true);
    outputs::Scope primary(static_cast<outputs::Surface*>(nullptr));
    if(preferencesWindow::visible())preferencesWindow::paint();
}
bool beginStart(HMONITOR target);
bool fromBarIcon=false;
void showPanel(PanelType type,int widget,bool navigation,HMONITOR startOn){
    if(type==TOOLS&&!validGroup(activeFolder))return;
    if(type==PREFS){openPrefs();return;}
    static POINT origin{};
    bool opening=panel==CENTER&&navigation,returning=type==CENTER&&navigation;
    if(opening){
        float units=companion::opened?companion::popupScale:dpi;
        origin={LONG(lround(motion::touchX*units)),LONG(lround(motion::touchY*units))};
        ClientToScreen(pop,&origin);
    }
    centerChild=opening;
    bool shared=(opening||returning)&&motion::enabled&&design::intensity;
    bool nested=panel!=NONE&&companion::opened&&GetForegroundWindow()==pop&&
        (opening||type==RECORDING||type==WIFI_LIST||type==BT_LIST||type==PREFS||(type==CENTER&&(returning||panel==WIFI_LIST||panel==BT_LIST||panel==RECORDING)));
    bool second=type!=START_APPS&&(nested||companion::invoking);
    int direction=panelDirection(panel,type,navigation);
    if(opening&&widget<0)widget=dockWidget;
    bool same=panel==type&&widget==dockWidget&&outputs::panelOwner==(outputs::extra()?dock:nullptr)&&(type==START_APPS?startDisplay::same(startOn):companion::opened==second);
    bool switching=panel!=NONE&&!same;
    hidePanel(switching);if(same)return;
    outputs::panelOwner=outputs::extra()?dock:nullptr;
    if(type==START_APPS&&!test&&!beginStart(startOn)){ShowWindow(pop,SW_HIDE);return;}
    dockWidget=widget;
    companion::opened=second;
    if(second&&!test)companion::popupScale=companion::basePopupScale;
    panel=type;monthDelta=audioStart=popHeight=0;
    if(type==CENTER||type==ENERGY){powerStatus.clear();powerInfo();if(type==CENTER){switches::refresh();controlHint.clear();brightness();radios();readNetworkName();readBluetoothNames();}}
    if(type==CENTER){scanTray(true);samplePC(true);if(!test){enumeratePorts();center::readVolume();utility::microphone(false);}}
    if(type==RECORDING){recorder::message.clear();recorder::desktop=true;recorder::mic=false;}
    if(type==BT_LIST){blue::searching=false;blue::scroll=0;if(blue::pendingId.empty()&&!blue::busy)blue::status.clear();controlHint.clear();blue::refresh();radios();}
    if(type==TOOLS){
        stacks::load();folderOpened=GetTickCount64();
        for(auto& s:shortcutHover)s={};
        for(auto& s:folderMenuHover)s={};
    }
    if(type==PREFS)prefsFrame::init();
    if(type==START_APPS)launcher::start();
    if(type==PLAYER)mini::start();
    if(type==TRAY){trayScroll=0;scanTray(false,true);}
    if(type==WIFI_LIST){radios();readNetworkName();selectedWifi.clear();networkScroll=0;queryNetworks();SetTimer(pop,29,6500,nullptr);}
    if(type==CALENDAR){agenda::refreshIfDue();syncHolidays();chosenDay=agendaScroll=0;}
    if(type==INBOX){closeToast();if(!notifyPaused&&permission!=NoticeAccess::Pending)connectNotices(false);scrollNotices=0;noticeOpen=true;markSeen();readAlerts();}
    drawBar();
    if(panel==MIX){deviceMessage.clear();enumeratePorts();scanAudio();SetTimer(pop,2,1250,nullptr);SetTimer(pop,30,33,nullptr);}
    renderPanel(false);
    fly.visual->SetOffsetX(0.f);
    int effect=studioPrefs::effect;
    Ptr<IDCompositionEffectGroup> fade;
    if(!shared&&design::intensity&&motion::enabled&&SUCCEEDED(comp->CreateEffectGroup(&fade))){
        fade->SetOpacity(tween(effect==1?.3f:effect==4?0.f:.74f,1,panel==COMMANDS?.09f:.14f).Get());
    }
    fly.visual->SetEffect(fade.Get());
    if(!motion::enabled||!design::intensity||effect==4){fly.visual->SetOffsetY(0.f);fly.visual->SetTransform(static_cast<IDCompositionTransform*>(nullptr));}
    else if(panel==COMMANDS){
        fly.visual->SetTransform(static_cast<IDCompositionTransform*>(nullptr));
        fly.visual->SetOffsetY(tween(float(px(-4)),0,.09f).Get());
    }else if(shared){
        Ptr<IDCompositionScaleTransform> transform;check(comp->CreateScaleTransform(&transform));
        POINT pivot=origin;ScreenToClient(pop,&pivot);
        transform->SetCenterX(float(pivot.x));
        transform->SetCenterY(float(pivot.y));
        float strength=design::intensity/100.f;
        auto k=tween(1+(returning?.13f:-.56f)*strength,1.f,.21f);
        transform->SetScaleX(k.Get());transform->SetScaleY(k.Get());
        fly.visual->SetOffsetY(0.f);fly.visual->SetTransform(transform.Get());
    }else if(panel==START_APPS&&effect==0){
        fly.visual->SetTransform(static_cast<IDCompositionTransform*>(nullptr));
        fly.visual->SetOffsetY(tween(float(startDisplay::pixels(startDisplay::current.edge==ABE_TOP?-9:9)),0,.135f).Get());
    }else if(dockWidget>=0||panel==TOOLS){
        Ptr<IDCompositionScaleTransform> zoomIn;
        check(comp->CreateScaleTransform(&zoomIn));
        RECT bounds{},base{};GetWindowRect(pop,&bounds);GetWindowRect(dock,&base);
        float pivot=px(popWidth/2.f);
        for(int i=0;i<int(items.size());i++)if(dockWidget>=0?items[i].path==widgetPins[dockWidget].path:panel==START_APPS?items[i].path==startTarget:items[i].kind==FOLDER&&items[i].group==activeFolder)
            pivot=clamp(float(base.left-bounds.left)+sprites[i].x1+dxp(shelfui::pivot(items[i])),0.f,float(px(popWidth)));
        if(dockSide()){pivot=opt.dockEdge==ABE_LEFT?0:px(popWidth);}
        zoomIn->SetCenterX(pivot);zoomIn->SetCenterY(dockSide()?px(popHeight/2):opt.dockEdge==ABE_TOP?0:float(px(popHeight)));
        auto scale=settle(personal::morph?.16f:effect==2?.72f:effect==3?.46f:.88f);
        zoomIn->SetScaleX(scale.Get());zoomIn->SetScaleY(personal::morph?settle(.09f).Get():scale.Get());
        fly.visual->SetTransform(zoomIn.Get());
        fly.visual->SetOffsetY(tween(float(px(opt.dockEdge==ABE_TOP?-9:9)),0,.18f).Get());
    }else if(personal::morph&&fromBarIcon&&!navigation&&panel!=START_APPS&&panel!=PREFS){
        RECT bounds{};GetWindowRect(pop,&bounds);
        POINT pt{};GetCursorPos(&pt);
        Ptr<IDCompositionScaleTransform> grow;check(comp->CreateScaleTransform(&grow));
        float x=clamp(float(pt.x-bounds.left),0.f,float(fly.width));
        float y=clamp(float(pt.y-bounds.top),0.f,float(fly.height));
        grow->SetCenterX(x);grow->SetCenterY(y);
        grow->SetScaleX(settle(.18f).Get());grow->SetScaleY(settle(.09f).Get());
        fly.visual->SetOffsetY(0.f);fly.visual->SetTransform(grow.Get());
    }else{
        float scale=aimPanel::scale(second?companion::popupScale:startDisplay::scale());
        int edge=panel==START_APPS?startDisplay::current.edge:displays::edge(second);
        float dx=direction?direction*20:edge==ABE_RIGHT?12:edge==ABE_LEFT?-12:0;
        float dy=direction?0:edge==ABE_BOTTOM?12:edge==ABE_TOP?-12:0;
        fly.visual->SetOffsetX(tween(dx*scale,0,.16f).Get());
        fly.visual->SetOffsetY(tween(dy*scale,0,.16f).Get());
        Ptr<IDCompositionScaleTransform> zoomIn;check(comp->CreateScaleTransform(&zoomIn));
        zoomIn->SetCenterX(panel==START_APPS?fly.width*.5f:(panel==PREFS?prefsWidth():popWidth)*.5f*scale);
        zoomIn->SetCenterY(panel==START_APPS?fly.height*.5f:edge==ABE_BOTTOM?float(fly.height):0.f);
        auto grow=settle(effect==2?.8f:effect==3?.58f:direction?.99f:.956f);
        zoomIn->SetScaleX(grow.Get());zoomIn->SetScaleY(effect==3?tween(.10f,1.f,.25f).Get():grow.Get());fly.visual->SetTransform(zoomIn.Get());
    }
    check(comp->Commit());
    if(!test){ShowWindow(pop,SW_SHOW);SetForegroundWindow(pop);SetFocus(pop);}
}
void toggleTray(){
    hidePanel();
    if(opt.nativeTray){activateTray({});return;}
    trayExpanded=!trayExpanded;
    trayFirst=0;
    if(trayExpanded){
        // A paused replacement leaves Explorer in charge of native overflow.
        // Read existing UIA hosts, but don't invoke its chevron for discovery.
        scanTray(false,!wantTaskbar||replaceBar);
        SetTimer(bar,35,2500,nullptr);
    }
    else{KillTimer(bar,35);cancelTrayDiscovery();}
    drawBar();
}
void click(Button what){
    struct Origin{Origin(){fromBarIcon=true;}~Origin(){fromBarIcon=false;}} origin;
    hideTip();
    if(what==CAPTUREBUTTON){showPanel(CAPTURE_VIEW);return;}
    if(what==SHELFBUTTON){hidePanel();floating::open(SHELFVIEW);return;}
    if(what>=REGISTRY0&&what<BADGE0){widgets::invoke(widgets::indexBar(ui::NightLight+int(what)-REGISTRY0));return;}
    if(what>=UTILITY0&&what<REGISTRY0){utility::perform(tiles::Cpu+int(what)-UTILITY0);return;}
    if(what==NETWORKBUTTON){showPanel(WIFI_LIST);return;}
    if(what==RADIOBUTTON){showPanel(BT_LIST);return;}
    if(what==STOPRECORD){hidePanel();recorder::requestStop();return;}
    if(what==TASKVIEW){hidePanel();sendKey(VK_TAB,true);return;}
    if(what==PICKCOLOR){picker::start();return;}
    if(what==SESSIONMENU){showPanel(POWER_LIST);return;}
    if(what==EJECTDEV){hidePanel();if(ejectItem.eject)activateTray(ejectItem);return;}
    if(what==FRONTAPP){titleActions();return;}
    if(what==LYRICBUTTON){floating::open(LYRICVIEW);return;}
    if(what==SONGTEXT){showPanel(PLAYER);return;}
    if(what==CLIMATE){if(opt.location.empty())openPrefs(6);else showPanel(FORECAST);return;}
    if(what==PCSTATUS){openPrefs(7);return;}
    if(what==DEVICES){openPrefs(8);return;}
    if(what==USAGE_BUTTON){showPanel(AIUSAGE);localData(false,true);return;}
    if(what==CAPTUREINFO){openPrefs(1);return;}
    if(what==ZONES){showPanel(CALENDAR);return;}
    if(what==ARROW){if(islandActive()&&!companion::invoking)showPanel(TRAY);else toggleTray();return;}
    if(what>=PIN0){
        int i=slotIndex(what);if(i<0)return;
        auto item=slots[i];hidePanel();activateTray(item);return;
    }
    if(what==CLOCK){showPanel(CALENDAR);return;}
    if(what==SOUND){showPanel(MIX);return;}
    if(what==BELL||what==QUICK||what==POWER){
        showPanel(what==BELL?INBOX:what==QUICK?CENTER:what==POWER?ENERGY:TRAY);return;
    }
    hidePanel();
    switch(what){
        case OPTIONS:if(islandActive())openPrefs();else menu(-2);break;
        case PREVIOUS:syncTrack(1);break;
        case PLAY:syncTrack(2);break;
        case NEXT:syncTrack(3);break;

        default:break;
    }
}
void panelClick(int x,int y){
    motion::touch(x,y);
    if(panel==RETICLE){crosshair::click(x,y);return;}
    if(panel==AIUSAGE){if(y<52&&x>278)openPrefs(9);else if(y>=243&&x<170)localData(false,true);else if(y>=243){hidePanel();run(studioPrefs::urls[studioPrefs::provider]);}return;}
    if(panel==FORECAST){forecastClick(x,y);return;}
    if(panel==START_APPS){launcher::down(x,y-launcher::header);return;}
    if(panel==BT_LIST){blue::click(x,y);return;}
    if(panel==CAPTURE_VIEW){captureUI::click(x,y);return;}
    if(panel==RECORDING){recorder::click(x,y);return;}
    if(panel==POWER_LIST){powerMenu::click(x,y);return;}
    if(panel==PLAYER){mini::clickAt(x,y);return;}
    if(panel==PREFS){settingsClick(x,y);return;}
    if(panel==COMMANDS){int i=commandAt(y);if(i>=0)dispatch(commands[i].id);return;}
    if(panel==WIFI_LIST){wifiClick(x,y);return;}
    if(panel>=CENTER){extraClick(x,y);return;}
    if(panel==TOOLS){
        if(folderMenu>=0){
            auto r=shortcutMenuBox();int i=exchange(folderMenu,-1);
            if(PtInRect(&r,{x,y})&&i<int(folderApps().size())){
                Str path=folderApps()[i];int folder=activeFolder;
                if(y<r.top+39){
                    NameDialog data{shortcutName(i),true,L"Rename shortcut"};drawPanel();
                    if(inputName(data)&&validGroup(folder)){
                        auto& names=folders[folder].aliases;
                        if(data.text==dockName(path))names.erase(path);else names[path]=data.text;
                        persist();
                    }
                }else{
                    auto& apps=folders[folder].apps;
                    folders[folder].aliases.erase(path);apps.erase(apps.begin()+i);persist();rebuild(true);
                }
            }
            toolHover=-1;drawPanel();return;
        }
        int i=toolIndex(x,y);
        if(i>=0){auto path=stacks::paths()[i];hidePanel();run(path);}
        else if(x>=210&&x<248&&y<50){stacks::options();}
        else if(x>=248&&x<=286&&y<50){hideTip();nameFolder(true);}
        else if(!stacks::linked()&&x>286&&y<50&&folderApps().size()<12){hideTip();pickTarget(activeFolder);}
    }else if(panel==CALENDAR){monthClick(x,y);
    }else if(panel==MIX){
        if(y<45&&x>287){if(centerChild)navigatePanel(CENTER);else hidePanel();return;}
        mixerClick(x,y);
        drawPanel();
    }
}
