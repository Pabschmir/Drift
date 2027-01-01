#pragma once
// The renderer has two slots. Device identity, preferences and topology are independent of slot numbers.
namespace displays {
struct Screen {
    Str key,name;
    RECT rect{};
    bool primary=false;
    HMONITOR handle=nullptr;
    int percent=100;
};
using Screens=vector<Screen>;
Screens connected;
bool dirty=true,editing=false,cardFocus=false,writeFailed=false;
unsigned generation=0;
Str preferred;
constexpr PCWSTR section=L"DisplayBarsV1";
Str fingerprint(const Str& path){
    if(path.empty())return {};
    // Opaque, deterministic lookup key. Never persist the raw monitor interface path.
    unsigned long long h=14695981039346656037ULL;
    for(auto c:path){h^=towlower(c);h*=1099511628211ULL;}
    return L"Screen"+to_wstring(h);
}
struct Target{Str key,name;};
map<Str,Target> paths(){
    map<Str,Target> result;
    for(int attempt=0;attempt<3;attempt++){
        UINT32 n=0,m=0;
        if(GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS,&n,&m)!=ERROR_SUCCESS||!n||n>512||m>2048)break;
        vector<DISPLAYCONFIG_PATH_INFO> path(n);
        vector<DISPLAYCONFIG_MODE_INFO> modes(m);
        auto code=QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS,&n,path.data(),&m,modes.data(),nullptr);
        if(code==ERROR_INSUFFICIENT_BUFFER)continue;
        if(code!=ERROR_SUCCESS)break;
        for(UINT32 i=0;i<n;i++){
            auto& p=path[i];
            DISPLAYCONFIG_SOURCE_DEVICE_NAME source{};
            source.header={DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME,sizeof(source),p.sourceInfo.adapterId,p.sourceInfo.id};
            DISPLAYCONFIG_TARGET_DEVICE_NAME target{};
            target.header={DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME,sizeof(target),p.targetInfo.adapterId,p.targetInfo.id};
            if(DisplayConfigGetDeviceInfo(&source.header)||DisplayConfigGetDeviceInfo(&target.header))continue;
            Str id=source.viewGdiDeviceName;
            if(result.contains(id))result[id]={L"",L"Mirrored displays"};
            else result[id]={fingerprint(target.monitorDevicePath),target.monitorFriendlyDeviceName};
        }
        break;
    }
    return result;
}
float scaleOf(HMONITOR handle,float fallback){
    if(auto dll=LoadLibraryExW(L"shcore.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32)){
        using Fn=HRESULT(WINAPI*)(HMONITOR,int,UINT*,UINT*);
        auto get=reinterpret_cast<Fn>(GetProcAddress(dll,"GetDpiForMonitor"));UINT x=0,y=0;
        if(get&&SUCCEEDED(get(handle,0,&x,&y))&&x)fallback=x/96.f;
        FreeLibrary(dll);
    }
    return fallback;
}
Screens scan(){
    struct Context {map<Str,Target> data;Screens list;};
    Context context{paths()};
    EnumDisplayMonitors(nullptr,nullptr,[](HMONITOR handle,HDC,LPRECT,LPARAM value)->BOOL{
        auto& ctx=*reinterpret_cast<Context*>(value);
        MONITORINFOEXW m{};m.cbSize=sizeof(m);
        if(!GetMonitorInfoW(handle,&m))return TRUE;
        auto it=ctx.data.find(m.szDevice);
        Target info{};
        if(it!=ctx.data.end())info=it->second;
        else{
            DISPLAY_DEVICEW device{sizeof(device)};
            if(EnumDisplayDevicesW(m.szDevice,0,&device,EDD_GET_DEVICE_INTERFACE_NAME))
                info={fingerprint(device.DeviceID),device.DeviceString};
        }
        bool main=(m.dwFlags&MONITORINFOF_PRIMARY)!=0;
        if(info.name.empty())info.name=main?L"Primary display":L"External display";
        int pct=int(lround(scaleOf(handle,1.f)*100));
        ctx.list.push_back({info.key,info.name,m.rcMonitor,main,handle,pct});
        return TRUE;
    },reinterpret_cast<LPARAM>(&context));
    return std::move(context.list);
}
struct Style {
    int glass=-1;
    bool date=true;
    bool operator==(const Style&)const=default;
};
struct Profile {
    ui::Layout items;
    array<int,ui::WidgetCount> last{};
    int edge=1,size=100;
    bool seconds=false,follow=false,enabled=false;
    Style style;
    bool operator==(const Profile& b)const{
        return edge==b.edge&&size==b.size&&seconds==b.seconds&&follow==b.follow&&enabled==b.enabled&&
            style==b.style&&last==b.last&&items.zone==b.items.zone&&items.order==b.items.order;
    }
};
Profile defaults(bool second){
    Profile p;
    if(second){p.items=Options::minimal();p.size=120;p.seconds=true;}
    return p;
}
Style styles[2];
bool linked=false;
Profile saved[2];
bool present[2]{};
bool secondaryVisible(int id){return opt.secondBar&&(connected.empty()||connected.size()>1)&&!linked&&opt.secondWidgets.zone[id];}
bool follows(){return linked&&connected.size()>1;}
bool own(bool second){return second&&!follows();}
const ui::Layout& layout(bool second){return own(second)?opt.secondWidgets:opt.widgets;}
int edge(bool second){return own(second)?opt.secondEdge:opt.barEdge;}
int sizeOf(bool second){return own(second)?opt.secondSize:opt.barSize;}
bool seconds(bool second){return own(second)?opt.secondSeconds:opt.seconds;}
const Style& style(bool second){return styles[own(second)];}
Profile capture(bool second){
    Profile p;
    p.items=second?opt.secondWidgets:opt.widgets;
    copy_n(opt.lastZone[second],ui::WidgetCount,p.last.begin());
    p.edge=second?opt.secondEdge:opt.barEdge;
    p.size=second?opt.secondSize:opt.barSize;
    p.seconds=second?opt.secondSeconds:opt.seconds;
    p.style=styles[second];
    p.follow=second?linked:saved[0].follow;
    p.enabled=second?opt.secondBar:saved[0].enabled;
    return p;
}
void apply(bool second,const Profile& p){
    (second?opt.secondWidgets:opt.widgets)=p.items;
    copy(p.last.begin(),p.last.end(),opt.lastZone[second]);
    (second?opt.secondEdge:opt.barEdge)=p.edge;
    (second?opt.secondSize:opt.barSize)=p.size;
    (second?opt.secondSeconds:opt.seconds)=p.seconds;
    styles[second]=p.style;
    if(second){linked=p.follow;opt.secondBar=p.enabled;}
}
Str encode(const Profile& p){
    wostringstream s;
    s<<1<<L' '<<p.edge<<L' '<<p.size<<L' '<<p.seconds<<L' '<<p.style.date<<L' '<<p.style.glass<<L' '<<p.follow<<L' '<<p.enabled;
    s<<L' '<<ui::WidgetCount;
    for(int i=0;i<ui::WidgetCount;i++)s<<L' '<<p.items.zone[i]<<L' '<<p.last[i];
    return s.str()+L" "+ui::encode(p.items.order);
}
bool decode(const Str& raw,Profile& dest){
    wistringstream s(raw);int version,n;Profile p=dest;
    if(!(s>>version>>p.edge>>p.size>>p.seconds>>p.style.date>>p.style.glass>>p.follow>>p.enabled>>n)||
       version!=1||n<1||n>ui::WidgetCount||p.edge<0||p.edge>3||p.size<80||p.size>180||p.style.glass< -1||p.style.glass>3)return false;
    for(int i=0;i<n;i++)if(!(s>>p.items.zone[i]>>p.last[i])||unsigned(p.items.zone[i])>3||unsigned(p.last[i])>3)return false;
    for(int i=n;i<ui::WidgetCount;i++)p.items.zone[i]=p.last[i]=0;
    Str order;getline(s,order);auto parsed=ui::decode(order,n);
    if(int(parsed.size())!=n-(n>ui::Retired28))return false;
    p.items.order=ui::decode(order,ui::WidgetCount,true);p.items.clean();
    dest=std::move(p);return true;
}
Str read(const Str& key){
    wchar_t buf[2048]{};
    GetPrivateProfileStringW(section,key.c_str(),L"",buf,2048,settings.c_str());return buf;
}
bool write(const Str& key,const Str& value){
    if(key.empty()||settings.empty())return false;
    if(WritePrivateProfileStringW(section,key.c_str(),value.c_str(),settings.c_str()))return true;
    writeFailed=true;return false;
}
void save(){
    for(int i=0;i<2&&i<int(connected.size());i++){
        if(connected[i].key.empty())continue;
        auto p=capture(i);
        if(present[i]&&saved[i]==p)continue;
        if(write(connected[i].key,encode(p))){saved[i]=std::move(p);present[i]=true;}
    }
}
bool bind(Screens list){
    if(list.empty()||count_if(list.begin(),list.end(),[](auto& d){return d.primary;})!=1)return false;
    save();
    if(connected.empty())preferred=read(L"Preferred");
    set<Str> ids,ambiguous;
    for(auto& d:list)if(!ids.insert(d.key).second)ambiguous.insert(d.key);
    for(auto& d:list)if(ambiguous.contains(d.key))d.key.clear();
    stable_sort(list.begin(),list.end(),[](auto& a,auto& b){
        if(a.primary!=b.primary)return a.primary;
        return !preferred.empty()&&a.key==preferred&&b.key!=preferred;
    });
    bool first=connected.empty(),same=!first&&connected.size()==list.size();
    if(same)for(int i=0;i<int(list.size());i++){
        auto& a=list[i];auto& b=connected[i];
        if(a.handle!=b.handle||a.key!=b.key||a.percent!=b.percent||a.name!=b.name||!EqualRect(&a.rect,&b.rect))same=false;
    }
    if(same)return false;
    auto oldPrimary=connected.empty()?Str{}:connected[0].key;
    Str chosen=editing&&connected.size()>1?connected[1].key:oldPrimary;
    bool wasDual=connected.size()>1;
    connected=std::move(list);++generation;
    for(int i=0;i<2&&i<int(connected.size());i++){
        auto& key=connected[i].key;
        auto current=capture(i);
        Profile value=current;
        auto raw=key.empty()?Str{}:read(key);
        present[i]=!raw.empty()&&decode(raw,value);
        if(!raw.empty()&&!present[i]){key.clear();writeFailed=true;}
        if(!present[i]&&!key.empty()&&(i?(wasDual||key==oldPrimary||!read(L"MigratedSecond").empty()):(!first&&key!=oldPrimary))){
            value=defaults(i);value.enabled=opt.secondBar;
        }
        if(!present[i]&&!i){value.follow=false;value.enabled=opt.secondBar;}
        saved[i]=value;apply(i,value);
    }
    editing=connected.size()>1&&!chosen.empty()&&connected[1].key==chosen;
    cardFocus=false;
    save();
    if(connected.size()>1&&present[1]&&read(L"MigratedSecond").empty())write(L"MigratedSecond",L"1");
    return true;
}
bool refresh(){
    if(!dirty||test)return false;
    auto next=scan();
    if(next.empty())return false;
    dirty=false;return bind(std::move(next));
}
void copyPrimary(){
    auto p=capture(false);p.follow=false;p.enabled=opt.secondBar;apply(true,p);
}
void reset(bool second){
    auto p=defaults(second);p.enabled=opt.secondBar;apply(second,p);
}
}
