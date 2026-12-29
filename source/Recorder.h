// Use OBS's display source and encoder. Only write to Drift collections.
namespace recorder {
bool desktop=true,mic=false;
Str message;
using Json=winrt::Windows::Data::Json::JsonValue;
Str executable(){
    wchar_t base[MAX_PATH]{};DWORD n=sizeof(base);
    RegGetValueW(HKEY_LOCAL_MACHINE,L"Software\\OBS Studio",nullptr,RRF_RT_REG_SZ,nullptr,base,&n);
    for(Str dir:{Str(base),expandPath(L"%ProgramFiles%\\obs-studio")}){
        if(dir.empty())continue;
        Str path=dir+L"\\bin\\64bit\\obs64.exe";
        if(PathFileExistsW(path.c_str()))return path;
    }
    return {};
}
bool running(){
    HANDLE list=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    if(list==INVALID_HANDLE_VALUE)return true;
    PROCESSENTRY32W p{sizeof(p)};bool active=false;
    for(BOOL more=Process32FirstW(list,&p);more;more=Process32NextW(list,&p))
        if(!_wcsicmp(p.szExeFile,L"obs64.exe")||!_wcsicmp(p.szExeFile,L"obs32.exe")){active=true;break;}
    CloseHandle(list);return active;
}
Str preset(int mask){
    const wchar_t* names[]={L"Drift Silent",L"Drift Desktop",L"Drift Mic",L"Drift Desktop Mic"};
    return names[mask];
}
bool onlyDisplay(const JObject& config){
    auto sources=config.GetNamedArray(L"sources");
    if(sources.Size()!=2)return false;
    bool screen=false,scene=false;
    for(auto entry:sources){
        auto src=entry.GetObject();auto kind=src.GetNamedString(L"id");
        if(kind==L"monitor_capture")screen=true;
        if(kind==L"scene"){
            auto items=src.GetNamedObject(L"settings").GetNamedArray(L"items");
            scene=items.Size()==1&&items.GetObjectAt(0).GetNamedBoolean(L"visible",true);
        }
    }
    return screen&&scene;
}
bool valid(const JObject& config,int mask){
    if(config.GetNamedString(L"name")!=preset(mask)||!onlyDisplay(config))return false;
    for(int i=0;i<6;i++){
        Str key=i<2?L"DesktopAudioDevice"+to_wstring(i+1):L"AuxAudioDevice"+to_wstring(i-1);
        bool wanted=i==0?(mask&1):i==2?(mask&2):false;
        if(config.HasKey(key)!=wanted)return false;
        if(wanted){
            auto source=config.GetNamedObject(key);
            if(source.GetNamedString(L"id")!=(i?L"wasapi_input_capture":L"wasapi_output_capture")||
                source.GetNamedBoolean(L"muted",false))return false;
        }
    }
    return true;
}
// A session-local auto-reset event exists only during an active OBS recording.
// OBS owns the handle. Drift never keeps it alive between polls.
constexpr auto stopEvent=LR"(Local\Drift.OBS.StopRecording.v1)";
bool active=false;
ULONGLONG requested=0;
bool stopping(){return requested&&GetTickCount64()-requested<3000;}
bool signal(bool send){
    HANDLE h=OpenEventW(EVENT_MODIFY_STATE,FALSE,stopEvent);
    if(!h)return false;
    bool ok=!send||SetEvent(h);CloseHandle(h);return ok;
}
void refresh(){
    bool now=signal(false);
    if(now==active&&(!requested||stopping()))return;
    active=now;requested=0;
    hideTip();drawBar();if(panel==CENTER||panel==RECORDING)drawPanel();
}
void requestStop(){
    if(!active||stopping()||test)return;
    if(!signal(true)){refresh();return;}
    requested=GetTickCount64();hideTip();drawBar();if(panel==CENTER||panel==RECORDING)drawPanel();
}
void indicator(Paint& p,int x,int y){
    auto color=stopping()?0xFFA778:0xFF465B;
    p.box(x-11,y-11,22,22,11,color,.19f);
    p.box(x-9,y-9,18,18,9,color,.95f,true);
    if(stopping()){
        for(int i=-1;i<=1;i++)p.box(x-1+i*4,y-1,2,2,1,color);
    }else p.box(x-4,y-4,8,8,1.5f,color);
}
constexpr char script[]=R"lua(-- Drift recording control. No network server or global hotkeys.
local obs = obslua
local ffi = require("ffi")
ffi.cdef[[
void* __stdcall CreateEventA(void*, int, int, const char*);
unsigned long __stdcall WaitForSingleObject(void*, unsigned long);
int __stdcall CloseHandle(void*);
]]
local win = ffi.load("kernel32")
local stop = nil

local function detach()
    if stop ~= nil then
        win.CloseHandle(stop)
        stop = nil
    end
end

local function update()
    if not obs.obs_frontend_recording_active() then
        detach()
    elseif stop == nil then
        stop = win.CreateEventA(nil, 0, 0, "Local\\Drift.OBS.StopRecording.v1")
    elseif win.WaitForSingleObject(stop, 0) == 0 then
        obs.obs_frontend_recording_stop()
    end
end

function script_description()
    return "Shows the active recording on Drift's desktop bar and handles Stop."
end

function script_load(settings)
    obs.timer_add(update, 200)
end

function script_unload()
    obs.timer_remove(update)
    detach()
end
)lua";
bool saveFile(const Str& path,const string& data,bool replace=false){
    auto temp=path+L".tmp-"+to_wstring(GetCurrentProcessId());
    HANDLE h=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    DWORD n=0;bool ok=WriteFile(h,data.data(),DWORD(data.size()),&n,nullptr)&&n==data.size();
    CloseHandle(h);
    if(ok&&MoveFileExW(temp.c_str(),path.c_str(),replace?MOVEFILE_REPLACE_EXISTING:0))return true;
    DeleteFileW(temp.c_str());return false;
}
bool attach(const JObject& cfg,Str path,bool& changed){
    using namespace winrt::Windows::Data::Json;
    if(!PathFileExistsW(path.c_str())&&!saveFile(path,script))return false;
    if(localBytes(path,65536)!=script)return false;
    replace(path.begin(),path.end(),L'\\',L'/');
    if(!cfg.HasKey(L"modules"))cfg.Insert(L"modules",JObject{});
    auto modules=cfg.GetNamedObject(L"modules");
    if(!modules.HasKey(L"scripts-tool"))modules.Insert(L"scripts-tool",JsonArray{});
    auto scripts=modules.GetNamedArray(L"scripts-tool");
    for(auto item:scripts){
        auto obj=item.GetObject();
        Str file=obj.GetNamedString(L"path",L"").c_str();
        replace(file.begin(),file.end(),L'\\',L'/');
        if(!_wcsicmp(file.c_str(),path.c_str()))return obj.GetNamedBoolean(L"enabled",true);
    }
    auto entry=JObject::Parse(LR"({"enabled":true,"settings":{}})");
    entry.SetNamedValue(L"path",Json::CreateStringValue(path));scripts.Append(entry);
    changed=true;return true;
}
bool prepare(int mask){
    try{
        auto dir=expandPath(L"%APPDATA%\\obs-studio\\basic\\scenes\\");
        Str file=dir+preset(mask)+L".json";
        auto read=[](Str path){return JObject::Parse(utf16(localBytes(path,4*1024*1024)));};
        if(test)return false;
        auto scriptFile=expandPath(L"%APPDATA%\\obs-studio\\drift-record-v1.lua");
        bool changed=false;
        if(PathFileExistsW(file.c_str())){
            auto cfg=read(file);
            if(!valid(cfg,mask)||!attach(cfg,scriptFile,changed))return false;
            return !changed||saveFile(file,winrt::to_string(cfg.Stringify()),true);
        }
        auto cfg=read(dir+L"Untitled.json");
        if(!onlyDisplay(cfg))return false;
        cfg.SetNamedValue(L"name",Json::CreateStringValue(preset(mask)));
        for(auto key:{L"modules",L"saved_projectors",L"virtual-camera"})if(cfg.HasKey(key))cfg.Remove(key);
        for(int i=0;i<2;i++){
            auto key=i?L"AuxAudioDevice1":L"DesktopAudioDevice1";
            if(!(mask&(1<<i))){if(cfg.HasKey(key))cfg.Remove(key);}
            else cfg.GetNamedObject(key).SetNamedValue(L"muted",Json::CreateBooleanValue(false));
        }
        if(!valid(cfg,mask)||!attach(cfg,scriptFile,changed))return false;
        return saveFile(file,winrt::to_string(cfg.Stringify()))&&valid(read(file),mask);
    }catch(...){return false;}
}
void start(){
    if(test)return;
    auto exe=executable();int mask=(desktop?1:0)+(mic?2:0);
    if(exe.empty())message=L"OBS Studio was not found.";
    else if(running())message=L"Close OBS before starting a Drift recording.";
    else if(!prepare(mask))message=L"Check the OBS display and audio setup.";
    else{
        auto args=L"--collection \""+preset(mask)+L"\" --startrecording";
        auto dir=exe.substr(0,exe.find_last_of(L'\\'));
        hidePanel();
        if((INT_PTR)ShellExecuteW(nullptr,L"open",exe.c_str(),args.c_str(),dir.c_str(),SW_SHOWNORMAL)<=32)
            MessageBoxW(bar,L"Could not start OBS.",L"Drift",MB_OK);
        return;
    }
    drawPanel();
}
void paint(Paint& p){
    p.glyph(0xE72B,28,27,15,dim);p.text(L"Record desktop",52,6,233,42,18,white,false,true);
    p.glyph(0xE711,315,27,13,dim);
    if(active){
        indicator(p,172,96);
        p.text(L"Recording in OBS",16,117,312,34,16,white,true,true);
        p.box(15,202,314,44,12,0xB62D41);
        p.text(stopping()?L"Stopping…":L"Stop recording",15,202,314,44,14,white,true,true);
        return;
    }
    for(int i=0;i<2;i++){
        int y=56+53*i;bool on=i?mic:desktop;
        p.box(15,y,314,46,11,white,.085f);
        p.glyph(i?0xE720:0xE767,39,y+23,17);
        p.text(i?L"Microphone":L"Desktop audio",62,y,185,46,14,white,false,true);
        p.box(267,y+12,45,22,11,on?white:0x565658);
        p.box(motion::toggles[80+i].display(on?293:270),y+15,16,16,8,on?night:white);
    }
    p.text(message.empty()?L"Stop from the desktop bar or OBS.":message,10,163,324,32,12,message.empty()?dim:0xFFBC98,true);
    p.box(15,202,314,44,12,white,.94f);
    p.box(86,218,12,12,6,0xDB3446);p.text(L"Start recording",109,202,180,44,14,night,false,true);
}
void click(int x,int y){
    if(y<49){if(x<62)navigatePanel(CENTER);else if(x>=289)hidePanel();return;}
    if(x<15||x>=329)return;
    if(active){if(y>=202&&y<246)requestStop();return;}
    if(y>=202&&y<246){start();return;}
    if(y>=56&&y<102)desktop=!desktop;
    if(y>=109&&y<155)mic=!mic;
    message.clear();drawPanel();
}
}
