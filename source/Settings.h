#include "Capture.h"
#include "Bindings.h"
#include "IconAccount.h"
namespace iconManager {
    enum Control {Provider=4910,Account,Auto,Names,Approve,Refresh,Manual,System,Credits,Preview,Apply};
    bool control(int id){return id>=Provider&&id<=Apply;}
    extern bool expanded,enabled,pendingApproval,scanning;
    extern Str status,results;
    extern bool preparing,staging,ready,manual;
    bool remote();
    Str previewTitle();
    void paintSamples(Paint&,int,int,int);
    extern shared_ptr<iconLibrary::Task> job;
    extern iconAccount::Result account;
    void action(int id);
    bool active();
    Str countLabel();
    Str detail(int id){
        if(id==Names)return L"Only names, never paths";
        if(id==Approve)return L"45 searches per 30 days · Includes future apps";
        if(health::safe)return L"Unavailable in safe mode";
        if(!expanded&&!active())return L"macOS Icons and local packs";
        if(job||scanning||pendingApproval)return status;
        if(preparing)return L"Preparing preview…";
        if(!remote())return results.empty()?status:results;
        if(health::blockLookups)return L"Offline · lookups blocked";
        if(account==iconAccount::Result::denied)return L"Invalid key · reconnect";
        if(status.starts_with(L"Limited")||status.starts_with(L"Partial")||status==L"Provider unavailable"||
            status.starts_with(L"Offline")||status==L"Download failed"||status.starts_with(L"Check pack"))return status;
        return results.empty()?status:results;
    }
}
#include "DoubleClick.h"
namespace agenda {void manage(int);}
namespace preferencesWindow {
    HWND window=nullptr;bool pinned=false;
    void open();void close();void paint();void finish();
    bool visible(){return window&&IsWindowVisible(window);}
}
int prefsW=0,prefsH=0;
bool adjustingPrefs=false;
constexpr int maxPrefsHeight=2160;
int sideExtra(){return prefsW>=820?44:0;}
int prefsExtra(){return prefsW?prefsW-658-sideExtra():clamp(int(screenW/dpi)-690,0,150);}
int prefsWidth(){return 658+prefsExtra()+sideExtra();}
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
namespace appearancePage {
constexpr bool enabled=true;
bool active();
}
int prefsHeight(){return prefsH?prefsH:clamp(settingsRoom(),380,852);}
constexpr int rowTop=92, rowHeight=50, rowPitch=rowHeight+design::space::tight;
Str prefQuery;
bool appearancePage::active(){return enabled&&page==15&&prefQuery.empty()&&personal::wizard<0;}
bool advancedType=false;
int editSymbol=0;
const vector<Str> symbolPacks={L"Adaptive",L"Outline",L"Filled",L"Windows"};
int navScroll=0,sliderOffset=0;
bool hidePreviewCard=false;
#include "DockSelector.h"
bool previewAllowed(){return prefQuery.empty()&&(page==15||page==13)&&prefsHeight()>=570;}
bool visualPage(){return previewAllowed()&&!hidePreviewCard;}
namespace displayUI {bool active();int stripH();}
int contentTop(){return rowTop+(dockUI::active()?dockUI::height():displayUI::active()?displayUI::stripH():visualPage()?83:0);}
int columns(){return prefsExtra()>=477&&prefQuery.empty()&&(page==15||page==19)?2:1;}
int columnStep(){return (445+prefsExtra())/columns();}
int columnExtra(){return columnStep()-445;}
int pageRows(){return columns()*max(1,(prefsHeight()-contentTop()-design::space::pad)/rowPitch);}
int settingsRowAt(int x,int y){
    return layoutCore::drift_settings_hit(x-201-sideExtra(),y-contentTop(),columnStep(),columns(),rowPitch,rowHeight,pageRows());
}
const wchar_t* pages[]={L"General",L"Desktop bar",L"Dock & taskbar",L"Clocks & calendar",L"Media",L"Notifications",L"Weather",L"PC monitor",L"Wireless devices",L"AI usage",L"System tray",L"Start & search",L"Quick tools",L"Layouts & profiles",L"Updates",L"Appearance",L"Keybinds",L"Advanced",L"Capture",L"Widgets"};
const wchar_t* captions[]={L"Manage startup, gaming mode and recent changes.",L"Turn on a widget to choose where it appears.",L"Choose when the dock appears and how it behaves.",L"Combine iCloud, Google and local .ics events.",L"Choose which apps can appear in the player.",L"Manage Windows sync, banners and unread indicators.",L"Conditions from Open-Meteo refresh every 30 minutes.",L"Live readings while this page or its widget is open.",L"Battery readings marked Last may be out of date.",L"Account limits · Codex or a linked local usage feed.",L"Choose how the tray opens and how icons respond.",L"Customize the launcher and its search results.",L"Open tools here or type > in Start for more commands.",L"Save layouts and choose window zones for each screen.",L"Drift 1.0 Preview   ·   Release notes, updates and recovery.",L"Preview changes here. Click a slider value to reset it.",L"Click a row, then use Ctrl or Alt + a key. Delete clears it.",L"System diagnostics, layout backups and recovery.",L"Save clips and recordings locally.",L"Widget library · Press Ctrl+F to search by name or action."};
constexpr wchar_t pageIcon[]={0xE713,0xE737,0xE7F4,0xE787,0xE8D6,0xEA8F,0xE706,0xE9D9,0xE702,0xE756,0xE74A,0xE721,0xE90F,0xE8A9,0xE895,0xE790,0xE765,0xE9F5,0xE714,0xECA5};
constexpr int navOrder[]={0,5,8,14,17,15,1,2,10,13,11,16,12,18,19,4,3,6,7,9};
#include "SettingsRail.h"
static_assert(size(navOrder)==settingsRail::count);
PCWSTR navLabel(int id){
    return id==16?L"Shortcuts":id==19?L"Widget library":pages[id];
}
Str settingsPath(int id){
    auto g=settingsRail::groups[settingsRail::owner(id)];
    Str path=g.title;
    if(g.count>1)path+=Str(L"  ›  ")+settingsRail::section(id,pages[id]);
    return path;
}
enum PreferenceId {ThemeChoice=85, AccentChoice=204, ResetStyle, DockAlerts, RevealAlerts, RecentChanges, SearchPlacement, CaptureApp, WeatherDock, OpenNotes, OpenConverter, AutoGaming, GameExe, IslandMode, BarLyrics, OnlineLyrics, DoubleAction, DoubleDetail, ScrollVolume, OpenLabels, BrowserMedia=4200, MediaExclusions};
enum StartPreference {StartKeyboard=4202,StartSpecific};
bool placeDockPin(const Str&,int);
void completeDockEdit();
constexpr int pageCount=int(size(navOrder));
static_assert(size(pages)==pageCount&&size(captions)==pageCount&&size(pageIcon)==pageCount);
struct SettingRow{int id;Str title,value;bool toggle=false,on=false;};
vector<SettingRow> rows;
bool& editingSecond=displays::editing;
namespace displayUI {void changed();}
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
int appearanceSection=0;
constexpr const wchar_t* sections[]={L"All",L"Themes",L"Material",L"Type & icons",L"Motion",L"Island"};
int appearanceGroup(int id){
    if(iconManager::control(id))return 3;
    if(id==IslandMode||id==2808||(id>=2810&&id<=2812))return 5;
    if(id==2805||id==86||id==515||id==87||id==564||id==565)return 4;
    if(id==540||id==541||id==561||(id>=2800&&id<=2807)||id==appearance::Colored||id==appearance::IconColor)return 3;
    if(id==signature::action||id==3950||id==ThemeChoice||id==AccentChoice||id==ResetStyle||id==appearance::TextColor||id==appearance::SaveTheme||id==appearance::LoadTheme)return 1;
    return 2;
}
#include "SearchSettings.h"
#include "SettingsSections.h"
namespace widgetLibrary {
enum Action {Back=7000,Preview,Configure,BarScreen,BarZone,BarOrder,BoardPage,BoardPin,BoardOrder,DockScreen,DockPin,DockOrder,DockOptions,BarOptions,Browse=7100};
int selected=-1;
bool entry(int id){return id>=Browse&&id<Browse+widgets::count;}
void build();
void edit(int);
}
void buildRows(bool allSections=false){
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
    if(page==19)widgetLibrary::build();
    else if(page==18){
        captureUI::settingsRows(row,toggle,!prefQuery.empty());
        if(captureUI::section==5||!prefQuery.empty())for(int i=16;i<int(bindings::actions.size());++i)row(bindings::first+i,bindings::actions[i],bindings::label(i));
    }else if(page==17){
        row(0,L"Version",L"1.0 Preview");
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
        if(signIn::known)toggle(7,signIn::packaged?L"Launch at sign-in":L"Register at sign-in",signIn::on);
        else row(7,L"Launch at sign-in",signIn::status);
        row(4500,L"Windows Startup apps",signIn::known?signIn::status:L"Check…");
        row(4501,L"Startup diagnostics",L"View log");
        toggle(AutoGaming,L"Automatic gaming efficiency",plusui::autoGame);
        row(3960,L"Efficiency exceptions",plusui::efficiencyExceptions.empty()?L"Choose app…":to_wstring(plusui::efficiencyExceptions.size())+L" apps");
        if(plusui::autoGame&&plusui::playingGame)row(0,L"Gaming mode",L"Game detected");
        if(plusui::autoGame)row(GameExe,L"Additional game",plusui::gamePath.empty()?L"Choose EXE…":PathFindFileNameW(plusui::gamePath.c_str()));
        toggle(84,L"Gaming mode in full screen",plusui::game);
        row(RecentChanges,L"Recently changed",changes.empty()?L"No changes yet":to_wstring(changes.size())+L" this session");
        row(92,L"Undo last removal",plusui::undo.empty()?L"Nothing to undo":L"Restore");
        row(13,L"Exit Drift",L"Ctrl + Alt + Shift + D");
    }else if(page==15){
        row(3950,L"Themes & colours",themeUI::active()?themeUI::current.name:L"Explore");
        row(IslandMode,L"Bar style",plusui::barStyles[plusui::island]);
        if(plusui::island==3){
            const wchar_t* labels[]={L"Left notch",L"Center notch",L"Right notch"};
            for(int j=0;j<3;j++)row(2810+j,labels[j],design::visibilityNames[design::visibility[j]]);
            row(2808,L"Hide delay",to_wstring(design::hideDelay)+L" ms");
        }
        row(a::Radius,L"Corner roundness",sizeVal(a::radius));
        row(liquid::modeId,L"Rendering & capture",liquid::modes[liquid::quality]);
        row(540,L"Interface font",style13::family);
        row(2800,L"Interface symbols",symbolPacks[design::pack]);
        row(2801,L"Type & symbols",advancedType?L"Collapse":L"Customize…");
        if(advancedType||!prefQuery.empty()){
            row(2802,L"Heading weight",to_wstring(design::weight));
            row(2803,L"Letter spacing",to_wstring(design::tracking));
            row(2804,L"Line height",sizeVal(design::leading));
            row(2806,L"Choose symbol",design::symbols[editSymbol].name);
            int selected=design::overrideIndex[editSymbol];
            row(2807,L"Replace with",selected?design::symbols[selected-1].name:L"Original");
        }
        row(2805,L"Animation intensity",sizeVal(design::intensity));
        toggle(541,L"Filled settings icons",style13::filled);
        row(ThemeChoice,L"Classic themes",appearance::themes[appearance::theme]);
        row(AccentChoice,L"Accent color",appearance::names[appearance::color]);
        {
            namespace im=iconManager;
            row(561,L"Active icon pack",compact(packs::title(personal::pack),22));
            row(im::Provider,im::staging?L"Preview · "+im::previewTitle():im::active()?L"macOS Icons":L"Icon packs",
                im::job?L"Stop":im::staging?L"Cancel":im::expanded?L"Close":im::active()?L"Manage…":L"Explore…");
            if(im::expanded){
                if(im::pendingApproval){
                    row(im::Names,L"App names",im::countLabel());
                    row(im::Approve,L"Share app names only",L"Review & allow…");
                }else{
                    if(im::preparing||im::ready)row(im::Preview,L"Your applications",im::preparing?L"Loading…":L"");
                    if(im::staging&&im::ready&&!im::job)row(im::Apply,L"Apply this pack",L"Apply");
                    if(!im::staging){
                        row(im::Manual,L"Manage icons",L"Edit an app…");
                        if(!personal::pack.empty())row(im::Refresh,L"Refresh icons",im::job?L"Working…":L"Refresh");
                        if(!personal::pack.empty())row(im::System,L"Restore original icons",L"Use system");
                    }
                }
                if(im::remote()){
                    if(!im::staging)toggle(im::Auto,L"Automatic matching",im::enabled);
                    row(im::Account,L"macOSicons connection",im::account==iconAccount::Result::valid?L"Connected":im::account==iconAccount::Result::denied?L"Replace key…":L"Connect…");
                    if(!im::pendingApproval)row(im::Names,L"App names",im::countLabel());
                    row(im::Credits,L"Artwork credits",L"macOSicons.com");
                }
            }
        }
        toggle(562,L"Wallpaper colours",personal::wallpaper);
        if(personal::wallpaper)row(563,L"Wallpaper intensity",sizeVal(personal::intensity));
        row(a::Finish,L"Default finish",a::solid?L"Matte":L"Glass");
        for(int i=0;i<personal::Count;i++)
            row(570+i,Str(personal::areas[i])+L" material",themeUI::active()&&themeUI::layer(i).material?Str(L"Theme · ")+personal::names[themeUI::layer(i).material]:personal::names[personal::material[i]]);

        if(liquid::quality){
            toggle(2732,L"Adaptive luminosity",liquid::adaptive);
            row(0,L"Live glass status",liquid::status);
            row(liquid::first+2,L"Live refraction",liquid::value(2));
            row(liquid::first+3,L"Live thickness",liquid::value(3));
            row(2730,L"Advanced lens controls",liquid::expanded?L"Collapse":L"Customize…");
            if(liquid::expanded||!prefQuery.empty()){
                row(2731,L"Glass tint",L"Choose color…");
                for(int i=0;i<liquid::count;i++)if(i!=2&&i!=3&&(i!=9||liquid::quality==2))
                    row(liquid::first+i,i==0?L"Lens tint opacity":i==12?L"Live radius limit":liquid::labels[i],liquid::value(i));
            }
        }
        row(a::Background,L"Background tint",L"Choose color");
        row(a::Tint,L"Tint strength",sizeVal(a::strength));
        row(a::Opacity,L"Glass opacity",sizeVal(a::coverage));
        toggle(4100,L"Enhance readability",treatment::readable);
        for(int i=0;i<9;i++){
            int k=treatment::choices[treatment::surfaces[i]];
            row(4110+i,Str(treatment::titles[i])+L" treatment",k<0?(i>=6?L"Inherit panels":L"Inherit"):treatment::labels[k]);
        }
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
        row(signature::action,L"Restore Drift Defaults",L"Restore…");
        if(appearanceSection&&prefQuery.empty())erase_if(rows,[](auto& r){return appearanceGroup(r.id)!=appearanceSection;});
    }else if(page==11){
        searchPrefs::append();
        toggle(542,L"Show home suggestions",style13::suggested&&opt.startSource!=3);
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
        row(StartKeyboard,L"Keyboard Start monitor",startDisplay::modes[opt.startKeyboard]);
        if(opt.startKeyboard==startDisplay::Specific)row(StartSpecific,L"Selected monitor",startDisplay::selected());
        toggle(74,opt.winStart&&!test&&!startHook?L"Windows key hook unavailable":L"Windows key opens Drift",opt.winStart);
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
        if(layoutWriteFailed||profileWriteFailed)row(4501,L"Settings could not be saved",L"View log");
        dockUI::build(row,toggle);
        if(dockUI::secondary())return;
        row(a::DockDisplay,L"Move main dock",dockScreen::label());
        if(outputs::mainProfile.enabled)row(60,L"Dock position",edgeLabels[opt.dockEdge]);
        row(0,L"Open a new window",L"Middle-click a dock app");
        toggle(10,!wantTaskbar||replaceBar?L"Replace Windows taskbar":
            recoveryBlocked?L"Replacement paused · check Windows taskbar":
            !appbars::available?L"Waiting for Windows shell":
            !appbars::settled()?L"Waiting for bar placement":L"Taskbar guard unavailable",wantTaskbar);
        if(!replaceBar&&(wantTaskbar||recoveryBlocked)){
            row(4518,releasePending?L"Verify Windows taskbar":L"Taskbar replacement",L"Retry");
            row(4501,L"Taskbar diagnostics",L"View log");
        }
        if(replaceBar&&guardLink.state&&shellGuard::read(guardLink.state->secondaryPending)){
            row(4518,L"Secondary taskbar pending",L"Retry");
            row(4501,L"Taskbar diagnostics",L"View log");
        }
        if(!outputs::mainProfile.enabled)return;
        toggle(8,L"Auto-hide dock",autoDock);
        toggle(OpenLabels,L"Show labels for open apps",plusui::openLabels);
        toggle(ScrollVolume,L"Scroll to adjust app volume",plusui::scrollVolume);
        toggle(DockAlerts,L"Bounce on new notifications",plusui::dockAlerts);
        if(plusui::dockAlerts){
            toggle(RevealAlerts,L"Reveal dock for notifications",plusui::revealAlerts);
        }
        if(!replaceBar&&!wantTaskbar)toggle(57,L"Lower dock to work area edge",lowDock);
        row(2,L"Dock size",sizeVal(opt.dockSize));row(3,L"Icon size",sizeVal(opt.iconSize));
        row(a::Spacing,L"Extra icon spacing",to_wstring(a::gap)+L" px");
        row(a::Padding,L"End padding",to_wstring(a::padding)+L" px");
        row(a::Indicator,L"Running indicator",a::indicators[a::marker]);
        toggle(a::Progress,L"Show transfer progress",a::progress);
        row(a::Mono,L"Dock icon style",a::dockIconStyles[a::mono]);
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
        bool second=editingSecond;
        if(displays::connected.size()>2)row(4405,L"Companion display",displays::connected[1].name);
        if(second){
            toggle(64,L"Show bar on this display",opt.secondBar);
            toggle(4400,L"Follow primary layout",displays::follows());
            row(4401,L"Copy primary layout",L"Copy…");
        }
        if(!second||!displays::follows()){
            row(61,L"Bar position",edgeLabels[displays::edge(second)]);
            row(second?65:1,L"Bar thickness",sizeVal(displays::sizeOf(second)));
            toggle(67,L"Show seconds",displays::seconds(second));
            if(!vertical(displays::edge(second)))toggle(4403,L"Show date beside time",displays::style(second).date);
            int k=displays::style(second).glass;
            row(4404,L"Glass treatment",k<0?L"Use Appearance":treatment::labels[k]);
            if(!second)toggle(545,L"Minimal top edge · Primary",style13::minimal);
            row(4402,L"Reset this display",L"Reset…");
            row(0,L"Widgets",L"Use arrows to reorder");
            for(int i:widgets.order)row(100+i,ui::labels[i],zoneLabel(widgets.zone[i]));
            row(15,L"Restore widget layout",L"Reset");
        }else row(0,L"Independent layout",L"Saved for later");
        row(0,L"All displays",L"Shared actions");
        gesture();
    }else if(page==3){
        row(62,L"Public holidays",opt.holidays?L"Indonesia":L"Off");
        if(opt.holidays)row(63,L"Refresh holidays",holidayStatus);
        row(16,L"Clocks above calendar",to_wstring(opt.clockCount));
        for(int i=0;i<opt.clockCount;i++){
            row(20+i,L"Clock "+to_wstring(i+1)+L" label",opt.city[i]);
            row(25+i,L"Time zone",zoneTitle(opt.zone[i]));
        }
        for(int g=0;g<2;++g){
            auto& account=agenda::accounts[g];
            Str title=g?L"Google Calendar":L"Apple iCloud";
            if(!account.email.empty())title+=L" · "+account.email;
            row(4210+g,title,agenda::connecting==g?L"Cancel sign-in":account.state());
        }
        if(!agenda::choices.empty())row(4213,L"Choose calendar",L"Select…");
        if(!agenda::calendars.empty()){
            auto* current=agenda::lookup(agenda::calendars,agenda::preferred);
            row(4214,L"New events",current?current->name:L"Choose default");
            row(4212,L"Sync now",agenda::status.empty()?L"Refresh":agenda::status);
            int key=4220;
            for(auto& c:agenda::calendars)row(key++,agenda::label(c),c.visible?L"Visible · Colour…":L"Hidden");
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
        toggle(BrowserMedia,L"Show browser media",opt.mediaFilter.browsers);
        row(MediaExclusions,L"Excluded apps",opt.mediaFilter.excluded.empty()?Str(L"Add app…"):to_wstring(opt.mediaFilter.excluded.size())+L" excluded");
        row(35,L"Preferred player",opt.mediaFilter.accepts(opt.player)?sessionName(opt.player):Str(L"Automatic"));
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
        row(525,L"Preview sounds",L"Listen…");
        row(526,L"Harmonic Glass defaults",L"Apply…");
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
    if(!allSections&&prefQuery.empty()&&sectionsUI::tabs(page).count)
        erase_if(rows,[](const SettingRow& r){return sectionsUI::index(page,r.id)!=sectionsUI::selected[page];});
}
bool prefFocus=false;
namespace prefEdit {
bool selected=false;
int origin=-1,sideDelta=0,bodyDelta=0;
deque<Str> undo,redo;
void reset(){
    selected=false;origin=-1;sideDelta=bodyDelta=0;
    undo.clear();redo.clear();
}
void remember(deque<Str>& stack){
    if(stack.size()>=64)stack.pop_front();
    stack.push_back(prefQuery);
}
}
int prefSelection=0,highlightRow=-1;
struct PrefMatch {int target,index;Str title;int key=0;};
vector<PrefMatch> matches;
void findSettings(){
    matches.clear();prefSelection=pageScroll=0;highlightRow=settingsHover=-1;
    if(prefQuery.empty())return;
    int saved=page;auto key=lower(prefQuery);
    for(int id:navOrder){
        page=id;buildRows();
        auto group=settingsRail::groups[settingsRail::owner(id)];
        bool category=lower(pages[id]).find(key)!=Str::npos||
            lower(settingsRail::section(id,pages[id])).find(key)!=Str::npos||
            key==lower(group.title)||key==lower(group.compact);
        for(int i=0;i<int(rows.size());i++){
            auto& r=rows[i];
            Str haystack=lower(r.title);
            auto sections=sectionsUI::tabs(id);
            if(sections.count)haystack+=L" "+lower(sections.names[sectionsUI::index(id,r.id)]);
            if(id==11){
                if(r.id==searchPrefs::customize)haystack+=L" sort priority ranking reorder apps first";
                if(r.id==searchPrefs::first+1)haystack+=L" apps first";
            }
            if(id==19)haystack+=L" widgets "+lower(r.value);
            if(r.id==DoubleAction)haystack+=L" double click gesture desktop icons media next previous play pause mute start task manager virtual key press shortcut taskbar alignment auto-hide url win tab";
            if(id==0&&r.id==7)haystack+=L" startup login sign in launch automatically run on boot";
            if(id==5&&r.id==appearance::SoundLevel)haystack+=L" alerts sound notification volume";
            if(id==2&&r.id==appearance::DockDisplay)haystack+=L" second monitor multi dock";
            if(id==11&&r.id==searchPrefs::first+1+searchPrefs::Items)haystack+=L" hide files documents";
            if(r.id==83)haystack+=L" preview files";
            if(r.id==89)haystack+=L" snapping zones monitors";
            if(r.id==3950)haystack+=L" gallery gradient palette custom colors colours contrast appearance material backgrounds favourite import export "+(themeUI::matches(key)?key:Str{});
            if(r.id>=2801&&r.id<=2807&&r.id!=2805)haystack+=L" advanced typography type symbols";
            if(r.id==561)haystack+=L" icon packs app icons macosicons";
            if(r.id==ThemeChoice)haystack+=L" theme light dark adaptive glass appearance";
            if(r.id==liquid::modeId)haystack+=L" live soft crystal liquid glass treatment native capture pink border";
            if(r.id==IslandMode)haystack+=L" pill multi notch island bar style";
            if(r.id>=bindings::first&&r.id<bindings::first+int(bindings::actions.size()))haystack+=L" keyboard shortcut hotkey "+lower(r.value);
            if(r.id==AccentChoice)haystack+=L" colour appearance wheel custom neutral control center";
            if(r.id==captureUI::Border)haystack+=L" pink outline capture borderless permission";
            if(r.id==captureUI::ManageGames)haystack+=L" game list added excluded applications detected executable";
            if(r.id==captureUI::ShowReady)haystack+=L" hide replay ready indicator";
            if(r.id==CaptureApp)haystack+=L" sharex screen capture snip";
            if(r.id==SearchPlacement)haystack+=L" launcher alignment left right top center bottom";
            if(r.id==StartKeyboard||r.id==StartSpecific)haystack+=L" windows key shortcut primary secondary monitor cursor foreground active window display specific start";
            if(r.id==201)haystack+=L" xhair reticle";
            if(r.id==ScrollVolume)haystack+=L" hover audio mouse wheel sound per app";
            if(r.id==OpenLabels)haystack+=L" running application names text";
            if(r.id==DockAlerts)haystack+=L" bounce notifications badges";
            if(r.id==84)haystack+=L" gamemode";
            if(r.id==202)haystack+=L" audio sound";
            if(r.id==4||r.id==appearance::Blur||r.id==appearance::Opacity||r.id==liquid::modeId||(r.id>=570&&r.id<=575))haystack+=L" transparency background material opacity blur";
            if(r.id==582||r.id==liquid::modeId||r.id==86)haystack+=L" fps frame rate performance rendering cpu";
            if(id==15&&appearanceGroup(r.id)==5)haystack+=L" dynamic island notch pill";
            if(id==16)haystack+=L" hotkey shortcut";
            if(r.id==3950&&themeUI::active())haystack+=L" "+lower(themeUI::current.name);
            if(!category&&haystack.find(key)==Str::npos)continue;
            // Only merge known shared actions. Other IDs can be reused across pages.
            int home=-1;
            if(r.id==86)home=15;
            if(r.id==97)home=14;
            if(r.id==appearance::RestoreClicks)home=17;
            if(r.id==12)home=12;
            if(r.id>=bindings::first&&r.id<bindings::first+int(bindings::actions.size()))home=16;
            PrefMatch match{id,i,r.title,r.id};
            if(home>=0){
                auto prior=find_if(matches.begin(),matches.end(),[&](auto& m){return m.key==r.id;});
                if(prior!=matches.end()){
                    if(id==home)*prior=match;
                    continue;
                }
            }
            matches.push_back(match);
        }
    }
    page=saved;
}
void settingsRows(){
    if(prefQuery.empty())buildRows();
    else{
        rows.clear();
        for(auto& m:matches){
            Str path=navLabel(m.target);
            if(auto t=sectionsUI::tabs(m.target);t.count)path=Str(pages[m.target])+L"  \u203a  "+t.names[sectionsUI::index(m.target,m.key)];
            rows.push_back({-1,m.title,path});
        }
    }
    // A temporary second column can clamp the viewport at the end of a page.
    // Restore its leading row until the user scrolls or changes context.
    static int previous=-1,capacity=0,shown=0,anchor=0;
    if(appearancePage::active()||!prefQuery.empty())previous=-1;
    if(appearancePage::active())return;
    int count=pageRows();
    if(previous!=page||pageScroll!=shown)anchor=clamp(pageScroll,0,max(0,int(rows.size())-count));
    else if(capacity!=count)pageScroll=anchor;
    capacity=count;previous=prefQuery.empty()?page:-1;
    shown=pageScroll=clamp(pageScroll,0,max(0,(int)rows.size()-count));
    if(!prefQuery.empty()&&!matches.empty())
        prefSelection=clamp(prefSelection,pageScroll,min(int(matches.size()),pageScroll+pageRows())-1);
}
int scrollMemory[pageCount]{};
int navLimit(){return settingsRail::Layout(page,prefsHeight()).limit(prefsHeight());}
void revealNav(){
    int h=prefsHeight();
    navScroll=settingsRail::Layout(page,h).reveal(navScroll,h);
}
constexpr int pillLeft=395,pillStep=58;
int widgetChoice(int x,int current,int previous){
    if(x>=576&&x<630)return current?0:previous;
    if(current&&x>=pillLeft&&x<pillLeft+3*pillStep)return 1+(x-pillLeft)/pillStep;
    return current;
}
constexpr auto widgetSymbols=[]{
    array<wchar_t,ui::WidgetCount> icons{};
    for(auto& w:widgetPins)icons[w.barId]=w.glyph;
    icons[ui::Tray]=0xE74A;icons[ui::Power]=0xE83F;icons[ui::Clock]=0xE823;
    return icons;
}();
static_assert(size(widgetSymbols)==ui::WidgetCount);
bool isBarWidget(int id){return id>=100&&id<100+ui::WidgetCount;}
wchar_t settingSymbol(int id){
    if(widgetLibrary::entry(id))return widgetPins[id-widgetLibrary::Browse].glyph;
    if(id>=widgetLibrary::Back&&id<=widgetLibrary::BarOptions){
        constexpr wchar_t icons[]={0xE72B,0xE8A9,0xE713,0xE7F4,0xE737,0xE8A7,0xE8A9,0xE713,0xE8A7,0xE7F4,0xE718,0xE8A7,0xE713,0xE713};
        return icons[id-widgetLibrary::Back];
    }
    if(id>=captureUI::Save&&id<captureUI::Limit){
        constexpr wchar_t symbols[]={0xE714,0xE777,0xE7FC,0xE7F4,0xE962,0xE737,0xE9A6,0xE9D9,0xE790,0xE9D9,0xE950,
            0xE823,0xE916,0xEDA2,0xE767,0xE7F5,0xE720,0xE720,0xE767,0xE720,0xE8D6,0xE8B7,0xEDA2,0xE9D9,0xE8B7,0xE8A9,0xE7C8,0xE823,0xE71A,0xE714,
            0xE710,0xE711,0xE916,0xE7F4,0xE91B,0xE7F4,0xE777,0xE9D9,0xE8C8,0xE9E9,0xE767,
            0xE72E,0xE720,0xE720,0xE767,0xE9D9,0xE720,0xE7C8,0xE714,0xE8D6,0xE777,0xE7FC,0xE7F4,0xE72B,0xE72C};
        static_assert(size(symbols)==captureUI::Limit-captureUI::Save);return symbols[id-captureUI::Save];
    }
    if(isBarWidget(id))return widgetSymbols[id-100];
    if(id>=searchPrefs::first&&id<=searchPrefs::customize){
        static constexpr wchar_t icons[]={0xe721,0xecaa,0xe713,0xe91b,0xe790,0xe8b7,0xe7c3,0xe774,0xe700};
        return icons[id-searchPrefs::first];
    }
    if(id>=searchPrefs::slot&&id<searchPrefs::slot+searchPrefs::Count){
        static constexpr wchar_t groupIcons[]={0xecaa,0xe713,0xe91b,0xe790,0xe7c3,0xe8b7,0xe756};
        return groupIcons[opt.search.order[id-searchPrefs::slot]];
    }
    switch(id){
        case BrowserMedia:return 0xE774;case MediaExclusions:return 0xE8D6;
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
        case 3950:case ThemeChoice:return 0xE793;case AccentChoice:return 0xE790;case 4:return 0xE7F4;
        case ResetStyle:case RecentChanges:return 0xE81C;
        case DockAlerts:return 0xEA8F;case RevealAlerts:return 0xE70E;case 86:case 87:return 0xE916;
        case 92:case 97:case 15:case 78:return 0xE7A7;
        case 74:return 0xE765;case 75:case 76:case 34:return 0xEB9F;
        case 79:case 89:return 0xE8A9;case 82:return 0xE774;case 83:case 6:return 0xE890;
        case 90:return 0xE74E;case 91:return 0xE8B7;case 88:return 0xE7F4;
        case 93:return 0xE77F;case 94:return 0xE8B7;case 95:return 0xE722;
        case CaptureApp:return 0xE722;case OpenNotes:return 0xE70B;case OpenConverter:return 0xE8EF;
        case WeatherDock:return 0xE706;case SearchPlacement:return 0xE721;
    case StartKeyboard:return 0xE765;case StartSpecific:return 0xE7F4;
        case 200:return 0xE756;case 201:return 0xE707;case 202:return 0xE767;
        case 203:return 0xE713;case 12:return 0xE9D9;
        case 64:case 66:return 0xE7F4;case 67:return 0xE823;case 61:case 60:return 0xE8B0;
        case 63:case 31:case 36:case 47:case 51:case 53:return 0xE72C;
        default:return pageIcon[page];
    }
}
#include "RowSymbols.h"
#include "SettingsControls.h"
motion::Value pillMotion[2][ui::WidgetCount];
void widgetControl(Paint& p,int key,int y,int offset,settingControl::State state){
    int zone=(editingSecond?opt.secondWidgets:opt.widgets).zone[key];
    settingControl::toggle(p,582,y+10,zone!=0,100+key+editingSecond*ui::WidgetCount,state);
    if(!zone)return;
    float index=pillMotion[editingSecond][key].display(float(zone-1));
    p.box(pillLeft,y+5,3*pillStep,31,10,white,.085f);
    p.box(pillLeft+2+index*pillStep,y+8,pillStep-4,25,8,accent,.30f);
    for(int i=0;i<3;i++){
        bool selected=zone==i+1;
        int left=pillLeft+i*pillStep;
        if(!selected&&motion::pointer.x>=left+offset&&motion::pointer.x<left+offset+pillStep&&abs(motion::pointer.y-y-20)<15)
            p.box(left+2,y+8,pillStep-4,25,8,white,.085f);
        p.text(zoneLabel(i+1),left,y,pillStep,41,12,selected?white:dim,true,selected);
    }
}
int navAt(int y){
    int h=prefsHeight();
    settingsRail::Layout layout(page,h);
    int i=layout.hit(y,navScroll,h);
    return i<0?-1:layout.items[i].id;
}
struct SliderSpec{
    int* field=nullptr;int low=0,high=100;
    float ratio()const{return float(*field-low)/(high-low);}
    int at(int x)const{return low+int(lround(clamp((x-405)/151.f,0.f,1.f)*(high-low)));}
};
SliderSpec sliderFor(int id){
    switch(id){
        case captureUI::Bitrate:return {&captureUI::bitrate,2,120};
        case captureUI::Rate:return {&captureUI::rate,15,120};
        case captureUI::Delay:return {&captureUI::delay,0,120};
        case captureUI::Threshold:return {&captureUI::sensitivity,-60,-1};
        case captureUI::Seconds:return {&captureUI::seconds,5,300};
        case captureUI::Gain:return {&captureUI::gain,0,150};
        case captureUI::Level:return {&captureUI::level,0,150};
        case captureUI::Quota:return {&captureUI::quota,1,2048};
    }
    if(id>=dockUI::Size&&id<dockUI::End){
        auto& a=dockUI::selected().look;
        switch(id){
        case dockUI::Size:return {&a.size,80,150};
        case dockUI::Icon:return {&a.icon,80,115};
        case dockUI::Mag:return {&a.mag,100,170};
        case dockUI::Gap:return {&a.gap,0,24};
        case dockUI::Pad:return {&a.pad,12,64};
        case dockUI::Radius:return {&a.radius,0,130};
        case dockUI::Opacity:return {&a.opacity,0,100};
        }
    }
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
    case appearance::Opacity:return {&appearance::coverage,0,100};
    case appearance::Border:return {&appearance::edge,0,50};
    case appearance::Radius:return {&appearance::radius,0,130};
    case appearance::Shadow:return {&appearance::shadow,0,40};
    case 1:return {&opt.barSize,80,180};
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
    if(id==captureUI::Rate)return 30;
    if(id==captureUI::Delay)return 10;
    if(id==captureUI::Threshold)return -40;
    if(id>=captureUI::Save&&id<captureUI::Limit)return id==captureUI::Bitrate?12:id==captureUI::Seconds?45:id==captureUI::Quota?50:100;
    if(id>=dockUI::Size&&id<dockUI::End)return id==dockUI::Gap?0:id==dockUI::Pad?22:id==dockUI::Mag?150:id==dockUI::Opacity?82:100;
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
motion::Value rowGlow[2*((maxPrefsHeight-rowTop-design::space::pad)/rowPitch+1)];
UINT categoryInk(bool light,int id){
    constexpr UINT hues[]={0x88baff,0x77d8da,0xc1a4ff,0x8de5ba,0xfba4c2,0xffbe80,0xffd174,0xa2c5ff,0x66d8c5,0xc5b0ff,0x9daff6,0x81c8fa,0x95deb4,0xedac86,0x86c6ff,0xe9a2ec,0xb7bbfb};
    return appearance::colorful?appearance::legible(hues[id%size(hues)],light):dim;
}
// Stable page IDs keep colour identity when the navigation order changes.
void categoryTile(Paint& p,int id,float cx,float cy,float side){
    constexpr UINT tones[]={
        0x677386,0x007ec4,0x6850da,0x099567,0xe32f69,0xe23c42,
        0xe47a08,0x00958c,0x087bf0,0x8c46e1,0x4963cc,0x1676d8,
        0x0c9970,0xe46825,0x2473ef,0xd73c98,0x565ac4,0x566377,0xd54064,0x067e8a};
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
void settingsAction(int index,int x);
#include "AppearancePage.h"
#include "DisplaySelector.h"
#include "SettingsSurfaces.h"
void settingsUI(Paint& p){
    if(personal::wizard>=0){personal::welcome(p);return;}
    settingsRows();int h=prefsHeight();
    const int side=sideExtra();
    const bool themed=themeUI::active();
    auto material=treatment::resolve(personal::Settings,personal::Settings);

    p.area=personal::Settings;
    p.glass(1,1,prefsWidth()-2,h-2,20,1.f);
    appearancePage::Colors palette(p);
    settingsSurface::backing(p,palette);
    const bool optical=material.kind!=treatment::Reference;
    // The glass plane already includes tint, alpha and the theme overlay.
    p.box(6,6,172+side,h-12,16,themed?themeUI::literal(themeUI::Sidebar):white,themed?1.f:optical?.09f*treatment::profile(treatment::Soft).backing:.052f);
    themeUI::draw(p.dc,6,D2D1::RoundedRect({6,6,float(178+side),float(h-6)},16,16));
    p.box(181+side,20,1,h-40,0,themed?themeUI::literal(themeUI::Separator):white,themed?1.f:.085f);
    UINT rail=themed&&!palette.hc?themeUI::literal(themeUI::Sidebar):palette.bg;
    if(palette.hc)p.box(6,6,172+side,h-12,16,rail);
    using appearancePage::readable;
    UINT railInk=readable(palette.ink,rail),railDim=readable(palette.muted,rail);
    UINT input=themed&&!palette.hc?themeUI::literal(themeUI::Input):rail;
    UINT hintInk=readable(palette.muted,input);
    p.text(L"Drift",20,9,120,38,design::type::window,railInk,false,true);
    bool finding=!prefQuery.empty();
    p.box(12,46,158+side,32,10,themed||palette.hc?input:white,themed||palette.hc?1.f:prefFocus?.14f:.075f);
    p.glyph(0xE721,29,62,13,prefFocus?palette.mark:hintInk);
    auto visible=prefQuery;
    while(!visible.empty()&&launcher::textWidth(visible,12)>98+side)visible.erase(0,IS_HIGH_SURROGATE(visible[0])?2:1);
    if(prefFocus&&prefEdit::selected&&finding)p.box(43,51,launcher::textWidth(visible,12)+2,22,3,accent,.42f);
    p.text(finding?visible:prefFocus?L"Type to search":L"Find  ·  Ctrl+F",44,46,101+side,32,design::type::secondary,finding?readable(palette.ink,input):hintInk);
    if(finding)p.glyph(0xE711,156+side,62,10,hintInk);
    if(prefFocus)p.box(21,77,139+side,1,1,accent,.8f);
    navScroll=clamp(navScroll,0,navLimit());
    p.dc->PushAxisAlignedClip({7,80,float(178+side),float(h-9)},D2D1_ANTIALIAS_MODE_ALIASED);
    settingsRail::Layout layout(page,h);
    int hovered=motion::pointer.x>=12&&motion::pointer.x<170+side?
        layout.hit(motion::pointer.y,navScroll,h):-1;
    const UINT selectedInk=themed&&!palette.hc?themeUI::literal(themeUI::Selected):palette.mark;
    const UINT hoverInk=themed&&!palette.hc?themeUI::literal(themeUI::Hover):railInk;
    for(int i=0;i<layout.length;++i){
        auto item=layout.items[i];

        int y=item.top-navScroll,height=item.height;
        if(y+height<=80||y>=h-9)continue;
        bool selected=i==layout.selected&&!finding;

        float cy=y+height*.5f;
        int left=12;
        if(i&&item.top-layout.items[i-1].top-layout.items[i-1].height>5)
            p.box(22,y-5,139+side,1,0,railInk,.10f);
        static motion::Value selection[pageCount];
        auto& glow=selection[item.id];
        float amount=glow.display(selected?1.f:0.f,false,settingsSurface::selectMs);
        if(hovered==i&&!selected)p.box(left,y,170+side-left,height,9,hoverInk,.08f);
        if(amount>.001f)p.box(left,y,170+side-left,height,9,selectedInk,.18f*amount);
        if(selected)p.box(left,cy-8,3,16,1.5f,readable(palette.mark,rail,3.f));
        categoryTile(p,item.id,30,cy,20.f);
        PCWSTR name=navLabel(item.id);
        p.text(name,47,y,122+side,height,side?design::type::label:13,railInk,false,selected);
    }
    p.dc->PopAxisAlignedClip();
    if(navLimit()){
        float track=h-94,thumb=track*track/(track+navLimit());
        p.box(174+side,82+navScroll*(track-thumb)/navLimit(),2,thumb,1,railInk,.32f);
    }
    if(appearancePage::active()){appearancePage::paint(p,palette);return;}
    SettingsOffset content(p,side);
    UINT heading=readable(palette.ink,palette.bg),description=readable(palette.muted,palette.bg);
    p.text(finding?L"Search results":navLabel(page),201,9,270+prefsExtra(),38,design::type::page,heading,false,true);p.glyph(0xE711,prefsWidth()-side-33,28,14,heading);
    if(!test||GetEnvironmentVariableW(L"DRIFT_STABILITY",nullptr,0)){
        p.glyph(0xE718,prefsWidth()-side-72,28,15,preferencesWindow::pinned?accent:description);
        for(int k=0;k<2;k++){
            p.elementOpacity=palette.hc||preferencesWindow::available(k==1)?1.f:.5f;
            p.glyph(k?0xE7A6:0xE7A7,prefsWidth()-side-150+39*k,28,14,heading);
        }
        p.elementOpacity=1;
    }
    else if(page==15&&!finding){
        for(int j=0;j<3;j++){
            int x=prefsWidth()-side-151+j*27;
            p.box(x,22,23,20,7,j==0?appearance::surface(p.light):j==1?accent:white,j==2?.55f:1.f);
            p.box(x,22,23,20,7,white,.17f,true);
        }
    }
    if(previewAllowed())p.glyph(hidePreviewCard?0xE70D:0xE70E,prefsWidth()-side-29,65,11,dim);
    if(auto tabs=sectionsUI::tabs(page);tabs.count&&!finding){
        int width=(435+prefsExtra())/tabs.count;
        p.box(201,51,width*tabs.count,31,10,palette.card,.98f);
        for(int j=0;j<tabs.count;++j){
            bool on=j==sectionsUI::selected[page];
            int x=201+j*width;
            if(on)p.box(x+2,53,width-4,27,8,palette.mark,.23f);
            p.text(tabs.names[j],x,51,width,31,width<100?12:13,on?heading:description,true,on);
        }
    }else if(page==18&&!finding){
        int width=(435+prefsExtra())/6;
        for(int j=0;j<6;j++){
            int x=201+width*j;
            bool on=j==captureUI::section;
            if(on)p.box(x,52,width-3,26,9,palette.mark,.16f);
            p.text(captureUI::tabs[j],x,52,width-3,26,width<85?11:13,on?heading:description,true,on);
        }
    }else if(page==15&&!finding){
        const int width=(403+prefsExtra())/6;
        for(int j=0;j<6;j++){
            int x=201+width*j;
            if(j==appearanceSection)p.box(x,52,width-3,25,9,accent,.14f);
            p.text(sections[j],x,52,width-3,25,width<85?11:13,j==appearanceSection?white:dim,true,j==appearanceSection);
        }
    }else p.text(finding?L"Use ↑ and ↓ to select a setting, then press Enter.":displayUI::active()?displayUI::caption():Str(captions[page]),201,45,(previewAllowed()?400:430)+prefsExtra(),38,design::type::description,description,false,false,false,false,true);
    if(finding&&rows.empty())p.text(L"No matching settings. Try another keyword.",207,99,420,32,14,dim);
    if(displayUI::active())displayUI::paint(p,heading,description,readable(palette.mark,palette.bg,3.f));
    else if(dockUI::active())dockUI::paint(p,heading,description,readable(palette.mark,palette.bg,3.f));
    else if(visualPage())layoutPreview(p);
    const int capacity=pageRows(), total=int(rows.size());
    settingsSurface::rowsBehind(p,palette,min(capacity,total-pageScroll),contentTop(),rowPitch,rowHeight);
    for(int i=0;i<capacity&&i+pageScroll<total;i++){
        int at=pageScroll+i, y=contentTop()+rowPitch*(i/columns());
        int origin=(i%columns())*columnStep();
        SettingsOffset column(p,origin);int extra=columnExtra();
        const auto& r=rows[at];
        bool marked=finding?at==prefSelection:at==highlightRow;
        const bool hot=settingsHover==i&&r.id;
        const UINT card=palette.card;
        UINT labelInk=palette.ink,detailInk=palette.muted;
        const float emphasis=rowGlow[i].display(marked?.16f:hot?.085f:0.f,false,settingsSurface::hoverMs);
        if(emphasis>.001f){
            UINT tint=themed&&!palette.hc?themeUI::literal(marked?themeUI::Selected:themeUI::Hover):marked?palette.mark:palette.ink;
            p.box(204,y+1,429+extra,rowHeight-2,settingsSurface::control,tint,emphasis);
        }
        settingControl::State state{!finding&&settingsHover==i,!finding&&settingControl::pressed==at};
        if(state.down)p.box(201,y,435+extra,rowHeight,12,labelInk,.08f);
        if(!finding&&!prefFocus&&settingControl::focus==at)settingControl::ring(p,202,y+1,433+extra,rowHeight-2,palette.mark);
        y+=(rowHeight-41)/2;
        if(!finding&&page==18&&captureUI::games::paint(p,r.id,y,extra,palette))continue;
        if(marked)p.box(201,y+13,3,15,1.5,accent);
        auto slider=sliderFor(r.id);
        auto rowColor=categoryInk(p.light,finding?matches[at].target:page);
        if(style13::filled&&!themed&&!isBarWidget(r.id))p.box(211,y+9,22,22,6,rowColor,.14f);
        if(!finding&&page==1&&isBarWidget(r.id)){
            settingsSurface::widget(p,r.id-100,y+20,readable(themed?themeUI::literal(themeUI::Icon):detailInk,card,3.f));
            int dx=motion::pointer.x-origin-side-201,dy=motion::pointer.y-y;
            for(int dir:{-1,1}){
                bool hover=state.hot&&dx>=0&&dx<34&&((dy<20)==(dir<0));
                if(hover)p.box(205,y+9+11*dir,27,22,7,palette.mark,.24f);
                p.glyph(dir<0?0xE70E:0xE70D,218,y+20+11*dir,10,hover?labelInk:detailInk);
            }
        }else if(!finding&&r.id>=4220&&r.id<4220+int(agenda::calendars.size())){
            auto& cal=agenda::calendars[r.id-4220];
            p.box(216,y+15,12,12,6,cal.color,1,!cal.visible);
        }else rowSymbols::draw(p,r.id,r.title,222,y+21,themed?themeUI::literal(themeUI::Icon):dim);
        int labelWidth=r.id==AccentChoice?127:r.toggle?334:isBarWidget(r.id)?152:slider.field?160:finding?224:184;
        labelWidth=(r.id==IslandMode?88:labelWidth)+extra-4;
        const Str& label=r.title;
        if(finding){
            auto i=lower(label).find(lower(prefQuery));
            if(i!=Str::npos){
                float left=launcher::textWidth(label.substr(0,i),14);
                float width=min(340.f+extra-left,launcher::textWidth(label.substr(i,prefQuery.size()),14)+3);
                if(width>0)p.box(242+left,y,width,21,4,accent,.2f);
            }
        }
        if(finding){
            p.text(label,243,y-1,340+extra,23,design::type::label,labelInk,false,true);
            p.text(Str(L"Settings  ›  ")+r.value,243,y+21,340+extra,19,design::type::secondary,detailInk);
            p.glyph(0xE76C,615+extra,y+20,11,dim);continue;
        }
        if(page==11&&r.id>=searchPrefs::slot&&r.id<searchPrefs::slot+searchPrefs::Count){
            int index=r.id-searchPrefs::slot;
            p.text(to_wstring(index+1),245,y,28,41,14,detailInk,true,true);
            p.text(label,282,y,240+extra,41,design::type::label,labelInk);
            for(int k=0;k<2;k++){
                int x=541+extra+k*44;
                bool available=k?index+1<searchPrefs::Count:index>0;
                if(!available)continue;
                p.box(x,y+3,39,35,9,palette.control);
                p.glyph(k?0xE70D:0xE70E,x+19,y+20,12,available?labelInk:detailInk);
            }
            continue;
        }
        if(page==19&&!r.id){
            p.text(label,243,y,180,41,design::type::label,labelInk);
            p.text(r.value,427,y,193+extra,41,design::type::secondary,detailInk,false,false,false,true);
            continue;
        }
        if(page==19&&(widgetLibrary::entry(r.id)||r.id==widgetLibrary::Preview)){
            bool preview=r.id==widgetLibrary::Preview;
            int pos=preview?widgetLibrary::selected:r.id-widgetLibrary::Browse;
            if(pos<0||pos>=widgets::count)continue;
            auto& w=widgetPins[pos];
            int available=preview?183+extra:346+extra;
            p.text(label,243,y-1,available,23,design::type::label,labelInk,false,true);
            p.text(r.value,243,y+21,available,19,design::type::secondary,detailInk);
            if(preview){
                int left=437+extra;
                p.box(left,y+6,43,29,12,palette.control);
                p.glyph(w.glyph,left+21,y+20,15,labelInk);
                p.box(left+50,y+3,86,35,10,palette.control);
                p.glyph(w.glyph,left+65,y+20,14,readable(palette.mark,palette.control,3.f));
                p.text(w.name,left+78,y+1,54,38,11,labelInk);
                p.box(left+143,y+4,33,33,9,palette.control);
                p.glyph(w.glyph,left+159,y+20,18,labelInk);
            }
            p.glyph(0xE76C,615+extra,y+20,11,detailInk);continue;
        }
        const int labelX=page==1&&isBarWidget(r.id)?262:243;
        labelWidth-=labelX-243;
        if(r.id==iconManager::Preview&&iconManager::ready){
            p.text(label,243,y,165+extra,41,design::type::label,labelInk);
            iconManager::paintSamples(p,414+extra,y+20,210);
            continue;
        }
        if(r.id==iconManager::Provider||r.id==iconManager::Names||r.id==iconManager::Approve){
            namespace im=iconManager;
            Str detail=im::detail(r.id);
            p.text(label,243,y,249+extra,23,design::type::label,labelInk,false,true);
            p.text(detail,243,y+22,249+extra,18,design::type::secondary,detailInk);
            p.box(501+extra,y+5,125,31,9,palette.control);
            p.text(r.value,502+extra,y,123,41,13,readable(palette.ink,palette.control),true);
            continue;
        }
        if(r.id==4210||r.id==4211){
            auto g=r.id-4210;auto& a=agenda::accounts[g];auto& stamp=agenda::lastSync[g];
            Str note=agenda::connecting==g?agenda::status:!a.problem.empty()?a.problem:
                a.linked?(stamp.empty()?Str(L"Choose calendars to sync"):L"Last sync  "+stamp):
                g?Str(L"Sign in through your browser"):Str(L"Use an Apple app-specific password");
            p.text(label,243,y,249+extra,23,design::type::label,labelInk,false,true);
            p.text(note,243,y+22,249+extra,18,design::type::secondary,detailInk);
            p.box(501+extra,y+5,125,31,9,palette.control);
            p.text(agenda::connecting==g?L"Cancel sign-in":!a.problem.empty()?(a.linked?L"Check account":L"Retry…"):a.linked?L"Connected":L"Connect…",504+extra,y,101,41,13,readable(palette.ink,palette.control),true);
            p.glyph(0xE76C,613+extra,y+20,10,detailInk);continue;
        }
        PCWSTR hint=r.id==searchPrefs::customize?L"Choose the order of groups in All":r.id==searchPrefs::first+1+searchPrefs::Suggestions?L"Allow history and Wikipedia previews":r.id==3950?L"Gallery, colours and gradients":r.id==574?L"Independent of the bar and dock":r.id==582?L"Memory and processor usage":r.id==liquid::modeId?L"Desktop capture is optional":nullptr;
        switch(r.id){
        case 100+ui::ToolAwake:hint=labelWidth>=273?L"Keeps your computer awake while enabled.":L"Keeps your PC awake.";break;
        case 100+ui::CaptureWidget:hint=L"Save clips and record a display.";break;
        case 100+ui::Shelf:case 94:hint=L"Keep files for later.";break;
        case 100+ui::ToolOcr:hint=L"Copy text on screen.";break;
        case 100+ui::ToolTopmost:hint=L"Keep a window in front.";break;
        case 100+ui::ToolReticle:case 201:hint=L"Show an aiming mark.";break;
        case 100+ui::ToolClip:hint=L"Find copied items.";break;
        case 301:hint=L"Manage game mode.";break;
        case 302:hint=L"Watch sound levels.";break;
        case MediaExclusions:hint=L"Hide apps from the player.";break;
        case StartKeyboard:hint=L"Dock buttons use their own display.";break;
        case StartSpecific:hint=L"Uses primary while disconnected.";break;
        }
        if(page==11&&r.id==searchPrefs::first)hint=L"First tab when Start opens";
        if(page==11&&r.id==searchPrefs::first+1)hint=L"Rank apps above matching files";
        if(page==0&&r.id==7)hint=L"Open Drift when you sign in to Windows";
        if(page==5&&r.id==41)hint=L"Show which apps have unread alerts";
        if(page==18){
            using namespace captureUI;
            if(r.id==MicMeter||r.id==PCMeter){
                p.text(label,labelX,y,labelWidth-20,41,design::type::label,labelInk);
                SettingsOffset alignControls(p,extra);
                drawMeter(p,r.id==MicMeter,y,labelInk,detailInk);continue;
            }
            hint=captureUI::detail(r.id);
        }
        if(hint&&(page==18||labelWidth>=186||isBarWidget(r.id)||r.id==94||r.id==201||r.id==301||r.id==302||r.id==MediaExclusions)){
            p.text(label,labelX,y,labelWidth,23,design::type::label,labelInk,false,marked);
            p.text(hint,labelX,y+22,labelWidth,18,design::type::secondary,detailInk);
        }else p.text(label,labelX,y,labelWidth,41,design::type::label,labelInk,false,marked);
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
        if(isBarWidget(r.id)){widgetControl(p,r.id-100,y,origin+extra+side,state);continue;}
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
            int local=motion::pointer.x-extra-origin-side;
            settingControl::slider(p,405,y+20,slider.ratio(),{state.hot&&local>=392&&local<570,activeSlider==r.id});
            bool reset=motion::pointer.x>=570+extra+origin+side&&motion::pointer.x<636+extra+origin+side&&settingsHover==i;
            if(reset)p.box(570,y+4,60,33,8,palette.mark,.13f);
            p.text(reset?L"Reset":r.value,568,y,65,41,design::type::value,reset?readable(palette.mark,card):labelInk,true,true);
        }else if(r.toggle){
            settingControl::toggle(p,582,y+9.5f,r.on,r.id,state);
        }else{
            if(r.id&&!r.value.empty()){
                int pill=clamp(int(launcher::textWidth(r.value,13))+42,76,207);
                bool raised=!palette.hc;
                if(raised)detailInk=readable(palette.muted,palette.control);
                p.box(628-pill,y+5,pill,31,9,raised?palette.control:white,raised?1.f:.085f);
                if(state.hot)p.box(628-pill,y+5,pill,31,9,labelInk,.09f);
            }
            bool direct=r.id==searchPrefs::slot+searchPrefs::Count||r.id==appearance::ResetLauncher||
                (page==5&&(r.id==525||r.id==526||r.id==43||r.id==37))||
                (page==11&&(r.id==78||r.id==76||r.id==75||r.id==518))||
                (page==0&&(r.id==13||r.id==92));
            p.text(r.value,429,y,direct?186:168,41,design::type::value,detailInk,false,false,false,true);
            if(r.id&&!direct){
                bool action=r.id==searchPrefs::customize||r.value.empty()||r.id==widgetLibrary::Configure||r.id==widgetLibrary::DockOptions||
                    r.id==widgetLibrary::BarOptions||r.id==captureUI::Save||r.id==captureUI::Show||r.id==captureUI::OpenWidget||
                    r.id==captureUI::Listen||r.id==captureUI::MicTest||r.id==captureUI::ResetPos||r.id==captureUI::MicState||
                    r.id==captureUI::Open||r.id==captureUI::StopAll||r.id==captureUI::Obs||r.id==captureUI::RateNumber||
                    r.id==captureUI::ManageGames||r.id==captureUI::Include||r.id==captureUI::Exclude||
                    r.id==captureUI::GameBack||r.id==captureUI::RefreshGames;
                p.glyph(action?0xE76C:r.id==widgetLibrary::Back?0xE72B:0xE70D,613,y+20,10,detailInk);
            }
        }
    }
    if(total>capacity){
        float track=capacity/columns()*rowPitch-(rowPitch-rowHeight);
        float thumb=max(18.f,track*capacity/total);
        float offset=(track-thumb)*pageScroll/(total-capacity);
        p.box(642+prefsExtra(),contentTop()+offset,3,thumb,1.5,heading,.4f);
    }
}
bool explicitSettingsDestination=false;
void navigatePrefs(int target,bool navigate=true){
    if(captureUI::games::expanded)captureUI::games::close();
    settingControl::focus=settingControl::pressed=-1;
    if(!target&&!navigate&&!test){signIn::inspect();preferencesWindow::open();return;}
    bindings::editing=-1;
    if(test&&!appearancePage::fixture)return;
    if(prefQuery.empty())scrollMemory[page]=pageScroll;
    else if(appearancePage::enabled&&prefEdit::origin>=0)scrollMemory[page]=prefEdit::origin;
    appearancePage::leave();
    prefEdit::reset();prefQuery.clear();matches.clear();prefFocus=false;highlightRow=-1;
    if(!displayUI::dual())editingSecond=false;
    displays::cardFocus=false;
    if(target==19&&navigate){widgetLibrary::selected=-1;scrollMemory[19]=0;}
    page=clamp(target,0,pageCount-1);pageScroll=scrollMemory[page];
    revealNav();
    settingsHover=-1;
    for(auto& glow:rowGlow)glow={};
    if(appearancePage::fixture)return;
    if(!target)signIn::inspect();
    if(page==7)samplePC(true);
    if(page==8||page==9)localData(page==8,page==9);
    if(page==4)syncTrack();
    if(page==5)switches::refresh();
    if(page==5&&permission!=NoticeAccess::Pending)connectNotices(false);
    explicitSettingsDestination=navigate;
    preferencesWindow::open();
    explicitSettingsDestination=false;
}
void openPrefs(int target){navigatePrefs(target,false);}
void repaintStats(){if((panel==START_APPS&&style13::headerMode==4)||(preferencesWindow::visible()&&page==7)||panel==CENTER)drawPanel();}
int choose(const vector<Str>& values,Str current){return launcher::choose(values,current);}
void removeBar();
bool bindStartKey(bool);
void syncGlass();
#include "DockSettings.h"
void slidePreference(int x){
    auto s=sliderFor(activeSlider);
    if(!s.field||s.at(x)==*s.field)return;
    *s.field=s.at(x);
    if(activeSlider==captureUI::Bitrate)captureUI::quality=3;
    motion::prefsFramePending=true;
    if(activeSlider>=liquid::first&&activeSlider<liquid::first+liquid::count)liquid::invalidateMaterial();
    motion::request();
}
void finishPreference(){
    int id=exchange(activeSlider,0);
    if(GetCapture()==preferencesWindow::window)ReleaseCapture();
    if(id>=captureUI::Save&&id<captureUI::Limit){
        if(id==captureUI::Bitrate)captureUI::quality=3;
        if(id==captureUI::Gain||id==captureUI::Level||id==captureUI::Threshold)captureUI::updateMix();
        captureUI::prefs(true);drawPanel();return;
    }
    if(id>=dockUI::Size&&id<dockUI::End){dockUI::commit();return;}
    auto slider=sliderFor(id);
    if(slider.field&&*slider.field!=sliderStart)
        for(const auto& r:rows)if(r.id==id){rememberChange(id,r.title);break;}
    if(!test){
        if(id>=liquid::first&&id<liquid::first+liquid::count){liquid::invalidateMaterial();liquid::io(true);drawPanel();return;}
        if(id>=2800&&id<=2808)design::io(true);else if(id==563||id==565)personal::io(true);
        else if(id==87||id>=appearance::Background)plusui::settingsIO(true);
        else if(id==5)storeDockValue(L"Zoom",to_wstring(zoom));
        else opt.profile(true);
    }
    if(id>=2800&&id<=2808){
        floating::refreshTheme();drawBar();drawPanel();return;
    }
    if(id==appearance::SoundLevel){if(!test)appearance::chime(studioPrefs::voices[studioPrefs::Reminder],true);drawPanel();return;}
    if(appearancePage::fixture)return;
    if(id==4||id>=appearance::Background){
        if(id>=appearance::Background){rebuild(true);placeEdge();}
        floating::refreshTheme();syncGlass();shelf.draw(shelfWidth,78,shelfBackground,dockFactor());drawBar();
    }else if(id!=79&&id!=87)position();
    drawPanel();
}
#include "SearchDestinations.h"
void jumpSetting(int n){
    if(n<0||n>=int(matches.size()))return;
    auto match=matches[n];
    if(match.target==15){
        appearanceSection=0;
        int id=match.key;
        if(id>=2802&&id<=2807&&id!=2805)advancedType=true;
        if(id==2731||(id>=liquid::first&&id<liquid::first+liquid::count&&
            id!=liquid::first+2&&id!=liquid::first+3))liquid::expanded=true;
    }
    if(match.target==18){
        namespace cap=captureUI;
        int key=match.key;
        captureUI::section=cap::tabFor(key);
    }
    sectionsUI::selected[match.target]=sectionsUI::index(match.target,match.key);
    navigatePrefs(match.target);
    if(match.target==19&&widgetLibrary::entry(match.key)){widgetLibrary::edit(match.key);return;}
    if(match.target==18||match.target==15||sectionsUI::tabs(match.target).count){
        // Search includes rows inside disclosures. Resolve again after opening the destination.
        buildRows();match.index=-1;
        for(int i=0;i<int(rows.size());++i)if(rows[i].id==match.key&&(match.key||rows[i].title==match.title)){match.index=i;break;}
    }
    if(preferencesWindow::window)SetTimer(preferencesWindow::window,2,1800,nullptr);
    highlightRow=match.index;
    if(appearancePage::active())appearancePage::reveal=match.index;else pageScroll=max(0,match.index-pageRows()/2);
    if(!appearancePage::fixture)drawPanel();
}
namespace prefEdit {
void scroll(bool sidebar,int delta){
    auto& pending=sidebar?sideDelta:bodyDelta;
    pending+=delta;
    int steps=pending/WHEEL_DELTA;pending%=WHEEL_DELTA;
    if(!steps)return;
    if(!sidebar)settingControl::focus=-1;
    if(sidebar)navScroll=clamp(navScroll-steps*72,0,navLimit());
    else if(appearancePage::active())appearancePage::scroll(-steps*84);
    else pageScroll-=steps*2*columns();
    settingsHover=-1;
}
void apply(Str value,bool record=true){
    selected=false;
    if(value==prefQuery)return;
    if(prefQuery.empty())origin=pageScroll;
    if(record){remember(undo);redo.clear();}
    prefQuery=std::move(value);findSettings();
    if(prefQuery.empty()&&origin>=0){pageScroll=origin;origin=-1;}
}
void history(bool forward){
    auto& from=forward?redo:undo;
    if(from.empty())return;
    remember(forward?undo:redo);
    apply(std::move(from.back()),false);from.pop_back();
}
void insert(const wchar_t* text,size_t count){
    Str value=selected?Str{}:prefQuery;
    for(size_t i=0;i<count&&value.size()<64&&text[i]>=32&&text[i]!=127;++i){
        if(IS_HIGH_SURROGATE(text[i])&&value.size()==63)break;
        value+=text[i];
    }
    if(value.size()>(selected?0:prefQuery.size()))apply(std::move(value));
}
void paste(){
    if(!prefFocus||inMenu||test||!OpenClipboard(preferencesWindow::window))return;
    Str text;
    if(HANDLE block=GetClipboardData(CF_UNICODETEXT)){
        if(auto data=static_cast<const wchar_t*>(GlobalLock(block))){
            auto limit=min<size_t>(64,GlobalSize(block)/sizeof(wchar_t));
            text.assign(data,wcsnlen(data,limit));GlobalUnlock(block);
        }
    }
    CloseClipboard();
    if(!text.empty())insert(text.data(),text.size());
}
bool shortcut(WPARAM key){
    if(key=='A')selected=!prefQuery.empty();
    else if(key=='V')paste();
    else if(key=='Z'||key=='Y')history(key=='Y');
    else return false;
    return true;
}
}
bool controlKey(WPARAM key){
    auto& at=settingControl::focus;
    if(!prefQuery.empty()||appearancePage::active()||activeSlider)return false;
    if(key==VK_TAB){
        settingsRows();
        int step=GetKeyState(VK_SHIFT)&0x8000?-1:1;
        int n=int(rows.size());
        if(prefFocus||at<0)at=step<0?n:-1;
        do at+=step;while(at>=0&&at<n&&!rows[at].id);
        prefFocus=at<0||at>=n;
        if(prefFocus)at=-1;
        else pageScroll=clamp(pageScroll,max(0,at-pageRows()+1),at);
        settingsHover=-1;preferencesWindow::paint();return true;
    }
    if(prefFocus||at<0||at>=int(rows.size()))return false;
    if(at<pageScroll||at>=pageScroll+pageRows()){at=-1;return false;}
    int id=rows[at].id;
    if(page==11&&id>=searchPrefs::slot&&id<searchPrefs::slot+searchPrefs::Count&&(key==VK_UP||key==VK_DOWN)){
        int step=key==VK_UP?-1:1,position=id-searchPrefs::slot;
        if(position+step>=0&&position+step<searchPrefs::Count){
            int before=opt.search.order[position];
            searchPrefs::edit(id,step);
            if(opt.search.order[position+step]==before){
                at+=step;pageScroll=clamp(pageScroll,max(0,at-pageRows()+1),at);
                preferencesWindow::paint();
            }
        }
        return true;
    }
    if(key==VK_ESCAPE){at=-1;preferencesWindow::paint();return true;}
    if(auto s=sliderFor(id);s.field){
        if(key==VK_HOME||key==VK_END||key==VK_DELETE||(key>=VK_LEFT&&key<=VK_DOWN)){
            int d=key==VK_UP||key==VK_RIGHT?1:-1;
            activeSlider=id;sliderStart=*s.field;
            *s.field=key==VK_HOME?s.low:key==VK_END?s.high:key==VK_DELETE?defaultSlider(id):
                clamp(sliderStart+d*max(1,(s.high-s.low)/100),s.low,s.high);
            preferencesWindow::finish();preferencesWindow::paint();return true;
        }
    }else if(isBarWidget(id)&&(key==VK_LEFT||key==VK_RIGHT)){
        int zone=(editingSecond?opt.secondWidgets:opt.widgets).zone[id-100];
        if(zone)settingsAction(at,pillLeft+clamp(zone-1+(key==VK_RIGHT?1:-1),0,2)*pillStep+8);
        return true;
    }else if(key==VK_RETURN||key==VK_SPACE){
        settingsAction(at,isBarWidget(id)?590:0);return true;
    }
    return false;
}
void selectSettingsTab(int next){
    sectionsUI::selected[page]=next;pageScroll=0;prefFocus=false;
    settingsHover=highlightRow=settingControl::focus=settingControl::pressed=-1;
    drawPanel();
}
bool prefKey(WPARAM key){
    if(personal::wizard>=0){personal::key(key);return true;}
    bool ctrl=(GetKeyState(VK_CONTROL)&0x8000)!=0;
    if(auto tabs=sectionsUI::tabs(page);tabs.count&&ctrl&&!activeSlider&&prefQuery.empty()&&(key==VK_PRIOR||key==VK_NEXT)){
        selectSettingsTab((sectionsUI::selected[page]+(key==VK_NEXT?1:tabs.count-1))%tabs.count);
        return true;
    }
    if(page==18&&ctrl&&!activeSlider&&prefQuery.empty()&&(key==VK_PRIOR||key==VK_NEXT)){
        captureUI::games::close();
        captureUI::section=(captureUI::section+(key==VK_NEXT?1:5))%6;
        pageScroll=0;highlightRow=settingsHover=settingControl::focus=-1;
        if(captureUI::section!=3)captureUI::stopPreview();
        if(captureUI::section==4)captureUI::scan();
        drawPanel();return true;
    }
    if(dockUI::active()&&ctrl&&!activeSlider&&(key==VK_PRIOR||key==VK_NEXT)){
        dockUI::select(dockUI::index()+(key==VK_NEXT?1:-1));return true;
    }
    if(displayUI::keyboard(key,ctrl))return true;
    if(!ctrl&&controlKey(key))return true;
    if(key=='F'&&ctrl){settingControl::focus=-1;prefFocus=true;prefEdit::selected=!prefQuery.empty();drawPanel();return true;}
    if(appearancePage::active()&&appearancePage::key(key))return true;
    if(!prefFocus)return false;
    if(ctrl&&prefEdit::shortcut(key)){drawPanel();return true;}
    if(key==VK_ESCAPE){
        prefFocus=false;prefEdit::apply(L"",false);prefEdit::reset();drawPanel();return true;
    }
    if(key==VK_DELETE&&prefEdit::selected){prefEdit::apply(L"");drawPanel();return true;}
    if(key==VK_RETURN){jumpSetting(prefSelection);return true;}
    if((key==VK_UP||key==VK_DOWN)&&!matches.empty()){
        prefSelection=clamp(prefSelection+(key==VK_DOWN?1:-1),0,int(matches.size())-1);
        pageScroll=clamp(pageScroll,max(0,prefSelection-pageRows()+1),prefSelection);drawPanel();return true;
    }
    return false;
}
void prefCharacter(wchar_t c){
    if(!prefFocus||inMenu)return;
    if(c==8){
        if(prefQuery.empty())return;
        size_t n=prefEdit::selected?0:prefQuery.size()-1;
        if(n&&IS_LOW_SURROGATE(prefQuery[n])&&IS_HIGH_SURROGATE(prefQuery[n-1]))--n;
        prefEdit::apply(prefQuery.substr(0,n));
    }else if(c>=32&&c!=127)prefEdit::insert(&c,1);
    else return;
    drawPanel();
}
void settingsClick(int x,int y){
    displays::cardFocus=false;
    if(dockUI::click(x,y))return;
    if(int card=displayUI::hit(x,y);card>=0){displayUI::select(card,true);return;}
    settingControl::focus=settingControl::pressed=-1;
    if(personal::wizard>=0){personal::click(x,y);return;}
    if(appearancePage::active())appearancePage::focus=0;
    if(x>=10&&x<171+sideExtra()&&y>=46&&y<78){
        prefFocus=true;
        prefEdit::selected=false;
        if(x>=145+sideExtra()&&!prefQuery.empty())prefEdit::apply(L"");
        drawPanel();return;
    }
    if(!appearancePage::active()&&x>=prefsWidth()-50&&y<54){preferencesWindow::close();return;}
    if(x>=10&&x<171+sideExtra()&&y>=80&&y<prefsHeight()-9){
        if(int id=navAt(y);id>=0)navigatePrefs(id);
        return;
    }
    if(appearancePage::active()){appearancePage::click(x,y);return;}
    if(previewAllowed()&&x>=prefsWidth()-50&&y>=54&&y<80){
        hidePreviewCard=!hidePreviewCard;drawPanel();return;
    }
    if(auto tabs=sectionsUI::tabs(page);tabs.count&&prefQuery.empty()&&y>=51&&y<82&&x>=201+sideExtra()){
        int n=(x-201-sideExtra())/((435+prefsExtra())/tabs.count);
        if(n<tabs.count)selectSettingsTab(n);
        return;
    }
    if(page==18&&prefQuery.empty()&&y>=52&&y<79&&x>=201+sideExtra()){
        int n=(x-201-sideExtra())/((435+prefsExtra())/6);
        if(n<6){captureUI::games::close();if(n!=3)captureUI::stopPreview();captureUI::section=n;pageScroll=0;highlightRow=settingsHover=settingControl::focus=-1;
            if(n==4)captureUI::scan();drawPanel();}
        return;
    }
    if(page==15&&prefQuery.empty()&&y>=52&&y<78&&x>=201+sideExtra()){
        int section=(x-201-sideExtra())/((403+prefsExtra())/6);
        if(section<6){appearanceSection=section;pageScroll=0;highlightRow=-1;settingsHover=-1;drawPanel();}
        return;
    }
    if(visualPage()&&x>=201+sideExtra()&&x<636+prefsExtra()+sideExtra()&&y>=rowTop&&y<rowTop+74){
        int tile=(x-201-sideExtra())*3/(435+prefsExtra());
        if(tile==0){
            plusui::island=(plusui::island+1)%4;plusui::settingsIO(true);position();drawBar();drawPanel();
        }else openPrefs(tile==1?2:1);
        return;
    }
    int n=settingsRowAt(x,y);
    if(n<0||n+pageScroll>=(int)rows.size())return;
    if(!prefQuery.empty()){jumpSetting(n+pageScroll);return;}
    prefEdit::reset();prefFocus=false;highlightRow=-1;
    if(rows[n+pageScroll].id)settingControl::pressed=n+pageScroll;
    sliderOffset=sideExtra()+columnExtra()+n%columns()*columnStep();x-=sliderOffset;
    if(displayUI::active()&&isBarWidget(rows[n+pageScroll].id)&&x+columnExtra()<235){
        displayUI::reorder(n+pageScroll,(y-contentTop())%rowPitch<rowHeight/2?-1:1);return;
    }
    settingsAction(n+pageScroll,x);
}
void settingsAction(int index,int x){
    int id=rows.at(index).id;if(!id)return;
    if(page==18&&captureUI::games::entry(id)){captureUI::games::edit(id);return;}
    if(page==19){widgetLibrary::edit(id);return;}
    if(page==1&&editingSecond&&displays::follows()&&(isBarWidget(id)||id==65||id==67||id==61||id==15))return;
    if(id>=dockUI::Display&&id<dockUI::Size){dockUI::apply(id);return;}
    if(page==11&&id==searchPrefs::customize){selectSettingsTab(searchPrefs::Order);return;}
    if(page==11&&id>=searchPrefs::slot&&id<searchPrefs::slot+searchPrefs::Count&&x>=541){
        if(x<624)searchPrefs::edit(id,x<583?-1:1);
        return;
    }
    if(searchPrefs::edit(id))return;
    if(id==signature::action){
        if(test||health::safe||themeUI::preview){if(!test)utility::tell(L"Close previews and open Drift normally to restore defaults.");return;}
        if(MessageBoxW(preferencesWindow::window,
            L"Apply Drift Default to the theme, glass, motion, dock styling, launcher and connected bars?\n\n"
            L"This replaces widget layouts on these bars. Pins, accounts, saved themes, notes, accessibility, capture and startup choices stay intact. Drift will back up your settings first.",
            L"Restore Drift Defaults",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES)return;
        if(!signature::restore(settings,true)){
            shellStage("defaults.restore.failed",GetLastError());
            MessageBoxW(preferencesWindow::window,L"Could not safely back up and replace settings. Check write access and try again.",L"Drift Default",MB_OK);return;
        }
        appearancePage::cancelGlass();themeUI::current.enabled=false;themeUI::invalidate();
        design::io(false);style13::io(false);personal::io(false);studioPrefs::io(false);
        plusui::settingsIO(false);treatment::load(settings);
        auto quality=liquid::quality;liquid::io(false);liquid::quality=quality;
        opt.profile(false);zoom=150;autoDock=sideGesture=true;lowDock=centerClock=false;
        for(int i=0;i<2;i++){
            auto profile=signature::bar(i);displays::apply(i,profile);
            if(size_t(i)<displays::connected.size()&&!displays::connected[i].key.empty()){
                displays::saved[i]=profile;displays::present[i]=true;
            }
        }
        motion::reset();motion::preferences();liquid::invalidateMaterial();
        appearancePage::status=L"Drift Default restored";shellStage("defaults.restored");
        position();rebuild(true);syncGlass();floating::refreshTheme();utility::pad::refresh();drawBar();drawPanel();return;
    }
    if(id>=4400&&id<=4405){displayUI::action(id);return;}
    if(id>=4210&&id<4236){agenda::manage(id);drawPanel();return;}
    if(id==MediaExclusions||id==BrowserMedia){
        auto caption=rows.at(index).title;
        auto& filter=opt.mediaFilter;
        if(id==BrowserMedia)filter.browsers=!filter.browsers;
        else{
            vector<Str> choices,keys;
            for(auto& key:filter.excluded)choices.push_back(L"Allow · "+sessionName(key));
            int count=int(choices.size());
            for(auto& app:players){
                auto key=shelfui::mediaToken(app);
                if(key.empty()||filter.listed(key)||find(keys.begin(),keys.end(),key)!=keys.end())continue;
                keys.push_back(key);choices.push_back(L"Exclude · "+sessionName(app));
            }
            choices.push_back(L"Add by app ID or .exe name…");
            int n=choose(choices,L"");if(n<0)return;
            if(n<count)filter.excluded.erase(filter.excluded.begin()+n);
            else{
                Str key;
                if(n-count<int(keys.size()))key=keys[n-count];
                else{
                    NameDialog data{L"",true,L"Media app ID or .exe name"};
                    if(!inputName(data))return;
                    key=data.text;
                }
                if(!filter.add(key)){utility::tell(L"Enter a new app ID. You can exclude up to 24 apps.");return;}
            }
        }
        rememberChange(id,caption);
        if(!test)opt.profile(true);
        mediaJobs.clear();
        if(!filter.accepts(track.source)||(track.source.empty()&&!filter.accepts(L"Spotify"))){
            track=Track{};spotifyWindow=nullptr;
            if(!test){refreshDockMusic();mini::updateMeter();}
        }
        erase_if(playbackById,[&](const auto& p){return !filter.accepts(p.first);});
        if(!test){refreshPreviewPlayback();syncTrack();drawBar();drawPanel();}
        return;
    }
    if(id==4100||(id>=4110&&id<=4118)){
        if(test)return;
        bool ok=false;
        if(id==4100)ok=treatment::enhance(settings,!treatment::readable);
        else{
            int i=id-4110,target=treatment::surfaces[i];
            vector<Str> options{i>=6?L"Inherit panels":L"Inherit"};
            for(auto label:treatment::labels)options.push_back(label);
            int n=choose(options,options[treatment::choices[target]+1]);
            if(n<0)return;
            ok=treatment::overrideGlass(settings,i,n-1);
        }
        if(!ok){utility::tell(L"Could not save the glass preference.");return;}
        rememberChange(id,rows.at(index).title);
        liquid::invalidateMaterial();themeUI::refresh();return;
    }
    auto& w=page==1&&editingSecond?opt.secondWidgets:opt.widgets;
    if(auto slider=sliderFor(id);slider.field){
        sliderStart=*slider.field;
        if(x>=570){activeSlider=id;*slider.field=defaultSlider(id);preferencesWindow::finish();}
        else if(x>=392){activeSlider=id;SetCapture(preferencesWindow::window);slidePreference(x);motion::request();}
        return;
    }
    if(id>=captureUI::Save&&id<captureUI::Limit){captureUI::change(id);return;}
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
            int k=choose(names,rows[index].value);if(k<0)return;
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
    if(id==2732){liquid::adaptive=!liquid::adaptive;liquid::invalidateMaterial();liquid::io(true);drawPanel();return;}
    if(id==2730){liquid::expanded=!liquid::expanded;drawPanel();return;}
    if(id==2731){
        static COLORREF colors[16]{};UINT& c=liquid::color;
        CHOOSECOLORW dialog{sizeof(dialog)};dialog.hwndOwner=preferencesWindow::window;dialog.lpCustColors=colors;
        dialog.rgbResult=RGB(c>>16,c>>8,c);dialog.Flags=CC_FULLOPEN|CC_RGBINIT;
        bool prior=exchange(inMenu,true);
        if(ChooseColorW(&dialog)){c=RGB(GetBValue(dialog.rgbResult),GetGValue(dialog.rgbResult),GetRValue(dialog.rgbResult));liquid::invalidateMaterial();liquid::io(true);}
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
    if(id==561||iconManager::control(id)){iconManager::action(id);return;}
    if(id>=570&&id<570+personal::Count&&themeUI::active()&&themeUI::layer(id-570).material){themeUI::open();return;}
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
    if(id>=520&&id<=526){
        using namespace studioPrefs;
        auto pickTone=[](int current,bool app,bool preview){
            vector<Str> groups{L"Drift Harmonic Glass",L"Drift Classic"};
            if(!preview)groups.push_back(L"Silent");
            if(app)groups.push_back(L"Use Other apps");
            int group=choose(groups,current==silent?(preview?L"":L"Silent"):groups[current>=firstGlass?0:1]);
            if(group<0)return -1;
            if(group==3)return inheritSound;
            if(group==2)return silent;
            int base=group?0:firstGlass;
            vector<Str> list(tones.begin()+base,tones.begin()+base+12);
            int i=choose(list,tones[current]);
            return i<0?-1:base+i;
        };
        if(id==526){
            if(choose({L"Keep current sounds",L"Apply four Harmonic Glass sounds"},L"Keep current sounds")==1){
                copy(begin(glassDefaults),end(glassDefaults),voices);io(true);
            }
        }else if(id==525){
            if(!appearance::alertVolume){utility::tell(L"Raise Drift chime volume to listen.");return;}
            int i=pickTone(voices[Apps],false,true);
            if(i>=0)appearance::chime(i,true);
        }else
        if(id==524){
            vector<Str> labels,ids;
            for(auto& a:alerts)if(!a.source.empty()&&!a.source.starts_with(L"drift.")&&find(ids.begin(),ids.end(),a.source)==ids.end()){
                ids.push_back(a.source);labels.push_back(a.app+L" · "+tones[appSound(a.source)]);
            }
            if(ids.empty()){utility::tell(L"Apps appear here after you receive a Windows notification from them.");return;}
            int a=choose(labels,L"");if(a<0)return;
            int choice=pickTone(appSound(ids[a]),true,false);if(choice==-1)return;
            WritePrivateProfileStringW(L"Chimes",appKey(ids[a]).c_str(),choice==inheritSound?nullptr:to_wstring(choice).c_str(),settings.c_str());
            appearance::chime(appSound(ids[a]),true);
        }else{
            auto& sound=voices[id-520];int i=pickTone(sound,false,false);if(i<0)return;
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
    if(id>=bindings::first&&id<bindings::first+int(bindings::actions.size())){
        bindings::editing=id-bindings::first;drawPanel();return;
    }
    auto clicked=rows[index];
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
        if(c.target==1)editingSecond=c.second&&displayUI::dual();
        sectionsUI::selected[c.target]=sectionsUI::index(c.target,c.id);
        openPrefs(c.target);
        for(int i=0;i<int(rows.size());++i)if(rows[i].id==c.id){
            highlightRow=i;if(appearancePage::active())appearancePage::reveal=i;else pageScroll=max(0,i-pageRows()/2);drawPanel();break;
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
            if(id==a::Background){themeUI::current.enabled=false;a::theme=a::Custom;if(!a::strength)a::strength=80;plusui::adaptive=false;}
            else (id==a::TextColor?a::useText:a::useIcons)=1;
            break;}
        case a::Finish:a::solid=!a::solid;break;
        case a::PreviewPane:a::previewPane=!a::previewPane;break;
        case a::Colored:a::colorful=!a::colorful;break;
        case a::SaveTheme:case a::LoadTheme:a::themeFile(id==a::LoadTheme);break;
        case a::Indicator:{int n=choose(a::indicators,clicked.value);if(n<0)return;a::marker=n;break;}
        case a::Mono:{int n=choose(a::dockIconStyles,clicked.value);if(n<0)return;a::mono=n;break;}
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
    if(id==3950){if(appearancePage::active())appearancePage::editor(false);else themeUI::open();return;}
    if(id==ThemeChoice||id==AccentChoice||id==ResetStyle){
        appearancePage::status.clear();
        if(id==ThemeChoice){
            int pick=choose(appearance::themes,clicked.value);
            if(pick<0)return;
            if(appearancePage::active()&&pick==appearance::Custom){appearancePage::editor(true);return;}
            themeUI::current.enabled=false;appearance::preset(pick);
        }else if(id==AccentChoice){
            if(x<418||x>=628)return;
            int pick=(x-418)/30;
            if(pick==6){
                int c=wheel::chooseColor(appearance::custom);
                if(c<0)return;
                if(appearancePage::active()&&themeUI::active()){appearancePage::editor(true,c);return;}
                appearance::custom=c;
            }else if(pick==appearance::color&&!themeUI::active())return;
            if(appearancePage::active()&&themeUI::active()){appearancePage::editor(true, pick==6?appearance::custom:int(appearance::shade(plusui::isLight(false),pick)));return;}
            appearance::color=pick;
        }else{
            if(MessageBoxW(preferencesWindow::window,L"Reset theme, color, opacity and motion settings?",L"Restore appearance",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
            themeUI::current.enabled=false;appearance::preset(0);appearance::color=0;
            appearancePage::cancelGlass();
            if(!test&&!treatment::reset(settings)){treatment::load(settings);utility::tell(L"Could not reset all glass preferences.");}
            liquid::invalidateMaterial();
            for(auto& v:personal::material)v=0;
            personal::material[personal::Settings]=personal::Matte;
            personal::wallpaper=false;personal::intensity=42;personal::spring=20;personal::morph=true;personal::io(true);
            a::edge=15;a::radius=100;a::shadow=16;a::blur=100;a::colorful=1;
            opt.opacity=defaultSlider(4);plusui::speed=defaultSlider(87);plusui::reduced=false;
            motion::preferences();opt.profile(true);syncGlass();
        }
        if(appearancePage::fixture)return;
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
    case StartKeyboard:case StartSpecific:{
        int mode=id==StartKeyboard?choose(startDisplay::modes,clicked.value):startDisplay::Specific;
        if(mode<0)return;
        if(mode==startDisplay::Specific){
            // The menu pumps messages. Do not use a transient display index after it returns.
            vector<Str> labels,keys;
            const auto& screens=displays::connected;
            for(int i=0;i<int(screens.size());++i)if(!screens[i].key.empty()){
                labels.push_back(startDisplay::name(screens[i],i));
                keys.push_back(screens[i].key);
            }
            if(keys.empty()){utility::tell(L"No monitor has a unique display identity. Try extending the desktop.");return;}
            int which=choose(labels,startDisplay::selected());
            if(which<0)return;
            opt.startScreen=keys.at(which);
        }
        opt.startKeyboard=mode;
        rememberChange(id,clicked.title);break;
    }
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
    case 7:signIn::inspect(true);return;
    case 4500:if(!test)signIn::guide();return;
    case 4501:if(!test){
        auto& file=shellDiagnostics::startup.path;
        if(file.empty()||(INT_PTR)ShellExecuteW(nullptr,L"open",file.c_str(),nullptr,nullptr,SW_SHOWNORMAL)<=32)
            MessageBoxW(bar,L"Startup.log is unavailable. Check write access to the local Drift folder.",L"Drift",MB_OK);
        }return;
    case 8:autoDock=!autoDock;resetEdge();break;
    case 9:sideGesture=!sideGesture;dockSides();break;
    case 4518:manualTaskbarRetry();drawPanel();return;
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
    case 66:displayUI::select(!editingSecond,false);return;
    case 67:if(editingSecond)opt.secondSeconds=!opt.secondSeconds;else opt.seconds=!opt.seconds;break;
    case 64:opt.secondBar=!opt.secondBar;resize=true;break;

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
        vector<Str> all={L"Automatic"};
        if(opt.mediaFilter.accepts(L"Spotify"))all.push_back(L"Spotify");
        for(auto& app:players)if(opt.mediaFilter.accepts(app))all.push_back(app);
        auto names=all;for(auto& s:names)s=sessionName(s);
        int i=choose(names,sessionName(opt.player));if(i>=0){opt.player=all[i];syncTrack();}break;
    }
    case 36:syncTrack();break;
    case 37:forceNotice();return;
    case 38:{int i=choose({L"Top left",L"Top center",L"Top right"},rows[index].value);if(i>=0){opt.anchor=i;forceNotice();}break;}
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
    if(resize)position();else{if(page==1&&(isBarWidget(id)||id==67))drawSelectedBar(editingSecond);else drawBar();drawPanel();}
}
