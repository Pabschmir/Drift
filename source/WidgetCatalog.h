#pragma once
#include "Layout.h"
#include <string_view>
// Stable identities. Keep legacy dock URLs, bar slots and module kinds independent
// of display names and list ordering. All entries support bar, board and dock.
struct WidgetPin {
    const wchar_t *path,*name;
    wchar_t glyph;
    unsigned color;
    int barId,kind,page;
    const wchar_t *description,*dependency;
};
inline constexpr WidgetPin widgetPins[]={
    {L"drift:music",L"Media player",0xE8D6,0xD4B9FF,layout::Music,27,4,L"Play and pause media",L"Media session"},
    {L"drift:calendar",L"Calendar",0xE787,0xFFBCAC,layout::Clock,41,3,L"Open calendar and events",L""},
    {L"drift:mixer",L"Volume mixer",0xE767,0xA6E6FF,layout::Volume,26,12,L"Mix application audio",L"Audio endpoint"},
    {L"drift:center",L"Control center",0xE713,0x93EBD9,layout::Controls,39,12,L"Open or edit controls",L""},
    {L"drift:notifications",L"Notifications",0xEA8F,0xFFDA97,layout::Bell,42,5,L"Review notifications",L"Notification access"},
    {L"drift:power",L"Battery",0xE850,0xB8F49F,layout::Power,40,7,L"See battery and power",L"Battery"},
    {L"drift:tray",L"System tray",0xE70E,0xB8C9FF,layout::Tray,38,10,L"Open tray icons",L"Explorer"},
    {L"drift:weather",L"Weather",0xE706,0x96D8D9,layout::Weather,31,6,L"See the forecast",L"Location and network"},
    {L"drift:crosshair",L"Crosshair",0xE707,0x8EFFAF,layout::ToolReticle,25,12,L"Customize your reticle",L""},
    {L"drift:monitor",L"PC monitor",0xE9D9,0x93EBD9,layout::Monitor,32,7,L"View PC performance",L""},
    {L"drift:wireless",L"Wireless battery",0xE83F,0x93EBD9,layout::Wireless,33,8,L"Check device batteries",L"Bluetooth accessories"},
    {L"drift:usage",L"AI usage",0xE756,0x93EBD9,layout::Limits,34,9,L"View account limits",L"Linked usage feed"},
    {L"drift:clocks",L"World clocks",0xE774,0x93EBD9,layout::World,35,3,L"View clocks and calendar",L""},
    {L"drift:privacy",L"Mic and camera",0xE720,0x93EBD9,layout::Privacy,36,1,L"Check camera and mic use",L""},
    {L"drift:unread",L"Unread apps",0xE8BD,0x93EBD9,layout::Badges,37,5,L"Review unread apps",L"Notification access"},
    {L"drift:window",L"Active window",0xE737,0x93EBD9,layout::Foreground,43,1,L"Active window actions",L"Focused window"},
    {L"drift:picker",L"Color picker",0xE2B1,0x93EBD9,layout::Picker,6,12,L"Copy a screen colour",L""},
    {L"drift:session",L"Power menu",0xE7E8,0x93EBD9,layout::PowerMenu,44,1,L"Power and sign out",L""},
    {L"drift:desktops",L"Virtual desktops",0xE7F4,0x93EBD9,layout::Desktops,45,13,L"Switch desktops",L""},
    {L"drift:cpu",L"CPU",0xE9D9,0x93EBD9,layout::ToolCpu,9,7,L"Inspect CPU load",L""},
    {L"drift:ram",L"RAM",0xE950,0x93EBD9,layout::ToolRam,10,7,L"Inspect RAM usage",L""},
    {L"drift:memory",L"Memory",0xE950,0x93EBD9,layout::ToolMemory,11,7,L"See memory capacity",L""},
    {L"drift:disk",L"System disk",0xEDA2,0x93EBD9,layout::ToolDisk,12,7,L"Inspect disk space",L""},
    {L"drift:traffic",L"Network speed",0xE839,0x93EBD9,layout::ToolTraffic,13,7,L"Check network traffic",L""},
    {L"drift:gpu",L"GPU",0xE7F4,0x93EBD9,layout::ToolGpu,14,7,L"Inspect GPU usage",L"GPU counters"},
    {L"drift:screenshot",L"Screenshot",0xE722,0x93EBD9,layout::ToolShot,15,12,L"Launch screenshot tool",L""},
    {L"drift:ocr",L"Screen OCR",0xE8D2,0x93EBD9,layout::ToolOcr,16,12,L"Extract text from a region",L"Windows OCR"},
    {L"drift:quick-notes",L"Quick notes",0xE70B,0x93EBD9,layout::ToolNotes,17,12,L"Write a quick note",L""},
    {L"drift:quick-translate",L"Translate",0xF2B7,0x93EBD9,layout::ToolTranslate,18,12,L"Translate text",L"Translation provider"},
    {L"drift:awake",L"Caffeine",0xE7F4,0x93EBD9,layout::ToolAwake,20,12,L"Keep this PC awake",L""},
    {L"drift:topmost",L"Always on top",0xE718,0x93EBD9,layout::ToolTopmost,21,12,L"Keep a window on top",L"Focused window"},
    {L"drift:clipboard",L"Clipboard",0xE77F,0x93EBD9,layout::ToolClip,22,12,L"Browse clipboard history",L""},
    {L"drift:mic-mute",L"Mic mute",0xE720,0x93EBD9,layout::ToolMicrophone,23,12,L"Mute the system mic",L"Input endpoint"},
    {L"drift:convert",L"Converter",0xE8EF,0x93EBD9,layout::ToolConvert,24,12,L"Convert units",L""},
    {L"drift:wifi",L"Wi-Fi",0xE701,0x93EBD9,layout::WifiButton,0,12,L"Browse networks",L"Network adapter"},
    {L"drift:bluetooth",L"Bluetooth",0xE702,0x93EBD9,layout::BluetoothButton,1,8,L"Connect devices",L"Bluetooth adapter"},
    {L"drift:shelf",L"Shelf",0xE8B7,0x93EBD9,layout::Shelf,46,12,L"Collect files",L""},
    {L"drift:capture",L"Capture",0xE714,0x93EBD9,layout::CaptureWidget,47,18,L"Replay and record clips",L"Capture helper and consent"},
    {L"drift:night",L"Night light",0xE708,0x93EBD9,layout::NightLight,2,12,L"Toggle warm colours",L"Windows night light"},
    {L"drift:quiet",L"Do not disturb",0xE7ED,0x93EBD9,layout::QuietMode,3,5,L"Silence notifications",L"Windows notifications"},
    {L"drift:brightness",L"Brightness",0xE706,0x93EBD9,layout::BrightnessWidget,4,12,L"Adjust display brightness",L"Display controls"},
    {L"drift:modes",L"Power modes",0xE945,0x93EBD9,layout::PowerModes,5,12,L"Choose a power plan",L"Windows power settings"},
    {L"drift:eject",L"Eject devices",0xE7F1,0x93EBD9,layout::EjectWidget,7,10,L"Safely remove hardware",L"Removable device"},
    {L"drift:recorder",L"OBS recorder",0xE7C8,0x93EBD9,layout::DesktopRecorder,8,12,L"Open OBS recording controls",L"OBS Studio"},
    {L"drift:connections",L"Connections",0xE701,0x93EBD9,layout::ConnectionsWidget,28,12,L"Choose Wi-Fi or Bluetooth",L"Network adapter"},
    {L"drift:outputs",L"Audio devices",0xE7F5,0x93EBD9,layout::AudioDevices,29,12,L"Choose audio devices",L"Audio endpoint"},
    {L"drift:quick-actions",L"Quick actions",0xE90F,0x93EBD9,layout::QuickActions,30,12,L"Mic, mixer, focus and games",L""},
    {L"drift:timer",L"Timer",0xE916,0x93EBD9,layout::TimerWidget,48,5,L"Start a countdown",L""},
    {L"drift:speed",L"Network monitor",0xE839,0x93EBD9,layout::SpeedWidget,49,7,L"View network activity",L""},
    {L"drift:qr",L"QR codes",0xED14,0x93EBD9,layout::QRWidget,50,12,L"Work with QR codes",L""},
    {L"drift:lyrics",L"Lyrics",0xE8D2,0x93EBD9,layout::LyricsWidget,51,4,L"Follow song lyrics",L"Media session"},
    {L"drift:focus",L"Focus",0xE823,0x93EBD9,layout::FocusWidget,52,12,L"Set a focus session",L""},
    {L"drift:gaming",L"Gaming",0xE7FC,0x93EBD9,layout::GamingWidget,53,12,L"Open gaming dashboard",L""},
    {L"drift:visualizer",L"Audio visualizer",0xE9D9,0x93EBD9,layout::VisualizerWidget,54,4,L"Watch audio levels",L"Audio endpoint"},
    {L"drift:devices",L"Device hub",0xE772,0x93EBD9,layout::DevicesWidget,55,8,L"Open device hub",L""},
    {L"drift:pin-shot",L"Pin screenshot",0xE722,0x93EBD9,layout::PinScreenshot,56,12,L"Pin a selected region",L""},
    {L"drift:task-manager",L"Task Manager",0xE9D9,0x93EBD9,layout::TaskManagerWidget,57,12,L"Manage processes",L""},
    {L"drift:commands",L"Launcher commands",0xE756,0x93EBD9,layout::CommandsWidget,58,12,L"Browse launcher commands",L""},
};
namespace widgets {
constexpr int count=int(std::size(widgetPins));
constexpr int indexBar(int id){
    for(int i=0;i<count;i++)if(widgetPins[i].barId==id)return i;
    return -1;
}
constexpr int indexKind(int k){
    for(int i=0;i<count;i++)if(widgetPins[i].kind==k)return i;
    return -1;
}
static_assert([]{
    if(count!=layout::WidgetCount-1)return false;
    for(int i=0;i<count;i++){
        auto& w=widgetPins[i];
        if(w.barId==layout::Retired28||w.kind==19||indexKind(w.kind)!=i||indexBar(w.barId)!=i||
            unsigned(w.kind)>count||unsigned(w.barId)>=layout::WidgetCount||!w.glyph||!*w.description)return false;
        for(int j=0;j<i;j++)if(std::wstring_view(w.path)==widgetPins[j].path)return false;
    }
    return true;
}());
std::wstring state(int index);
void invoke(int index,bool fromDock=false);
void manage(int index=-1,bool fromDock=false);
void refreshCapture();
}
