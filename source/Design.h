#pragma once
// Semantic glyph keys also serve as fallback codes for Segoe Fluent Icons.
namespace design {
constexpr float caption=12,body=14,title=24,tileRadius=16;
// Logical pixels. Weight, tracking and line height stay with the user's type settings.
namespace type {
constexpr int window=18,page=22,section=16,group=11,label=14,secondary=12,
              description=13,value=13,compact=11,status=12;
}
namespace space {constexpr int tight=4,related=8,pad=12,group=16,margin=20,section=28;}
constexpr UINT blue=0x1679f4,green=0x26b779;
struct Symbol{wchar_t key,code;PCWSTR name;};
constexpr Symbol symbols[]={
    {0xE713,0xe270,L"gear"},
    {0xE737,0xe32e,L"monitor"},
    {0xE7F4,0xe5da,L"app-window"},
    {0xE787,0xe10a,L"calendar-blank"},
    {0xE8D6,0xe340,L"music-notes"},
    {0xEA8F,0xe0ce,L"bell"},
    {0xE706,0xe472,L"sun"},
    {0xE9D9,0xe156,L"chart-line-up"},
    {0xE702,0xe0da,L"bluetooth"},
    {0xE756,0xe6a2,L"sparkle"},
    {0xE74A,0xe464,L"squares-four"},
    {0xE721,0xe30c,L"magnifying-glass"},
    {0xE90F,0xeca0,L"toolbox"},
    {0xE8A9,0xe466,L"stack"},
    {0xE895,0xe094,L"arrows-clockwise"},
    {0xE790,0xe6c8,L"palette"},
    {0xE765,0xe2d8,L"keyboard"},
    {0xE9F5,0xe434,L"sliders-horizontal"},
    {0xE701,0xe4ea,L"wifi-high"},
    {0xE74F,0xe45a,L"speaker-slash"},
    {0xE767,0xe44a,L"speaker-high"},
    {0xE720,0xe326,L"microphone"},
    {0xE7F5,0xe2a6,L"headphones"},
    {0xE7ED,0xe0d4,L"bell-slash"},
    {0xE708,0xe330,L"moon"},
    {0xE839,0xeb5a,L"plugs-connected"},
    {0xE774,0xe288,L"globe"},
    {0xE945,0xe2de,L"lightning"},
    {0xEF3C,0xe568,L"eyedropper"},
    {0xF847,0xe212,L"eject"},
    {0xE7C8,0xe3ee,L"record"},
    {0xE710,0xe3d4,L"plus"},
    {0xE711,0xe4f6,L"x"},
    {0xE70D,0xe136,L"caret-down"},
    {0xE76C,0xe13a,L"caret-right"},
    {0xE72B,0xe058,L"arrow-left"},
    {0xE73E,0xe182,L"check"},
    {0xE70F,0xe3b4,L"pencil-simple"},
    {0xE74D,0xe4a6,L"trash"},
    {0xE892,0xe5a4,L"skip-back"},
    {0xE893,0xe5a6,L"skip-forward"},
    {0xE768,0xe3d0,L"play"},
    {0xE769,0xe39e,L"pause"},
    {0xE9E9,0xe22a,L"faders-horizontal"},
    {0xE8B7,0xe24a,L"folder"},
    {0xE80F,0xe2c2,L"house"},
    {0xE8C8,0xe1ca,L"copy"},
    {0xE77B,0xe4c2,L"user"},
    {0xE7E8,0xe3da,L"power"},
    {0xE72E,0xe2fa,L"lock"},
    {0xE823,0xe19a,L"clock"},
    {0xE91B,0xe2ca,L"image"},
    {0xE7BA,0xe4e0,L"warning"},
    {0xE946,0xe2ce,L"info"},
    {0xE91C,0xe006,L"alarm"},
    {0xE718,0xe3e2,L"push-pin"},
    {0xE8A7,0xe0a2,L"arrows-out"},
    {0xE8E5,0xe2f0,L"list"},
    {0xE8EF,0xe538,L"calculator"},
    {0xE7C3,0xe10e,L"camera"},
    {0xE8A5,0xe20c,L"download-simple"},
    {0xE7B8,0xe256,L"folder-open"},
    {0xE8FA,0xe34c,L"note-pencil"},
    {0xE7EE,0xe492,L"timer"},
    {0xE890,0xe5de,L"arrow-square-out"},
    {0xE8B1,0xe422,L"shuffle"},
    {0xE9CA,0xe946,L"plug"},
    {0xE7C1,0xe1d0,L"corners-out"},
    {0xE81E,0xe0f8,L"cards"},
    {0xE7B3,0xe1aa,L"cloud"},
    {0xE712,0xe1fe,L"dots-three"},
    {0xE8CB,0xe3dc,L"printer"},
    {0xE777,0xe036,L"arrow-clockwise"},
    {0xE7A8,0xe1ac,L"cloud-arrow-down"},
    {0xE8D2,0xe48a,L"text-t"},
    {0xF2B7,0xe4a2,L"translate"},
    {0xE77F,0xe198,L"clipboard-text"},
    {0xE707,0xe1d6,L"crosshair"},
    {0xEC54,0xe328,L"microphone-slash"},
    {0xE83F,0xe0c2,L"battery-high"},
    {0xE8BD,0xe40c,L"shield-check"},
    {0xE950,0xe610,L"cpu"},
    {0xEDA2,0xe29e,L"hard-drive"},
    {0xECA5,0xec5e,L"shapes"},
    {0xE916,0xe6de,L"waves"},
    {0xE7FC,0xe26e,L"game-controller"},
    {0xE793,0xe210,L"drop"},
    {0xE71D,0xe662,L"scribble-loop"},
    {0xE8AC,0xe42a,L"sign-out"},
    {0xE70E,0xe13c,L"caret-up"},
    {0xE915,0xe2dc,L"lightbulb"},
    {0xE703,0xe0dc,L"bluetooth-connected"},
    {0xE11A,0xe2a8,L"heart"},
    {0xE8C6,0xeae0,L"scissors"},
    {0xE8A1,0xe0e8,L"bookmark"},
    {0xE72C,0xe06c,L"arrow-right"},
    {0xE74E,0xe44c,L"speaker-low"},
    {0xE8D7,0xe33c,L"music-note"},
    {0xE76B,0xe138,L"caret-left"},
    {0xE71A,0xe32a,L"minus"},
};
int pack=0,tracking=0,leading=100,weight=600,intensity=70;
int visibility[3]{},hideDelay=460;
const vector<Str> visibilityNames={L"Always",L"Auto hide",L"Hidden"};
int overrideIndex[size(symbols)]{};
Ptr<IDWriteFontFace> faces[2];
map<wchar_t,int> lookup;
void init(){
    style13::loadFonts();
    for(int i=0;i<int(size(symbols));++i)lookup.emplace(symbols[i].key,i);
    lookup[0xE700]=lookup.at(0xE8E5);
    lookup[0xE779]=lookup.at(0xE737);
    lookup[0xE7F8]=lookup.at(0xE702);
    lookup[0xE840]=lookup.at(0xE7F5);
    lookup[0xE753]=lookup.at(0xE706);
    lookup[0xE8BB]=lookup.at(0xE711);
    lookup[0xE722]=lookup.at(0xE7C3);
    lookup[0xE70B]=lookup.at(0xE8FA);
    lookup[0xECAA]=lookup.at(0xE74A);
    lookup[0xE8D4]=lookup.at(0xE769);
    lookup[0xE8F1]=lookup.at(0xE8A5);
    lookup[0xE73D]=lookup.at(0xE73E);
    lookup[0xE70C]=lookup.at(0xE70E);
    lookup[0xE738]=lookup.at(0xE823);
    lookup[0xE10C]=lookup.at(0xE712);
    if(!style13::loader)return;
    for(int i=0;i<2;i++){
        auto r=FindResourceW(nullptr,MAKEINTRESOURCEW(147+i),RT_RCDATA);
        if(!r)continue;
        Ptr<IDWriteFontFile> font;
        if(SUCCEEDED(style13::loader->CreateInMemoryFontFileReference(dw.Get(),LockResource(LoadResource(nullptr,r)),SizeofResource(nullptr,r),nullptr,&font))){
            auto raw=font.Get();
            dw->CreateFontFace(DWRITE_FONT_FACE_TYPE_TRUETYPE,1,&raw,0,DWRITE_FONT_SIMULATIONS_NONE,&faces[i]);
        }
    }
}
void io(bool save){
    if(test||settings.empty())return;
    auto field=[&](PCWSTR key,int& v,int lo,int hi){
        if(save)WritePrivateProfileStringW(L"Design",key,to_wstring(v).c_str(),settings.c_str());
        else v=clamp(int(GetPrivateProfileIntW(L"Design",key,v,settings.c_str())),lo,hi);
    };
    field(L"Symbols",pack,0,3);field(L"Tracking",tracking,0,12);field(L"LineHeight",leading,90,120);
    field(L"Weight",weight,400,850);field(L"Motion",intensity,0,100);
    field(L"Left",visibility[0],0,2);field(L"Center",visibility[1],0,2);field(L"Right",visibility[2],0,2);
    field(L"HideDelay",hideDelay,100,1800);
    if(!save)for(int i=0;i<int(size(symbols));i++){
        wchar_t chosen[96]{};
        GetPrivateProfileStringW(L"Symbols",symbols[i].name,L"",chosen,96,settings.c_str());
        for(int j=0;j<int(size(symbols));j++)if(!wcscmp(symbols[j].name,chosen)){overrideIndex[i]=j+1;break;}
    }
}
bool draw(ID2D1DeviceContext* dc,ID2D1Brush* brush,wchar_t key,float cx,float cy,float size,bool solid){
    if(pack==3)return false;
    auto it=lookup.find(key);if(it==lookup.end())return false;
    int index=it->second;
    if(overrideIndex[index])index=overrideIndex[index]-1;
    int variant=pack==2||(pack==0&&solid&&key!=0xE701&&key!=0xE711);
    auto face=faces[variant].Get();if(!face)return false;
    struct Entry{UINT16 glyph;float x,y,em;};
    static map<pair<int,int>,Entry> cached;
    auto& e=cached[{index,variant}];
    if(!e.glyph){
        UINT32 code=symbols[index].code;
        if(FAILED(face->GetGlyphIndices(&code,1,&e.glyph))||!e.glyph)return false;
        DWRITE_GLYPH_METRICS m{};DWRITE_FONT_METRICS fm{};face->GetMetrics(&fm);
        if(FAILED(face->GetDesignGlyphMetrics(&e.glyph,1,&m)))return false;
        float left=m.leftSideBearing,right=float(m.advanceWidth)-m.rightSideBearing;
        float top=m.verticalOriginY-m.topSideBearing,bottom=m.verticalOriginY-float(m.advanceHeight)+m.bottomSideBearing;
        float span=max(right-left,top-bottom);if(span<=0)return false;
        e.x=(left+right)*.5f/span;e.y=(top+bottom)*.5f/span;e.em=fm.designUnitsPerEm/span;
    }
    float advance=0;
    DWRITE_GLYPH_RUN run{face,e.em*size,1,&e.glyph,&advance,nullptr,FALSE,0};
    dc->DrawGlyphRun({cx-e.x*size,cy+e.y*size},&run,brush,DWRITE_MEASURING_MODE_NATURAL);
    return true;
}
}
