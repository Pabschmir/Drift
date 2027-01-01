#pragma once
// Shared by the native UI and the portable regression suite.
#include <array>
#include <algorithm>
#include <string>
#include <vector>
#include <cwctype>
#include <cwchar>
#include <sstream>
namespace layout {
using namespace std;
enum Widget { Music, Weather, Monitor, Wireless, Limits, World, Privacy, Badges, Tray,
              Controls, Volume, Power, Clock, Bell, Foreground, Picker, PowerMenu, Desktops, ToolCpu, ToolRam, ToolMemory, ToolDisk, ToolTraffic, ToolGpu, ToolShot, ToolOcr, ToolNotes, ToolTranslate, Retired28, ToolAwake, ToolTopmost, ToolClip, ToolMicrophone, ToolConvert, ToolReticle, WifiButton, BluetoothButton, Shelf, CaptureWidget,
              NightLight, QuietMode, BrightnessWidget, PowerModes, EjectWidget, DesktopRecorder, ConnectionsWidget, AudioDevices, QuickActions, TimerWidget, SpeedWidget, QRWidget, LyricsWidget, FocusWidget, GamingWidget, VisualizerWidget, DevicesWidget, PinScreenshot, TaskManagerWidget, CommandsWidget, WidgetCount };
constexpr const wchar_t* labels[]={L"Media player",L"Weather",L"PC monitor",L"Wireless battery",L"AI usage",L"World clocks",L"Mic and camera",L"Unread apps",L"App tray",L"Control Center",L"Volume",L"Battery",L"Date and time",L"Notifications",L"Active window",L"Color picker",L"Power menu",L"Virtual desktops",L"CPU",L"RAM",L"Memory",L"System disk",L"Network speed",L"GPU",L"Screenshot",L"Screen OCR",L"Quick notes",L"Translate",L"",L"Caffeine",L"Always on top",L"Clipboard",L"Mic mute",L"Converter",L"Crosshair",L"Wi-Fi",L"Bluetooth",L"Shelf",L"Capture",
    L"Night light",L"Do not disturb",L"Brightness",L"Power modes",L"Eject devices",L"OBS recorder",L"Connections",L"Audio devices",L"Quick actions",L"Timer",L"Network monitor",L"QR codes",L"Lyrics",L"Focus",L"Gaming",L"Audio visualizer",L"Device hub",L"Pin screenshot",L"Task Manager",L"Launcher commands"};
static_assert(Retired28==28&&Shelf==37&&CaptureWidget==38&&std::size(labels)==WidgetCount);
constexpr const wchar_t* sides[]={L"Off",L"Left",L"Center",L"Right"};
struct Layout{
    array<int,WidgetCount> zone{3,0,0,0,0,0,3,3,3,3,3,3,3,3,1,0,3};
    vector<int> order;
    Layout(){for(int i=0;i<WidgetCount;i++)if(i!=Retired28)order.push_back(i);move(Music,3,Tray);move(Picker,0,Controls);}
    void clean(){zone[Retired28]=0;std::erase(order,int(Retired28));}
    void move(int id,int dest,int before=-1){
        if(id==Retired28||id<0||id>=WidgetCount||dest<0||dest>3)return;
        zone[id]=dest;
        if(id==before)return;
        erase(order,id);auto it=find(order.begin(),order.end(),before);
        order.insert(it,id);
    }
    // Items take their preferred width. Reduce the widest flexible items first,
    // then collapse optional ones. Always leave the menu reachable.
    struct Box{int id,x,w;};
    vector<Box> fit(int width,array<int,WidgetCount> sizes,bool prioritizeTray=false,int reserved=0)const{
        constexpr int floor[]={90,58,78,54,30,60,22,23,29,32,32,56,65,32,56,32,32,50};
        int budget=max(0,width-46-reserved),sum=0;
        for(int i=0;i<WidgetCount;i++){if(i==Retired28||!zone[i])sizes[i]=0;sum+=sizes[i];}
        array<int,10> shrink{Foreground,Music,Tray,Monitor,World,Badges,Weather,Wireless,Limits,Clock};
        if(prioritizeTray)rotate(shrink.begin()+2,shrink.begin()+3,shrink.end());
        for(int id:shrink){
            int cut=min(max(0,sum-budget),max(0,sizes[id]-(id==Tray&&prioritizeTray?58:floor[id])));
            sum-=cut;sizes[id]-=cut;
        }
        for(int id=WidgetCount-1;id>=ToolCpu&&sum>budget;--id){sum-=sizes[id];sizes[id]=0;}
        for(int id:{Foreground,Monitor,Desktops,World,Weather,Limits,Wireless,Music,Badges,Picker,PowerMenu,Power,Volume,Tray,Bell,Clock,Privacy,Controls}){
            if(sum<=budget)break;
            sum-=sizes[id];sizes[id]=0;
        }
        int used[4]{};
        for(int id:order)used[zone[id]]+=sizes[id];
        int x[4]={0,38+reserved,clamp((width-used[2])/2,38+reserved+used[1],max(38+reserved+used[1],width-8-used[3]-used[2])),width-8-used[3]};
        vector<Box> boxes;
        for(int i:order)if(sizes[i]>0){
            int& a=x[zone[i]];boxes.push_back({i,a,sizes[i]});a+=sizes[i];
        }
        return boxes;
    }
};
inline wstring encode(const vector<int>& items){
    wstring out;for(int i:items)out+=to_wstring(i)+L" ";return out;
}
inline vector<int> decode(wstring raw,int n,bool fill=false){
    vector<int> out;wistringstream ss(raw);
    auto push=[&](int i){if(i>=0&&i<n&&find(out.begin(),out.end(),i)==out.end())out.push_back(i);};
    for(int i;ss>>i;)push(i);
    if(fill)for(int i=0;i<n;i++)push(i);
    return out;
}
inline bool putShortcut(vector<wstring>& v,const wstring& path,size_t limit=12){
    if(path.empty()||v.size()>=limit)return false;
    for(auto& s:v)if(equal(s.begin(),s.end(),path.begin(),path.end(),[](auto a,auto b){return towlower(a)==towlower(b);}))return false;
    v.push_back(path);return true;
}
inline bool pinDrop(vector<wstring>& pins,const wstring& path,bool onBar){
    auto it=find(pins.begin(),pins.end(),path);
    if(!onBar){if(it==pins.end())return false;pins.erase(it);return true;}
    return putShortcut(pins,path);
}
inline bool trayCandidate(const wstring& path){
    auto i=path.find_last_of(L"\\/");
    wstring file=path.substr(i==wstring::npos?0:i+1);
    for(auto& c:file)c=wchar_t(towlower(c));
    return !file.empty()&&file!=L"explorer.exe"&&file!=L"startmenuexperiencehost.exe"&&
        file!=L"shellexperiencehost.exe"&&file!=L"systemsettings.exe";
}
inline bool ejectButton(wstring name){
    for(auto& c:name)c=towlower(c);
    return name.starts_with(L"safely remove hardware")||name==L"eject media";
}
inline wstring warpIcon(wstring status){
    for(auto& c:status)c=towlower(c);
    if(status.find(L"disconnected")!=wstring::npos||status.find(L"not connected")!=wstring::npos||
       status.find(L"paused")!=wstring::npos)return L"disconnected_dark";
    if(status.find(L"connecting")!=wstring::npos||status.find(L"attention")!=wstring::npos)return L"attention";
    if(status.find(L"connected")!=wstring::npos)return L"connected";
    return {};
}
inline bool sameTray(const wstring& name,const wstring& tip,const wstring& title){
    auto normalize=[](const wstring& s){
        wstring r;for(auto c:s)if(iswalnum(c))r+=towlower(c);return r;
    };
    auto n=normalize(name),k=normalize(title),t=normalize(tip);
    if(n.empty()||k.empty())return false;
    if(k==n||k==t)return true;
    if((n==L"batteryhub"||n==L"wirelessbattery")&&(k.starts_with(L"batteryhub")||k.starts_with(L"wirelessbattery")))return true;
    if((n==L"playit"||n==L"playitgg"||n==L"playitdtray")&&
       (k==L"playitgg"||k==L"playit"||k.starts_with(L"playitplayit")))return true;
    if((n==L"obs64"||n==L"obs32")&&(k==L"obs"||k.starts_with(L"obsstudio")))return true;
    if(n==L"whatsapproot"&&k==L"whatsapp")return true;
    if(n==L"googledrivefs"&&k==L"googledrive")return true;
    if(n==L"rtss"&&k.starts_with(L"rivatunerstatisticsserver"))return true;
    if(n==L"upc"&&k==L"ubisoftconnect")return true;
    if(n==L"microsoftcmdpalui"&&k==L"windowscommandpalette")return true;
    if(n==L"powertoys")return k.starts_with(L"administratorpowertoysv")||
        (k.starts_with(L"powertoysv")&&k.size()>10&&iswdigit(k[10]));
    if((n==L"cloudflarewarp"||n==L"warp")&&(k.starts_with(L"cloudflareoneclient")||k.starts_with(L"cloudflarewarp")||k.starts_with(L"warpconnected")||k==L"warp"||k.starts_with(L"warpdisconnected")))return true;
    if(n==L"chatgpt"&&k.starts_with(L"openaichatgpt"))return true;
    if(n.size()<3||!k.starts_with(n))return false;
    size_t pos=0;for(size_t j=0;j<title.size();j++)if(iswalnum(title[j])&&++pos==n.size())
        return j+1==title.size()||!iswalnum(title[j+1]);
    return false;
}
struct Event{wstring start,title;bool utc=false;wstring resource,tag,uid,calendarKey;unsigned color=0;};
// Read VEVENT occurrences only. Never launch a URI, attachment or alarm.
inline vector<Event> events(wstring data){
    vector<Event> out;wstring line,physical;
    wistringstream ss(data);bool reading=false,cancelled=false;int nested=0;
    Event ev;
    auto accept=[&]{
        if(line==L"BEGIN:VEVENT"){reading=true;cancelled=false;nested=0;ev={};return;}
        if(!reading)return;
        if(line==L"END:VEVENT"){
            reading=false;
            if(!cancelled&&ev.start.size()>=8&&!ev.title.empty())out.push_back(ev);
            return;
        }
        if(line.starts_with(L"BEGIN:")){nested++;return;}
        if(line.starts_with(L"END:")){if(nested)nested--;return;}
        if(nested)return;
        auto sep=line.find(L':');if(sep==wstring::npos)return;
        auto key=line.substr(0,min(sep,line.find(L';'))),value=line.substr(sep+1);
        if(key==L"STATUS"&&value==L"CANCELLED")cancelled=true;
        if(key==L"DTSTART"&&value.size()>=8){
            auto stamp=value.substr(0,8);
            if(stamp.find_first_not_of(L"0123456789")!=wstring::npos)return;
            int year=stoi(stamp.substr(0,4)),m=stoi(stamp.substr(4,2)),d=stoi(stamp.substr(6));
            int days[]={0,31,28+(year%4==0&&(year%100!=0||year%400==0)),31,30,31,30,31,31,30,31,30,31};
            if(m<1||m>12||d<1||d>days[m])return;
            if(value.size()>=13&&value[8]=='T'){
                auto hm=value.substr(9,4);if(hm.find_first_not_of(L"0123456789")!=wstring::npos||stoi(hm.substr(0,2))>23||stoi(hm.substr(2))>59)return;
                stamp+=hm;ev.utc=value.back()=='Z';
            }
            ev.start=stamp;
        }
        if(key==L"SUMMARY")for(size_t i=0;i<value.size()&&ev.title.size()<180;i++){
            wchar_t c=value[i];if(c=='\\'&&i+1<value.size()){c=value[++i];if(c=='n'||c=='N')c=' ';}
            if(c>=32)ev.title+=c;
        }
    };
    while(getline(ss,physical)&&out.size()<5000){
        if(!physical.empty()&&physical.back()=='\r')physical.pop_back();
        if(!physical.empty()&&(physical[0]==' '||physical[0]=='\t'))line+=physical.substr(1);
        else{accept();line=physical;}
    }
    accept();
    stable_sort(out.begin(),out.end(),[](auto& a,auto& b){return a.start<b.start;});
    return out;
}
}
