#pragma once
namespace studioPrefs {
const vector<Str> shells{L"PowerShell",L"Command Prompt",L"Linux (WSL)"};
const vector<Str> effects{L"Classic",L"Calm",L"Magnify",L"Genie",L"Fade",L"Off"};
const vector<Str> tones{L"Bell",L"Pebble",L"Glass",L"Low pulse",L"Soft tap",L"Spark"};
const vector<Str> providers{L"ChatGPT",L"Claude",L"Gemini",L"Grok"};
const vector<Str> urls{L"https://chatgpt.com/codex/settings/usage",L"https://claude.ai/settings/usage",L"https://gemini.google.com/",L"https://grok.com/"};
int shell=0,effect=1,tone=0,provider=0,altTab=0;
void io(bool save){
    if(test)return;
    auto field=[&](PCWSTR k,int& v,int limit){
        if(save)WritePrivateProfileStringW(L"Studio",k,to_wstring(v).c_str(),settings.c_str());
        else v=clamp(int(GetPrivateProfileIntW(L"Studio",k,v,settings.c_str())),0,limit);
    };
    field(L"Shell",shell,2);field(L"Effect",effect,5);field(L"Tone",tone,5);field(L"Provider",provider,3);field(L"AltTab",altTab,1);
}
}
namespace desk {
void terminal(Str command={},Str cwd={});
void manage();
void switcher(bool reverse=false);
void endInline();
void fileMenu(Str path);
void controls(Str key);void enrich(Str key);void openSuggestion(Str);void setup();
void folder(Str path);
bool routeCustom(Str q);
bool fuzzy(Str,Str);void registerAction(Str,Str,function<void()>);
}
