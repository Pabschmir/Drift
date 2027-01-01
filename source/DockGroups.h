#pragma once
// HWND is opaque here so the same grouping logic can be tested without Explorer.
enum Kind{APP,FOLDER,BIN,DIVIDER};
struct Item {
    Str path,name;
    HWND hwnd=nullptr;
    Kind kind=APP;
    bool pinned=false;
    int group=-1;
    Str key;
    vector<HWND> windows;
    int token=-1; // Fixed shelf order reference. Running apps and automatic dividers have none.
    int labelWidth=0; // Whole tile width before the inter-item gap.
    bool owns(HWND w)const{return w&&(w==hwnd||find(windows.begin(),windows.end(),w)!=windows.end());}
    bool operator==(const Item&)const=default;
};
// Store app windows use a versioned executable with generic artwork.
struct WidgetPin {const wchar_t *path,*name; wchar_t glyph; unsigned color;};
inline constexpr WidgetPin widgetPins[]={
    {L"drift:music",L"Media player",0xE8D6,0xD4B9FF},
    {L"drift:calendar",L"Calendar",0xE787,0xFFBCAC},
    {L"drift:mixer",L"Volume mixer",0xE767,0xA6E6FF},
    {L"drift:center",L"Control center",0xE713,0x93EBD9},
    {L"drift:notifications",L"Notifications",0xEA8F,0xFFDA97},
    {L"drift:power",L"Battery",0xE850,0xB8F49F},
    {L"drift:tray",L"System tray",0xE70E,0xB8C9FF},
    {L"drift:weather",L"Weather",0xE706,0x96D8D9},
    {L"drift:crosshair",L"Crosshair",0xE707,0x8EFFAF}
};
inline int widgetIndex(const Str& path){
    for(int i=0;i<int(sizeof(widgetPins)/sizeof(*widgetPins));++i)if(path==widgetPins[i].path)return i;
    return -1;
}
inline constexpr wchar_t startTarget[]=L"drift:start";
inline constexpr wchar_t stickyNotesTarget[]=L"shell:AppsFolder\\Microsoft.MicrosoftStickyNotes_8wekyb3d8bbwe!App";
inline constexpr wchar_t whatsAppTarget[]=L"shell:AppsFolder\\5319275A.WhatsAppDesktop_cv1g1gvanyjgm!App";
inline constexpr wchar_t spotifyTarget[]=L"shell:AppsFolder\\SpotifyAB.SpotifyMusic_zpdnekdrzrea0!Spotify";
inline bool packageTarget(const Str& path){
    return path==whatsAppTarget||path==spotifyTarget||path==stickyNotesTarget;
}
Str dockKey(Str path){
    for(auto& c:path)c=c==L'/'?L'\\':wchar_t(towlower(c));
    if(path==L"shell:appsfolder\\microsoft.microsoftstickynotes_8wekyb3d8bbwe!app"||
       (path.find(L"\\windowsapps\\microsoft.microsoftstickynotes_")!=Str::npos&&
        path.ends_with(L"__8wekyb3d8bbwe\\microsoft.notes.exe")))return stickyNotesTarget;
    if(path==L"shell:appsfolder\\spotifyab.spotifymusic_zpdnekdrzrea0!spotify"||
       (path.find(L"\\windowsapps\\spotifyab.spotifymusic_")!=Str::npos&&
        path.ends_with(L"__zpdnekdrzrea0\\spotify.exe")))return spotifyTarget;
    if(path==L"shell:appsfolder\\5319275a.whatsappdesktop_cv1g1gvanyjgm!app"||
       (path.find(L"\\windowsapps\\5319275a.whatsappdesktop_")!=Str::npos&&
        (path.ends_with(L"__cv1g1gvanyjgm\\whatsapp.root.exe")||path.ends_with(L"__cv1g1gvanyjgm\\whatsapp.exe"))))
        return whatsAppTarget;
    // Packaged applications move to a new version directory on update.
    // Keep publisher and relative executable path, ignoring only the version.
    auto root=path.find(L"\\windowsapps\\");
    if(root!=Str::npos){
        auto start=path.find(L'_',root+13);
        if(start!=Str::npos&&start<path.find(L'\\',root+13)){
            auto end=path.find(L'_',start+1);
            if(end!=Str::npos&&end>start+1&&path.find_first_not_of(L"0123456789.",start+1)==end)
                path.erase(start,end-start);
        }
    }
    if(path.ends_with(L"\\steamwebhelper.exe")){
        auto cef=path.find(L"\\bin\\cef\\");
        if(cef!=Str::npos)return path.substr(0,cef)+L"\\steam.exe";
    }
    if(path.ends_with(L"\\notepad.exe")&&(path.find(L"\\microsoft.windowsnotepad_")!=Str::npos||
        path.ends_with(L"\\windows\\system32\\notepad.exe")))return L"windows:notepad";
    return path;
}
Str dockTarget(const Str& path){
    auto key=dockKey(path);
    return packageTarget(key)?key:path;
}
Str dockName(const Str& path){
    if(dockKey(path)==stickyNotesTarget)return L"Sticky Notes";
    if(path==L"drift:settings")return L"Drift Settings";
    if(path==L"drift:translate")return L"Translate";
    if(path==L"drift:notes")return L"Quick Notes";
    if(int i=widgetIndex(path);i>=0)return widgetPins[i].name;
    if(path==startTarget)return L"Start";
    if(dockKey(path)==spotifyTarget)return L"Spotify";
    if(dockKey(path)==whatsAppTarget)return L"WhatsApp";
    auto name=label(path);
    Str key=name;
    for(auto& c:key)c=wchar_t(towlower(c));
    if(key==L"explorer")return L"File Explorer";
    if(key==L"systemsettings")return L"Settings";
    if(key==L"chatgpt")return L"ChatGPT";
    if(key==L"msedge")return L"Microsoft Edge";
    if(key==L"chrome")return L"Google Chrome";
    if(key==L"code")return L"Visual Studio Code";
    return name;
}
void addDockApp(vector<Item>& list,const Str& path,const Str& key,HWND w){
    auto it=find_if(list.begin(),list.end(),[&](const Item& a){return a.kind==APP&&a.key==key;});
    if(it==list.end()){
        if(list.size()>=64)return;
        list.push_back({dockTarget(path),dockName(path),nullptr,APP,!w,-1,key});
        it=prev(list.end());
    }
    if(w&&!it->owns(w)){
        if(!it->hwnd)it->hwnd=w;
        it->windows.push_back(w);
    }
}
const Item* runningIconSource(const vector<Item>& list,const Str& path){
    auto key=dockKey(path);
    // Shortcuts can deliberately override the target's artwork.
    if(key.ends_with(L".lnk"))return nullptr;
    for(auto& app:list)if(app.kind==APP&&app.hwnd&&app.key==key)return &app;
    return nullptr;
}
size_t dockOrder(const vector<Item>& old,const Item& item){
    for(size_t k=0;k<old.size();++k)if(old[k].kind==APP&&old[k].key==item.key)return k;
    return old.size();
}
