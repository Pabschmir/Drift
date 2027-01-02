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
int scroll=0,held=-1,hovered=-1,target=-1;
POINT start{},pos{};
bool shortScreen(){
    return companion::opened?(companion::monitor.bottom-companion::monitor.top)/companion::popupScale<535:
        (desktopArea.bottom-desktopArea.top)/dpi<445;
}
bool draggingVolume=false;
motion::Value audioLevel;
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
void portsClick(int x){
        int flow=x>=176;enumeratePorts();auto list=ports[flow];vector<Str> names;
        for(auto& entry:list)names.push_back(entry.name);
        if(names.empty()){utility::tell(L"No connected audio devices.");return;}
        int choice=choose(names,portName(flow));
        if(choice>=0){
            if(!setDefaultPort(flow,list[choice].id))utility::tell(L"Windows couldn’t switch audio devices.");
            if(!flow)bindOutput();
            enumeratePorts();utility::microphone(false);drawBar();
        }
    drawPanel();
}
void hover(int id){
    if(hovered==id)return;
    hovered=id;KillTimer(pop,62);hideTip();
    if(!editing&&id>=Picker&&id<Count&&held<0)SetTimer(pop,62,365,nullptr);
}
void tipText(){
    KillTimer(pop,62);
    if(panel!=CENTER||editing||hovered<Picker||hovered>=Count||held>=0)return;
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
void tile(Paint& p,Box b,motion::Value* hoverState=nullptr){
    auto [id,x,y,w,h]=b;int cy=y+h/2;
    if(id==Brightness)return;
    if(id==Mode){modes(p,y+29);return;}
    float glow=hoverState?.075f*hoverState->display(!editing&&b.contains(motion::pointer.x,motion::pointer.y)?1.f:0.f,false,110):0;
    if(id==Net||id==Blue){
        bool bt=id==Blue,wlan=wifi!=0&&!networks.current.empty(),linked=bluetooth!=0&&!connectedBluetooth.empty();
        bool offline=linkState==LinkState::Local||linkState==LinkState::Offline;
        bool on=bt?linked||bluetooth==1:!offline&&(wired||wlan||wifi==1);
        Str title=bt?L"Bluetooth":wired?L"Ethernet":offline&&!wlan?L"Network":L"Wi-Fi";
        Str detail=bt?(linked?connectedBluetooth:radioLabel(bluetooth)):
            offline?(linkState==LinkState::Local?L"No internet":L"Offline"):
            wired?(linkState==LinkState::Checking?L"Checking…":L"Connected"):wlan?networks.current:radioLabel(wifi);
        p.box(x,y,w,h,design::tileRadius,on?design::blue:white,(on?.28f:.09f)+glow);
        p.glyph(bt?0xE702:offline?0xE774:wired?0xE839:0xE701,x+25,cy,20,on?white:dim);
        if(!bt&&offline)p.box(x+30,cy+5,9,9,4.5,0xFF785E);
        p.text(title,x+49,cy-21,w-54,22,13,white,false,true);
        p.text(compact(detail,w==152?15:40),x+49,cy,w-54,21,11.5f,dim);return;
    }
    if(id==Night||id==Quiet){
        int i=id==Quiet;bool on=switches::state[i]==1;
        p.box(x,y,w,h,16,on?accent:white,(on?.20f:.08f)+glow);
        p.glyph(i?(on?0xE7ED:0xEA8F):(on?0xE708:0xE706),x+21,cy,18,on?white:dim);
        p.text(names[id],x+40,cy-19,w-42,21,13,white,false,true);
        p.text(switches::label(i),x+40,cy,w-43,18,11,on?white:dim);return;
    }
    bool small=w<100;
    int cx=x+(small?w/2:25),iy=cy;
    bool lit=utility::lit(id);
    auto color=id==Eject&&!ejectItem.eject?0x939397:lit?accent:white;
    p.box(x,y,w,h,16,lit?accent:white,(lit?.21f:.08f)+glow);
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
        iy=cy-9;
        const wchar_t* label=id==Shot?L"Screenshot":id==Reticle?L"Crosshair":id==Notes?L"Notes":id==Picker?L"Color":id==Record?(captureUI::viaOBS()?L"OBS":L"Record"):id==Clip?L"Clipboard":id==Eject?L"Eject":id==Topmost?L"Pin":id==Translate?L"Translate":names[id];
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
#include "ControlBoard.h"
}
int centerHeight(){return center::height();}
void centerUI(Paint& p){bool prior=exchange(p.solidSymbols,true);center::paint(p);p.solidSymbols=prior;}
void centerClick(int x,int y){
    using namespace tiles;using namespace center;
    center::hover(-1);
    if(editing){editClick(x,y);return;}
    if(y<48){
        if(x>=251&&x<291)openPrefs(0);
        else if(x>=206&&x<251)enter();
        else if(x>=171&&x<206&&master){master->SetMute(!muted,nullptr);readVolume();drawPanel();}
        return;
    }
    if(y<topY){selectPage(pageAt(x,y));return;}
    int i=indexAt(x,y);
    if(i<0){center::start={x,y};SetTimer(pop,197,450,nullptr);return;}
    auto b=bounds(book.current().items[i]);int id=b.id;
    if(id>=Shared){widgets::invoke(widgets::indexKind(id));return;}
    if(id==Connections)id=x<b.x+b.w/2?Net:Blue;
    switch(id){
        case VolumeControl:case Brightness:
            dragBox=b;
            if(id==Brightness&&(light<0||lightBusy)){if(!lightBusy){hidePanel();run(L"ms-settings:display");}return;}
            if(id==VolumeControl&&!master)return;
            draggingVolume=id==VolumeControl;SetCapture(pop);slide(x,y);return;
        case MediaControl:
            if(b.h>90&&y>b.y+b.h-57)syncTrack(2+clamp(int(lround((x-b.x-b.w/2)/40.f)),-1,1));
            else if(b.h<=90&&x>b.x+b.w-(b.w>=230?110:46))syncTrack(b.w>=230?1+clamp((x-b.x-b.w+107)/34,0,2):2);
            else navigatePanel(PLAYER);
            return;
        case Outputs:portsClick(x);return;
        case Actions:
            switch((x-16)/80){
                case 0:utility::microphone(true);break;
                case 1:navigatePanel(MIX);return;
                case 2:hidePanel();floating::open(FOCUSVIEW);return;
                case 3:plusui::toggleGame();break;
            }
            drawPanel();return;
        case Picker:picker::start();break;
        case Record:captureUI::recordRoute();break;
        case Eject:
            if(ejectItem.eject){auto item=ejectItem;hidePanel();activateTray(item);}
            else{controlHint=L"No removable devices found";powerStatus.clear();scanTray();drawPanel();}
            break;
        case Mode:{
            int row=y-b.y;
            if(x>=19&&x<325&&row>=29&&row<65){powerInfo((x-19)/102);drawPanel();drawBar();}
            break;
        }
        case Net:if(wired){hidePanel();run(L"ms-settings:network-ethernet");}else navigatePanel(WIFI_LIST);break;
        case Blue:navigatePanel(BT_LIST);break;
        case Night:case Quiet:systemSwitch(id==Quiet);break;
        default:if(id>=Cpu)utility::perform(id);
    }
}
