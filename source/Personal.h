#pragma once
namespace personal {
enum Area {Bar,Dock,Launcher,Panels,Settings,Widgets,Count};
enum Finish {Default,Frost,Clear,Matte,Solid,Liquid,Satin,Smoked};
const vector<Str> names{L"Follow theme",L"Frosted",L"Clear",L"Matte",L"Solid",L"Liquid glass",L"Satin",L"Smoked glass"};
constexpr PCWSTR areas[]={L"Bar",L"Dock",L"Launcher",L"Panels",L"Settings",L"Widgets"};
int material[Count]{0,0,0,0,Matte,0},intensity=42,spring=20;
bool wallpaper=false,morph=true,fresh=false,songPopups=false;
int wizard=-1;
Str pack;
UINT hue=0;
bool sampled=false;
int finish(int area){
    if(material[area])return material[area];
    return appearance::solid?Matte:appearance::theme==appearance::Liquid?Liquid:Default;
}
void io(bool save){
    if(test)return;
    auto value=[&](PCWSTR name,int n,int limit){
        if(save)WritePrivateProfileStringW(L"Personalisation",name,to_wstring(n).c_str(),settings.c_str());
        else n=clamp(int(GetPrivateProfileIntW(L"Personalisation",name,n,settings.c_str())),0,limit);
        return n;
    };
    for(int i=0;i<Count;i++)material[i]=value(areas[i],material[i],Smoked);
    intensity=value(L"Intensity",intensity,100);spring=value(L"Spring",spring,100);
    songPopups=value(L"SongPopups",songPopups,1);
    wallpaper=value(L"Wallpaper",wallpaper,1);morph=value(L"Morph",morph,1);
    if(save)WritePrivateProfileStringW(L"Personalisation",L"Icons",pack.c_str(),settings.c_str());
    else{wchar_t path[MAX_PATH]{};GetPrivateProfileStringW(L"Personalisation",L"Icons",L"",path,MAX_PATH,settings.c_str());pack=path;}
}
// Group nearby colours and favour chromatic regions over neutral borders.
UINT dominant(const BYTE* rgb,int count){
    struct Bin {int n=0,r=0,g=0,b=0,weight=0;};
    Bin bins[512]{};int best=0;
    for(int i=0;i<count;i++,rgb+=3){
        int r=rgb[0],g=rgb[1],b=rgb[2],k=(r>>5)*64+(g>>5)*8+(b>>5);
        auto& v=bins[k];++v.n;v.r+=r;v.g+=g;v.b+=b;
        v.weight+=24+max({r,g,b})-min({r,g,b});
        if(v.weight>bins[best].weight)best=k;
    }
    auto v=bins[best];return v.n?UINT((v.r/v.n)<<16|(v.g/v.n)<<8|v.b/v.n):0;
}
UINT tint(UINT base){return wallpaper&&sampled?appearance::blend(base,hue,intensity*45/100):base;}
}
