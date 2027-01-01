#pragma once
namespace studioPrefs {
const vector<Str> shells{L"PowerShell",L"Command Prompt",L"Linux (WSL)"};
const vector<Str> effects{L"Classic",L"Calm",L"Magnify",L"Genie",L"Fade",L"Off"};
// IDs 0..12 are part of the existing INI format, including per-app silence.
constexpr int silent=12,firstGlass=13,lastGlass=24,inheritSound=-2;
const vector<Str> tones{L"Bell",L"Pebble",L"Glass",L"Low pulse",L"Soft tap",L"Spark",L"Dew",L"Opal",L"Bloom",L"Ripple",L"Air",L"Porcelain",L"Silent",
    L"Glint",L"Refraction",L"Daybreak",L"Tidepool",L"Undertow",L"Stillwater",
    L"Lift",L"Orbit",L"Homecoming",L"Afterglow",L"Beacon",L"Pendulum"};
constexpr int glassDefaults[]={14,15,18,13}; // Reminder, timer, focus, notifications
int checkedTone(UINT id){return id<=lastGlass?int(id):silent;}
enum Sound {Reminder,Timer,Focus,Apps};
int voices[]={6,silent,silent,silent};
constexpr PCWSTR soundKeys[]={L"Reminder",L"Timer",L"Focus",L"Apps"};
constexpr PCWSTR soundLabels[]={L"Note reminders",L"Countdown timers",L"Focus & break endings",L"Other apps"};
Str appKey(const Str& source){return L"App-"+to_wstring(hash<Str>{}(source));}
int appTone(const Str& file,const Str& source,int fallback){
    return checkedTone(GetPrivateProfileIntW(L"Chimes",appKey(source).c_str(),fallback,file.c_str()));
}
int appSound(const Str& source){
    return test||source.empty()?voices[Apps]:appTone(settings,source,voices[Apps]);
}
int eventTone(const Str& file,int i){
    int fallback=i?silent:GetPrivateProfileIntW(L"Studio",L"Tone",6,file.c_str());
    return checkedTone(GetPrivateProfileIntW(L"Chimes",soundKeys[i],fallback,file.c_str()));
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
        else voices[i]=eventTone(settings,i);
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
void resetIndex();void controls(Str key);void openSuggestion(Str);void setup();
void folder(Str path);
bool routeCustom(Str q);
bool fuzzy(Str,Str);void registerAction(Str,Str,function<void()>);
}
