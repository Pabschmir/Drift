#pragma once
// Appearance only. The desktop feed still requires the original finish and a separate grant.
namespace treatment {
enum Kind {Reference,Soft,Liquid,Crystal};
constexpr PCWSTR ids[]={L"reference",L"soft",L"liquid",L"crystal"};
constexpr PCWSTR labels[]={L"Original",L"Soft Glass",L"Liquid Glass",L"Crystal Glass"};
Kind read(const Str& path){
    wchar_t buf[32]{};
    GetPrivateProfileStringW(L"Personalisation",L"GlassTreatment",L"",buf,32,path.c_str());
    for(int i=1;i<=Crystal;i++)if(!_wcsicmp(ids[i],buf))return Kind(i);
    return Reference;
}
bool write(const Str& path,Kind value){
    if(path.empty()||unsigned(value)>Crystal)return false;
    return WritePrivateProfileStringW(L"Personalisation",L"GlassTreatment",
        value==Reference?nullptr:ids[value],path.c_str()) && read(path)==value;
}
#if defined(DRIFT_MATERIAL_LAB) || defined(DRIFT_D33_TEST)
Kind selected=[](){
    wchar_t name[2]{};
    if(GetEnvironmentVariableW(L"DRIFT_D32",name,2)!=1)return Reference;
    return name[0]=='A'?Soft:name[0]=='B'?Liquid:name[0]=='C'?Crystal:Reference;
}();
#else
Kind selected=Reference;
#endif
bool opaqueOnly=false;
void accessibility(){
    HIGHCONTRASTW high{sizeof(high)};
    DWORD flag=1,bytes=sizeof(flag);
    RegGetValueW(HKEY_CURRENT_USER,LR"(Software\Microsoft\Windows\CurrentVersion\Themes\Personalize)",
                 L"EnableTransparency",RRF_RT_REG_DWORD,nullptr,&flag,&bytes);
    opaqueOnly=!flag||(SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(high),&high,0)
                        &&(high.dwFlags&HCF_HIGHCONTRASTON));
}
// Preserve explicit finishes. Ordinary inherited glass can opt into a native
// approximation, never into a live lens. Missing choices inherit. Explicit Original is a distinct stored value.
constexpr int surfaces[]={0,1,2,3,4,5,10,11,12};
constexpr PCWSTR titles[]={L"Bar",L"Dock",L"Launcher",L"Panels",L"Settings",L"Widgets",L"Control Center",L"Notifications",L"Menus"};
int choices[13]={-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
bool readable=false;
constexpr PCWSTR keys[]={L"BarGlass",L"DockGlass",L"LauncherGlass",L"PanelsGlass",L"SettingsGlass",L"WidgetsGlass",L"CenterGlass",L"NotificationGlass",L"MenuGlass"};
static_assert(size(keys)==size(surfaces)&&size(keys)==size(titles));
constexpr PCWSTR section=L"Personalisation",readKey=L"GlassReadability";
int readChoice(const Str& path,int i){
    wchar_t value[32]{};
    GetPrivateProfileStringW(section,keys[i],L"",value,32,path.c_str());
    for(int k=Reference;k<=Crystal;k++)if(!_wcsicmp(value,ids[k]))return k;
    return -1;
}
void load(const Str& path){
    selected=read(path);
    readable=GetPrivateProfileIntW(section,readKey,0,path.c_str())==1;
    for(size_t i=0;i<size(keys);i++)choices[surfaces[i]]=readChoice(path,int(i));
}
bool overrideGlass(const Str& path,int i,int k){
    if(path.empty()||unsigned(i)>=size(keys)||k< -1||k>Crystal)return false;
    if(!WritePrivateProfileStringW(section,keys[i],k<0?nullptr:ids[k],path.c_str())||readChoice(path,i)!=k)return false;
    choices[surfaces[i]]=k;
    return true;
}
bool enhance(const Str& path,bool on){
    if(path.empty()||!WritePrivateProfileStringW(section,readKey,on?L"1":nullptr,path.c_str())||
       GetPrivateProfileIntW(section,readKey,0,path.c_str())!=UINT(on))return false;
    readable=on;
    return true;
}
bool reset(const Str& path){
    if(!write(path,Reference)||!enhance(path,false))return false;
    selected=Reference;
    for(size_t i=0;i<size(keys);i++)if(!overrideGlass(path,int(i),-1))return false;
    return true;
}
Kind effective(int target){
    if(target<0||target>=13)return selected;
    int k=choices[target];
    if(k<0&&target>=7&&target<=9)k=choices[personal::Bar];
    if(k<0&&target>=10)k=choices[personal::Panels];
    return k<0?selected:Kind(k);
}
float alpha(int target){
    auto n=themeUI::active()?themeUI::layer(target).opacity:-1;
    float a=clamp((n<0?appearance::coverage:n)*.01f,0.f,1.f);
    return readable?a+.40f*(1.f-a):a;
}
struct Group {
    ID2D1DeviceContext* dc=nullptr;
    void begin(ID2D1DeviceContext* context,D2D1_RECT_F rect,float alpha){
        dc=context;
        dc->PushLayer(D2D1::LayerParameters1(rect,nullptr,D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                      D2D1::Matrix3x2F::Identity(),alpha),nullptr);
    }
    ~Group(){if(dc)dc->PopLayer();}
};
struct Surface {int finish;Kind kind;};
Surface resolve(int area,int target,int overrideKind=-1){
    int f=themeUI::finish(area,target);
    if(opaqueOnly)return {personal::Solid,Reference};
    auto k=overrideKind<0?effective(target):Kind(overrideKind);
    if(!k||target<0||(f!=personal::Default&&f!=personal::Liquid))return {f,Reference};
    return {personal::Liquid,k};
}
struct Profile {
    float diffusion,bend,band,saturation,specular,rim,dispersion,grain,transmission;
    float backing,mix,rimGain,shadow;
};
constexpr Profile profiles[]={
    {1,1,1,1,1,1,1,1,0,    .82f,1,1,1},
    {2.35f,.135f,.69f,.84f,.28f,.86f,.045f,.36f,-.24f, .79f,1,.47f,.58f},
    {.64f,.90f,.96f,.91f,.87f,.84f,.19f,.18f,.53f, .69f,.52f,.90f,.85f},
    {.48f,.56f,.62f,.94f,.62f,.52f,.38f,.14f,.94f, .58f,.80f,.80f,.65f}
};
const Profile& profile(Kind kind=selected){return profiles[kind];}
// Modulate intermediate opacity only. Explicitly opaque and transparent stay so.
float density(float opacity,Kind kind=selected){
    return opacity-profile(kind).transmission*opacity*(1-opacity);
}
}
