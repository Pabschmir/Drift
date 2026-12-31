#pragma once
namespace plusui {
bool quick=true,game=true,snap=true,adaptive=true,updates=true,reduced=false,light[2]{},peek=false;
bool isLight(bool second){
    if(themeUI::active())return appearance::luma(themeUI::get(themeUI::Base))>=145;
    return adaptive?light[second]:appearance::theme==appearance::Light||
        (appearance::theme>=appearance::Obsidian&&appearance::luma(appearance::base)>=145);
}
int speed=100;
bool autoGame=true,playingGame=false,barLyrics=false,onlineLyrics=false;
int island=0;
const vector<Str> barStyles={L"Bar",L"Pill",L"Notch",L"Multi-notch"};
Str gamePath;
vector<Str> efficiencyExceptions;
bool exempt=false,foregroundGame=false;
atomic<bool> deferIndex{false};
void saveExceptions(){
    Str paths;
    for(auto& path:efficiencyExceptions){if(!paths.empty())paths+=L'|';paths+=path;}
    if(!test)WritePrivateProfileStringW(L"Experience",L"EfficiencyExceptions",paths.c_str(),settings.c_str());
}
bool gaming(){return !exempt&&((game&&fullscreen)||(autoGame&&foregroundGame));}
bool reticlePriority=false;
bool conserve(){return gaming()||(!exempt&&reticlePriority);}
ULONGLONG timerLength=0;
bool focusing=false;
bool quiet(){return opt.quiet||focusing;}
bool dockAlerts=true,revealAlerts=true,scrollVolume=true,openLabels=false;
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
    if(write&&!themeUI::preview)val(L"StudioPalette",themeUI::current.enabled&&appearance::theme==appearance::Custom);
    quick=val(L"QuickLook",quick);game=val(L"Gaming",game);snap=val(L"Snap",snap);
    autoGame=val(L"AutoGame",autoGame);island=clamp(val(L"Island",island),0,3);
    barLyrics=val(L"BarLyrics",barLyrics);
    if(!write){
        wchar_t path[4096]{};
        GetPrivateProfileStringW(L"LocalTools",L"Game",L"",path,4096,settings.c_str());
        gamePath=path;
        wchar_t raw[8192]{};
        GetPrivateProfileStringW(L"Experience",L"EfficiencyExceptions",L"",raw,8192,settings.c_str());
        wistringstream paths(raw);Str entry;efficiencyExceptions.clear();
        while(getline(paths,entry,L'|'))if(!entry.empty())efficiencyExceptions.push_back(entry);
        GetPrivateProfileStringW(L"LocalTools",L"ProfileApp",L"",path,4096,settings.c_str());
        appearance::linkedApp=path;onlineLyrics=GetPrivateProfileIntW(L"LocalTools",L"LyricsOnline",0,settings.c_str())!=0;
    }
    scrollVolume=val(L"ScrollVolume",scrollVolume);
    openLabels=val(L"OpenLabels",openLabels);
    dockAlerts=val(L"DockAlerts",dockAlerts);
    revealAlerts=val(L"RevealAlerts",revealAlerts);
    reduced=val(L"ReduceMotion",reduced);speed=clamp(val(L"Speed",speed),50,200);
    int legacy=val(L"Adaptive",adaptive);
    appearance::theme=clamp(val(L"Theme",write?appearance::theme:(legacy?0:1)),0,int(appearance::Liquid));
    appearance::fields(val);appearance::layoutFields(val);
    appearance::color=clamp(val(L"Accent",write?appearance::color:0),0,int(size(appearance::onDark)));
    appearance::custom=clamp(val(L"CustomAccent",appearance::custom),0,0xffffff);
    adaptive=appearance::theme==appearance::Automatic||appearance::theme==appearance::Crystal;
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
