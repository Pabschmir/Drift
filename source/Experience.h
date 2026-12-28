#pragma once
namespace plusui {
bool explorerNew=true,quick=true,game=true,snap=true,adaptive=true,updates=true,reduced=false,light[2]{},peek=false;
bool isLight(bool second){
    return appearance::theme==appearance::Light||(adaptive&&light[second]);
}
int speed=100;
bool dockAlerts=true,revealAlerts=true;
ULONGLONG due=0;
bool shutdownDue=false;
Str lastUpdate;
vector<Str> stash;
deque<function<void()>> undo;
void push(function<void()> f){
    if(test)return;
    if(undo.size()>=12)undo.pop_front();
    undo.push_back(std::move(f));
}
void undoLast(){if(!undo.empty()){auto f=std::move(undo.back());undo.pop_back();f();}}
void settingsIO(bool write){
    auto val=[&](PCWSTR key,int n){if(write)WritePrivateProfileStringW(L"Experience",key,to_wstring(n).c_str(),settings.c_str());
        return write?n:int(GetPrivateProfileIntW(L"Experience",key,n,settings.c_str()));};
    explorerNew=val(L"ExplorerNew",explorerNew);quick=val(L"QuickLook",quick);game=val(L"Gaming",game);snap=val(L"Snap",snap);
    dockAlerts=val(L"DockAlerts",dockAlerts);
    revealAlerts=val(L"RevealAlerts",revealAlerts);
    reduced=val(L"ReduceMotion",reduced);speed=clamp(val(L"Speed",speed),50,200);
    int legacy=val(L"Adaptive",adaptive);
    appearance::theme=clamp(val(L"Theme",write?appearance::theme:(legacy?0:1)),0,2);
    appearance::color=clamp(val(L"Accent",write?appearance::color:0),0,int(size(appearance::onDark)));
    appearance::custom=clamp(val(L"CustomAccent",appearance::custom),0,0xffffff);
    adaptive=appearance::theme==appearance::Automatic;
    updates=val(L"Updates",updates);
}
void toggleGame(){
    game=!game;
    if(!test)WritePrivateProfileStringW(L"Experience",L"Gaming",game?L"1":L"0",settings.c_str());
}
void action(int);
void alarm();
bool appVolume(Str,float,bool);
void cycleAudio();
void sampleGlass();
void showHubWindow();
void capturePin(shared_ptr<vector<uint8_t>>,int,int);
void checkUpdate(bool);
void screenSettings();
void toggleStash(Str);
void openHub(Str);
void profiles(bool);
void rememberWidget(bool second,int id){
    if(id<0||id>=ui::WidgetCount)return;
    auto zone=(second?opt.secondWidgets:opt.widgets).zone[id];
    if(zone)push([second,id,zone]{
        (second?opt.secondWidgets:opt.widgets).zone[id]=zone;
        opt.profile(true);drawBar();
    });
}
}
