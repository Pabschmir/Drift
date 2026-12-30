#include "Bindings.h"
#include "DoubleClick.h"
namespace preferencesWindow {
    HWND window=nullptr;bool pinned=false;
    void open();void close();void paint();void finish();
    bool visible(){return window&&IsWindowVisible(window);}
}
int prefsW=0,prefsH=0;
bool adjustingPrefs=false;
constexpr int maxPrefsHeight=2160;
int prefsExtra(){return prefsW?prefsW-658:clamp(int(screenW/dpi)-690,0,150);}
int prefsWidth(){return 658+prefsExtra();}
struct SettingsOffset{
    Paint& p;D2D1::Matrix3x2F original;
    SettingsOffset(Paint& p,int dx):p(p){
        p.dc->GetTransform(&original);
        p.dc->SetTransform(D2D1::Matrix3x2F::Translation(float(dx),0)*original);
    }
    ~SettingsOffset(){p.dc->SetTransform(original);}
};
int page=0,pageScroll=0,settingsHover=-1;
int settingsRoom();
int prefsHeight(){return prefsH?prefsH:clamp(settingsRoom(),380,852);}
constexpr int rowTop=92, rowPitch=54, rowHeight=50;
Str prefQuery;
bool advancedType=false;
int editSymbol=0;
const vector<Str> symbolPacks={L"Adaptive",L"Outline",L"Filled",L"Windows"};
int navScroll=0,sliderOffset=0;
bool visualPage(){return prefQuery.empty()&&(page==1||page==2||page==15||page==13)&&prefsHeight()>=570;}
int contentTop(){return rowTop+(visualPage()?83:0);}
int columns(){return prefsExtra()>=477&&prefQuery.empty()?2:1;}
int columnStep(){return (445+prefsExtra())/columns();}
int columnExtra(){return columnStep()-445;}
int pageRows(){return columns()*max(1,(prefsHeight()-contentTop()-33)/rowPitch);}
int settingsRowAt(int x,int y){
    return layoutCore::drift_settings_hit(x-201,y-contentTop(),columnStep(),columns(),rowPitch,rowHeight,pageRows());
}
const wchar_t* pages[]={L"General",L"Desktop bar",L"Dock & taskbar",L"Clocks & calendar",L"Media",L"Notifications",L"Weather",L"PC monitor",L"Wireless devices",L"AI usage",L"System tray",L"Start & search",L"Quick tools",L"Layouts & profiles",L"Updates",L"Appearance",L"Keybinds",L"Advanced"};
const wchar_t* captions[]={L"Manage startup, gaming mode and recent changes.",L"Turn on a widget to choose where it appears.",L"Choose when the dock appears and how it behaves.",L"Use Windows time zones and a local or synced .ics file.",L"Start playing something to see the app here.",L"Manage Windows sync, banners and unread indicators.",L"Conditions from Open-Meteo refresh every 30 minutes.",L"Live readings while this page or its widget is open.",L"Battery readings marked Last may be out of date.",L"Account limits · Codex or a linked local usage feed.",L"Choose how the tray opens and how icons respond.",L"Customize the launcher and its search results.",L"Open tools here or type > in Start for more commands.",L"Save layouts and choose window zones for each screen.",L"Drift 0.10.3   ·   Release notes, updates and recovery.",L"Preview changes here. Click a slider value to reset it.",L"Click a row, then use Ctrl or Alt + a key. Delete clears it.",L"Diagnostics, performance and recovery for this PC."};
constexpr wchar_t pageIcon[]={0xE713,0xE737,0xE7F4,0xE787,0xE8D6,0xEA8F,0xE706,0xE9D9,0xE702,0xE756,0xE74A,0xE721,0xE90F,0xE8A9,0xE895,0xE790,0xE765,0xE9F5};
constexpr int navOrder[]={0,5,8,14,17,15,1,2,10,13,11,16,12,4,3,6,7,9};
struct NavGroup{int first;const wchar_t* label;};
constexpr NavGroup groupsNav[]={{0,L"SYSTEM"},{5,L"DESKTOP & STYLE"},
    {10,L"SEARCH & TOOLS"},{13,L"WIDGETS"}};
enum PreferenceId {ThemeChoice=85, AccentChoice=204, ResetStyle, DockAlerts, RevealAlerts, RecentChanges, SearchPlacement, CaptureApp, WeatherDock, OpenNotes, OpenConverter, AutoGaming, GameExe, IslandMode, BarLyrics, OnlineLyrics, DoubleAction, DoubleDetail, ScrollVolume, OpenLabels};
bool placeDockPin(const Str&,int);
void completeDockEdit();
constexpr int pageCount=int(size(navOrder));
static_assert(size(pages)==pageCount&&size(captions)==pageCount&&size(pageIcon)==pageCount);
struct SettingRow{int id;Str title,value;bool toggle=false,on=false;};
vector<SettingRow> rows;
bool atLogin=false,editingSecond=false;
struct Change {int target,id;Str title;bool second;};
deque<Change> changes;
void rememberChange(int id,const Str& title){
    bool second=page==1&&editingSecond;
    erase_if(changes,[&](const Change& c){return c.target==page&&c.id==id&&c.second==second;});
    changes.push_front({page,id,title,second});
    if(changes.size()>10)changes.pop_back();
}
Str zoneTitle(const Str& s){auto i=s.find(L" Standard Time");return i!=Str::npos?s.substr(0,i):s;}
Str pcStatus(){return L"CPU "+percentText(stats.cpu)+L"   RAM "+percentText(stats.ram);}
Str sessionName(Str s){
    if(s.empty())return L"Automatic";
    auto app=shelfui::mediaToken(s);
    if(app==L"amazonmusic")return L"Amazon Music";
    if(app==L"zen")return L"Zen Browser";
    if(app==L"msedge")return L"Microsoft Edge";
    if(app==L"chrome")return L"Google Chrome";
    if(app==L"firefox")return L"Firefox";
    if(s==track.source&&!track.sourceName.empty()&&track.sourceName!=s)return track.sourceName;
    if(s.size()>=12&&all_of(s.begin(),s.end(),[](wchar_t c){return iswxdigit(c)!=0;}))return L"Browser";
    auto b=s.find(L'!');if(b!=Str::npos)s.resize(b);
    if((b=s.rfind(L'_'))!=Str::npos&&s.size()-b>=13)s.resize(b);
    if((b=s.rfind(L'\\'))!=Str::npos)s=s.substr(b+1);
    return s;
}
Str zoneLabel(int id){
    if((editingSecond?opt.secondEdge%2==0:barSide())&&(id==1||id==3))return id==1?L"Top":L"Bottom";
    return ui::sides[id];
}
void buildRows(){
    rows.clear();
    auto row=[](int id,Str k,Str v=L""){rows.push_back({id,k,v});};
    auto toggle=[](int id,Str k,bool flag){rows.push_back({id,k,L"",true,flag});};
    auto sizeVal=[](int i){return to_wstring(i)+L"%";};
    auto& widgets=page==1&&editingSecond?opt.secondWidgets:opt.widgets;
    auto gesture=[&]{
        using namespace doubleClick;
        row(DoubleAction,L"Double-click action",names[action]);
        if(action==Switch)row(DoubleDetail,L"Desktop direction",directions[direction]);
        if(action==Open)row(DoubleDetail,L"App, path or URL",target);
        if(action==Shortcut)row(DoubleDetail,L"Keyboard shortcut",shortcut);
    };
    namespace a=appearance;
    if(page==17){
        row(0,L"Version",L"0.10.3");
        row(0,L"Displays",to_wstring(GetSystemMetrics(SM_CMONITORS)));
        row(0,L"System scaling",sizeVal(int(lround(dpi*100))));
        row(0,L"Notification sync",notifyEnabled?L"Connected":noticeStatus);
        row(0,L"Audio outputs",to_wstring(ports[0].size()));
        toggle(86,L"Reduce motion",plusui::reduced);
        row(90,L"Back up layout",L"Save…");
        row(91,L"Restore layout",L"Browse…");
        row(97,L"Roll back Drift",L"Previous version");
        row(a::RestoreClicks,L"Disable widget click-through",L"Restore input");
        row(0,L"Emergency quit",L"Ctrl + Alt + Shift + D");
    }else if(page==16){
        for(int i=0;i<int(bindings::actions.size());i++)row(bindings::first+i,bindings::actions[i],bindings::label(i));
        row(0,L"Quit Drift",L"Ctrl + Alt + Shift + D");
    }else if(page==0){
        row(560,L"Set up Drift",L"Open guide");
        toggle(581,L"Block online lookups",health::blockLookups.load());
        row(582,L"Drift health",health::guard.saving?L"Conserving":L"View usage");
        toggle(7,L"Launch at sign-in",atLogin);
        toggle(AutoGaming,L"Automatic gaming efficiency",plusui::autoGame);
        row(3960,L"Efficiency exceptions",plusui::efficiencyExceptions.empty()?L"Choose app…":to_wstring(plusui::efficiencyExceptions.size())+L" apps");
        if(plusui::autoGame&&plusui::playingGame)row(0,L"Gaming mode",L"Game detected");
        if(plusui::autoGame)row(GameExe,L"Additional game",plusui::gamePath.empty()?L"Choose EXE…":PathFindFileNameW(plusui::gamePath.c_str()));
        toggle(84,L"Gaming mode in full screen",plusui::game);
        row(RecentChanges,L"Recently changed",changes.empty()?L"No changes yet":to_wstring(changes.size())+L" this session");
        row(92,L"Undo last removal",plusui::undo.empty()?L"Nothing to undo":L"Restore");
        row(13,L"Exit Drift",L"Ctrl + Alt + Shift + D");
    }else if(page==15){
        row(IslandMode,L"Bar style",plusui::barStyles[plusui::island]);
        if(plusui::island==3){
            const wchar_t* labels[]={L"Left notch",L"Center notch",L"Right notch"};
            for(int j=0;j<3;j++)row(2810+j,labels[j],design::visibilityNames[design::visibility[j]]);
            row(2808,L"Hide delay",to_wstring(design::hideDelay)+L" ms");
        }
        row(a::Radius,L"Corner roundness",sizeVal(a::radius));
        row(liquid::modeId,L"Glass rendering",liquid::modes[liquid::quality]);
        row(540,L"Interface font",style13::family);
        row(2800,L"Interface symbols",symbolPacks[design::pack]);
        row(2801,L"Type & symbols",advancedType?L"Collapse":L"Customize…");
        if(advancedType){
            row(2802,L"Heading weight",to_wstring(design::weight));
            row(2803,L"Letter spacing",to_wstring(design::tracking));
            row(2804,L"Line height",sizeVal(design::leading));
            row(2806,L"Choose symbol",design::symbols[editSymbol].name);
            int selected=design::overrideIndex[editSymbol];
            row(2807,L"Replace with",selected?design::symbols[selected-1].name:L"Original");
        }
        row(2805,L"Animation intensity",sizeVal(design::intensity));
        toggle(541,L"Filled settings icons",style13::filled);
        row(ThemeChoice,L"Themes",appearance::themes[appearance::theme]);
        row(AccentChoice,L"Accent color",appearance::names[appearance::color]);
        row(561,L"Icon pack",personal::pack.empty()?L"System":compact(PathFindFileNameW(personal::pack.c_str()),16)+L" · "+to_wstring(packs::images.size()));
        toggle(562,L"Wallpaper colours",personal::wallpaper);
        if(personal::wallpaper)row(563,L"Wallpaper intensity",sizeVal(personal::intensity));
        row(a::Finish,L"Default finish",a::solid?L"Matte":a::theme==a::Liquid?L"Liquid glass":L"Glass");
        for(int i=0;i<personal::Count;i++)
            row(570+i,Str(personal::areas[i])+L" material",personal::names[personal::material[i]]);

        if(liquid::quality){
            toggle(2732,L"Adaptive luminosity",liquid::adaptive);
            row(0,L"Live glass status",liquid::status);
            row(2730,L"Lens controls",liquid::expanded?L"Collapse":L"Customize…");
            if(liquid::expanded){
                row(2731,L"Glass tint",L"Choose color…");
                for(int i=0;i<liquid::count;i++)if(i!=9||liquid::quality==2)
                    row(liquid::first+i,i==12?L"Live radius limit":liquid::labels[i],liquid::value(i));
            }
        }
        row(a::Background,L"Background tint",L"Choose color");
        row(a::Tint,L"Tint strength",sizeVal(a::strength));
        row(a::Opacity,L"Glass opacity",sizeVal(a::coverage));
        row(4,L"Bar and dock opacity",sizeVal(opt.opacity));
        row(a::Blur,L"Backdrop blur mix",sizeVal(a::blur));
        row(a::Border,L"Border opacity",sizeVal(a::edge));

        row(a::Shadow,L"Shadow strength",sizeVal(a::shadow));
        row(a::TextColor,L"Text color",a::useText?L"Custom":L"Automatic");
        row(a::IconColor,L"Icon color",a::useIcons?L"Custom":L"Automatic");
        toggle(a::Colored,L"Colorful settings icons",a::colorful);
        row(a::SaveTheme,L"Export theme",L"Save…");
        row(a::LoadTheme,L"Import theme",L"Browse…");
        toggle(86,L"Reduce motion",plusui::reduced);
        row(515,L"Motion style",studioPrefs::effects[studioPrefs::effect]);
        row(87,L"Animation speed",sizeVal(plusui::speed));
        toggle(564,L"Morph from icons",personal::morph);
        row(565,L"Spring bounce",sizeVal(personal::spring));
        row(ResetStyle,L"Restore appearance",L"Reset");
    }else if(page==11){
        toggle(542,L"Show suggestions",style13::suggested&&opt.startSource!=3);
        toggle(543,L"Show applications",style13::applications);
        row(544,L"Launcher header",style13::headers[style13::headerMode]);
        row(513,L"Default shell",studioPrefs::shells[studioPrefs::shell]);
        row(518,L"Open terminal",L"Run…");
        row(514,L"Commands & workflows",L"Edit…");
        toggle(517,L"Searchable Alt + Tab",studioPrefs::altTab);
        toggle(a::PreviewPane,L"File preview pane",a::previewPane);
        row(a::Size,L"Launcher size",sizeVal(a::launcherSize));
        row(a::ResetLauncher,L"Restore launcher size & position",L"Reset");
        row(SearchPlacement,L"Search position",launcher::placements[opt.startPosition]);
        toggle(74,L"Windows key opens Drift",opt.winStart);
        row(75,L"Start icon",opt.startImage.empty()?L"Import PNG…":L"Change PNG…");
        if(!opt.startImage.empty())row(76,L"Restore Start icon",L"Reset");
        row(79,L"Start grid columns",to_wstring(opt.startColumns));
        row(77,L"Start suggestions",launcher::sources[opt.startSource]);
        row(78,L"Hidden suggestions",L"Restore all");
        toggle(82,L"Web previews via Wikipedia",opt.webPreview);
        toggle(83,L"Quick Look with Space",plusui::quick);
    }else if(page==12){
        row(200,L"Launcher commands",L"Browse all");
        row(OpenNotes,L"Quick notes",L">notes");
        row(OpenConverter,L"Converter",L">converter");
        row(CaptureApp,L"Screenshot app",utility::shotName());
        row(93,L"Clipboard manager",L"Search history");
        row(a::RestoreClicks,L"Disable widget click-through",L"Restore input");
        row(300,L"Focus",L">focus 25m");
        row(301,L"Gaming dashboard",L">gaming");
        row(302,L"Audio visualizer",L">visualizer");
        row(303,L"Device hub",L">devices");
        row(94,L"Smart file shelf",to_wstring(plusui::stash.size())+L" items");
        row(95,L"Pin screenshot",L"Select area");
        row(201,L"Crosshair",L"Customize");
        row(202,L"Volume mixer",L"Apps & outputs");
        row(203,L"Control Center",L"Open");
        toggle(68,L"Color picker in Control Center",center::hasPicker());
        row(12,L"Task Manager",L"Open");
    }else if(page==13){
        row(a::Profile,L"Desktop profile",a::profileNames[a::current]);
        row(a::SaveProfile,L"Save current desktop",L"As Custom");
        toggle(a::AutoProfile,L"Switch profile for games",a::autoProfile);
        row(a::ProfileApp,L"Linked app",a::linkedApp.empty()?L"Choose app…":PathFindFileNameW(a::linkedApp.c_str()));
        if(!a::linkedApp.empty())row(a::AppTarget,L"When app opens",a::profileNames[a::target]);
        toggle(88,L"Shift + drag to snap",plusui::snap);
        row(89,L"Screen layouts",L"Edit presets");
        row(531,L"Workspace sessions",L"Manage");
        row(532,L"Desktop widgets",L"Arrange");
        toggle(533,L"Island event expansions",islandEvents::enabled);
        row(90,L"Export layout preset",L"Save…");
        row(91,L"Import layout preset",L"Choose…");
    }else if(page==14){
        toggle(96,L"Check for updates daily",plusui::updates);
        row(390,L"Release notes",L"GitHub");
        row(80,L"Check for updates",plusui::lastUpdate.empty()?L"Check now":plusui::lastUpdate);
        row(97,L"Roll back Drift",L"Previous version");
        row(11,L"Other app updates",L"WinGet");
    }else if(page==2){
        row(a::DockDisplay,L"Dock display",dockScreen::label());
        row(60,L"Dock position",edgeLabels[opt.dockEdge]);
        row(0,L"Open a new window",L"Middle-click a dock app");
        toggle(10,L"Replace Windows taskbar",wantTaskbar);
        toggle(8,L"Auto-hide dock",autoDock);
        toggle(OpenLabels,L"Show labels for open apps",plusui::openLabels);
        toggle(ScrollVolume,L"Scroll to adjust app volume",plusui::scrollVolume);
        toggle(DockAlerts,L"Bounce on new notifications",plusui::dockAlerts);
        if(plusui::dockAlerts){
            toggle(RevealAlerts,L"Reveal dock for notifications",plusui::revealAlerts);
        }
        if(!replaceBar)toggle(57,L"Lower dock to work area edge",lowDock);
        row(2,L"Dock size",sizeVal(opt.dockSize));row(3,L"Icon size",sizeVal(opt.iconSize));
        row(a::Spacing,L"Extra icon spacing",to_wstring(a::gap)+L" px");
        row(a::Padding,L"End padding",to_wstring(a::padding)+L" px");
        row(a::Indicator,L"Running indicator",a::indicators[a::marker]);
        toggle(a::Progress,L"Show transfer progress",a::progress);
        toggle(a::Mono,L"Monochrome icons",a::mono);
        row(a::Delay,L"Hide delay",to_wstring(a::hideDelay)+L" ms");
        row(a::Reveal,L"Reveal edge",to_wstring(a::sensitivity)+L" px");
        row(a::ResetDock,L"Restore dock appearance",L"Reset");
        row(5,L"Hover magnification",sizeVal(zoom));toggle(6,L"Window previews",opt.previews);
        gesture();
        toggle(9,L"Double-click beside the dock",sideGesture);
    }else if(page==10){
        toggle(14,L"Open Windows tray directly",opt.nativeTray);
        if(!opt.nativeTray)row(55,L"Tray layout",opt.fullTray?L"Show all":L"Compact • scroll");
        toggle(56,L"Left-click opens tray menus",opt.trayClickMenu);
        row(58,L"Tray apps",L"Manage pins");
    }else if(page==1){
        toggle(545,L"Minimal top edge",style13::minimal);
        row(a::ResetBar,L"Restore bar sizes",L"Reset");
        toggle(64,L"Second monitor bar",opt.secondBar);
        if(opt.secondBar)row(66,L"Editing display",editingSecond?L"Second monitor":L"Main monitor");
        row(61,L"Bar position",edgeLabels[editingSecond?opt.secondEdge:opt.barEdge]);
        if(editingSecond)row(65,L"Second bar size",sizeVal(opt.secondSize));
        else row(1,L"Main bar size",sizeVal(opt.barSize));
        gesture();
        toggle(67,L"Show seconds",editingSecond?opt.secondSeconds:opt.seconds);
        for(int i:widgets.order)row(100+i,ui::labels[i],zoneLabel(widgets.zone[i]));
        row(15,L"Restore widget layout",L"Reset");
    }else if(page==3){
        row(62,L"Public holidays",opt.holidays?L"Indonesia":L"Off");
        if(opt.holidays)row(63,L"Refresh holidays",holidayStatus);
        row(16,L"Clocks above calendar",to_wstring(opt.clockCount));
        for(int i=0;i<opt.clockCount;i++){
            row(20+i,L"Clock "+to_wstring(i+1)+L" label",opt.city[i]);
            row(25+i,L"Time zone",zoneTitle(opt.zone[i]));
        }
        row(30,L"Link .ics calendar",opt.calendar.empty()?L"Choose file":PathFindFileNameW(opt.calendar.c_str()));
        if(!opt.calendar.empty()){row(31,L"Refresh calendar",scheduleStatus);row(32,L"Disconnect calendar",L"Remove link");}
    }else if(page==4){
        toggle(33,L"Show player on bar",widgets.zone[ui::Music]!=0);
        toggle(34,L"Show artwork",opt.cover);
        toggle(546,L"Compact artwork on bar",style13::compactMusic);
        toggle(547,L"Preview player on hover",style13::musicHover);
        toggle(548,L"Album colours across player",style13::mediaTint);
        toggle(566,L"Song change popups on island",personal::songPopups);
        toggle(BarLyrics,L"Lyrics on music widget",plusui::barLyrics);
        toggle(OnlineLyrics,L"Look up lyrics on LRCLIB",plusui::onlineLyrics);
        row(35,L"Preferred player",sessionName(opt.player));
        row(36,L"Refresh players",to_wstring(players.size())+L" available");
        row(0,L"Now playing",track.title.empty()?L"Idle":track.title);
        row(0,L"Current app",track.source.empty()?L"—":sessionName(track.source));
    }else if(page==5){
        row(59,L"Open notifications",alerts.empty()?L"View inbox":to_wstring(alerts.size())+L" saved");
        row(42,L"Windows notifications",noticeAction());
        row(0,L"Sync status",notifyEnabled?L"Connected":noticeStatus);
        toggle(41,L"Show unread app icons",widgets.zone[ui::Badges]!=0);
        toggle(39,L"Display Drift banners",opt.banners);

        row(a::SoundLevel,L"Drift chime volume",a::alertVolume?sizeVal(a::alertVolume):L"Off");
        for(int i=0;i<4;i++)row(520+i,studioPrefs::soundLabels[i],studioPrefs::tones[studioPrefs::voices[i]]);
        row(524,L"App sound overrides",L"Choose app…");
        toggle(81,L"Hide matching Windows banners",opt.hideNative);
        toggle(40,L"Quiet Drift banners",opt.quiet);
        const wchar_t* anchors[]={L"Top left",L"Top center",L"Top right",L"Custom"};
        row(38,L"Banner position",anchors[opt.anchor]);
        row(37,L"Test a Drift banner",L"Show & position");
        row(44,L"Windows Do not disturb",switches::label(1));
        if(hasIdentity())row(43,L"Send a Windows test",L"Send");
        row(54,L"Import banner position",L"Choose file");
    }else if(page==6){
        toggle(WeatherDock,L"Show weather in dock",find(pins.begin(),pins.end(),L"drift:weather")!=pins.end());
        row(45,L"Location",opt.location.empty()?L"Set town":opt.location);
        row(46,L"Temperature",opt.fahrenheit?L"Fahrenheit":L"Celsius");
        row(47,L"Refresh weather",degrees);
        row(0,L"Matched area",place);row(0,L"Conditions",conditions);
        if(!opt.location.empty())row(48,L"Stop weather requests",L"Clear location");
        row(49,L"Weather data",L"Open-Meteo");
    }else if(page==7){
        row(0,L"CPU",percentText(stats.cpu));row(0,L"Memory",percentText(stats.ram));
        row(0,L"GPU · busiest engine",percentText(stats.gpuLoad));row(0,L"System drive used",percentText(stats.storage));
        row(0,L"Network",stats.network);row(12,L"Task Manager",L"Open");
    }else if(page==8){
        row(50,L"Battery source",opt.batteryTool.empty()?L"Built-in + optional sources":opt.batteryTool==L"native"?L"Built-in only":L"Built-in + file");
        row(51,L"Refresh devices",dataBusy?L"Reading…":to_wstring(accessories.size())+L" devices");
        if(!opt.batteryTool.empty())row(52,L"Restore automatic path",L"Reset");
        if(accessories.empty())row(0,L"No readings available",L"Check devices");
        for(auto& a:accessories)row(0,a.name,a.value);
    }else if(page==9){
        row(510,L"AI provider",studioPrefs::providers[studioPrefs::provider]);
        if(studioPrefs::provider==1)row(519,L"Claude Code status line",L"Copy setup…");
        row(511,L"Usage data",ai::sourceFile(studioPrefs::provider).empty()?studioPrefs::provider?L"Link JSON…":L"Local Codex":L"Linked file");
        row(53,L"Sync now",dataBusy?L"Reading…":ai::age());
        row(0,L"Session",ai::value(0));row(0,L"Week",ai::value(1));
        row(512,L"Open account",studioPrefs::providers[studioPrefs::provider]);
    }

}
bool prefFocus=false;
int prefSelection=0,highlightRow=-1;
struct PrefMatch {int target,index;Str title;};
vector<PrefMatch> matches;
void findSettings(){
    matches.clear();prefSelection=pageScroll=0;highlightRow=settingsHover=-1;
    if(prefQuery.empty())return;
    int saved=page;auto key=lower(prefQuery);
    for(int id:navOrder){
        page=id;buildRows();
        bool category=lower(pages[id]).find(key)!=Str::npos;
        for(int i=0;i<int(rows.size());i++){
            auto& r=rows[i];
            Str haystack=lower(r.title);
            if(r.id==DoubleAction)haystack+=L" double click gesture desktop icons media next previous play pause mute start task manager virtual key press shortcut taskbar alignment auto-hide url win tab";
            if(r.id==83)haystack+=L" preview files";
            if(r.id==89)haystack+=L" snapping zones monitors";
            if(r.id==ThemeChoice)haystack+=L" theme light dark adaptive glass appearance";
            if(r.id==liquid::modeId)haystack+=L" live liquid glass native capture pink border";
            if(r.id==IslandMode)haystack+=L" pill multi notch island bar style";
            if(r.id>=bindings::first&&r.id<bindings::first+int(bindings::actions.size()))haystack+=L" keyboard shortcut hotkey "+lower(r.value);
            if(r.id==AccentChoice)haystack+=L" colour appearance wheel custom neutral control center";
            if(r.id==CaptureApp)haystack+=L" sharex screen capture snip";
            if(r.id==SearchPlacement)haystack+=L" launcher alignment left right top center bottom";
            if(r.id==201)haystack+=L" xhair reticle";
            if(r.id==ScrollVolume)haystack+=L" hover audio mouse wheel sound per app";
            if(r.id==OpenLabels)haystack+=L" running application names text";
            if(r.id==DockAlerts)haystack+=L" bounce notifications badges";
            if(r.id==84)haystack+=L" gamemode";
            if(r.id==202)haystack+=L" audio sound";
            if(r.id==4)haystack+=L" transparency";
            if(category||haystack.find(key)!=Str::npos)matches.push_back({id,i,r.title});
        }
    }
    page=saved;
}
void settingsRows(){
    if(prefQuery.empty())buildRows();
    else{
        rows.clear();
        for(auto& m:matches)rows.push_back({-1,m.title,pages[m.target]});
    }
    pageScroll=clamp(pageScroll,0,max(0,(int)rows.size()-pageRows()));
}
int groupSpace(){return 25;}
int tabStep(){return 36;}
int navLimit(){return max(0,92+pageCount*tabStep()+int(size(groupsNav))*groupSpace()-prefsHeight());}
int navTop(int i){
    int y=80+i*tabStep()-navScroll;
    for(auto group:groupsNav)if(group.first<=i)y+=groupSpace();
    return y;
}
constexpr int pillLeft=395,pillStep=58;
int widgetChoice(int x,int current,int previous){
    if(x>=576&&x<630)return current?0:previous;
    if(current&&x>=pillLeft&&x<pillLeft+3*pillStep)return 1+(x-pillLeft)/pillStep;
    return current;
}
constexpr wchar_t widgetSymbols[]={0xE8D6,0xE706,0xE9D9,0xE83F,0xE756,0xE774,0xE720,0xE8BD,0xE74A,
    0xE713,0xE767,0xE83F,0xE823,0xEA8F,0xE737,0xE2B1,0xE7E8,0xE7F4,0xE9D9,0xE950,0xE950,0xEDA2,
    0xE839,0xE7F4,0xE722,0xE8D2,0xE70B,0xF2B7,0xE8D6,0xE7F4,0xE718,0xE77F,0xE720,0xE8EF,0xE707,0xE701,0xE702};
static_assert(size(widgetSymbols)==ui::WidgetCount);
bool isBarWidget(int id){return id>=100&&id<100+ui::WidgetCount;}
wchar_t settingSymbol(int id){
    if(isBarWidget(id))return widgetSymbols[id-100];
    switch(id){
        case 2800:case 2806:case 2807:return 0xE74A;
        case 2801:case 2802:case 2803:case 2804:return 0xE8D2;
        case 2805:return 0xE916;case 2808:return 0xE823;
        case 2810:case 2811:case 2812:return 0xE737;
        case 540:return 0xE8D2;case 541:return 0xECA5;
        case 560:return 0xE71D;case 561:return 0xECAA;case 562:return 0xE91B;
        case 563:return 0xE790;case 564:return 0xE8A7;case 565:return 0xE916;
        case 570:return 0xE7F4;case 571:return 0xE8A9;case 572:return 0xE721;
        case 573:return 0xE81E;case 574:return 0xE713;case 575:return 0xECAA;
        case 7:return 0xE7E8;case 13:return 0xE8BB;case 84:return 0xE7FC;
        case IslandMode:case appearance::DockDisplay:return 0xE7F4;
        case appearance::Background:return 0xE91B;
        case appearance::Finish:return 0xE8A9;
        case appearance::Tint:case appearance::SoundLevel:return 0xE9E9;
        case appearance::Opacity:return 0xE793;
        case appearance::Blur:return 0xE81E;
        case appearance::Border:return 0xE739;
        case appearance::Radius:return 0xE7C1;
        case appearance::Shadow:return 0xE708;
        case appearance::TextColor:return 0xE8D2;
        case appearance::IconColor:case appearance::Colored:return 0xE790;
        case appearance::SaveTheme:case appearance::SaveProfile:return 0xE74E;
        case appearance::LoadTheme:return 0xE8B7;
        case appearance::Spacing:case appearance::Padding:return 0xE7C2;
        case appearance::Delay:case 300:return 0xE823;
        case 301:return 0xE7FC;case 302:return 0xE9D9;case 303:return 0xE772;
        case ThemeChoice:return 0xE793;case AccentChoice:return 0xE790;case 4:return 0xE7F4;
        case ResetStyle:case RecentChanges:return 0xE81C;
        case DockAlerts:return 0xEA8F;case RevealAlerts:return 0xE70E;case 86:case 87:return 0xE916;
        case 92:case 97:case 15:case 78:return 0xE7A7;
        case 74:return 0xE765;case 75:case 76:case 34:return 0xEB9F;
        case 79:case 89:return 0xE8A9;case 82:return 0xE774;case 83:case 6:return 0xE890;
        case 90:return 0xE74E;case 91:return 0xE8B7;case 88:return 0xE7F4;
        case 93:return 0xE77F;case 94:return 0xE8B7;case 95:return 0xE722;
        case CaptureApp:return 0xE722;case OpenNotes:return 0xE70B;case OpenConverter:return 0xE8EF;
        case WeatherDock:return 0xE706;case SearchPlacement:return 0xE721;
        case 200:return 0xE756;case 201:return 0xE707;case 202:return 0xE767;
        case 203:return 0xE713;case 12:return 0xE9D9;
        case 64:case 66:return 0xE7F4;case 67:return 0xE823;case 61:case 60:return 0xE8B0;
        case 63:case 31:case 36:case 47:case 51:case 53:return 0xE72C;
        default:return pageIcon[page];
    }
}
#include "RowSymbols.h"
motion::Value pillMotion[2][ui::WidgetCount];
void widgetControl(Paint& p,int key,int y){
    int zone=(editingSecond?opt.secondWidgets:opt.widgets).zone[key];
    chrome::toggle(p,582,y+10,zone!=0,100+key+editingSecond*ui::WidgetCount);
    if(!zone)return;
    float index=pillMotion[editingSecond][key].display(float(zone-1));
    p.box(pillLeft,y+6,3*pillStep,29,14.5f,white,.065f);
    p.box(pillLeft+2+index*pillStep,y+8,pillStep-4,25,12.5f,accent,.23f);
    for(int i=0;i<3;i++){
        bool selected=zone==i+1;
        int left=pillLeft+i*pillStep;
        if(!selected&&motion::pointer.x>=left+prefsExtra()&&motion::pointer.x<left+prefsExtra()+pillStep&&abs(motion::pointer.y-y-20)<15)
            p.box(left+2,y+8,pillStep-4,25,12.5f,white,.085f);
        p.text(zoneLabel(i+1),left,y,pillStep,41,12,selected?white:dim,true,selected);
    }
}
int navAt(int y){
    for(int i=0;i<pageCount;++i)if(y>=navTop(i)&&y<navTop(i)+tabStep()-2)return navOrder[i];
    return -1;
}
struct SliderSpec{
    int* field=nullptr;int low=0,high=100;
    float ratio()const{return float(*field-low)/(high-low);}
    int at(int x)const{return low+int(lround(clamp((x-405)/151.f,0.f,1.f)*(high-low)));}
};
SliderSpec sliderFor(int id){
    if(id>=liquid::first&&id<liquid::first+liquid::count){
        int i=id-liquid::first;return {&liquid::values[i],0,liquid::maximum[i]};
    }
    switch(id){
    case 2808:return {&design::hideDelay,100,1800};
    case 2802:return {&design::weight,400,850};
    case 2803:return {&design::tracking,0,12};
    case 2804:return {&design::leading,90,120};
    case 2805:return {&design::intensity,0,100};
    case 563:return {&personal::intensity,0,100};
    case 565:return {&personal::spring,0,100};
    case appearance::SoundLevel:return {&appearance::alertVolume,0,100};
    case appearance::Blur:return {&appearance::blur,0,100};
    case appearance::Size:return {&appearance::launcherSize,75,130};
    case appearance::Spacing:return {&appearance::gap,0,24};
    case appearance::Padding:return {&appearance::padding,12,64};
    case appearance::Delay:return {&appearance::hideDelay,80,1600};
    case appearance::Reveal:return {&appearance::sensitivity,1,12};
    case appearance::Tint:return {&appearance::strength,0,100};
    case appearance::Opacity:return {&appearance::coverage,55,100};
    case appearance::Border:return {&appearance::edge,0,50};
    case appearance::Radius:return {&appearance::radius,0,130};
    case appearance::Shadow:return {&appearance::shadow,0,40};
    case 1:return {&opt.barSize,80,140};
    case 2:return {&opt.dockSize,80,150};
    case 3:return {&opt.iconSize,80,115};
    case 4:return {&opt.opacity,0,100};
    case 5:return {&zoom,100,170};
    case 65:return {&opt.secondSize,80,180};
    case 87:return {&plusui::speed,50,200};
    case 79:return {&opt.startColumns,4,10};
    default:return {};
    }
}
int activeSlider=0,sliderStart=0;
int defaultSlider(int id){
    if(id>=liquid::first&&id<liquid::first+liquid::count)return liquid::initial(id-liquid::first);
    switch(id){
    case 2808:return 460;case 2802:return 600;case 2803:return 0;case 2804:return 100;case 2805:return 70;case 563:return 42;case 565:return 20;
    case appearance::SoundLevel:case appearance::Spacing:case appearance::Tint:return 0;
    case appearance::Padding:return 22;
    case appearance::Delay:return 235;
    case appearance::Reveal:return 2;
    case appearance::Opacity:return 86;
    case appearance::Border:return 15;
    case appearance::Shadow:return 16;
    case 4:return 82;
    case 5:return 150;
    case 65:return 120;
    case 79:return 8;
    default:return 100;
    }
}
motion::Value rowGlow[2*((maxPrefsHeight-rowTop-33)/rowPitch+1)];
UINT categoryInk(bool light,int id){
    constexpr UINT hues[]={0x88baff,0x77d8da,0xc1a4ff,0x8de5ba,0xfba4c2,0xffbe80,0xffd174,0xa2c5ff,0x66d8c5,0xc5b0ff,0x9daff6,0x81c8fa,0x95deb4,0xedac86,0x86c6ff,0xe9a2ec,0xb7bbfb};
    return appearance::colorful?appearance::legible(hues[id%size(hues)],light):dim;
}
// Stable page IDs keep colour identity when the navigation order changes.
void categoryTile(Paint& p,int id,float cx,float cy,float side){
    constexpr UINT tones[]={
        0x677386,0x007ec4,0x6850da,0x099567,0xe32f69,0xe23c42,
        0xe47a08,0x00958c,0x087bf0,0x8c46e1,0x4963cc,0x1676d8,
        0x0c9970,0xe46825,0x2473ef,0xd73c98,0x565ac4,0x566377};
    static_assert(size(tones)==size(pages));
    float font=min(14.f,side*.68f);
    if(!style13::filled){p.glyph(pageIcon[id],cx,cy,font,categoryInk(p.light,id));return;}
    UINT tone=appearance::colorful?tones[id]:0x606772;
    UINT start=appearance::blend(tone,0xffffff,22);
    UINT end=appearance::blend(tone,0x000000,14);
    if(appearance::colorful&&id==15){start=0xff9143;end=0x8552ff;}
    float r=side*.5f;
    D2D1_GRADIENT_STOP stops[]={{0,D2D1::ColorF(start)},{.56f,D2D1::ColorF(tone)},{1,D2D1::ColorF(end)}};
    Ptr<ID2D1GradientStopCollection> colors;Ptr<ID2D1LinearGradientBrush> fill;
    auto shape=D2D1::RoundedRect({cx-r,cy-r,cx+r,cy+r},side*.265f,side*.265f);
    if(SUCCEEDED(p.dc->CreateGradientStopCollection(stops,3,&colors))&&
       SUCCEEDED(p.dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({cx-r*.56f,cy-r},{cx+r*.56f,cy+r}),colors.Get(),&fill)))
        p.dc->FillRoundedRectangle(shape,fill.Get());
    else p.box(cx-r,cy-r,side,side,side*.265f,tone);
    bool prior=exchange(p.solidSymbols,true);p.glyph(pageIcon[id],cx,cy,font,0xffffff);p.solidSymbols=prior;
}
void layoutPreview(Paint& p){
    int width=(435+prefsExtra())/3;
    constexpr wchar_t icons[]={0xE8B7,0xE787,0xE8D6,0xE713};
    for(int k=0;k<3;k++){
        int x=201+width*k,c=x+width/2,y=rowTop;
        p.box(x,y,width-5,72,12,accent,.11f);
        p.text(k==0?plusui::barStyles[plusui::island]:k==1?L"Dock":L"Widgets",x,y+44,width-5,23,12,white,true,true);
        if(!k){
            int n=plusui::island==3?3:1;
            for(int i=0;i<n;i++){
                int left=x+10+i*(width-25)/n,w=(width-25)/n-3;
                if(n==3&&design::visibility[i]){
                    if(design::visibility[i]==1)p.box(left+4,y+12,w-8,4,2,accent);
                    continue;
                }
                p.box(left,y+12,w,24,plusui::island?11:3,night,.9f);
                if(plusui::island>=2)p.box(left,y+12,w,10,0,night,.9f);
                p.glyph(i?0xEA8F:0xE701,left+w/2,y+24,12);
            }
        }else if(k==1){
            int d=clamp(opt.dockSize/5,16,26);int old=p.area;p.area=personal::Dock;
            bool live=exchange(p.liveLens,false);p.glass(c-2*d-12,y+8,4*d+21,34,12,.88f);p.liveLens=live;p.area=old;
            for(int i=0;i<4;i++)p.glyph(icons[i],c+(i-1.5f)*d,y+25,13);
        }else{
            int n=0;
            for(int zone=1;zone<=3;zone++)for(int i=0;i<ui::WidgetCount&&n<5;i++)if(opt.widgets.zone[i]==zone){
                p.glyph(widgetSymbols[i],c-47+23*n,y+25,14,zone==2?accent:white);n++;
            }
        }
    }
}
#include "Welcome.h"
void settingsUI(Paint& p){
    if(personal::wizard>=0){personal::welcome(p);return;}
    settingsRows();int h=prefsHeight(),step=tabStep();
    p.glass(1,1,prefsWidth()-2,h-2,20,clamp(tint(),.84f,.93f));
    if(!p.liveLens)p.box(2,2,prefsWidth()-4,h-4,19,p.light?0xf7f7fb:0x0f1014,.68f);
    p.box(6,6,172,h-12,16,white,.045f);
    p.box(7,7,170,h-14,15,accent,.034f);
    p.box(181,20,1,h-40,0,white,.085f);
    p.glyph(0xE71D,29,28,18,accent);
    p.text(L"Drift",46,9,120,38,19,white,false,true);
    bool finding=!prefQuery.empty();
    p.box(11,46,159,30,15,white,prefFocus?.14f:.075f);
    p.glyph(0xE721,27,61,13,prefFocus?accent:dim);
    auto visible=prefQuery;
    while(!visible.empty()&&launcher::textWidth(visible,12)>102)visible.erase(0,1);
    p.text(finding?visible:prefFocus?L"Type to search":L"Find  ·  Ctrl+F",41,46,107,30,12,finding?white:dim);
    if(finding)p.glyph(0xE711,156,61,10,dim);
    if(prefFocus)p.box(21,75,139,1,1,accent,.8f);
    navScroll=clamp(navScroll,0,navLimit());
    p.dc->PushAxisAlignedClip({7,80,178,float(h-9)},D2D1_ANTIALIAS_MODE_ALIASED);
    if(groupSpace())for(auto group:groupsNav)
        p.text(group.label,20,navTop(group.first)-groupSpace()+1,149,groupSpace()-1,10.f,dim,false,true);
    int hovered=motion::pointer.x>=10&&motion::pointer.x<171?navAt(motion::pointer.y):-1;
    for(int i=0;i<pageCount;i++){
        int id=navOrder[i],y=navTop(i);bool selected=id==page&&!finding;
        float cy=y+(step-2)*.5f;
        if(selected||hovered==id)
            p.box(12,y,158,step-2,9,selected?accent:white,selected?.18f:.075f);
        if(selected)p.box(12,y+9,3,16,1.5f,accent);
        categoryTile(p,id,30,cy,min(24.f,float(step-5)));
        p.text(pages[id],50,y,119,step-2,13,white,false,selected);
    }
    p.dc->PopAxisAlignedClip();
    if(navLimit()){
        float track=h-94,thumb=track*track/(track+navLimit());
        p.box(174,82+navScroll*(track-thumb)/navLimit(),2,thumb,1,white,.28f);
    }
    p.text(finding?L"Search results":pages[page],204,15,385,38,design::title,white,false,true);p.glyph(0xE711,prefsWidth()-30,31,14);
    if(!test||GetEnvironmentVariableW(L"DRIFT_STABILITY",nullptr,0)){p.glyph(0xE718,prefsWidth()-70,31,15,preferencesWindow::pinned?accent:dim);p.glyph(0xE7A7,prefsWidth()-111,31,14,dim);p.glyph(0xE7A6,prefsWidth()-148,31,14,dim);}
    else if(page==15&&!finding){
        for(int j=0;j<3;j++){
            int x=prefsWidth()-151+j*27;
            p.box(x,22,23,20,7,j==0?appearance::surface(p.light):j==1?accent:white,j==2?.55f:1.f);
            p.box(x,22,23,20,7,white,.17f,true);
        }
    }
    p.text(finding?L"Use ↑ and ↓ to select a setting, then press Enter.":captions[page],205,51,430+prefsExtra(),26,13,dim);
    if(finding&&rows.empty())p.text(L"No matching settings. Try another keyword.",207,99,420,32,14,dim);
    if(visualPage())layoutPreview(p);
    const int capacity=pageRows(), total=int(rows.size());
    for(int i=0;i<capacity&&i+pageScroll<total;i++){
        int at=pageScroll+i, y=contentTop()+rowPitch*(i/columns());
        int origin=(i%columns())*columnStep();
        SettingsOffset column(p,origin);int extra=columnExtra();
        const auto& r=rows[at];
        bool marked=finding?at==prefSelection:at==highlightRow;
        p.box(201,y,435+extra,rowHeight,12,white,rowGlow[i].display(marked?.175f:settingsHover==i&&r.id?.14f:p.light?.05f:.07f,false,170));
        y+=(rowHeight-41)/2;
        if(marked)p.box(201,y+13,3,15,1.5,accent);
        auto slider=sliderFor(r.id);
        auto rowColor=categoryInk(p.light,finding?matches[at].target:page);
        if(style13::filled)p.box(211,y+9,22,22,6,rowColor,.14f);
        rowSymbols::draw(p,r.id,r.title,222,y+21,appearance::blend(rowColor,p.light?0x111111:0xffffff,62));
        int labelWidth=r.id==AccentChoice?127:r.toggle?334:isBarWidget(r.id)?152:slider.field?160:finding?224:184;
        labelWidth=(r.id==IslandMode?88:labelWidth)+extra-4;
        Str label=r.title;
        if(launcher::textWidth(label,14)>labelWidth-4){
            int count=int(label.size());
            while(count>4&&launcher::textWidth(label,14)>labelWidth-4)label=compact(r.title,--count);
        }
        if(finding){
            auto i=lower(label).find(lower(prefQuery));
            if(i!=Str::npos)p.box(242+launcher::textWidth(label.substr(0,i),14),y+10,launcher::textWidth(label.substr(i,prefQuery.size()),14)+3,21,4,accent,.2f);
        }
        p.text(label,243,y,labelWidth,41,14,white,false,marked);
        SettingsOffset alignControls(p,extra);
        if(r.id==appearance::Background||r.id==appearance::TextColor||r.id==appearance::IconColor)
            wheel::swatch(p,446,y+20,9,r.id==appearance::Background?appearance::base:r.id==appearance::TextColor?appearance::foreground:appearance::icons);
        if(r.id==IslandMode){
            p.box(329,y+5,300,31,15,white,.075f);
            for(int k=0;k<4;k++){
                bool on=plusui::island==k;
                if(on)p.box(331+75*k,y+7,71,27,13,accent,.22f);
                p.text(plusui::barStyles[k],329+k*75,y,75,41,11,on?white:dim,true,on);
            }
            continue;
        }
        if(r.id==2807)p.glyph(design::symbols[editSymbol].key,393,y+20,16);
        if(r.id>=bindings::first&&r.id<bindings::first+int(bindings::actions.size())){
            int width=clamp(int(launcher::textWidth(r.value,12))+24,68,190);
            p.box(622-width,y+7,width,27,7,white,.08f);
            p.box(622-width,y+7,width,27,7,bindings::editing==r.id-bindings::first?accent:white,.32f,true);
            p.text(r.value,622-width,y,width,41,12,white,true,true);continue;
        }
        if(isBarWidget(r.id)){widgetControl(p,r.id-100,y);continue;}
        if(r.id==AccentChoice){
            p.text(r.value,352,y,65,41,12,dim,true);
            for(int k=0;k<int(appearance::names.size());++k){
                int cx=433+30*k;
                if(k==6){
                    paintLogo(p,wheel::disk(),cx-10,y+10,20);
                    if(appearance::color==6)wheel::swatch(p,cx,y+20,6,appearance::custom);
                }else wheel::swatch(p,cx,y+20,9,appearance::shade(p.light,k));
                if(k==appearance::color)p.box(cx-13,y+7,26,26,13,white,.95f,true);
            }
            continue;
        }
        if(slider.field){
            chrome::slider(p,405,y+20,151,slider.ratio(),activeSlider==r.id);
            bool reset=motion::pointer.x>=570+extra+origin&&motion::pointer.x<636+extra+origin&&settingsHover==i;
            p.text(reset?L"Reset":r.value,568,y,65,41,13,reset?accent:white,true,true);
        }else if(r.toggle){
            chrome::toggle(p,582,y+10,r.on,r.id);
        }else{
            if(r.id&&!finding&&!r.value.empty()){
                int pill=clamp(int(launcher::textWidth(r.value,13))+42,76,207);
                p.box(628-pill,y+6,pill,29,14,white,.075f);
            }
            p.text(compact(r.value,25),finding?466:427,y,finding?131:170,41,13,dim,false,false,false,true);
            if(r.id)p.glyph(0xE76C,615,y+20,11,dim);
        }
    }
    if(total>capacity){
        float track=capacity/columns()*rowPitch-(rowPitch-rowHeight);
        float thumb=max(18.f,track*capacity/total);
        float offset=(track-thumb)*pageScroll/(total-capacity);
        p.box(642+prefsExtra(),contentTop()+offset,3,thumb,1.5,white,.45f);
        Str range=to_wstring(pageScroll+1)+L" – "+to_wstring(pageScroll+capacity)+L" of "+to_wstring(total);
        p.text(range,201,h-31,435+prefsExtra(),23,12,dim,true);
    }
}
void navigatePrefs(int target,bool navigate=true){
    if(!target&&!navigate&&!test){atLogin=launchValue()==launchCommand();preferencesWindow::open();return;}
    bindings::editing=-1;
    if(test)return;
    prefQuery.clear();matches.clear();prefFocus=false;highlightRow=-1;
    if(!opt.secondBar)editingSecond=false;
    page=clamp(target,0,pageCount-1);pageScroll=0;
    for(int i=0;i<pageCount;i++)if(navOrder[i]==page){
        navScroll+=min(0,navTop(i)-82);
        navScroll+=max(0,navTop(i)+tabStep()-prefsHeight()+10);
        navScroll=clamp(navScroll,0,navLimit());
    }
    settingsHover=-1;
    atLogin=launchValue()==launchCommand();
    if(page==7)samplePC(true);
    if(page==8||page==9)localData(page==8,page==9);
    if(page==4)syncTrack();
    if(page==5)switches::refresh();
    if(page==5&&permission!=NoticeAccess::Pending)connectNotices(false);
    preferencesWindow::open();
}
void openPrefs(int target){navigatePrefs(target,false);}
void repaintStats(){if((panel==START_APPS&&style13::headerMode==4)||(preferencesWindow::visible()&&page==7)||panel==CENTER)drawPanel();}
int choose(const vector<Str>& values,Str current){return launcher::choose(values,current);}
void removeBar();
bool bindStartKey(bool);
void syncGlass();
void slidePreference(int x){
    auto s=sliderFor(activeSlider);
    if(!s.field||s.at(x)==*s.field)return;
    *s.field=s.at(x);
    motion::request();
}
void finishPreference(){
    int id=exchange(activeSlider,0);
    if(GetCapture()==preferencesWindow::window)ReleaseCapture();
    auto slider=sliderFor(id);
    if(slider.field&&*slider.field!=sliderStart)
        for(const auto& r:rows)if(r.id==id){rememberChange(id,r.title);break;}
    if(!test){
        if(id>=liquid::first&&id<liquid::first+liquid::count){liquid::io(true);drawPanel();return;}
        if(id>=2800&&id<=2808)design::io(true);else if(id==563||id==565)personal::io(true);
        else if(id==87||id>=appearance::Background)plusui::settingsIO(true);
        else if(id==5)WritePrivateProfileStringW(L"Layout",L"Zoom",to_wstring(zoom).c_str(),settings.c_str());
        else opt.profile(true);
    }
    if(id>=2800&&id<=2808){
        floating::refreshTheme();drawBar();drawPanel();return;
    }
    if(id==appearance::SoundLevel){if(!test)appearance::chime();drawPanel();return;}
    if(id==4||id>=appearance::Background){
        if(id>=appearance::Background){rebuild(true);placeEdge();}
        floating::refreshTheme();syncGlass();shelf.draw(shelfWidth,78,shelfBackground,dockFactor());drawBar();
    }else if(id!=79&&id!=87)position();
    drawPanel();
}
void jumpSetting(int n){
    if(n<0||n>=int(matches.size()))return;
    auto match=matches[n];navigatePrefs(match.target);
    highlightRow=match.index;pageScroll=max(0,match.index-pageRows()/2);drawPanel();
}
bool prefKey(WPARAM key){
    if(personal::wizard>=0){personal::key(key);return true;}
    if(key=='F'&&(GetKeyState(VK_CONTROL)&0x8000)){prefFocus=true;drawPanel();return true;}
    if(!prefFocus)return false;
    if(key==VK_ESCAPE){prefFocus=false;prefQuery.clear();findSettings();drawPanel();return true;}
    if(key==VK_RETURN){jumpSetting(prefSelection);return true;}
    if((key==VK_UP||key==VK_DOWN)&&!matches.empty()){
        prefSelection=clamp(prefSelection+(key==VK_DOWN?1:-1),0,int(matches.size())-1);
        pageScroll=clamp(pageScroll,max(0,prefSelection-pageRows()+1),prefSelection);drawPanel();return true;
    }
    return false;
}
void prefCharacter(wchar_t c){
    if(!prefFocus||inMenu)return;
    if(c==8){if(!prefQuery.empty())prefQuery.pop_back();}
    else if(c>=32&&c!=127&&prefQuery.size()<64)prefQuery+=c;
    else return;
    findSettings();drawPanel();
}
void settingsClick(int x,int y){
    if(personal::wizard>=0){personal::click(x,y);return;}
    if(x>=10&&x<171&&y>=46&&y<78){
        prefFocus=true;
        if(x>=145&&!prefQuery.empty()){prefQuery.clear();findSettings();}
        drawPanel();return;
    }
    if(x>595+prefsExtra()&&y<54){preferencesWindow::close();return;}
    if(x>=10&&x<171&&y>=78){
        int id=navAt(y);if(id>=0)navigatePrefs(id);return;
    }
    if(visualPage()&&x>=201&&x<636+prefsExtra()&&y>=rowTop&&y<rowTop+74){
        int tile=(x-201)*3/(435+prefsExtra());
        if(tile==0){
            plusui::island=(plusui::island+1)%4;plusui::settingsIO(true);position();drawBar();drawPanel();
        }else openPrefs(tile==1?2:1);
        return;
    }
    int n=settingsRowAt(x,y);
    if(n<0||n+pageScroll>=(int)rows.size())return;
    if(!prefQuery.empty()){jumpSetting(n+pageScroll);return;}
    prefFocus=false;highlightRow=-1;
    sliderOffset=columnExtra()+n%columns()*columnStep();x-=sliderOffset;
    int id=rows[n+pageScroll].id;if(!id)return;
    auto& w=page==1&&editingSecond?opt.secondWidgets:opt.widgets;
    if(auto slider=sliderFor(id);slider.field){
        sliderStart=*slider.field;
        if(x>=570){activeSlider=id;*slider.field=defaultSlider(id);preferencesWindow::finish();}
        else if(x>=392){activeSlider=id;SetCapture(preferencesWindow::window);slidePreference(x);motion::request();}
        return;
    }
    if(id>=2810&&id<=2812){
        int& value=design::visibility[id-2810];
        int k=choose(design::visibilityNames,design::visibilityNames[value]);if(k<0)return;
        if(k==2&&count(begin(design::visibility),end(design::visibility),2)>=2&&value!=2){
            utility::tell(L"Keep at least one notch available.");return;
        }
        value=k;design::io(true);position();drawBar();drawPanel();return;
    }
    if(id>=2800&&id<=2807){
        if(id==2800){int k=choose(symbolPacks,symbolPacks[design::pack]);if(k<0)return;design::pack=k;design::io(true);drawBar();floating::refreshTheme();}
        if(id==2801)advancedType=!advancedType;
        if(id>=2806){
            vector<Str> names;if(id==2807)names.push_back(L"Original");
            for(auto& s:design::symbols)names.push_back(s.name);
            int k=choose(names,rows[n+pageScroll].value);if(k<0)return;
            if(id==2806)editSymbol=k;
            else {
                design::overrideIndex[editSymbol]=k;
                if(!test)WritePrivateProfileStringW(L"Symbols",design::symbols[editSymbol].name,k?names[k].c_str():nullptr,settings.c_str());
                drawBar();floating::refreshTheme();
            }
        }
        drawPanel();return;
    }
    if(id==566){personal::songPopups=!personal::songPopups;personal::io(true);drawPanel();return;}
    if(id==liquid::modeId){
        if(health::safe){utility::tell(L"Live capture is disabled in safe mode.");return;}
        int pick=choose(liquid::modes,liquid::modes[liquid::quality]);if(pick<0)return;
        if(!liquid::quality&&pick&&!health::confirm(L"Use Windows Graphics Capture for Liquid glass surfaces? Windows must allow borderless capture. Otherwise Drift will use native glass. These surfaces will be excluded from screenshots. No desktop images are saved."))return;
        liquid::request(pick);return;
    }
    if(id==2732){liquid::adaptive=!liquid::adaptive;liquid::io(true);drawPanel();return;}
    if(id==2730){liquid::expanded=!liquid::expanded;drawPanel();return;}
    if(id==2731){
        static COLORREF colors[16]{};UINT& c=liquid::color;
        CHOOSECOLORW dialog{sizeof(dialog)};dialog.hwndOwner=preferencesWindow::window;dialog.lpCustColors=colors;
        dialog.rgbResult=RGB(c>>16,c>>8,c);dialog.Flags=CC_FULLOPEN|CC_RGBINIT;
        bool prior=exchange(inMenu,true);
        if(ChooseColorW(&dialog)){c=RGB(GetBValue(dialog.rgbResult),GetGValue(dialog.rgbResult),GetRValue(dialog.rgbResult));liquid::io(true);}
        inMenu=prior;drawPanel();return;
    }
    if(id==581){
        if(health::safe){utility::tell(L"Lookups stay blocked in safe mode.");return;}
        bool block=!health::blockLookups;
        if(WritePrivateProfileStringW(L"Safety",L"BlockLookups",block?L"1":L"0",settings.c_str()))health::blockLookups=block;
        else utility::tell(L"Could not save privacy setting.");
        drawPanel();return;
    }
    if(id==582){
        Str report=health::guard.saving?L"Conserving resources":L"Normal operation";
        report+=L"\nCPU (one core): "+to_wstring(health::cpu)+L"%\nPrivate memory: "+to_wstring(health::mib)+L" MiB\nSession peak: "+to_wstring(health::peak)+L" MiB";
        MessageBoxW(preferencesWindow::window,report.c_str(),L"Drift health",MB_OK|MB_ICONINFORMATION);return;
    }
    if(id==560){personal::begin();return;}
    if(id==561){
        int n=choose({L"Choose local icon folder…",L"Reload icon pack",L"Use system icons"},L"");
        if(n<0)return;
        if(n==2){packs::load({},true);return;}
        if(n==1&&!personal::pack.empty()){packs::load(personal::pack,true);return;}
        BROWSEINFOW b{};b.hwndOwner=preferencesWindow::window;b.lpszTitle=L"PNG or ICO files named after apps, e.g. explorer.png";b.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;
        inMenu=true;auto pid=SHBrowseForFolderW(&b);inMenu=false;
        if(pid){wchar_t dir[MAX_PATH]{};bool ok=SHGetPathFromIDListW(pid,dir);CoTaskMemFree(pid);
            if(ok&&!PathIsUNCW(dir))packs::load(dir,true);}
        return;
    }
    if(id==562||id==564||(id>=570&&id<570+personal::Count)){
        if(id==562){personal::wallpaper=!personal::wallpaper;if(personal::wallpaper)plusui::sampleGlass();}
        else if(id==564)personal::morph=!personal::morph;
        else{
            auto& v=personal::material[id-570];
            int n=choose(personal::names,personal::names[v]);if(n<0)return;v=n;
        }
        personal::io(true);syncGlass();rebuild(true);floating::refreshTheme();drawBar();drawPanel();return;
    }
    if(id>=540&&id<=548){
        using namespace style13;
        if(id==540){
            vector<Str> list{L"Segoe UI",L"Inter",L"DM Sans",L"Segoe UI Variable",L"Onest",L"Choose installed font…"};
            int pick=choose(list,family);if(pick<0)return;
            if(pick==5){
                LOGFONTW lf{};lf.lfHeight=-16;wcsncpy_s(lf.lfFaceName,family.c_str(),_TRUNCATE);
                CHOOSEFONTW dlg{sizeof(dlg)};dlg.hwndOwner=preferencesWindow::window;dlg.lpLogFont=&lf;
                dlg.Flags=CF_SCREENFONTS|CF_INITTOLOGFONTSTRUCT|CF_FORCEFONTEXIST|CF_NOVERTFONTS;
                inMenu=true;bool ok=ChooseFontW(&dlg);inMenu=false;if(!ok)return;family=lf.lfFaceName;
            }else family=list[pick];
        }
        if(id==541)filled=!filled;
        if(id==542){suggested=!suggested||opt.startSource==3;if(suggested&&opt.startSource==3){opt.startSource=1;opt.profile(true);}}
        if(id==543)applications=!applications;
        if(id==544){int n=choose(headers,headers[headerMode]);if(n>=0)headerMode=n;}
        if(id==545){minimal=!minimal;style13::expanded=false;if(minimal){if(opt.barEdge!=ABE_TOP)removeBar();opt.barEdge=ABE_TOP;opt.profile(true);}}
        if(id==546)compactMusic=!compactMusic;
        if(id==547)musicHover=!musicHover;
        if(id==548)mediaTint=!mediaTint;
        style13::io(true);if(id==545)position();drawBar();drawPanel();floating::refreshTheme();return;
    }
    if(id==531){workspace::manage();return;}
    if(id==532){floating::manage();return;}
    if(id==533){
        islandEvents::enabled=!islandEvents::enabled;
        WritePrivateProfileStringW(L"Experience",L"IslandEvents",islandEvents::enabled?L"1":L"0",settings.c_str());
        drawPanel();return;
    }
    if(id>=520&&id<=524){
        using namespace studioPrefs;
        if(id==524){
            vector<Str> labels,ids;
            for(auto& a:alerts)if(!a.source.empty()&&!a.source.starts_with(L"drift.")&&find(ids.begin(),ids.end(),a.source)==ids.end()){
                ids.push_back(a.source);labels.push_back(a.app+L" · "+tones[appSound(a.source)]);
            }
            if(ids.empty()){utility::tell(L"Apps appear here after you receive a Windows notification from them.");return;}
            int a=choose(labels,L"");if(a<0)return;
            auto choices=tones;choices.push_back(L"Use Other apps");
            int choice=choose(choices,tones[appSound(ids[a])]);if(choice<0)return;
            WritePrivateProfileStringW(L"Chimes",appKey(ids[a]).c_str(),choice>silent?nullptr:to_wstring(choice).c_str(),settings.c_str());
            appearance::chime(appSound(ids[a]),true);
        }else{
            auto& sound=voices[id-520];int i=choose(tones,tones[sound]);if(i<0)return;
            sound=i;io(true);appearance::chime(i,true);
        }
        drawPanel();return;
    }
    if(id>=510&&id<=519){
        using namespace studioPrefs;
        auto pick=[&](int& current,const vector<Str>& labels){int i=choose(labels,labels[current]);if(i>=0)current=i;};
        if(id==510)pick(provider,providers);
        if(id==511){
            Str path;
            if(!ai::sourceFile(provider).empty()){
                int i=choose({L"Choose a new file",L"Disconnect file"},L"");if(i<0)return;
                if(i==1)path=L"-";
            }
            if(path.empty())path=chooseFile(L"Usage feed · rate_limits JSON",L"JSON files\0*.json\0\0");
            if(path.empty())return;
            WritePrivateProfileStringW(L"AIUsage",providers[provider].c_str(),path==L"-"?nullptr:path.c_str(),settings.c_str());
        }
        if(id==512){run(urls[provider]);return;}
        if(id==513)pick(shell,shells);
        if(id==514){desk::manage();return;}
        if(id==515){pick(effect,effects);motion::preferences();}
        if(id==517){altTab=!altTab;if(!bindStartKey(opt.winStart))altTab=0;}
        if(id==518){desk::terminal();return;}
        if(id==519&&!test){
            bool previous=exchange(inMenu,true);
            int answer=MessageBoxW(preferencesWindow::window,L"Link Drift to Claude Code and copy a statusLine setting? Merge it into your Claude Code settings to start syncing. Only usage percentages and reset times are stored. Your existing Claude settings won’t be changed.",L"Claude usage",MB_OKCANCEL|MB_ICONINFORMATION);
            inMenu=previous;if(answer!=IDOK)return;
            using Value=winrt::Windows::Data::Json::JsonValue;
            JObject config,status;
            Str exe=appPath();replace(exe.begin(),exe.end(),L'\\',L'/');
            status.SetNamedValue(L"type",Value::CreateStringValue(L"command"));
            status.SetNamedValue(L"command",Value::CreateStringValue(L"\""+exe+L"\" --claude-usage"));
            config.SetNamedValue(L"statusLine",status);
            if(!picker::copy(config.Stringify().c_str())){utility::tell(L"Couldn’t copy setup.");return;}
            WritePrivateProfileStringW(L"AIUsage",L"Claude",ai::claudeFile().c_str(),settings.c_str());
            ai::current={};localData(false,true);
        }
        io(true);if(id==510||id==511){ai::current={};localData(false,true);}
        drawBar();drawPanel();return;
    }
    if(id>=bindings::first){
        bindings::editing=id-bindings::first;drawPanel();return;
    }
    auto clicked=rows[n+pageScroll];
    if(id==DoubleAction||id==DoubleDetail){
        int next=doubleClick::action;
        if(id==DoubleAction)next=choose(doubleClick::names,doubleClick::names[next]);
        if(next>=0&&doubleClick::configure(next)){rememberChange(id,clicked.title);drawPanel();}
        return;
    }
    if(id==RecentChanges){
        if(changes.empty())return;
        vector<Str> names;
        for(auto& c:changes)names.push_back(c.title+L" · "+(c.second?L"Second display":pages[c.target]));
        int pick=choose(names,L"");
        if(pick<0||pick>=int(changes.size()))return;
        auto c=changes[pick];
        if(c.target==1)editingSecond=c.second&&opt.secondBar;
        openPrefs(c.target);
        for(int i=0;i<int(rows.size());++i)if(rows[i].id==c.id){
            highlightRow=i;pageScroll=max(0,i-pageRows()/2);drawPanel();break;
        }
        return;
    }
    namespace a=appearance;
    if(id>=a::Background&&id<=a::AppTarget){
        switch(id){
        case a::Background:case a::TextColor:case a::IconColor:{
            if(id!=a::Background){
                int pick=choose({L"Automatic contrast",L"Choose color…"},L"");
                if(pick<0)return;
                if(!pick){(id==a::TextColor?a::useText:a::useIcons)=0;break;}
            }
            int& rgb=id==a::Background?a::base:id==a::TextColor?a::foreground:a::icons;
            int c=wheel::chooseColor(rgb);if(c<0)return;rgb=c;
            if(id==a::Background){a::theme=a::Custom;if(!a::strength)a::strength=80;plusui::adaptive=false;}
            else (id==a::TextColor?a::useText:a::useIcons)=1;
            break;}
        case a::Finish:a::solid=!a::solid;break;
        case a::PreviewPane:a::previewPane=!a::previewPane;break;
        case a::Colored:a::colorful=!a::colorful;break;
        case a::SaveTheme:case a::LoadTheme:a::themeFile(id==a::LoadTheme);break;
        case a::Indicator:{int n=choose(a::indicators,clicked.value);if(n<0)return;a::marker=n;break;}
        case a::Mono:a::mono=!a::mono;break;
        case a::DockDisplay:{
            dockScreen::refresh();vector<Str> choices;
            for(auto& m:dockScreen::displays)choices.push_back(dockScreen::name(m));
            if(choices.empty())return;
            int i=choose(choices,dockScreen::label());if(i<0)return;
            dockScreen::switchTo(i);break;}
        case a::Progress:a::progress=!a::progress;break;
        case a::ResetDock:a::marker=a::gap=a::mono=0;a::progress=1;a::padding=22;a::hideDelay=235;a::sensitivity=2;opt.dockSize=opt.iconSize=100;zoom=150;break;
        case a::ResetBar:opt.barSize=100;opt.secondSize=120;break;
        case a::ResetLauncher:a::launcherSize=100;opt.startPosition=0;break;
        case a::Profile:{int n=choose(a::profileNames,clicked.value);if(n>=0)a::switchProfile(n);return;}
        case a::SaveProfile:a::switchProfile(-1);return;
        case a::AutoProfile:a::autoProfile=!a::autoProfile;break;
        case a::ProfileApp:{
            int n=a::linkedApp.empty()?0:choose({L"Choose app…",L"Remove link"},L"");
            if(n<0)return;
            Str path=n?L"":chooseFile(L"Choose a desktop app",L"Application\0*.exe\0\0");
            if(!n&&(path.empty()||!lower(path).ends_with(L".exe")))return;
            a::linkedApp=path;
            WritePrivateProfileStringW(L"LocalTools",L"ProfileApp",path.c_str(),settings.c_str());break;}
        case a::AppTarget:{
            int n=choose(a::profileNames,clicked.value);if(n<0)return;
            a::target=n;break;}
        case a::RestoreClicks:a::restoreClicks();return;
        default:return;
        }
        rememberChange(id,clicked.title);plusui::settingsIO(true);opt.profile(true);persist();floating::refreshTheme();utility::pad::refresh();
        if(id==a::ResetDock||id==a::ResetBar||id==a::DockDisplay)position();
        else{syncGlass();rebuild(true);placeEdge();drawBar();drawPanel();}
        return;
    }
    if(id==ThemeChoice||id==AccentChoice||id==ResetStyle){
        if(id==ThemeChoice){
            int pick=choose(appearance::themes,clicked.value);
            if(pick<0)return;
            appearance::preset(pick);
        }else if(id==AccentChoice){
            if(x<418||x>=628)return;
            int pick=(x-418)/30;
            if(pick==6){
                int c=wheel::chooseColor(appearance::custom);
                if(c<0)return;
                appearance::custom=c;
            }else if(pick==appearance::color)return;
            appearance::color=pick;
        }else{
            if(MessageBoxW(preferencesWindow::window,L"Reset theme, color, opacity and motion settings?",L"Restore appearance",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
            appearance::preset(0);appearance::color=0;
            for(auto& v:personal::material)v=0;
            personal::wallpaper=false;personal::intensity=42;personal::spring=20;personal::morph=true;personal::io(true);
            a::edge=15;a::radius=100;a::shadow=16;a::blur=100;a::colorful=1;
            opt.opacity=defaultSlider(4);plusui::speed=defaultSlider(87);plusui::reduced=false;
            motion::preferences();opt.profile(true);syncGlass();
        }
        plusui::adaptive=a::theme==a::Automatic||a::theme==a::Crystal;
        syncGlass();
        if(id!=AccentChoice)plusui::sampleGlass();
        rememberChange(id,clicked.title);
        plusui::settingsIO(true);floating::refreshTheme();utility::pad::refresh();rebuild(true);drawBar();drawPanel();return;
    }
    if(id==ScrollVolume||id==OpenLabels){
        auto& flag=id==ScrollVolume?plusui::scrollVolume:plusui::openLabels;
        flag=!flag;plusui::settingsIO(true);rememberChange(id,clicked.title);
        if(id==OpenLabels){rebuild(true);dockSides();}
        drawPanel();return;
    }
    if(id==DockAlerts||id==RevealAlerts){
        bool& flag=id==DockAlerts?plusui::dockAlerts:plusui::revealAlerts;
        flag=!flag;
        if(!plusui::dockAlerts||!plusui::revealAlerts)attention::holdUntil=0;
        rememberChange(id,clicked.title);
        plusui::settingsIO(true);drawPanel();return;
    }
    bool resize=false;
    if((id>=83&&id<=98)||id==80){
        if(clicked.toggle)rememberChange(id,clicked.title);
        plusui::action(id);return;
    }
    if(isBarWidget(id)){
        int key=id-100;
        int& previous=opt.lastZone[editingSecond][key];
        int value=widgetChoice(x,w.zone[key],previous?previous:3);
        if(value==w.zone[key])return;
        rememberChange(id,clicked.title);
        previous=value?value:w.zone[key];
        {
            if(!value)plusui::rememberWidget(editingSecond,key);
            w.zone[key]=value;
            if(key==ui::Desktops&&value)desktops::refresh();
            if((key==ui::WifiButton||key==ui::BluetoothButton)&&value)radios();
            if(key==ui::Weather&&value&&opt.location.empty()){opt.profile(true);drawBar();openPrefs(6);return;}
            if(key==ui::Wireless||key==ui::Limits)localData();
            if(key==ui::Monitor||key==ui::Privacy)samplePC();
        }
    }else switch(id){
    case 390:run(L"https://github.com/Pabschmir/Drift/releases/latest");return;
    case 300:floating::open(FOCUSVIEW);return;
    case 301:floating::open(GAMEVIEW);return;
    case 302:floating::open(VISUALVIEW);return;
    case 303:floating::open(DEVICEVIEW);return;
    case IslandMode:
        if(x<329||x>=629)return;
        plusui::island=(x-329)/75;plusui::settingsIO(true);resize=true;break;
    case 3960:{
        auto& paths=plusui::efficiencyExceptions;
        vector<Str> options{L"Add application…"};
        for(auto& path:paths)options.push_back(L"Remove "+path);
        int choice=choose(options,L"");if(choice<0)return;
        if(choice==0){
            auto file=chooseFile(L"Exclude from efficiency mode",L"Applications\0*.exe\0\0");
            size_t used=file.size();for(auto& path:paths)used+=path.size()+1;
            if(file.empty()||used>=8191||any_of(paths.begin(),paths.end(),[&](auto& path){return !_wcsicmp(file.c_str(),path.c_str());}))return;
            paths.push_back(file);
        }else paths.erase(paths.begin()+choice-1);
        plusui::saveExceptions();break;
    }
    case AutoGaming:plusui::autoGame=!plusui::autoGame;plusui::settingsIO(true);break;
    case GameExe:{
        Str next;
        int action=plusui::gamePath.empty()?0:choose({L"Choose game…",L"Remove game"},L"");
        if(action<0)return;
        if(action==0){
            next=chooseFile(L"Detect a running game",L"Application\0*.exe\0\0");if(next.empty())return;
        }else if(MessageBoxW(preferencesWindow::window,L"Remove this game from automatic detection?",L"Drift",MB_YESNO)!=IDYES)return;
        plusui::gamePath=next;WritePrivateProfileStringW(L"LocalTools",L"Game",next.c_str(),settings.c_str());break;
    }
    case BarLyrics:
        plusui::barLyrics=!plusui::barLyrics;plusui::settingsIO(true);
        if(plusui::barLyrics&&!opt.widgets.zone[ui::Music])opt.widgets.zone[ui::Music]=1;
        break;
    case OnlineLyrics:
        if(!plusui::onlineLyrics){
            inMenu=true;
            int answer=MessageBoxW(preferencesWindow::window,L"Send music titles and artist names to LRCLIB for lyrics? This includes videos with a recognizable artist and song title.",L"Online lyrics",MB_YESNO|MB_DEFBUTTON2);
            inMenu=false;if(answer!=IDYES)return;
        }
        plusui::onlineLyrics=!plusui::onlineLyrics;
        WritePrivateProfileStringW(L"LocalTools",L"LyricsOnline",plusui::onlineLyrics?L"1":L"0",settings.c_str());
        lyrics::key.clear();++lyrics::generation;break;
    case OpenNotes:utility::perform(tiles::Notes);return;
    case OpenConverter:utility::perform(tiles::Convert);return;
    case CaptureApp:utility::chooseScreenshot();drawPanel();return;
    case SearchPlacement:{
        int value=choose(launcher::placements,clicked.value);
        if(value<0||opt.startPosition==value)return;
        opt.startPosition=value;rememberChange(id,clicked.title);break;
    }
    case WeatherDock:{
        auto it=find(pins.begin(),pins.end(),L"drift:weather");
        if(it!=pins.end()){shelfOrder.remove(int(it-pins.begin()));pins.erase(it);}
        else if(!placeDockPin(L"drift:weather",-1)){utility::tell(L"The dock is full.");return;}
        rememberChange(id,clicked.title);completeDockEdit();drawPanel();return;
    }
    case 200:plusui::openHub(L">");return;
    case 201:showPanel(RETICLE);return;
    case 202:showPanel(MIX);return;
    case 203:showPanel(CENTER);return;
    case 77:{
        int j=choose(launcher::sources,launcher::sources[opt.startSource]);
        if(j>=0){opt.startSource=j;style13::suggested=j!=3;style13::io(true);}
        break;
    }
    case 82:opt.webPreview=!opt.webPreview;break;
    case 78:WritePrivateProfileStringW(L"StartHidden",nullptr,nullptr,settings.c_str());break;
    case 74:
        if(bindStartKey(!opt.winStart))opt.winStart=!opt.winStart;
        else utility::tell(L"Windows key unavailable");
        break;
    case 75:{
        auto file=chooseFile(L"Choose a Start icon",L"PNG image\0*.png\0\0");
        if(file.empty())return;
        auto art=readStartArt(file);
        if(!art){utility::tell(L"Could not read this PNG");return;}
        startArt=art;opt.startImage=file;rebuild(true);break;
    }
    case 76:startArt.reset();opt.startImage.clear();rebuild(true);break;
    case 6:opt.previews=!opt.previews;hidePreview();break;
    case 7:startup();atLogin=launchValue()==launchCommand();break;
    case 8:autoDock=!autoDock;resetEdge();break;
    case 9:sideGesture=!sideGesture;dockSides();break;
    case 10:swapShell();resize=true;break;
    case 11:checkUpdates();return;
    case 12:run(sysFile(L"Taskmgr.exe"));return;
    case 13:PostMessage(bar,WM_CLOSE,0,0);return;
    case 14:opt.nativeTray=!opt.nativeTray;trayExpanded=false;KillTimer(bar,35);break;
    case 68:
        center::ensure();
        if(center::editing)return;
        if(center::hasPicker()){
            erase_if(center::book.current().items,[](auto& m){return m.kind==tiles::Picker;});
            if(opt.center.order.size()>1)erase(opt.center.order,int(tiles::Picker));
        }
        else {
            if(center::book.current().items.size()>=32)return;
            if(!opt.center.has(tiles::Picker))opt.center.order.push_back(tiles::Picker);
            center::add(center::book,tiles::Picker,1);center::resolve(center::book.current());
        }
        center::persistBoard();
        break;
    case 66:editingSecond=!editingSecond;pageScroll=0;break;
    case 67:if(editingSecond)opt.secondSeconds=!opt.secondSeconds;else opt.seconds=!opt.seconds;break;
    case 64:opt.secondBar=!opt.secondBar;editingSecond=opt.secondBar;resize=true;break;

    case 60:case 61:{
        auto& edge=id==60?opt.dockEdge:editingSecond?opt.secondEdge:opt.barEdge;
        int pick=choose({L"Left",L"Top",L"Right",L"Bottom"},edgeLabels[edge]);
        if(pick>=0&&pick!=edge){
            if(id==61&&!editingSecond){removeBar();style13::minimal=style13::expanded=false;style13::io(true);}
            edge=pick;resize=true;hidePreview();hideTip();
        }
        break;
    }
    case 62:{
        int pick=choose({L"Off",L"Indonesia"},opt.holidays?L"Indonesia":L"Off");
        if(pick>=0){opt.holidays=pick==1;syncHolidays(true);}
        break;
    }
    case 63:syncHolidays(true);drawPanel();return;
    case 57:lowDock=!lowDock;resize=true;break;
    case 58:showPanel(TRAY);return;
    case 59:showPanel(INBOX);return;
    case 56:opt.trayClickMenu=!opt.trayClickMenu;break;
    case 55:{
        int choice=choose({L"Compact • scroll",L"Show all"},opt.fullTray?L"Show all":L"Compact • scroll");
        if(choice>=0){opt.fullTray=choice==1;trayFirst=0;}
        break;
    }
    case 15:w=editingSecond?Options::minimal():ui::Layout{};break;
    case 16:{
        int i=choose({L"1",L"2",L"3"},to_wstring(opt.clockCount));
        if(i>=0){opt.clockCount=i+1;}
        break;
    }
    case 20:case 21:case 22:{NameDialog data{opt.city[id-20],true,L"Clock label"};if(inputName(data)){opt.city[id-20]=data.text.substr(0,18);}break;}
    case 25:case 26:case 27:{
        DYNAMIC_TIME_ZONE_INFORMATION zone{};vector<Str> all;
        for(DWORD i=0;EnumDynamicTimeZoneInformation(i,&zone)==ERROR_SUCCESS;i++)all.emplace_back(zone.TimeZoneKeyName);
        sort(all.begin(),all.end());
        int i=choose(all,opt.zone[id-25]);if(i>=0){opt.zone[id-25]=all[i];opt.city[id-25]=zoneTitle(all[i]);}break;
    }
    case 30:{auto file=chooseFile(L"Link a local or Drive-synced calendar",L"iCalendar\0*.ics\0\0");if(!file.empty()){opt.calendar=file;reloadSchedule();}break;}
    case 31:reloadSchedule();break;
    case 32:opt.calendar.clear();reloadSchedule();break;
    case 33:w.zone[ui::Music]=w.zone[ui::Music]?0:3;break;
    case 34:opt.cover=!opt.cover;syncTrack();break;
    case 35:{
        vector<Str> all={L"Spotify",L"Automatic"};all.insert(all.end(),players.begin(),players.end());
        auto names=all;for(auto& s:names)s=sessionName(s);
        int i=choose(names,sessionName(opt.player));if(i>=0){opt.player=all[i];syncTrack();}break;
    }
    case 36:syncTrack();break;
    case 37:forceNotice();return;
    case 38:{int i=choose({L"Top left",L"Top center",L"Top right"},rows[n+pageScroll].value);if(i>=0){opt.anchor=i;forceNotice();}break;}
    case 81:opt.hideNative=!opt.hideNative;break;
    case 39:opt.banners=!opt.banners;break;
    case 40:opt.quiet=!opt.quiet;break;
    case 41:w.zone[ui::Badges]=w.zone[ui::Badges]?0:3;break;
    case 42:accessClick();return;
    case 43:testWindowsToast();return;
    case 44:systemSwitch(true);return;
    case 45:{NameDialog data{opt.location,true,L"Town or postal code, e.g. Dalung, ID"};
        if(inputName(data)){opt.location=data.text;getWeather();}break;}
    case 46:opt.fahrenheit=!opt.fahrenheit;if(!opt.location.empty())getWeather();break;
    case 47:getWeather();break;
    case 48:opt.location.clear();getWeather();break;
    case 49:run(L"https://open-meteo.com/");return;
    case 50:{int k=choose({L"Built-in only",L"Built-in + optional sources",L"Add status file…"},L"");
        if(k<0)return;
        if(k<2){opt.batteryTool=k?L"":L"native";mergeBatteries();localData(true);break;}
        auto file=chooseFile(L"Choose BatteryHub status.json",L"Status JSON\0*.json\0\0");if(!file.empty()){opt.batteryTool=file;localData(true);}break;}
    case 51:localData(true);break;
    case 52:opt.batteryTool.clear();localData(true);break;
    case 53:localData(false,true);break;
    case 54:{
        auto file=chooseFile(L"Import banner position",L"Drift position\0*.ini\0\0");
        if(file.empty())return;
        int x=GetPrivateProfileIntW(L"Personal",L"BannerX",-1,file.c_str());
        int y=GetPrivateProfileIntW(L"Personal",L"BannerY",-1,file.c_str());
        int anchor=GetPrivateProfileIntW(L"Personal",L"Anchor",-1,file.c_str());
        if(x<0||y<0||x>10000||y>10000||anchor<0||anchor>3){
            MessageBoxW(preferencesWindow::window,L"No valid banner position in this file.",L"Drift",MB_OK);return;
        }
        opt.anchor=anchor;opt.customX=x;opt.customY=y;forceNotice();break;
    }
    }
    if(clicked.toggle){
        buildRows();
        for(auto& r:rows)if(r.id==id&&r.on!=clicked.on){rememberChange(id,clicked.title);break;}
    }
    if(id==8||id==9||id==10||id==57)persist();
    else if(!test)opt.profile(true);
    if(resize)position();else{drawBar();drawPanel();}
}
