#pragma once
// Included inside launcher::unified. Only this local table can supply launch targets.
struct Link {
    int group;
    Str title,aliases,folded,target,arguments;
    wchar_t icon;
    int page=-1,control=0;
    bool available=true,checked=false;
    Str description;
};
vector<Link> catalog;
void add(int g,Str title,Str aliases,wchar_t icon,Str target={},int page=-1,int control=0){
    catalog.push_back({g,title,lower(aliases),lower(title),target,{},icon,page,control});
}
void driftLinks(); // Defined after the Settings metadata.
void revealSetting(int page,int control);
void addLocalCommands(); // Registered actions and names, never workflow arguments.
void systemLinks(){
    // Microsoft Learn, Launch Windows Settings. No per-keystroke protocol probes.
    add(ModernPages,L"Power & battery",L"battery power sleep screen timeout energy charging hibernate",0xe83e,L"powersleep");
    add(ModernPages,L"Display settings",L"resolution screen scale brightness monitors orientation hdr",0xe7f4,L"display");
    add(ModernPages,L"Advanced display",L"refresh rate hz adapter",0xe7f4,L"display-advanced");
    add(ModernPages,L"Night light",L"blue light color temperature",0xe706,L"nightlight");
    add(ModernPages,L"Graphics",L"gpu hardware acceleration games",0xe7f4,L"display-advancedgraphics");
    add(ModernPages,L"Sound",L"volume audio speakers headphones microphone playback input output",0xe767,L"sound");
    add(ModernPages,L"Volume mixer",L"audio per app output",0xe9e9,L"apps-volume");
    add(ModernPages,L"Notifications",L"alerts banners do not disturb",0xea8f,L"notifications");
    add(ModernPages,L"Storage",L"drive disk space cleanup temporary files",0xeda2,L"storagesense");
    add(ModernPages,L"Multitasking",L"snap windows desktops alt tab",0xe737,L"multitasking");
    add(ModernPages,L"Clipboard",L"history paste",0xe77f,L"clipboard");
    add(ModernPages,L"About this PC",L"specs system information device name windows version",0xe946,L"about");
    add(ModernPages,L"Bluetooth & devices",L"pair bluetooth headphones wireless mouse",0xe702,L"bluetooth");
    add(ModernPages,L"Printers & scanners",L"default printer",0xe749,L"printers");
    add(ModernPages,L"Mouse",L"pointer cursor speed wheel",0xe962,L"mousetouchpad");
    add(ModernPages,L"Network & internet",L"network status adapter ethernet internet",0xe774,L"network-status");
    add(ModernPages,L"Wi-Fi",L"wifi wireless internet network hotspot wlan",0xe701,L"network-wifi");
    add(ModernPages,L"Ethernet",L"wired lan network ip address",0xe839,L"network-ethernet");
    add(ModernPages,L"VPN",L"network virtual private",0xe705,L"network-vpn");
    add(ModernPages,L"Proxy",L"internet network",0xe774,L"network-proxy");
    add(ModernPages,L"Personalization",L"personalize appearance desktop themes",0xe790,L"personalization");
    add(ModernPages,L"Background",L"wallpaper desktop slideshow",0xe91b,L"personalization-background");
    add(ModernPages,L"Colors",L"colours dark mode light accent transparency",0xe790,L"personalization-colors");
    add(ModernPages,L"Taskbar",L"task bar alignment auto hide icons",0xe7f4,L"taskbar");
    add(ModernPages,L"Installed apps",L"remove app uninstall programs applications modify software",0xe71d,L"appsfeatures");
    add(ModernPages,L"Default apps",L"browser defaults file associations",0xe71d,L"defaultapps");
    add(ModernPages,L"Startup apps",L"startup launch at login sign in",0xe7e8,L"startupapps");
    add(ModernPages,L"Your info",L"accounts user picture profile",0xe77b,L"yourinfo");
    add(ModernPages,L"Sign-in options",L"accounts login pin password hello",0xe72e,L"signinoptions");
    add(ModernPages,L"Other users",L"accounts local users family",0xe716,L"otherusers");
    add(ModernPages,L"Date & time",L"clock timezone time zone",0xe787,L"dateandtime");
    add(ModernPages,L"Language & region",L"keyboard language country",0xe774,L"regionlanguage");
    add(ModernPages,L"Accessibility",L"ease of access text size font",0xe776,L"easeofaccess-display");
    add(ModernPages,L"Contrast themes",L"accessibility high contrast",0xe790,L"easeofaccess-highcontrast");
    add(ModernPages,L"Narrator",L"screen reader accessibility",0xe767,L"easeofaccess-narrator");
    add(ModernPages,L"Keyboard",L"sticky keys filter accessibility",0xe765,L"easeofaccess-keyboard");
    add(ModernPages,L"Privacy & security",L"permissions privacy",0xe72e,L"privacy");
    add(ModernPages,L"Camera privacy",L"webcam permissions access",0xe722,L"privacy-webcam");
    add(ModernPages,L"Microphone privacy",L"mic permissions access",0xe720,L"privacy-microphone");
    add(ModernPages,L"Location privacy",L"gps permissions",0xe707,L"privacy-location");
    add(ModernPages,L"Windows Security",L"defender antivirus firewall",0xea18,L"windowsdefender");
    add(ModernPages,L"Windows Update",L"updates patches upgrade drivers",0xe895,L"windowsupdate");
    add(ModernPages,L"Update history",L"installed updates patches",0xe81c,L"windowsupdate-history");
    add(ModernPages,L"Recovery",L"reset pc advanced startup troubleshooting",0xe777,L"recovery");
    add(ModernPages,L"Game Mode",L"gaming performance",0xe7fc,L"gaming-gamemode");
    add(ModernPages,L"Captures",L"gaming xbox recording game clips",0xe7fc,L"gaming-gamedvr");
    add(Classic,L"Power Options",L"battery sleep power plan energy hibernate",0xe83e,L"powercfg.cpl");
    add(Classic,L"Programs and Features",L"remove app uninstall software applications programs",0xe71d,L"appwiz.cpl");
    add(Classic,L"Network Connections",L"wifi wireless ethernet adapters network",0xe701,L"ncpa.cpl");
    add(Classic,L"Mouse Properties",L"pointer cursor speed wheel mouse",0xe962,L"main.cpl");
    add(Classic,L"Sound control panel",L"sound audio speakers microphone playback recording devices",0xe767,L"mmsys.cpl");
    add(Classic,L"Devices and Printers",L"hardware printers devices",0xe749,L"/name Microsoft.DevicesAndPrinters");
    add(Classic,L"Internet Options",L"internet properties browser connections",0xe774,L"inetcpl.cpl");
    add(Classic,L"Date and Time",L"clock timezone",0xe787,L"timedate.cpl");
    add(Classic,L"System Properties",L"advanced system protection restore",0xe713,L"sysdm.cpl");
    add(Classic,L"Indexing Options",L"search index folders",0xe721,L"/name Microsoft.IndexingOptions");
    add(Classic,L"File Explorer Options",L"hidden files folder options extensions",0xe8b7,L"/name Microsoft.FolderOptions");
    add(Classic,L"Control Panel",L"classic windows tools",0xe713,L"");
    add(Applications,L"Device Manager",L"hardware drivers devices",0xe772,L"devmgmt.msc");
    add(Applications,L"Disk Management",L"partition storage drives volumes",0xeda2,L"diskmgmt.msc");
    add(Applications,L"System Information",L"specs hardware details",0xe946,L"msinfo32.exe");
    add(Applications,L"Task Manager",L"taskmgr processes cpu ram performance",0xe9d9,L"taskmgr.exe");
    add(Applications,L"Services",L"background windows services",0xe713,L"services.msc");
    add(Applications,L"Event Viewer",L"logs events diagnostics",0xe9d9,L"eventvwr.msc");
    add(Applications,L"Environment Variables",L"advanced system properties path variables",0xe713,L"SystemPropertiesAdvanced.exe");
    add(Applications,L"Windows Features",L"turn windows features on off optional",0xe71d,L"OptionalFeatures.exe");
    add(Applications,L"Computer Management",L"administrator tools storage",0xe7f4,L"compmgmt.msc");
    add(Applications,L"Resource Monitor",L"resources cpu performance disk",0xe9d9,L"resmon.exe");
    add(Applications,L"Disk Cleanup",L"storage temporary files free space",0xeda2,L"cleanmgr.exe");
    add(Applications,L"Windows version",L"about build winver",0xe946,L"winver.exe");
    add(Applications,L"File Explorer",L"explorer files folders this pc",0xe8b7,L"@explorer.exe");
    add(Applications,L"Calculator",L"calc math",0xe8ef,L"calc.exe");
    add(Applications,L"Notepad",L"text editor notes",0xe70f,L"notepad.exe");
}
Str systemDir(bool root){
    wchar_t path[MAX_PATH]{};
    UINT n=root?GetWindowsDirectoryW(path,MAX_PATH):GetSystemDirectoryW(path,MAX_PATH);
    return n&&n<MAX_PATH?Str(path)+L"\\":Str{};
}
bool present(const Str& path){
    auto a=GetFileAttributesW(path.c_str());
    return a!=INVALID_FILE_ATTRIBUTES&&!(a&FILE_ATTRIBUTE_DIRECTORY);
}
bool available(Link& d){
    if(!d.checked&&(d.group==Applications||d.group==Classic)){
        d.checked=true;
        if(d.available&&d.arguments.starts_with(L"\""))d.available=present(d.arguments.substr(1,d.arguments.size()-2));
        d.available=d.available&&present(d.target);
    }
    return d.available;
}
void initialize(){
    if(!catalog.empty())return;
    systemLinks();
    auto sys=systemDir(false),root=systemDir(true);
    for(auto& d:catalog){
        if(d.group==ModernPages){d.target=L"ms-settings:"+d.target;continue;}
        auto name=d.target;
        d.target=sys+L"control.exe";
        if(d.group==Classic){
            if(name.starts_with(L"/name "))d.arguments=name;
            else if(!name.empty()){
                d.arguments=L"\""+sys+name+L"\"";
            }
        }else if(name.ends_with(L".msc")){
            d.target=sys+L"mmc.exe";d.arguments=L"\""+sys+name+L"\"";
        }else d.target=name.starts_with(L"@")?root+name.substr(1):sys+name;
        d.available=d.available&&!sys.empty()&&!root.empty();
    }
    driftLinks();
    for(auto& c:hub::commands){
        // Avoid offering the very same destination under its command spelling.
        Str n=c.name;
        if(n==L"display"||n==L"sound"||n==L"storage"||n==L"updates"||n==L"taskmgr"||n==L"dock"||n==L"settings")continue;
        add(Other,L">"+n,c.description,0xe756,L">"+Str(c.example));
        catalog.back().description=c.description;
    }
    for(Str n:{L"terminal",L"prefixes",L"profile",L"everything",L"qr",L"emoji",L"keepawake",L"lyrics",L"island",L"timer",L"cancel",L"gamemode",L"note",L"notes",L"converter",L"calendar",L"player",L"weather",L"crosshair",L"screenshot",L"ocr",L"translate",L"power",L"clip",L"stash",L"recent",L"undo",L"wifi",L"bluetooth",L"audio",L"pin screenshot",L"uninstall",L"speedtest",L"help"}){
        auto value=n==L"timer"?L"timer 10m":n;
        add(Other,L">"+n,n==L"keepawake"?L"caffeine keep awake":n==L"clip"?L"clipboard":n==L"crosshair"?L"xhair":L"",0xe756,L">"+value);
    }
}
void open(Link d){
    if(!available(d)||test)return;
    if(d.group==Other){hub::set(d.target);return;}
    remember();hidePanel();
    if(d.group==Drift){revealSetting(d.page,d.control);return;}
    if(d.arguments.empty()&&appLaunch::application(d.target)){openApplication(d.target);return;}
    SHELLEXECUTEINFOW info{sizeof(info)};
    info.fMask=SEE_MASK_FLAG_NO_UI;info.lpFile=d.target.c_str();info.nShow=SW_SHOWNORMAL;
    info.lpParameters=d.arguments.empty()?nullptr:d.arguments.c_str();
    if(!ShellExecuteExW(&info))utility::tell(L"Windows could not open "+d.title+L" on this device.");
}
