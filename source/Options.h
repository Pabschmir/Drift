#pragma once
namespace studioPrefs {
const vector<Str> shells{L"PowerShell",L"Command Prompt",L"Linux (WSL)"};
const vector<Str> effects{L"Classic",L"Calm",L"Magnify",L"Genie",L"Fade",L"Off"};
const vector<Str> tones{L"Bell",L"Pebble",L"Glass",L"Low pulse",L"Soft tap",L"Spark",L"Dew",L"Opal",L"Bloom",L"Ripple",L"Air",L"Porcelain",L"Silent"};
constexpr int silent=12;
enum Sound {Reminder,Timer,Focus,Apps};
int voices[]={6,silent,silent,silent};
constexpr PCWSTR soundKeys[]={L"Reminder",L"Timer",L"Focus",L"Apps"};
constexpr PCWSTR soundLabels[]={L"Note reminders",L"Countdown timers",L"Focus & break endings",L"Other apps"};
Str appKey(const Str& source){return L"App-"+to_wstring(hash<Str>{}(source));}
int appSound(const Str& source){
    if(test||source.empty())return voices[Apps];
    return clamp(int(GetPrivateProfileIntW(L"Chimes",appKey(source).c_str(),voices[Apps],settings.c_str())),0,silent);
}
int selectSound(const Str& source){
    if(source.starts_with(L"drift.note."))return voices[Reminder];
    if(source==L"drift.timer")return voices[Timer];
    return appSound(source);
}
const vector<Str> providers{L"ChatGPT",L"Claude",L"Gemini",L"Grok"};
const vector<Str> urls{L"https://chatgpt.com/codex/settings/usage",L"https://claude.ai/settings/usage",L"https://gemini.google.com/",L"https://grok.com/"};
int shell=0,effect=1,provider=0,altTab=0,gpuReticle=0;
void io(bool save){
    if(test)return;
    auto field=[&](PCWSTR k,int& v,int limit){
        if(save)WritePrivateProfileStringW(L"Studio",k,to_wstring(v).c_str(),settings.c_str());
        else v=clamp(int(GetPrivateProfileIntW(L"Studio",k,v,settings.c_str())),0,limit);
    };
    for(int i=0;i<4;i++){
        if(save)WritePrivateProfileStringW(L"Chimes",soundKeys[i],to_wstring(voices[i]).c_str(),settings.c_str());
        else voices[i]=clamp(int(GetPrivateProfileIntW(L"Chimes",soundKeys[i],i? silent:GetPrivateProfileIntW(L"Studio",L"Tone",6,settings.c_str()),settings.c_str())),0,silent);
    }
    field(L"Shell",shell,2);field(L"Effect",effect,5);field(L"Provider",provider,3);field(L"AltTab",altTab,1);field(L"GpuReticle",gpuReticle,1);
}
}
namespace islandEvents {extern bool enabled;}
namespace workspace {void manage();void save();void restore();}
namespace everyday {void open(bool);void remind(Str,Str);}
namespace desk {
void terminal(Str command={},Str cwd={});
void manage();
void switcher(bool reverse=false);
void endInline();
void fileMenu(Str path,bool suggestion=false);
void resetIndex();void controls(Str key);void enrich(Str key);void openSuggestion(Str);void setup();
void folder(Str path);
bool routeCustom(Str q);
bool fuzzy(Str,Str);void registerAction(Str,Str,function<void()>);
}
