#pragma once
namespace sectionsUI {
int selected[pageCount]{};
constexpr PCWSTR general[]={L"Overview",L"Startup",L"Gaming"};
constexpr PCWSTR media[]={L"Player",L"Artwork",L"Lyrics"};
constexpr PCWSTR notifications[]={L"Overview",L"Banners",L"Sounds"};
constexpr PCWSTR tools[]={L"Everyday",L"Gaming",L"System"};
struct Tabs {const PCWSTR* names;int count;};
constexpr Tabs tabs(int target){
    switch(target){
        case 0:return {general,3};
        case 4:return {media,3};
        case 5:return {notifications,3};
        case 11:return {searchPrefs::views,searchPrefs::ViewCount};
        case 12:return {tools,3};
        default:return {};
    }
}
int index(int target,int id){
    switch(target){
        case 0:
            if(id==4500||id==4501||id==7)return 1;
            if(id==AutoGaming||id==3960||id==GameExe||id==84||!id)return 2;
            break;
        case 4:
            if(id==BarLyrics||id==OnlineLyrics)return 2;
            if(id==34||id==546||id==547||id==548||id==566)return 1;
            break;
        case 5:
            if(id==appearance::SoundLevel||(id>=520&&id<=526))return 2;
            if(id==81||id==40||id==38||id==37||id==54||id==39)return 1;
            break;
        case 11:return searchPrefs::viewOf(id);
        case 12:
            if(id==301||id==201)return 1;
            if(id==303||id==202||id==203||id==68||id==12||id==appearance::RestoreClicks)return 2;
            break;
    }
    return 0;
}
}
