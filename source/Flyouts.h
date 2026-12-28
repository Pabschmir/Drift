void position();
int centerHeight();
int rowsFit(int space,int n){return clamp(int((bottom-top)/dpi-110)/space,1,n);}
int noticeRows(){return min(rowsFit(86,5),(int)alerts.size());}
int trayRows(){return min(rowsFit(44,8),(int)tray.size());}
int extraHeight(){
    switch(panel){
        case RETICLE:return crosshair::height;
        case FORECAST:return 466;
        case START_APPS:return launcher::height();
        case COMMANDS:return commandHeight;
        case BT_LIST:return blue::height();
        case POWER_LIST:return 247;
        case RECORDING:return 262;
        case WIFI_LIST:return wifiHeight();
        case CENTER:return centerHeight();
        case ENERGY:return 285;
        case INBOX:return alerts.empty()?208:80+noticeRows()*86;
        case TRAY:return tray.empty()?144:85+trayRows()*44;
        default:return 0;
    }
}
Str radioLabel(int v){
    return v==-1?(radioBusy?L"Checking…":L"Unavailable"):v==0?L"Off":v==1?L"On":L"Locked";
}
void centerUI(Paint&);
void powerUI(Paint& p){
    p.text(L"Power",20,9,320,38,18,white,false,true);p.glyph(0xE711,315,28,13,dim);
    p.box(16,54,312,58,12,0x49494B,.66f);
    p.text(battery.level>=0?to_wstring(battery.level)+L"%":L"AC",30,54,85,58,24,accent,false,true);
    p.text(battery.left,115,54,202,58,14,white,false,true);
    for(int i=0;i<3;i++){
        int y=122+40*i;bool pick=battery.mode==i;
        if(pick)p.box(16,y,312,37,10,slate);
        p.glyph(i==0?0xEBA7:i==1?0xE9D9:0xE945,34,y+19,15,pick?accent:dim);
        p.text(modeNames[i],55,y,235,37,14,pick?accent:white,false,pick);
        if(pick)p.glyph(0xE73E,306,y+19,16,accent);
    }
    p.text(!powerStatus.empty()?powerStatus:battery.mode<0?L"Mode unavailable on this device":
        battery.plugged?L"Applies while plugged in":L"Applies while on battery",15,243,314,30,12,dim,true);
}
void inboxUI(Paint& p){
    p.text(L"Notifications",19,9,200,37,18,white,false,true);
    if(!alerts.empty()){
        p.box(224,12,104,31,9,white,.09f);
        p.text(dismissingAll?L"Dismissing…":L"Dismiss all",224,12,104,31,12,white,true,true);
    }else{
        p.text(L"Test",164,12,58,32,12,dim,true);
    }
    if(alerts.empty()){
        p.glyph(0xEA8F,172,75,25,accent);
        p.text(!notifyEnabled?L"Connect Windows notifications":L"You're all caught up",10,94,324,29,15,white,true,true);
        p.text(!noticeStatus.empty()?noticeStatus:notifyEnabled?L"New notifications will appear here":L"Read and dismiss alerts from other apps",4,121,336,23,12,dim,true);
        if(!notifyEnabled){p.box(86,153,172,35,11,accent);p.text(noticeAction(),86,153,172,35,13,night,true,true);}
        return;
    }
    scrollNotices=clamp(scrollNotices,0,(int)alerts.size()-noticeRows());
    for(int i=0;i<noticeRows();i++){
        auto& a=alerts[i+scrollNotices];int y=52+i*86;
        p.box(14,y,316,79,12,0x3A3A3C,.59f);
        if(!paintLogo(p,a.logo,25,y+6,24)){
            auto match=find_if(items.begin(),items.end(),[&](auto& app){return !app.path.empty()&&lower(app.name)==lower(a.app);});
            if(match!=items.end())icon(p,match->path,25,y+6,24);
            else p.glyph(0xECAA,37,y+18,18,accent);
        }
        p.text(compact(a.app,30),58,y+7,224,24,12,accent,false,true);
        p.glyph(0xE711,309,y+18,11,dim);
        p.text(compact(a.title,38),27,y+30,288,24,13,white,false,true);
        p.text(compact(a.body,45),27,y+52,288,21,12,dim);
    }
    p.text(noticeStatus.empty()?L"Dismissals also clear Windows notifications":noticeStatus,10,popHeight-30,324,22,12,dim,true);
}
void trayUI(Paint& p){
    trayScroll=clamp(trayScroll,0,(int)tray.size()-trayRows());
    p.text(L"Tray apps",19,9,145,37,18,white,false,true);
    p.box(169,12,116,31,9,white,.095f);
    p.text(L"Windows tray",169,12,116,31,13,white,true);
    p.glyph(0xE72C,312,28,15,accent);
    if(tray.empty())p.text(trayBusy?L"Checking running apps…":L"No running tray apps found",10,55,324,41,14,dim,true);
    for(int i=0;i<trayRows();i++){
        auto& t=tray[i+trayScroll];int y=51+44*i;
        bool pin=pinnedTray(t.path);
        if(pin)p.box(14,y,316,41,10,slate);
        if(t.path.starts_with(L"uia:"))p.text(t.name.substr(0,1),27,y+10,21,21,14,white,true,true);
        else if(!paintLogo(p,t.snapshot,27,y+10,21))icon(p,t.path,27,y+10,21);
        p.text(compact(t.name,28),59,y,225,41,14);

    }
    p.text(trayHint.empty()?L"Drag to bar to pin  ·  Drag off to unpin":trayHint,12,popHeight-32,320,22,12,dim,true);
}
void showPanel(PanelType type);
#include "Controls.h"
void extraClick(int x,int y){
    if((panel==CENTER||panel==ENERGY)&&x>290&&y<48){hidePanel();return;}
    if(panel==CENTER){
        centerClick(x,y);
    }else if(panel==ENERGY&&y>=122&&y<242&&x>=16&&x<328){
        powerInfo((y-122)/40);drawPanel();
    }else if(panel==TRAY){
        if(x>=169&&x<=285&&y<47){
            hidePanel();
            activateTray({});
            return;
        }
        if(x>285&&y<47){scanTray();return;}
        if(y<51)return;int n=(y-51)/44;
        if(n<trayRows()){
            auto item=tray[n+trayScroll];
            hidePanel();activateTray(item);
        }
    }else if(panel==INBOX){
        if(dismissingAll)return;
        if(!alerts.empty()&&y<52){
            if(x>=224&&x<328&&y>=12&&y<43)dismissAll();
            return;
        }
        if(x>=164&&x<222&&y<46){forceNotice();return;}
        if(!notifyEnabled&&alerts.empty()){if(y>=153&&y<=188&&x>=86&&x<=258)accessClick();return;}
        if(y<52)return;
        int i=(y-52)/86;
        if(i<noticeRows()){
            auto item=alerts[i+scrollNotices];
            if(x>=286&&(y-52)%86<40)dismiss(item.id);
            else if(openSource(item.source))hidePanel();
            else{noticeStatus=L"Windows could not launch this app";drawPanel();}
        }
    }
}
