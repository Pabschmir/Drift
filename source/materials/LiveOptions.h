#pragma once
#include "Renderer.h"
#include "Monitor.h"
namespace liquid {
constexpr int modeId=2710,first=2711,count=16;
constexpr PCWSTR labels[]={L"Glass opacity",L"Background blur",L"Refraction",L"Lens thickness",L"Edge curvature",L"Glass saturation",L"Glass luminosity",L"Specular intensity",L"Reflection width",L"Dispersion",L"Glass noise",L"Shadow softness",L"Glass radius",L"Fresnel",L"Caustics",L"Light angle"};
constexpr int maximum[]={100,60,30,40,100,200,200,100,160,60,60,64,48,100,100,360};
constexpr PCWSTR units[]={L"%",L" px",L" px",L" px",L"%",L"%",L"%",L"%",L" px",L" px",L"%",L" px",L" px",L"%",L"%",L"°"};
const vector<Str> modes{L"Native · no capture",L"Balanced",L"Full"};
int quality=0,values[count]{};
UINT color=0x808080;
bool adaptive=true,granted=false;
unsigned requestGeneration=0;
void request(int level);
bool expanded=false,active=false;
Str status=L"Starting";
int factor(int i){return i>=8&&i<=10?20:1;}
int initial(int i){return int(lround(optics::defaults[0].v[i]*factor(i)));}
Str value(int i){
    wchar_t text[32];
    swprintf_s(text,factor(i)==20?L"%.2f%ls":L"%.0f%ls",double(values[i])/factor(i),units[i]);
    return text;
}
void io(bool save){
    if(test||health::safe||settings.empty())return;
    auto field=[&](PCWSTR key,int v,int cap){
        if(save)WritePrivateProfileStringW(L"LiveGlass",key,to_wstring(v).c_str(),settings.c_str());
        else v=clamp(int(GetPrivateProfileIntW(L"LiveGlass",key,v,settings.c_str())),0,cap);
        return v;
    };
    quality=field(L"Quality",quality,2);
    adaptive=field(L"AdaptiveLight",adaptive,1);
    color=field(L"Color",color,0xffffff);
    if(!field(L"NeutralVersion",save?1:0,1)&&color==0x10273c)color=0x808080;
    for(int i=0;i<count;i++)values[i]=field(labels[i],save?values[i]:initial(i),maximum[i]);
}
optics::Preset preset(){
    auto p=optics::defaults[0];
    UINT pigment=color==0x808080?UINT(appearance::base):color;
    p.tint=appearance::blend(0x808080,pigment,appearance::strength);
    for(int i=0;i<count;i++)p.v[i]=float(values[i])/factor(i);
    return p;
}
void invalidateMaterial();
void schedule();
void close();
void tick();
}
