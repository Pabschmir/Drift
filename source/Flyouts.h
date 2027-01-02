void position();
int centerHeight();
int rowsFit(int space,int n){return clamp(int((bottom-top)/dpi-110)/space,1,n);}
int noticeRows(){return min(rowsFit(86,5),(int)inbox::visible.size());}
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
        case CAPTURE_VIEW:return 405;
        case WIFI_LIST:return wifiHeight();
        case CENTER:return centerHeight();
        case ENERGY:return 285;
        case INBOX:inbox::rebuild();return inbox::visible.empty()?236:116+noticeRows()*86;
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
    using namespace inbox;
    p.text(L"Notifications",18,8,175,34,18,white,false,true);
    p.box(198,11,130,29,10,white,.095f);
    p.text(filter.empty()?L"All apps  ▾":compact(filter,16),201,11,124,29,12,accent,true,true);
    const wchar_t* tabs[]={L"Inbox",L"Snoozed",L"History"};
    for(int n=0;n<3;n++){
        p.box(14+n*106,49,103,28,10,n==tab?accent:white,n==tab?.20f:.055f);
        p.text(tabs[n],14+n*106,49,103,28,12,n==tab?accent:dim,true,true);
    }
    if(visible.empty()){
        p.glyph(0xEA8F,172,112,23,accent);
        p.text(tab==2?L"No dismissed notifications":tab==1?L"Nothing snoozed":!notifyEnabled?L"Connect Windows notifications":L"You're all caught up",10,131,324,28,15,white,true,true);
        p.text(tab==2?L"History lasts until Drift exits":tab==1?L"Choose the clock on an alert to snooze":noticeStatus,8,161,328,21,12,dim,true);
        p.text(!filter.empty()?L"Reset filter":tab?L"Back to inbox":!notifyEnabled?noticeAction():Str(L"Test notification"),12,190,320,30,13,accent,true,true);
        return;
    }
    scrollNotices=clamp(scrollNotices,0,(int)visible.size()-noticeRows());
    for(int i=0;i<noticeRows();i++){
        auto& a=visible[i+scrollNotices];int y=85+i*86;
        p.box(14,y,316,79,12,0x3A3A3C,.59f);
        if(!paintLogo(p,packs::lookup(a.source,a.app,a.logo),25,y+6,24)){
            auto match=find_if(items.begin(),items.end(),[&](auto& app){return !app.path.empty()&&lower(app.name)==lower(a.app);});
            if(match!=items.end())icon(p,match->path,25,y+6,24);
            else p.glyph(0xECAA,37,y+18,18,accent);
        }
        p.text(compact(a.app,25),58,y+7,190,24,12,accent,false,true);
        if(!tab)p.glyph(0xE823,271,y+18,15,accent);p.glyph(tab==1?0xE7A7:0xE711,309,y+18,13,dim);
        p.text(compact(a.title,38),27,y+30,288,24,13,white,false,true);
        p.text(compact(a.body,45),27,y+52,288,21,12,dim);
    }
    p.text(tab==2?L"Clear session history":tab==1?L"Use the arrow to cancel a snooze":filter.empty()&&later.empty()?L"Dismiss all in Windows":L"Dismiss individually to clear in Windows",10,popHeight-30,324,22,12,dim,true);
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
        if(!paintLogo(p,t.snapshot,27,y+10,21)){
            if(t.unidentified())p.glyph(0xEA8F,37,y+20,16);
            else if(t.path.starts_with(L"uia:"))p.text(trayLabel::initial(t.name),27,y+10,21,21,14,white,true,true);
            else icon(p,t.path,27,y+10,21);
        }
        p.text(trayLabel::clip(t.name,28),59,y,225,41,14);

    }
    p.text(trayHint.empty()?L"Drag to bar to pin  ·  Drag off to unpin":trayHint,12,popHeight-32,320,22,12,dim,true);
}
void showPanel(PanelType type);
#include "Controls.h"
void extraClick(int x,int y){
    if(((panel==CENTER&&!center::editing)||panel==ENERGY)&&x>290&&y<48){hidePanel();return;}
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
        if(x>285&&y<47){scanTray(false,true);return;}
        if(y<51)return;int n=(y-51)/44;
        if(n<trayRows()){
            auto item=tray[n+trayScroll];
            hidePanel();activateTray(item);
        }
    }else if(panel==INBOX){
        using namespace inbox;
        if(dismissingAll)return;
        if(y<46){
            if(x>=195){
                vector<Str> apps{L"All apps"};
                auto append=[&](const Alert& a){if(find(apps.begin(),apps.end(),a.app)==apps.end())apps.push_back(a.app);};
                for(auto& a:alerts)append(a);for(auto& a:history)append(a);for(auto& s:later)append(s.item);
                int n=choose(apps,filter.empty()?apps.front():filter);if(n>=0)filter=n?apps[n]:Str{};
                scrollNotices=0;drawPanel();
            }
            return;
        }
        if(y<82){tab=clamp((x-14)/106,0,2);scrollNotices=0;drawPanel();return;}
        if(visible.empty()){
            if(y<188)return;
            if(!filter.empty())filter.clear();else if(tab)tab=0;else if(!notifyEnabled)accessClick();else forceNotice();
            drawPanel();return;
        }
        if(y>=popHeight-30){
            if(tab==2){history.clear();drawPanel();}
            else if(!tab&&filter.empty()&&later.empty())dismissAll();
            return;
        }
        int i=(y-85)/86;
        if(y<85||i>=noticeRows()||i+scrollNotices>=int(visible.size()))return;
        auto item=visible[i+scrollNotices];
        if(x>=250&&(y-85)%86<38){
            if(tab==1)erase_if(later,[&](auto& s){return same(item,s.item);});
            else if(tab==2)erase_if(history,[&](auto& a){return same(item,a);});
            else if(x>=293){dismiss(item.id);return;}
            else{
                int n=choose({L"Snooze 5 minutes",L"Snooze 15 minutes",L"Snooze 1 hour",L"Snooze 4 hours"},L"");
                if(n>=0){constexpr int mins[]={5,15,60,240};later.push_back({item,GetTickCount64()+mins[n]*60000ull});}
            }
            drawPanel();
        }else if(openSource(item.source))hidePanel();
        else{noticeStatus=L"Windows could not launch this app";drawPanel();}
    }
}
