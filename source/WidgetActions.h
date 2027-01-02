#pragma once
// Only explicit invocation can open a provider. Catalog painting reads cached UI state.
namespace widgets {
void captureMark(Paint& p,float x,float y,float scale){captureUI::mark(p,x,y,scale);}
void refreshCapture(){
    static int previous=0;
    int next=!captureUI::active()?0:captureUI::state.record?2:1;
    if(exchange(previous,next)==next||closing)return;
    auto repaint=[]{
        if(!dockFullscreen)repaintIcons({{L"drift:capture",nullptr}});
    };
    repaint();
    // Reveal reuses cached sprites. A tucked dock also needs the transition,
    // otherwise it could still claim recording is active after a stop.
    for(auto& [name,s]:outputs::surfaces){
        outputs::Scope use(s.get());repaint();
    }
}
Str state(int index){
    if(unsigned(index)>=count)return {};
    auto& w=widgetPins[index];
    if(w.kind>=tiles::Cpu&&w.kind<tiles::Count)return utility::hint(w.kind);
    switch(w.barId){
    case ui::CaptureWidget:return captureUI::status();
    case ui::DesktopRecorder:return captureUI::viaOBS()?(recorder::active?L"OBS active":L"Open OBS"):captureUI::status();
    case ui::Music:return track.title.empty()?L"No media":track.playing?L"Playing":L"Paused";
    case ui::Weather:if(opt.location.empty())return L"Set location";if(health::blockLookups)return L"Offline";return opt.location;
    case ui::Wireless:return to_wstring(accessories.size())+L" devices";
    case ui::Monitor:return pcStatus();
    case ui::Power:return battery.level<0?L"No battery":percentText(battery.level);
    case ui::NightLight:case ui::QuietMode:return switches::label(w.barId==ui::QuietMode);
    case ui::WifiButton:case ui::BluetoothButton:{
        int on=w.barId==ui::WifiButton?wifi:bluetooth;
        return on<0?L"Unavailable":on?L"On":L"Off";
    }
    case ui::Privacy:return stats.mic&&stats.camera?L"Mic + camera":stats.mic?L"Mic active":stats.camera?L"Camera active":L"Idle";
    case ui::Shelf:return to_wstring(plusui::stash.size())+L" items";
    case ui::Foreground:return foregroundTitle.empty()?L"No active app":foregroundTitle;
    case ui::Badges:case ui::Bell:return unread()?L"Unread":L"Up to date";
    case ui::FocusWidget:return plusui::focusing?L"Focusing":L"Off";
    case ui::GamingWidget:return plusui::game?L"On":L"Off";
    case ui::TimerWidget:return plusui::due&&!plusui::shutdownDue?L"Running":L"Set timer";
    case ui::SpeedWidget:return stats.network;
    case ui::EjectWidget:return ejectItem.eject?L"Available":L"No devices";
    case ui::Desktops:return desktops::name;
    default:return w.description;
    }
}
void invoke(int index,bool fromDock){
    if(unsigned(index)>=count)return;
    auto& w=widgetPins[index];
    auto open=[&](PanelType p){showPanel(p,fromDock?index:-1,!fromDock&&panel==CENTER);};
    auto view=[](PanelType p){hidePanel();floating::open(p);};
    auto command=[](Str s){hidePanel();plusui::openHub(s);};
    switch(w.barId){
    case ui::CaptureWidget:open(CAPTURE_VIEW);break;
    case ui::Music:open(PLAYER);break;
    case ui::Clock:case ui::World:open(CALENDAR);break;
    case ui::Volume:open(MIX);break;
    case ui::Controls:if(panel==CENTER&&!fromDock)center::enter();else open(CENTER);break;
    case ui::Badges:case ui::Bell:open(INBOX);break;
    case ui::Power:open(ENERGY);break;
    case ui::Tray:open(TRAY);break;
    case ui::Weather:if(opt.location.empty())openPrefs(6);else open(FORECAST);break;
    case ui::ToolReticle:open(RETICLE);break;
    case ui::Limits:open(AIUSAGE);localData(false,true);break;
    case ui::Foreground:click(FRONTAPP);break;
    case ui::Picker:click(PICKCOLOR);break;
    case ui::PowerMenu:open(POWER_LIST);break;
    case ui::Desktops:click(TASKVIEW);break;
    case ui::WifiButton:open(WIFI_LIST);break;
    case ui::BluetoothButton:open(BT_LIST);break;
    case ui::Shelf:view(SHELFVIEW);break;
    case ui::NightLight:case ui::QuietMode:systemSwitch(w.barId==ui::QuietMode);break;
    case ui::BrightnessWidget:hidePanel();run(L"ms-settings:display");break;
    case ui::PowerModes:hidePanel();run(L"ms-settings:powersleep");break;
    case ui::EjectWidget:if(ejectItem.eject)click(EJECTDEV);else utility::tell(L"No removable devices found.");break;
    case ui::DesktopRecorder:captureUI::recordRoute();break;
    case ui::ConnectionsWidget:{
        int n=choose({L"Wi-Fi",L"Bluetooth"},L"");
        if(n>=0)open(n?BT_LIST:WIFI_LIST);
        break;
    }
    case ui::AudioDevices:open(MIX);break;
    case ui::QuickActions:{
        switch(choose({L"Toggle microphone mute",L"Mixer",L"Focus",L"Gaming"},L"")){
        case 0:utility::microphone(true);break;
        case 1:open(MIX);break;
        case 2:view(FOCUSVIEW);break;
        case 3:plusui::toggleGame();break;
        }
        break;
    }
    case ui::TimerWidget:if(plusui::due&&!plusui::shutdownDue)view(COUNTDOWN);else command(L">timer 10m");break;
    case ui::SpeedWidget:view(SPEEDVIEW);break;
    case ui::QRWidget:command(L">qr ");break;
    case ui::LyricsWidget:view(LYRICVIEW);break;
    case ui::FocusWidget:view(FOCUSVIEW);break;
    case ui::GamingWidget:view(GAMEVIEW);break;
    case ui::VisualizerWidget:view(VISUALVIEW);break;
    case ui::DevicesWidget:view(DEVICEVIEW);break;
    case ui::PinScreenshot:hidePanel();utility::scan::begin(true);break;
    case ui::TaskManagerWidget:hidePanel();run(sysFile(L"Taskmgr.exe"));break;
    case ui::CommandsWidget:command(L">");break;
    default:
        if(w.kind>=tiles::Cpu&&w.kind<tiles::Count)utility::perform(w.kind);
        else openPrefs(w.page);
    }
}
}
#include "WidgetLibrary.h"
