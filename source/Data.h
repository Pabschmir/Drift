#include <filesystem>
namespace fs=std::filesystem;
using JObject=winrt::Windows::Data::Json::JsonObject;
Str expandPath(const wchar_t* input){
    wchar_t path[4096]{};auto n=ExpandEnvironmentStringsW(input,path,4096);return n&&n<=4096?path:L"";
}
Str utf16(const string& bytes){
    if(bytes.empty())return {};
    auto n=MultiByteToWideChar(CP_UTF8,0,bytes.data(),(int)bytes.size(),nullptr,0);
    Str s(n,0);if(n)MultiByteToWideChar(CP_UTF8,0,bytes.data(),(int)bytes.size(),s.data(),n);
    if(!s.empty()&&s.front()==0xfeff)s.erase(0,1);return s;
}
string localBytes(const Str& path,DWORD limit,bool tail=false){
    HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return {};
    LARGE_INTEGER size{};string s;
    if(GetFileSizeEx(h,&size)&&size.QuadPart>0&&(tail||size.QuadPart<=limit)){
        LARGE_INTEGER pos{};pos.QuadPart=max<LONGLONG>(0,size.QuadPart-limit);
        if(SetFilePointerEx(h,pos,nullptr,FILE_BEGIN)){
            DWORD n=0;s.resize((size_t)(size.QuadPart-pos.QuadPart));
            if(ReadFile(h,s.data(),(DWORD)s.size(),&n,nullptr))s.resize(n);else s.clear();
        }
    }
    CloseHandle(h);return s;
}
Str dateKey(const SYSTEMTIME& t,bool time=false){
    wchar_t result[32]{};
    swprintf_s(result,L"%04d%02d%02d%02d%02d",(int)t.wYear,(int)t.wMonth,(int)t.wDay,(int)t.wHour,(int)t.wMinute);
    return Str(result,time?12:8);
}
vector<ui::Event> schedule;
Str scheduleStatus=L"Select a local .ics file";
void reloadSchedule(){
    if(test)return;
    Str path=opt.calendar;
    if(path.empty()){schedule.clear();scheduleStatus=L"Select a local .ics file";return;}
    background([to=bar,path]{
        auto data=localBytes(path,8*1024*1024);
        auto list=ui::events(utf16(data));
        for(auto& ev:list)if(ev.utc){
            SYSTEMTIME t{},converted{};auto& s=ev.start;
            t.wYear=stoi(s.substr(0,4));t.wMonth=stoi(s.substr(4,2));t.wDay=stoi(s.substr(6,2));
            t.wHour=stoi(s.substr(8,2));t.wMinute=stoi(s.substr(10,2));
            if(SystemTimeToTzSpecificLocalTime(nullptr,&t,&converted))s=dateKey(converted,true);
        }
        stable_sort(list.begin(),list.end(),[](auto& a,auto& b){return a.start<b.start;});
        post(to,[path,list,ok=!data.empty()]{
            if(path!=opt.calendar)return;
            schedule=list;scheduleStatus=ok?to_wstring(schedule.size())+L" events linked":L"Unavailable or over 8 MB";drawPanel();
        });
    });
}
struct InternetHandle{HINTERNET h;~InternetHandle(){if(h)WinHttpCloseHandle(h);}};
string getJsonBytes(PCWSTR host,Str path,size_t limit=262144){
    InternetHandle s{WinHttpOpen(L"Drift/0.9.10 (https://github.com/Pabschmir/Drift)",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};
    if(!s.h)throw 1;
    WinHttpSetTimeouts(s.h,4500,4500,6000,6000);
    InternetHandle c{WinHttpConnect(s.h,host,INTERNET_DEFAULT_HTTPS_PORT,0)};
    if(!c.h)throw 1;
    InternetHandle r{WinHttpOpenRequest(c.h,L"GET",path.c_str(),nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};
    if(!r.h||!WinHttpSendRequest(r.h,nullptr,0,nullptr,0,0,0)||!WinHttpReceiveResponse(r.h,nullptr))throw 1;
    string out;char buf[8192];DWORD n;
    while(WinHttpReadData(r.h,buf,sizeof(buf),&n)&&n){out.append(buf,n);if(out.size()>limit)throw 1;}
    return out;
}
JObject weatherJson(PCWSTR host,Str path){return JObject::Parse(utf16(getJsonBytes(host,path)));}
map<Str,Str> holidayDates;
Str holidayStatus=L"Off";
bool loadingHolidays=false;
ULONGLONG holidayCheck=0;
map<Str,Str> parseHolidays(const string& bytes){
    map<Str,Str> dates;
    if(bytes.empty())return dates;
    try{
        auto root=JObject::Parse(utf16(bytes));
        for(auto pair:root){
            Str key=pair.Key().c_str();
            if(key.size()!=10||key[4]!=L'-'||key[7]!=L'-')continue;
            key.erase(7,1);key.erase(4,1);
            if(key.find_first_not_of(L"0123456789")!=Str::npos)continue;
            SYSTEMTIME d{};FILETIME ft{};
            d.wYear=stoi(key.substr(0,4));d.wMonth=stoi(key.substr(4,2));d.wDay=stoi(key.substr(6,2));
            if(!SystemTimeToFileTime(&d,&ft))continue;
            Str name=pair.Value().GetObject().GetNamedString(L"summary",L"").c_str();
            if(!name.empty())dates[key]=compact(name,150);
        }
    }catch(...){return {};}
    return dates;
}
void syncHolidays(bool force=false){
    if(test||closing)return;
    if(!opt.holidays){holidayDates.clear();holidayStatus=L"Off";holidayCheck=0;return;}
    if(loadingHolidays||(!force&&holidayCheck&&GetTickCount64()<holidayCheck))return;
    loadingHolidays=true;holidayStatus=L"Syncing…";
    auto cache=(fs::path(settings).parent_path()/L"Indonesia-holidays.json").wstring();
    background([to=bar,cache]{
        auto cached=parseHolidays(localBytes(cache,262144));
        if(!cached.empty())post(to,[cached]{if(opt.holidays){holidayDates=cached;drawPanel();}});
        map<Str,Str> fresh;
        try{
            auto raw=getJsonBytes(L"raw.githubusercontent.com",L"/guangrei/APIHariLibur_V2/main/holidays.json");
            fresh=parseHolidays(raw);
            if(!fresh.empty()){
                auto temp=cache+L".tmp";
                if(auto f=_wfopen(temp.c_str(),L"wb")){
                    auto written=fwrite(raw.data(),1,raw.size(),f);
                    if(!fclose(f)&&written==raw.size())MoveFileExW(temp.c_str(),cache.c_str(),MOVEFILE_REPLACE_EXISTING);
                }
            }
        }catch(...){}
        post(to,[fresh]{
            loadingHolidays=false;if(!opt.holidays)return;
            holidayCheck=GetTickCount64()+(fresh.empty()?900000:86400000);
            if(!fresh.empty())holidayDates=fresh;
            holidayStatus=fresh.empty()?(holidayDates.empty()?L"Unavailable":L"Offline copy"):
                fresh.begin()->first.substr(0,4)+L" – "+fresh.rbegin()->first.substr(0,4);
            drawPanel();
        });
    });
}
Str encoded(Str s){
    Str r;for(unsigned char c:winrt::to_string(winrt::hstring(s))){
        if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9'))r+=c;
        else{wchar_t v[4];swprintf_s(v,L"%%%02X",(unsigned)c);r+=v;}
    }return r;
}
Str degrees,place,conditions;
#include "ForecastData.h"
void getWeather(){
    if(test)return;
    auto request=++weatherRequest;outlook={};degrees.clear();place.clear();conditions=opt.location.empty()?L"Select a town":L"Checking…";
    refreshDockWeather();
    if(opt.location.empty())return;
    background([to=bar,q=opt.location,f=opt.fahrenheit,request]{WeatherReport report;
        Str location,temp,summary=L"Weather unavailable";
        try{
            // Optional ISO country suffix disambiguates towns with the same name.
            auto comma=q.rfind(L',');Str city=q,country;
            if(comma!=Str::npos){
                auto code=q.substr(comma+1);erase(code,L' ');
                if(code.size()==2){country=L"&countryCode="+encoded(code);city=q.substr(0,comma);}
            }
            auto geo=weatherJson(L"geocoding-api.open-meteo.com",L"/v1/search?count=1&language=en&name="+encoded(city)+country);
            if(!geo.HasKey(L"results"))summary=L"Town not found";
            auto g=geo.GetNamedArray(L"results").GetObjectAt(0);
            location=Str(g.GetNamedString(L"name").c_str())+L", "+g.GetNamedString(L"country_code",L"").c_str();
            auto path=L"/v1/forecast?latitude="+to_wstring(g.GetNamedNumber(L"latitude"))+L"&longitude="+to_wstring(g.GetNamedNumber(L"longitude"))+
                      L"&timezone=auto&forecast_days=5&current=temperature_2m,weather_code,relative_humidity_2m,apparent_temperature,wind_speed_10m,wind_direction_10m"
                      L"&hourly=temperature_2m,weather_code,is_day,uv_index&daily=temperature_2m_min,temperature_2m_max,weather_code"+(f?L"&temperature_unit=fahrenheit":L"");
            auto json=weatherJson(L"api.open-meteo.com",path);
            auto current=json.GetNamedObject(L"current");
            int code=(int)current.GetNamedNumber(L"weather_code");
            temp=to_wstring(lround(current.GetNamedNumber(L"temperature_2m")))+(f?L"°F":L"°C");
            summary=weatherLabel(code);
            report=parseWeather(json);
        }catch(...){}
        post(to,[=]{if(request!=weatherRequest||q!=opt.location||f!=opt.fahrenheit)return;outlook=report;place=location;degrees=temp;conditions=summary;refreshDockWeather();drawBar();drawPanel();});
    });
}
struct Reading{Str name,value;bool direct=false;};
#include "ReceiverBattery.h"
vector<Reading> accessories,quota,hardware;
wchar_t deviceSymbol(Str name){
    name=lower(name);
    if(name.find(L"mouse")!=Str::npos||name.find(L"superlight")!=Str::npos||name.find(L"g pro x")!=Str::npos)return 0xE962;
    if(name.find(L"keyboard")!=Str::npos||name.find(L"keychron")!=Str::npos||name.find(L"wkb")!=Str::npos)return 0xE765;
    if(name.find(L"head")!=Str::npos||name.find(L"buds")!=Str::npos||name.find(L"pods")!=Str::npos)return 0xE7F6;
    if(name.find(L"controller")!=Str::npos||name.find(L"xbox")!=Str::npos)return 0xE7FC;
    return 0xE702;
}
void readPercentages(Str tip,bool cached){
    Str name;
    for(size_t pos=0;pos<tip.size();){
        auto end=tip.find_first_of(L"\r\n",pos);
        Str row=tip.substr(pos,end-pos);pos=end==Str::npos?tip.size():end+1;
        if(row.empty())continue;
        auto pct=row.find(L'%');
        if(pct==Str::npos){name=row;continue;}
        auto start=pct;
        while(start&&iswdigit(row[start-1]))--start;
        if(start==pct||pct-start>3||_wtoi(row.c_str()+start)>100)continue;
        auto last=row.find_last_not_of(L" :\t-–",start?start-1:0);
        if(start&&last!=Str::npos)name=row.substr(0,last+1);
        if(name.empty())name=L"Wireless device";
        Str value=row.substr(start,pct-start+1);
        if(cached||lower(row).find(L"last")!=Str::npos)value+=L" · Last";
        else if(lower(row).find(L"charging")!=Str::npos)value+=L" · Charging";
        auto it=find_if(accessories.begin(),accessories.end(),[&](auto& a){return lower(a.name)==lower(name);});
        if(it==accessories.end())accessories.push_back({name,value});
        else if(!it->direct&&(!cached||it->value.starts_with(L"Unknown")))it->value=value;
        name.clear();
    }
}
void mergeBatteries(){
    accessories=hardware;
    if(opt.batteryTool==L"native"){erase_if(accessories,[](auto& r){return !r.direct;});return;}
    erase_if(trayUpdates::batteryTips,[](auto& item){return !IsWindow(item.second.owner);});
    for(auto& item:tray)if(lower(item.path).ends_with(L"wirelessbattery.exe")){
        if(item.liveName.find(L'%')!=Str::npos)readPercentages(item.liveName,false);
        else if(trayUpdates::batteryTips.empty())readPercentages(item.tip,true);
    }
    for(auto& [key,t]:trayUpdates::batteryTips)readPercentages(t.text,false);
    stable_partition(accessories.begin(),accessories.end(),[](auto& a){return a.value.find(L'%')!=Str::npos;});
}
Str quotaSummary=L"Codex";
void nativeBatteries(vector<Reading>& result){
    const DEVPROPKEY level={{0x104ea319,0x6ee2,0x4701,{0xbd,0x47,0x8d,0xdb,0xf4,0x25,0xbb,0xe5}},2};
    receivers::scan(result);
    auto set=SetupDiGetClassDevsW(nullptr,nullptr,nullptr,DIGCF_PRESENT|DIGCF_ALLCLASSES);
    if(set==INVALID_HANDLE_VALUE)return;
    SP_DEVINFO_DATA node{sizeof(node)};
    for(DWORD i=0;SetupDiEnumDeviceInfo(set,i,&node);i++){
        BYTE pct=255;DEVPROPTYPE type=0;
        if(!SetupDiGetDevicePropertyW(set,&node,&level,&type,&pct,1,nullptr,0)||type!=DEVPROP_TYPE_BYTE||pct>100)continue;
        ULONG flags=0,problem=0;
        if(CM_Get_DevNode_Status(&flags,&problem,node.DevInst,0)!=CR_SUCCESS||(flags&0x02000000UL))continue;
        wchar_t label[256]{};
        for(auto key:{SPDRP_FRIENDLYNAME,SPDRP_DEVICEDESC})
            if(SetupDiGetDeviceRegistryPropertyW(set,&node,key,nullptr,(BYTE*)label,sizeof(label)-sizeof(wchar_t),nullptr))break;
        label[255]=0;
        if(!label[0]||any_of(result.begin(),result.end(),[&](auto& r){return !_wcsicmp(r.name.c_str(),label);}))continue;
        result.push_back({label,to_wstring(pct)+L"%",true});
    }
    SetupDiDestroyDeviceInfoList(set);
}
vector<Reading> deviceData(Str path){
    if(path.empty())path=expandPath(L"%LOCALAPPDATA%\\WirelessBattery\\status.json");
    vector<Reading> result;
    nativeBatteries(result);
    if(path==L"native")return result;
    try{
        WIN32_FILE_ATTRIBUTE_DATA info{};FILETIME ft;GetSystemTimeAsFileTime(&ft);
        auto asInt=[](FILETIME f){return ((uint64_t)f.dwHighDateTime<<32)|f.dwLowDateTime;};
        bool stale=!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&info)||asInt(ft)>asInt(info.ftLastWriteTime)+6000000000ULL;
        auto list=JObject::Parse(utf16(localBytes(path,1024*1024))).GetNamedArray(L"devices");
        for(unsigned i=0;i<list.Size()&&result.size()<64;i++){
            auto d=list.GetObjectAt(i);
            if(!d.GetNamedBoolean(L"connected",true))continue;
            int percent=(int)d.GetNamedNumber(L"percent",-1);
            bool live=!stale&&d.GetNamedBoolean(L"live",false);
            Str value=percent<0||percent>100?L"Unknown":to_wstring(percent)+L"%";
            if(!live)value+=L" · Last";else if(d.GetNamedBoolean(L"charging",false))value+=L" · Charging";
            Str name=d.GetNamedString(L"name").c_str();
            if(!any_of(result.begin(),result.end(),[&](auto& r){return !_wcsicmp(r.name.c_str(),name.c_str());}))result.push_back({name,value});
        }
    }catch(...){}
    return result;
}
// Read only rate-limit fields from the tail of recent local Codex rollouts.
// No authentication files, prompts, or external requests are used for this tile.
vector<Reading> localQuota(){
    vector<Reading> result;
    try{
        Str base=expandPath(L"%CODEX_HOME%");
        if(base.empty()||base==L"%CODEX_HOME%")base=expandPath(L"%USERPROFILE%\\.codex");
        fs::path root=fs::path(base)/L"sessions";
        vector<pair<fs::file_time_type,fs::path>> paths;
        auto recent=[&](fs::path p){
            vector<fs::path> dirs;error_code ec;
            for(auto& it:fs::directory_iterator(p,ec)){
                auto name=it.path().filename().wstring();
                if(name.empty()||name.find_first_not_of(L"0123456789")!=Str::npos||!it.is_directory(ec))continue;
                dirs.push_back(it.path());
            }
            sort(dirs.rbegin(),dirs.rend());if(dirs.size()>2)dirs.resize(2);return dirs;
        };
        for(auto& y:recent(root))for(auto& m:recent(y))for(auto& d:recent(m))
            for(auto& file:fs::directory_iterator(d))
                if(file.path().extension()==L".jsonl"&&file.path().filename().wstring().starts_with(L"rollout-"))paths.emplace_back(file.last_write_time(),file.path());
        sort(paths.rbegin(),paths.rend());
        if(paths.size()>4)paths.resize(4);
        for(auto& file:paths){
            auto raw=localBytes(file.second.wstring(),1024*1024,true);
            for(auto end=raw.size();end>0;){
                auto begin=raw.rfind('\n',end-1);size_t p=begin==string::npos?0:begin+1;
                auto len=end-p;end=p?p-1:0;
                if(len>65536||len<30)continue;
                auto line=raw.substr(p,len);
                if(line.find("\"rate_limits\"")==string::npos||line.find("\"token_count\"")==string::npos)continue;
                try{
                    auto msg=JObject::Parse(utf16(line)).GetNamedObject(L"payload");
                    if(msg.GetNamedString(L"type")!=L"token_count")continue;
                    auto limits=msg.GetNamedObject(L"rate_limits");
                    for(auto key:{L"primary",L"secondary"})try{
                        auto data=limits.GetNamedObject(key);int pct=(int)lround(data.GetNamedNumber(L"used_percent"));
                        int mins=(int)data.GetNamedNumber(L"window_minutes",0);
                        if(pct<0||pct>100)continue;
                        auto reset=(long long)data.GetNamedNumber(L"resets_at",0);
                        Str name=mins?to_wstring(mins/60)+L"h window":Str(key);
                        if(reset>0&&reset<=time(nullptr))result.push_back({name,L"Expired"});
                        else result.push_back({name,to_wstring(pct)+L"% used"});
                    }catch(...){}
                    if(!result.empty())return result;
                }catch(...){}
            }
        }
    }catch(...){}
    return result;
}
bool dataBusy=false;
void localData(bool batteryRequest=false,bool quotaRequest=false){
    bool bat=batteryRequest||opt.visible(ui::Wireless),limits=quotaRequest||opt.visible(ui::Limits);
    if(test||dataBusy||(!bat&&!limits))return;
    dataBusy=true;
    background([to=bar,bat,limits,path=opt.batteryTool]{
        vector<Reading> a,b;
        if(bat)a=deviceData(path);
        if(limits)b=localQuota();
        post(to,[=]{
            dataBusy=false;
            if(bat&&path==opt.batteryTool){hardware=a;mergeBatteries();}
            if(limits){quota=b;quotaSummary=b.empty()?L"Codex":b.front().value;}
            drawBar();drawPanel();
        });
    });
}
