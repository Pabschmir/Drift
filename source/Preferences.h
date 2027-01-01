#include "Layout.h"
#include "CenterLayout.h"
namespace ui=layout;
#include "MediaFilter.h"
namespace displays {void save();bool secondaryVisible(int);}
bool profileWriteFailed=false;
#include "SearchPreferences.h"
struct Options {
    searchPrefs::Config search;
    MediaFilter mediaFilter;
    static ui::Layout minimal(){
        ui::Layout l;l.zone.fill(0);l.zone[ui::Bell]=1;l.zone[ui::Clock]=2;l.zone[ui::Music]=3;return l;
    }
    ui::Layout widgets,secondWidgets=minimal();
    int lastZone[2][ui::WidgetCount]{};
    int secondEdge=1;
    tiles::Config center;
    bool seconds=false,secondSeconds=true;
    bool visible(int i)const{return widgets.zone[i]||displays::secondaryVisible(i);}
    int barEdge=1,dockEdge=3;
    bool holidays=false,secondBar=false;
    int secondSize=120;
    int barSize=100,dockSize=100,iconSize=100,opacity=82,anchor=2,customX=5000,customY=0,clockCount=2;
    bool hideNative=true,webPreview=true;
    bool trayClickMenu=false,fullTray=false,nativeTray=false,cover=true,previews=true,banners=true,quiet=false,fahrenheit=false;
    int startSource=1,startColumns=8,aimStyle=0,aimColor=1;
    array<int,6> aim{10,3,2,95,0,0};
    bool aimDot=false,aimOutline=true;
    int aimRGB=0x8effaf,startPosition=0,startKeyboard=0;
    Str startScreen;
    Str aimImage;
    bool winStart=false,zenSites=false,windowsRecent=false;
    Str startImage;
    Str player=L"Automatic",location,calendar,batteryTool;
    Str zone[3]={L"Singapore Standard Time",L"GMT Standard Time",L"Eastern Standard Time"};
    Str city[3]={L"Bali",L"Edinburgh",L"New York"};
    void profile(bool write){
        struct Report {bool writing;~Report(){if(writing&&profileWriteFailed)shellStage("config.personal.write.failed");}} report{write};
        // Read once and merge existing keys so a slider release needs only one INI write.
        map<Str,Str> section;
        if(write){profileWriteFailed=false;displays::save();}
        bool batch=write;
        if(write){
            vector<wchar_t> raw(32768);
            DWORD size=GetPrivateProfileSectionW(L"Personal",raw.data(),DWORD(raw.size()),settings.c_str());
            batch=size<raw.size()-2;
            if(batch)for(auto p=raw.data();*p;p+=wcslen(p)+1){
                Str row=p;auto eq=row.find(L"=");
                if(eq!=Str::npos)section[row.substr(0,eq)]=row.substr(eq+1);
            }
        }
        auto stringOpt=[&](Str name,Str value){
            if(batch){section[name]=value;return value;}
            if(write){if(!WritePrivateProfileStringW(L"Personal",name.c_str(),value.c_str(),settings.c_str()))profileWriteFailed=true;return value;}
            wchar_t result[4096]{};
            GetPrivateProfileStringW(L"Personal",name.c_str(),value.c_str(),result,4096,settings.c_str());return Str(result);
        };
        auto number=[&](Str name,int value,int lo=0,int hi=1){
            if(write){stringOpt(name,to_wstring(value));return value;}
            return clamp((int)GetPrivateProfileIntW(L"Personal",name.c_str(),value,settings.c_str()),lo,hi);
        };
        aimStyle=number(L"AimStyle",aimStyle,0,6);aimColor=number(L"AimColor",aimColor,0,6);
        aimRGB=number(L"AimRGB",aimRGB,0,0xffffff);aimDot=number(L"AimDot",aimDot);
        aimOutline=number(L"AimOutline",aimOutline);aimImage=stringOpt(L"AimImage",aimImage);
        aim[4]=number(L"AimX",aim[4],-100,100);aim[5]=number(L"AimY",aim[5],-100,100);
        startPosition=number(L"StartPosition",startPosition,0,5);
        startKeyboard=number(L"StartKeyboardMonitor",write?startKeyboard:0,0,3);
        startScreen=stringOpt(L"StartDisplayKey",write?startScreen:Str{});
        aim[0]=number(L"AimSize",aim[0],3,48);aim[1]=number(L"AimGap",aim[1],0,18);
        aim[2]=number(L"AimThickness",aim[2],1,10);aim[3]=number(L"AimOpacity",aim[3],10,100);
        startSource=number(L"StartSource",startSource,0,4);
        startColumns=number(L"StartColumns",startColumns,4,10);
        zenSites=number(L"ZenSites",zenSites);windowsRecent=number(L"WindowsRecent",windowsRecent);
        winStart=number(L"WinStart",winStart);startImage=stringOpt(L"StartImage",startImage);
        barEdge=number(L"BarEdge",barEdge,0,3);dockEdge=number(L"DockEdge",dockEdge,0,3);
        // Reserve retired numeric slots. Old layouts keep every other ID.
        if(batch)for(auto key:{L"Place28",L"SecondPlace28",L"LastZone28",L"SecondLastZone28",L"ControlWidth19",L"ControlPinned19"})section.erase(key);
        if(!write&&number(L"CenterPicker",1)==0)erase(center.order,int(tiles::Picker));
        auto savedControls=stringOpt(L"ControlOrder",center.order.empty()?L"-":ui::encode(center.order));
        center.order=ui::decode(savedControls,tiles::Count);
        if(center.order.empty()&&savedControls!=L"-")center=tiles::Config{};
        erase(center.order,int(tiles::Retired19));
        for(int i=0;i<tiles::Count;i++)
            if(i!=tiles::Retired19)center.resize(i,number(L"ControlWidth"+to_wstring(i),center.span[i],1,4));
        for(int i=0;i<tiles::Count;i++)if(i!=tiles::Retired19)center.pinned[i]=number(L"ControlPinned"+to_wstring(i),center.pinned[i]);
        center.sortPins();
        secondEdge=number(L"SecondEdge",secondEdge,0,3);
        seconds=number(L"Seconds",seconds);secondSeconds=number(L"SecondSeconds",secondSeconds);
        for(int i=0;i<ui::WidgetCount;i++)
            if(i!=ui::Retired28)secondWidgets.zone[i]=number(i==ui::Picker?L"SecondPicker":L"SecondPlace"+to_wstring(i),secondWidgets.zone[i],0,3);
        secondWidgets.order=ui::decode(stringOpt(L"SecondOrder",ui::encode(secondWidgets.order)),ui::WidgetCount,true);
        for(int screen=0;screen<2;screen++)for(int i=0;i<ui::WidgetCount;i++){
            if(i==ui::Retired28)continue;
            auto& last=lastZone[screen][i];
            last=number((screen?L"SecondLastZone":L"LastZone")+to_wstring(i),last,0,3);
        }
        secondBar=number(L"SecondBar",secondBar);
        secondSize=number(L"SecondBarSize",secondSize,80,180);
        holidays=number(L"IndonesiaHolidays",holidays);
        barSize=number(L"BarSize",barSize,80,180);dockSize=number(L"DockSize",dockSize,80,150);
        iconSize=number(L"IconSize",iconSize,80,115);opacity=number(L"Opacity",opacity,0,100);
        anchor=number(L"Anchor",anchor,0,3);
        customX=number(L"BannerX",customX,0,10000);customY=number(L"BannerY",customY,0,10000);clockCount=number(L"Clocks",clockCount,1,3);
        trayClickMenu=number(L"TrayClickMenu",trayClickMenu);
        fullTray=number(L"FullTray",fullTray);
        nativeTray=number(L"NativeTray06",nativeTray);
        cover=number(L"Artwork",cover);previews=number(L"Previews",previews);
        if(!write)search=searchPrefs::Config::read(settings);
        hideNative=number(L"HideNative",hideNative);webPreview=number(L"WebPreview",webPreview);
        banners=number(L"Banners",banners);quiet=number(L"Quiet",quiet);fahrenheit=number(L"Fahrenheit",fahrenheit);
        player=stringOpt(L"Media",player);
        mediaFilter.browsers=number(L"BrowserMedia",1*mediaFilter.browsers);
        int ignored=number(L"ExcludedCount",int(mediaFilter.excluded.size()),0,MediaFilter::limit);
        if(!write)mediaFilter.excluded.clear();
        for(int i=0;i<ignored;i++){
            auto v=stringOpt(L"ExcludedMedia"+to_wstring(i),write?mediaFilter.excluded[i]:L"");
            if(!write)mediaFilter.add(v);
        }
        if(batch)for(int i=ignored;i<MediaFilter::limit;i++)section.erase(L"ExcludedMedia"+to_wstring(i));
        location=stringOpt(L"Location",location);
        calendar=stringOpt(L"Calendar",calendar);batteryTool=stringOpt(L"BatteryTool",batteryTool);
        for(int i=0;i<3;i++){
            zone[i]=stringOpt(L"TimeZone"+to_wstring(i),zone[i]);city[i]=stringOpt(L"City"+to_wstring(i),city[i]);
        }
        if(!write&&centerClock)widgets.zone[ui::Clock]=2;
        for(int i=0;i<ui::WidgetCount;i++)if(i!=ui::Retired28)widgets.zone[i]=number(i==ui::Picker?L"Picker":L"Place"+to_wstring(i),widgets.zone[i],0,3);
        auto saved=ui::decode(stringOpt(L"Order",ui::encode(widgets.order)),ui::WidgetCount);
        widgets.order=ui::decode(ui::encode(saved),ui::WidgetCount,true);
        widgets.clean();secondWidgets.clean();
        centerClock=widgets.zone[ui::Clock]==2;
        if(batch){
            Str block;
            for(auto& [key,value]:section){block+=key+L"="+value;block.push_back(0);}
            if(!WritePrivateProfileSectionW(L"Personal",block.c_str(),settings.c_str()))
                for(auto& [key,value]:section)if(!WritePrivateProfileStringW(L"Personal",key.c_str(),value.c_str(),settings.c_str()))profileWriteFailed=true;
        }
    }
} opt;
#include "DisplayProfiles.h"
float barFactor(){return opt.barSize*.01f;}
float dockFit=1.f,dockDpiRatio=1.f;
float dockFactor(){return min(opt.dockSize*.01f*dockDpiRatio,dockFit);}
int bx(float n){return px(n*barFactor());}
int dxp(float n){return px(n*dockFactor());}
float tint(){return opt.opacity*.01f;}
int barHeightPx(){return bx(30);}
void post(HWND,std::function<void()>);
void background(std::function<void()>);
void drawPanel();void drawBar();void refreshIcons();
void hidePreview();bool previewOpen();
Str appPath(){
    wchar_t file[4096]{};GetModuleFileNameW(nullptr,file,4096);return file;
}
Str sysFile(const wchar_t* name){
    wchar_t sys[MAX_PATH]{};GetSystemDirectoryW(sys,MAX_PATH);return Str(sys)+L"\\"+name;
}
Str chooseFile(const wchar_t* title,const wchar_t* filter){
    if(test||inMenu)return {};
    wchar_t path[4096]{};
    OPENFILENAMEW f{sizeof(f)};f.hwndOwner=IsWindowVisible(pop)?pop:bar;
    f.lpstrFile=path;f.nMaxFile=4096;f.lpstrFilter=filter;f.lpstrTitle=title;
    f.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT|OFN_NODEREFERENCELINKS;
    inMenu=true;BOOL ok=GetOpenFileNameW(&f);inMenu=false;
    return ok?Str(path):Str{};
}
