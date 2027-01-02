#pragma once
namespace plusui {bool quiet();bool gaming();}
namespace appearance {
enum Theme {Automatic, Dark, Light,Obsidian,Frost,Graphite,Midnight,Sage,Rose,Lavender,Amber,Crystal,Custom,Liquid};
struct Palette {int base,highlight,strength,coverage,solid;};
constexpr Palette palettes[]={
    {0x21252b,0x72cfff,0,86,0},{0x17191c,0x72cfff,28,98,0},{0xf3f6fa,0x72cfff,30,98,0},
    {0x15171b,0xbcd4e8,90,91,0},{0xe9f5ff,0x529de1,78,88,0},{0x2c2e32,0xc8ced8,100,100,1},
    {0x10182a,0x88b8ff,94,93,0},{0xd4e4ce,0x42634a,82,94,0},{0xffdbe2,0x9d3857,82,94,0},
    {0xe8dffd,0x62469a,84,94,0},{0x39271e,0xffc987,86,94,0},{0x1c2430,0x9edaff,15,74,0},
    {0x283743,0x72cfff,80,92,0},{0x808080,0xaddafb,0,74,0}};
int base=0x21252b,strength=0,coverage=86,solid=0,edge=15,radius=100,shadow=16,blur=100;
int foreground=0xeeeeee,icons=0xd3eaff,useText=0,useIcons=0,colorful=1;
enum Option {Background=320,Tint,Opacity,Border,Radius,Shadow,Finish,Blur,TextColor,IconColor,Colored,SaveTheme,LoadTheme,
    Size,Spacing,Padding,Indicator,Delay,Reveal,Progress,Mono,ResetDock,ResetLauncher,ResetBar,Profile,SaveProfile,AutoProfile,RestoreClicks,SoundLevel,PreviewPane,DockDisplay,ProfileApp,AppTarget};
int alertVolume=0,previewPane=1;
int launcherSize=100,gap=0,padding=22,marker=0,hideDelay=235,sensitivity=2,progress=1,mono=0;
const vector<Str> indicators={L"Automatic",L"Dot",L"Line",L"Pill",L"Glow"};
// Preserve the old MonoIcons values for original and automatic contrast.
const vector<Str> dockIconStyles={L"Original",L"Auto monochrome",L"Pure white",L"Pure black",L"White outline",L"Black outline"};
int luma(UINT rgb){return ((rgb>>16)*3+((rgb>>8)&255)*6+(rgb&255))/10;}
UINT blend(UINT a,UINT b,int n){
    UINT rgb=0;
    for(int shift:{0,8,16})rgb|=((((a>>shift)&255)*(100-n)+((b>>shift)&255)*n)/100)<<shift;
    return rgb;
}
float curve(float r){return min(24.f,r*radius*.01f);}
COLORREF nativeColor(UINT rgb){return RGB(rgb>>16,rgb>>8,rgb);}
UINT surface(bool light){return blend(light?0xeef0f3:0x202226,base,strength);}
UINT legible(UINT c,bool light){
    if(light&&luma(c)>106)return blend(c,0,64);
    if(!light&&luma(c)<160)return blend(c,0xffffff,65);
    return c;
}
int theme=Automatic, color=0;
int custom=0x72cfff;
const vector<Str> themes={L"Adaptive glass",L"Dark",L"Light",L"Obsidian",L"Frost",L"Graphite",L"Midnight",L"Sage",L"Rose",L"Lavender",L"Amber",L"Crystal",L"Custom",L"Liquid glass"};
const vector<Str> names={L"Neutral",L"Sky",L"Mint",L"Lilac",L"Rose",L"Amber",L"Custom"};
constexpr UINT onDark[]={0xF3F3F3,0x88CBFF,0x80E4C1,0xC7AEFF,0xFFA6C3,0xFFCB77};
constexpr UINT onLight[]={0x171717,0x005FA8,0x006B50,0x673AB2,0xA52056,0x844900};
static_assert(size(onDark)==size(onLight)&&size(palettes)==Liquid+1);
void preset(int i){
    theme=i;auto v=palettes[i];
    base=v.base;strength=v.strength;coverage=v.coverage;solid=v.solid;
    useText=useIcons=0;
    if(i>=Obsidian){color=6;custom=v.highlight;}
}
template<class F>void fields(F val){
    auto read=[&](PCWSTR key,int& v,int lo=0,int hi=100){v=clamp(val(key,v),lo,hi);};
    read(L"TintRGB",base,0,0xffffff);read(L"TintStrength",strength);
    if(theme==Liquid&&base==0x24313b&&strength==36){base=0x808080;strength=0;}
    read(L"GlassCoverage",coverage,0,100);read(L"Matte",solid,0,1);
    read(L"Border",edge,0,50);read(L"Curves",radius,0,130);read(L"Shadow",shadow,0,40);
    read(L"BlurAmount",blur);read(L"SettingsColors",colorful,0,1);
    read(L"TextColor",foreground,0,0xffffff);read(L"IconColor",icons,0,0xffffff);
    read(L"UseText",useText,0,1);read(L"UseIcons",useIcons,0,1);
}
const vector<Str> profileNames={L"Custom",L"Work",L"Gaming",L"Focus",L"Minimal"};
int current=0,autoProfile=0,target=1;
Str linkedApp;
void switchProfile(int,bool automatic=false);
void restoreClicks();
// Keep only the current gain-adjusted buffer alive until PlaySound stops.
// All callers are on the UI thread. No worker, codec or audio engine at idle.
bool auditChimes=false;
int playedTone=-1;
const BYTE* glassWave(int mode,DWORD& bytes){
    if(mode<studioPrefs::firstGlass||mode>studioPrefs::lastGlass)return nullptr;
    auto r=FindResourceW(nullptr,MAKEINTRESOURCEW(7600+mode-studioPrefs::firstGlass),RT_RCDATA);
    if(!r)return nullptr;
    bytes=SizeofResource(nullptr,r);
    auto* data=static_cast<const BYTE*>(LockResource(LoadResource(nullptr,r)));
    DWORD payload=0;
    if(!data||bytes<48||bytes>2*1024*1024||memcmp(data,"RIFF",4)||memcmp(data+8,"WAVEfmt ",8)||
       memcmp(data+36,"data",4)||data[20]!=1||data[22]!=2||data[34]!=16)return nullptr;
    memcpy(&payload,data+40,4);
    return payload==bytes-44&&payload%4==0?data:nullptr;
}
void chime(int mode=studioPrefs::voices[studioPrefs::Reminder],bool preview=false,bool actionFeedback=false){
    if((test&&!auditChimes)||mode<0||mode>studioPrefs::lastGlass||
       (!preview&&(mode==studioPrefs::silent||!alertVolume||plusui::quiet()||(!actionFeedback&&(fullscreen||plusui::gaming())))))return;
    static auto library=LoadLibraryExW(L"winmm.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    using Play=BOOL(WINAPI*)(LPCWSTR,HMODULE,DWORD);
    static auto play=library?reinterpret_cast<Play>(GetProcAddress(library,"PlaySoundW")):nullptr;
    if(!play)return;
    static ULONGLONG last=0;
    if(!preview&&!actionFeedback&&last&&GetTickCount64()-last<650)return;
    play(nullptr,nullptr,0);
    if(!alertVolume||mode==studioPrefs::silent)return;
    last=GetTickCount64();
    if(mode>=studioPrefs::firstGlass){
        DWORD bytes=0;auto* data=glassWave(mode,bytes);
        if(!data)return;
        static vector<short> buffer;
        buffer.resize(bytes/2);
        memcpy(buffer.data(),data,bytes);
        if(alertVolume<100)for(size_t i=22;i<buffer.size();i++)buffer[i]=short(int(buffer[i])*alertVolume/100);
        if(play(reinterpret_cast<LPCWSTR>(buffer.data()),nullptr,0x0007))playedTone=mode;
        return;
    }
    constexpr int samples=12000;
    alignas(4) static unsigned char sound[44+samples*2]{};
    memcpy(sound,"RIFF    WAVEfmt ",16);memcpy(sound+36,"data",4);
    auto field=[](int at,int value,int count=4){memcpy(sound+at,&value,count);};
    field(4,sizeof(sound)-8);field(16,16);field(20,1,2);field(22,1,2);
    field(24,24000);field(28,48000);field(32,2,2);field(34,16,2);field(40,samples*2);
    for(int i=0;i<samples;i++){
        float t=i/24000.f;
        // Original short UI tones, with soft attacks and slightly detuned partials.
        constexpr float pitch[]={880,550,1318,310,730,1570,812,622,465,1010,1420,718};
        constexpr float decay[]={28,40,22,26,65,35,15,10,9,14,12,11};
        constexpr float bend[]={0,-1.5f,0,0,0,.65f,-.23f,0,.11f,.24f,-.06f,0};
        constexpr float partial[]={0,0,0,0,0,0,2.07f,2.71f,1.997f,1.52f,1.012f,3.14f};
        float phase=6.283185f*t*pitch[mode]*(1+min(t,.21f)*bend[mode]);
        float wave=sinf(phase)+.32f*expf(-9*t)*sinf(phase*partial[mode]);
        float envelope=min(1.f,i/(mode>=6?230.f:90.f))*expf(-decay[mode]*t)*min(1.f,(samples-i)/600.f);
        if(mode==9)envelope*=.68f+.32f*cosf(46*t);
        int v=int(160*alertVolume*envelope*wave);
        field(44+i*2,v,2);
    }
    if(play(reinterpret_cast<LPCWSTR>(sound),nullptr,0x0007))playedTone=mode; // ASYNC | NODEFAULT | MEMORY
}
void themeFile(bool importing);
template<class F>void layoutFields(F val){
    alertVolume=clamp(val(L"ChimeVolume",alertVolume),0,100);
    previewPane=clamp(val(L"FilePreview",previewPane),0,1);
    target=clamp(val(L"ProfileTarget",target),0,4);
    current=clamp(val(L"DesktopProfile",current),0,4);autoProfile=clamp(val(L"GameProfile",autoProfile),0,1);
    launcherSize=clamp(val(L"LauncherSize",launcherSize),75,130);
    gap=clamp(val(L"DockSpacing",gap),0,24);padding=clamp(val(L"DockPadding",padding),12,64);
    marker=clamp(val(L"Marker",marker),0,4);hideDelay=clamp(val(L"HideDelay",hideDelay),80,1600);
    sensitivity=clamp(val(L"RevealEdge",sensitivity),1,12);progress=clamp(val(L"Progress",progress),0,1);
    mono=clamp(val(L"MonoIcons",mono),0,int(dockIconStyles.size())-1);
}
UINT shade(bool light,int index){
    if(index<int(size(onDark)))return light?onLight[index]:onDark[index];
    // Keep small text and the switch thumb legible on both themes.
    int r=custom>>16,g=(custom>>8)&255,b=custom&255;
    float luma=(r*3+g*6+b)*.1f;
    if(light&&luma>118){float f=118/luma;return (int(r*f)<<16)|(int(g*f)<<8)|int(b*f);}
    if(!light&&luma<155){
        float f=100/(255-luma);
        return (int(255-(255-r)*f)<<16)|(int(255-(255-g)*f)<<8)|int(255-(255-b)*f);
    }
    return custom;
}
}
