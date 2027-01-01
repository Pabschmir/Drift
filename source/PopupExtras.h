// A non-activating tooltip keeps bar hit areas fixed under the pointer.
bool trayExpanded=false;
int trayFirst=0,trayCapacity=0,trayTotal=0;
vector<TrayItem> slots;
map<Str,Art> trayArt;
void hideTip(){
    if(!tip)return;
    KillTimer(pop,58);KillTimer(bar,16);ShowWindow(tip,SW_HIDE);
}
int slotIndex(Button b){
    int i=int(b)-int(PIN0);
    return i>=0&&i<(int)slots.size()?i:-1;
}
namespace ai{void hint();void mark(Paint&,float,float);}
void weatherHint();void mediaHint();
void hint(Button button){
    if(!tip||panel!=NONE||fullscreen||test)return;
    Str text;
    if(button==USAGE_BUTTON){ai::hint();return;}
    if(button==CLIMATE){weatherHint();return;}
    if(button==SONGTEXT&&style13::musicHover){mediaHint();return;}
    int slotId=slotIndex(button);
    if(button==SHELFBUTTON)text=L"Shelf · Drop files here to keep them for later.";
    else if(button>=REGISTRY0&&button<BADGE0)text=ui::labels[ui::NightLight+int(button)-REGISTRY0];
    else if(button==CAPTUREBUTTON)text=L"Capture · "+widgets::state(widgets::indexBar(ui::CaptureWidget));
    else if(button>=UTILITY0&&button<REGISTRY0)text=utility::hint(tiles::Cpu+int(button)-UTILITY0);
    else if(button==SOUND)text=L"Volume mixer  ·  Scroll for volume";
    else if(button==TASKVIEW)text=L"Task View  ·  Win + Tab";
    else if(button==OPTIONS)text=L"Settings  ·  Ctrl + F to search";
    else if(button==BELL)text=L"Notifications";
    else if(button==NETWORKBUTTON)text=wifi==0?L"Wi-Fi · Off":L"Wi-Fi networks";
    else if(button==RADIOBUTTON)text=bluetooth==0?L"Bluetooth · Off":L"Bluetooth devices";
    else if(button==STOPRECORD)text=L"Stop recording in OBS";
    else if(button==EJECTDEV)text=L"Safely eject devices";
    else if(button==POWER){
        powerInfo();text=to_wstring(battery.level)+L"%  ·  "+battery.left;
    }else if(slotId>=0){
        auto& i=slots[slotId];text=compact(i.name,25)+(pinnedTray(i.path)?L"  ·  Drag off to unpin":L"  ·  Drag onto bar to pin");
        if(!i.liveName.empty())text=trayLabel::clip(i.liveName,47);else if(!i.tip.empty())text=trayLabel::clip(i.tip,47);
    }else if(button==ARROW){
        text=trayExpanded?(trayTotal?L"Collapse tray":trayBusy?L"Checking tray apps…":L"No more tray apps"):L"Tray  ·  Middle-click for Windows tray";
    }else return;
    for(auto& b:buttons)if(b.id==button){
        int width=clamp(28+(int)text.size()*7,142,368);
        tooltip.draw(width,34,[&](Paint& p){
            p.glass(1,1,width-2,32,9,.93f);
            p.text(text,6,1,width-12,32,12,white,true);
        });
        check(comp->Commit());
        RECT r{};GetWindowRect(bar,&r);
        auto at=byBar(bx(b.x+b.w/2),px(width),px(34));
        SetWindowPos(tip,HWND_TOPMOST,at.x,at.y,px(width),px(34),SWP_NOACTIVATE|SWP_SHOWWINDOW);
        return;
    }
}
#include "Commands.h"
int wifiRows(){return min((int)networks.rows.size(),clamp((int)((screenH-top)/dpi-200)/53,1,7));}
int wifiHeight(){return 136+53*max(1,wifiRows());}
void wifiUI(Paint& p){
    p.glyph(0xE72B,29,28,15,dim);
    p.text(L"Wi-Fi",53,7,150,40,18,white,false,true);
    p.glyph(0xE72C,241,28,15,dim);
    bool enabled=wifi==1;
    p.box(272,17,46,22,11,enabled?accent:slate);
    p.box(motion::radioSwitch[0].display(enabled?297:276),20,16,16,8,enabled?night:dim);
    p.text(wifi==0?L"Wi-Fi is off":networks.current.empty()?L"Choose a network":L"Connected to "+compact(networks.current,30),19,48,310,26,13,accent,false,true);
    networkScroll=clamp(networkScroll,0,(int)networks.rows.size()-wifiRows());
    if(networks.rows.empty())p.text(wifiBusy?L"Checking networks…":wifi==0?L"Use the switch to enable Wi-Fi":!networks.reason.empty()?networks.reason:L"No networks found",12,79,320,46,13,dim,true);
    for(int i=0;i<wifiRows();i++){
        auto& row=networks.rows[networkScroll+i];float y=78+53*i;
        bool joining=!connecting.empty()&&connecting==row.profile;
        p.box(14,y,316,49,10,row.connected||row.name==selectedWifi?0x545457:slate,row.connected?.79f:.66f);
        for(int j=0;j<4;j++)p.box(26+5*j,y+31-4*j,3,4+4*j,1,dim,row.strength>DWORD(j*25)?1:.3f);
        p.text(compact(row.name,26),58,y+2,210,25,13,white,false,true);
        p.text(row.connected?L"Connected":joining?L"Connecting…":!row.profile.empty()?L"Saved":row.secure?L"Secured  ·  Windows sign-in":L"Open  ·  Windows sign-in",58,y+23,220,21,12,row.connected?accent:dim);
        if(row.connected)p.glyph(0xE73E,302,y+25,16,accent);
        else if(!row.profile.empty())p.text(L"Join",270,y+9,47,30,13,accent,true,true);
        else p.glyph(0xE8A7,301,y+25,14,dim);
    }
    Str status=(!networks.rows.empty()&&!networks.reason.empty())?networks.reason:wifiBusy?L"Refreshing…":L"Windows network picker  ↗";
    if(!selectedWifi.empty())status=L"Sign in to "+compact(selectedWifi,18)+L" in Windows";
    p.box(14,popHeight-46,316,37,10,white,.07f);
    p.text(status,10,popHeight-48,324,39,12,accent,true);
}
void wifiClick(int x,int y){
    if(y<50){
        if(x<65){navigatePanel(CENTER);return;}
        if(x>=266){if(wifi==0||wifi==1){toggleRadio(1);SetTimer(bar,27,1600,nullptr);}return;}
        if(x>=207){queryNetworks(true);drawPanel();}return;
    }
    bool picker=y>=popHeight-49;
    if(y>=78&&y<78+wifiRows()*53&&x>=14&&x<=330){
        auto row=networks.rows[networkScroll+(y-78)/53];if(row.connected)return;
        if(!row.profile.empty()){selectedWifi.clear();joinSaved(row);return;}
        selectedWifi=row.name;drawPanel();return;
    }
    if(picker){run(L"ms-availablenetworks:");}
}
