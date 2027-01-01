#pragma once
// The same allowlist drives the fresh profile and the explicit visual reset.
// No profile import, persisted account, startup route or capture grant belongs here.
namespace signature {
constexpr PCWSTR name=L"Drift Default";
constexpr int action=4502;
using Fields=map<Str,map<Str,Str>>;
displays::Profile bar(bool second){
    displays::Profile p;
    p.enabled=true;p.size=second?120:100;p.edge=ABE_TOP;p.seconds=second;
    auto& w=p.items;w.zone.fill(0);
    if(second){
        w.order={ui::Bell,ui::Clock,ui::Music};
        w.zone[ui::Bell]=1;w.zone[ui::Clock]=2;w.zone[ui::Music]=3;
    }else{
        // The AI usage widget reads a local account source. Keep it opt-in.
        w.order={ui::Foreground,ui::Weather,ui::Badges,ui::Wireless,ui::Tray,ui::Music,ui::ToolNotes,
                 ui::Controls,ui::Volume,ui::Power,ui::Clock,ui::Bell,ui::PowerMenu};
        for(auto id:w.order)w.zone[id]=id==ui::Foreground||id==ui::Weather?1:3;
    }
    w.order=ui::decode(ui::encode(w.order),ui::WidgetCount,true);w.clean();
    return p;
}
Fields visuals(bool reset){
    Fields fields;
    auto numbers=[&](PCWSTR section,initializer_list<pair<PCWSTR,int>> values){
        for(auto [key,value]:values)fields[section][key]=to_wstring(value);
    };
    numbers(L"Experience",{
        {L"Theme",appearance::Automatic},{L"StudioPalette",0},{L"Accent",6},{L"CustomAccent",0xaddafb},
        {L"TintRGB",0x21252b},{L"TintStrength",0},{L"GlassCoverage",86},{L"Matte",0},{L"Border",15},
        {L"Curves",90},{L"Shadow",16},{L"BlurAmount",80},{L"SettingsColors",1},
        {L"UseText",0},{L"UseIcons",0},{L"LauncherSize",100},{L"Speed",100},
        {L"OpenLabels",0},{L"DockAlerts",1},{L"RevealAlerts",1},{L"ScrollVolume",1},
        {L"DockSpacing",0},{L"DockPadding",22},{L"Marker",0},{L"HideDelay",235},
        {L"RevealEdge",2},{L"Progress",1},{L"MonoIcons",0}});
    numbers(L"Layout",{{L"Hide",1},{L"Zoom",150},{L"LowDock",0},{L"DockSides",1},{L"CenteredClock",0}});
    numbers(L"Personal",{{L"DockSize",100},{L"DockEdge",ABE_BOTTOM},{L"IconSize",100},{L"Opacity",45},
        {L"Previews",1},{L"StartPosition",0},{L"StartColumns",8},{L"Artwork",1},{L"SecondBar",1}});
    for(int second=0;second<2;++second){
        auto p=bar(second);
        Str prefix=second?L"Second":L"";
        auto& values=fields[L"Personal"];
        values[second?L"SecondEdge":L"BarEdge"]=to_wstring(p.edge);
        values[prefix+L"BarSize"]=to_wstring(p.size);
        values[prefix+L"Seconds"]=to_wstring(p.seconds);
        values[prefix+L"Order"]=ui::encode(p.items.order);
        for(int i:p.items.order)values[prefix+(i==ui::Picker?Str(L"Picker"):L"Place"+to_wstring(i))]=to_wstring(p.items.zone[i]);
        if(reset&&size_t(second)<displays::connected.size()){
            const auto& key=displays::connected[second].key;
            if(!key.empty())fields[displays::section][key]=displays::encode(p);
        }
    }
    numbers(L"Design",{{L"Symbols",0},{L"Tracking",0},{L"LineHeight",100},{L"Weight",600},{L"Motion",70}});
    numbers(L"DesktopStyle",{{L"SmallArtwork",1},{L"HoverMusic",1},{L"AppIcons",1},{L"Minimal",0},{L"Header",1},{L"MediaTint",1}});
    fields[L"DesktopStyle"][L"Font"]=L"Segoe UI";
    numbers(L"Studio",{{L"Effect",0}});
    auto& material=fields[L"Personalisation"];
    for(auto area:personal::areas)material[area]=L"0";
    material[L"GlassTreatment"]=L"liquid";
    numbers(L"Personalisation",{{L"Spring",20},{L"Morph",1},{L"Wallpaper",0},{L"Intensity",42}});
    // Do not change Quality, ReduceMotion or an existing readability enhancement.
    constexpr int optics[]={24,5,19,35,74,123,102,78,46,9,11,34,46,42,18,0};
    static_assert(size(optics)==liquid::count);
    numbers(L"LiveGlass",{{L"Color",0x808080},{L"NeutralVersion",1},{L"AdaptiveLight",1}});
    for(int i=0;i<liquid::count;i++)fields[L"LiveGlass"][liquid::labels[i]]=to_wstring(optics[i]);
    return fields;
}
enum class Pin {Explorer,Edge,Steam,Discord,Zen,WhatsApp,Spotify};
Str installed(Pin id){
    auto local=[](Str path)->Str{
        if(path.size()<4||path[1]!=L':'||path[2]!=L'\\'||path.find_first_of(L"\r\n")!=Str::npos)return {};
        if(GetDriveTypeW(path.substr(0,3).c_str())!=DRIVE_FIXED)return {};
        DWORD attrs=GetFileAttributesW(path.c_str());
        return attrs!=INVALID_FILE_ATTRIBUTES&&!(attrs&FILE_ATTRIBUTE_DIRECTORY)?path:Str{};
    };
    if(id==Pin::Explorer){wchar_t dir[MAX_PATH]{};GetWindowsDirectoryW(dir,MAX_PATH);return local(Str(dir)+L"\\explorer.exe");}
    if(id==Pin::WhatsApp||id==Pin::Spotify){
        PCWSTR target=id==Pin::Spotify?spotifyTarget:whatsAppTarget;
        PIDLIST_ABSOLUTE pid=nullptr;
        if(SUCCEEDED(SHParseDisplayName(target,nullptr,&pid,0,nullptr))&&pid){
            CoTaskMemFree(pid);return target;
        }
        return {};
    }
    PCWSTR leaf=id==Pin::Edge?L"msedge.exe":id==Pin::Steam?L"steam.exe":id==Pin::Discord?L"Discord.exe":L"zen.exe";
    Str key=Str(L"Software\\Microsoft\\Windows\\CurrentVersion\\App Paths\\")+leaf;
    // Resolve each default on this machine, including 32-bit registrations on
    // 64-bit Windows. Never synthesize an installation path from a user name.
    for(auto hive:{HKEY_CURRENT_USER,HKEY_LOCAL_MACHINE})for(DWORD view:{DWORD(RRF_SUBKEY_WOW6464KEY),DWORD(RRF_SUBKEY_WOW6432KEY)}){
        wchar_t buf[1024]{};DWORD n=sizeof buf;
        if(RegGetValueW(hive,key.c_str(),nullptr,RRF_RT_REG_SZ|RRF_RT_REG_EXPAND_SZ|view,nullptr,buf,&n))continue;
        Str path=buf;
        if(path.size()>=2&&path.front()==L'"'&&path.back()==L'"')path=path.substr(1,path.size()-2);
        if(!_wcsicmp(PathFindFileNameW(path.c_str()),leaf)&&!local(path).empty())return path;
    }
    return {};
}
template<class Resolve>void pinsFor(Fields& f,Resolve resolve){
    vector<Str> values={startTarget};
    for(auto id:{Pin::Explorer,Pin::Edge,Pin::Steam,Pin::Discord,Pin::Zen,Pin::WhatsApp,Pin::Spotify}){
        auto value=resolve(id);
        if(value.empty()||find(values.begin(),values.end(),value)!=values.end())continue;
        values.push_back(value);
    }
    values.push_back(L"drift:music");
    auto& v=f[L"Pins"];v[L"Count"]=to_wstring(values.size());
    for(size_t i=0;i<values.size();++i)v[to_wstring(i)]=values[i];
}
bool absent(const Str& file){
    return GetFileAttributesW(file.c_str())==INVALID_FILE_ATTRIBUTES&&GetLastError()==ERROR_FILE_NOT_FOUND;
}
bool fresh(const Str& file){
    for(auto suffix:{L"",L".bak",L".backup.tmp",L".appearance.json",L".safe.ini"})
        if(!absent(file+suffix))return false;
    return true;
}
struct Staged {
    Str path;bool owned=false;
    ~Staged(){if(owned)DeleteFileW(path.c_str());}
};
bool seed(const Str& path,Fields fields){
    if(!fresh(path))return false;
    Str text=L"\uFEFF";
    for(auto& [section,entries]:fields){
        text+=L"["+section+L"]\r\n";
        for(auto& [k,v]:entries)text+=k+L"="+v+L"\r\n";
    }
    Staged temp{path+L".first-"+to_wstring(GetCurrentProcessId())};
    HANDLE h=CreateFileW(temp.path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    temp.owned=true;DWORD n=DWORD(text.size()*sizeof(wchar_t)),written=0;
    bool ok=WriteFile(h,text.data(),n,&written,nullptr)&&written==n&&FlushFileBuffers(h);
    CloseHandle(h);
    if(!ok||!MoveFileExW(temp.path.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH))return false;
    temp.owned=false;return true;
}
void seedChimes(Fields& f){
    f[L"Experience"][L"ChimeVolume"]=L"30";
    for(int i=0;i<4;i++)f[L"Chimes"][studioPrefs::soundKeys[i]]=to_wstring(studioPrefs::glassDefaults[i]);
}
void initialize(const Str& path){
    if(!fresh(path)){shellStage("defaults.existing");return;}
    auto f=visuals(false);pinsFor(f,installed);
    seedChimes(f);
    if(!seed(path,std::move(f)))shellStage("defaults.create.failed",GetLastError());
    else shellStage("defaults.created");
}
// Existing users must opt in. Stage a sibling, retain every unlisted field and
// make a new, separate backup. Never regenerate personal sections from defaults.
bool restore(const Str& path,bool confirmed){
    if(!confirmed||health::safe||path.empty())return false;
    WIN32_FILE_ATTRIBUTE_DATA before{},after{};
    if(!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&before)||
       before.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_READONLY))return false;
    auto unique=to_wstring(GetTickCount64())+L"-"+to_wstring(GetCurrentProcessId());
    Str backup=path+L".before-defaults-"+unique+L".bak";
    Staged copy{path+L".restore-"+unique};
    if(!CopyFileW(path.c_str(),backup.c_str(),TRUE)||!CopyFileW(backup.c_str(),copy.path.c_str(),TRUE))return false;
    copy.owned=true;
    auto update=[&](PCWSTR area,PCWSTR key,PCWSTR value){
        return WritePrivateProfileStringW(area,key,value,copy.path.c_str())!=FALSE;
    };
    for(auto& [section,rows]:visuals(true))for(auto& [k,v]:rows)
        if(!update(section.c_str(),k.c_str(),v.c_str()))return false;
    for(auto key:treatment::keys)if(!update(treatment::section,key,nullptr))return false;
    WritePrivateProfileStringW(nullptr,nullptr,nullptr,copy.path.c_str());
    if(!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&after)||
        CompareFileTime(&before.ftLastWriteTime,&after.ftLastWriteTime)||before.nFileSizeLow!=after.nFileSizeLow||
        before.nFileSizeHigh!=after.nFileSizeHigh)return false;
    if(!ReplaceFileW(path.c_str(),copy.path.c_str(),nullptr,0,nullptr,nullptr))return false;
    copy.owned=false;WritePrivateProfileStringW(nullptr,nullptr,nullptr,path.c_str());return true;
}
}
