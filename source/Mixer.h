// Master notifications wake the top bar. Session reads occur only while the mixer is open.
struct VolumeEvents final: IAudioEndpointVolumeCallback,IMMNotificationClient{
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** p) override{
        if(!p)return E_POINTER; *p=nullptr;
        if(id==IID_IUnknown||id==__uuidof(IAudioEndpointVolumeCallback))*p=static_cast<IAudioEndpointVolumeCallback*>(this);
        if(id==__uuidof(IMMNotificationClient))*p=static_cast<IMMNotificationClient*>(this);
        if(!*p)return E_NOINTERFACE;AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override{return 2;}
    ULONG STDMETHODCALLTYPE Release() override{return 1;}
    HRESULT STDMETHODCALLTYPE OnNotify(PAUDIO_VOLUME_NOTIFICATION_DATA) override{PostMessage(bar,AUDIO,0,0);return S_OK;}
    HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow flow,ERole role,LPCWSTR) override{
        if(role==eMultimedia)PostMessage(bar,AUDIO,flow==eRender?1:2,0);return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR,DWORD) override{PostMessage(bar,AUDIO,2,0);return S_OK;}
    HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR) override{return S_OK;}
    HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR) override{return S_OK;}
    HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR,const PROPERTYKEY) override{return S_OK;}
} volumeEvents;
Ptr<IMMDeviceEnumerator> devices;
Ptr<IMMDevice> output;
Ptr<IAudioEndpointVolume> master;
#include "Devices.h"
#include "AppAudio.h"
namespace packs {Art lookup(const Str&,const Str&,const Art&);}
struct Channel{
    Str name;
    Ptr<ISimpleAudioVolume> ctl;
    float volume=0;
    BOOL muted=FALSE;
    DWORD pid=0;
    Ptr<AudioPeak> meter;
    float levelNow=0;
    Art art;
    Str key,appId;bool live=false;
    Str endpoint,exe;
    void read(){
        if(ctl){ctl->GetMasterVolume(&volume);ctl->GetMute(&muted);}
        else if(master){master->GetMasterVolumeLevelScalar(&volume);master->GetMute(&muted);}
    }
    void level(float v){
        volume=clamp(v,0.f,1.f);
        if(ctl)ctl->SetMasterVolume(volume,nullptr);
        else if(master)master->SetMasterVolumeLevelScalar(volume,nullptr);
    }
    void toggle(){
        muted=!muted;
        if(ctl)ctl->SetMute(muted,nullptr);
        else if(master)master->SetMute(muted,nullptr);
    }
};
vector<Channel> audio;
HRESULT sessionResult=S_OK;
int audioStart=0,drag=-1;
void bindOutput(bool quit=false){
    audio.clear();drag=-1;audioStart=0;
    if(master)master->UnregisterControlChangeNotify(&volumeEvents);
    master.Reset();output.Reset();
    if(quit){if(devices)devices->UnregisterEndpointNotificationCallback(&volumeEvents);devices.Reset();return;}
    if(!devices){
        if(FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&devices))))return;
        devices->RegisterEndpointNotificationCallback(&volumeEvents);
    }
    if(FAILED(devices->GetDefaultAudioEndpoint(eRender,eMultimedia,&output)))return;
    if(SUCCEEDED(output->Activate(__uuidof(IAudioEndpointVolume),CLSCTX_ALL,nullptr,(void**)master.GetAddressOf())))
        master->RegisterControlChangeNotify(&volumeEvents);
}
void scanAudio(vector<Channel>& audio=::audio,bool meterOnly=false){
    vector<Channel> old=std::move(audio);audio.clear();sessionResult=S_OK;
    if(!master)return;
    audio.push_back({L"Master volume"});audio.back().read();
    output->Activate(peakId,CLSCTX_ALL,nullptr,(void**)audio.back().meter.GetAddressOf());
    if(!old.empty())audio[0].levelNow=old[0].levelNow;
    auto collect=[&](IMMDevice* endpoint,bool primary){
    auto id=deviceId(endpoint);
    Ptr<IAudioSessionManager2> mgr;Ptr<IAudioSessionEnumerator> list;
    auto hr=endpoint->Activate(__uuidof(IAudioSessionManager2),CLSCTX_ALL,nullptr,(void**)mgr.GetAddressOf());
    if(SUCCEEDED(hr))hr=mgr->GetSessionEnumerator(&list);
    if(primary)sessionResult=hr;
    if(FAILED(hr))return;
    int n=0;hr=list->GetCount(&n);if(primary)sessionResult=hr;
    for(int i=0;i<n;++i){
        Ptr<IAudioSessionControl> session;Ptr<IAudioSessionControl2> info;AudioSessionState state;
        Channel row;
        if(FAILED(list->GetSession(i,&session))||FAILED(session.As(&info))||FAILED(session.As(&row.ctl))||
           FAILED(session->GetState(&state))||state==AudioSessionStateExpired)continue;
        DWORD pid=0;info->GetProcessId(&pid);
        if(info->IsSystemSoundsSession()==S_OK)pid=0;
        if(!pid&&!primary)continue;
        row.endpoint=id;row.exe=processPath(pid);
        row.name=pid?label(row.exe):L"System sounds";
        if(row.name.empty())row.name=L"Audio session "+to_wstring(pid);
        row.pid=pid;row.live=state==AudioSessionStateActive;row.read();
        if(pid){
            HANDLE proc=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
            if(proc){
                wchar_t id[512]{};UINT32 len=512;
                using ReadAppId=LONG(WINAPI*)(HANDLE,UINT32*,PWSTR);
                static auto readId=(ReadAppId)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"GetApplicationUserModelId");
                if(readId&&readId(proc,&len,id)==ERROR_SUCCESS){
                    row.appId=id;for(auto& ch:row.appId)ch=towlower(ch);
                }
                CloseHandle(proc);
            }
        }
        session->QueryInterface(peakId,(void**)row.meter.GetAddressOf());
        LPWSTR uid=nullptr;
        if(SUCCEEDED(info->GetSessionInstanceIdentifier(&uid))&&uid){row.key=uid;CoTaskMemFree(uid);}
        auto prior=find_if(old.begin(),old.end(),[&](auto& c){return c.ctl&&c.pid==row.pid&&c.key==row.key;});
        if(prior!=old.end()){row.levelNow=prior->levelNow;row.art=prior->art;}
        else if(pid&&!meterOnly)row.art=fileArt(processPath(pid));
        audio.push_back(std::move(row));
    }
    };
    collect(output.Get(),true);
    Ptr<IMMDeviceCollection> endpoints;UINT total=0;
    if(devices&&SUCCEEDED(devices->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,&endpoints))){
        endpoints->GetCount(&total);auto mainId=deviceId(output.Get());
        for(UINT i=0;i<total;i++){
            Ptr<IMMDevice> d;
            if(SUCCEEDED(endpoints->Item(i,&d))&&deviceId(d.Get())!=mainId)collect(d.Get(),false);
        }
    }
    vector<DWORD> playing;
    for(auto& a:audio)if(a.live&&a.pid)playing.push_back(a.pid);
    erase_if(audio,[&](auto& a){return !a.live&&find(playing.begin(),playing.end(),a.pid)!=playing.end();});
    stable_sort(audio.begin()+1,audio.end(),[](const auto& a,const auto& b){return a.name<b.name;});
}

int mixerTop(){return 145+deviceHeight();}
int visibleRows(){return clamp((int)((bottom-top)/dpi-mixerTop()-105)/54,1,8);}
int rowCount(){return min(visibleRows(),(int)audio.size());}
int rowIndex(int row){return row==0?0:row+clamp(audioStart,0,(int)audio.size()-rowCount());}
int mixerH(){return mixerTop()+43+max(1,rowCount())*54;}
bool samplePeaks(){
    bool changed=false;
    for(int i=0;i<rowCount();i++){
        auto& a=audio[rowIndex(i)];
        float raw=0;
        if(a.meter&&!a.muted&&FAILED(a.meter->GetPeakValue(&raw)))raw=0;
        // A short decay keeps short transients visible between UI frames.
        float next=max(sqrtf(clamp(raw,0.f,1.f)),a.levelNow*.78f);
        if(next<.012f)next=0;
        if(abs(next-a.levelNow)>.004f||(!next&&a.levelNow)){changed=true;a.levelNow=next;}
    }
    return changed;
}
void mixer(Paint& p){
    p.text(L"Volume mixer",19,5,220,39,18,white,false,true);
    p.glyph(0xE711,313,25,13,dim);
    deviceUI(p);
    if(audio.empty())p.text(L"No playback device available",20,mixerTop(),305,34,14,dim);
    for(int i=0;i<rowCount();i++){
        auto& a=audio[rowIndex(i)];float y=mixerTop()+i*54+motion::dropHeight.display(deviceHeight())-deviceHeight();
        auto& knob=motion::volumes[a.key.empty()?a.name:a.key];
        float v=knob.display(a.volume,false,drag==rowIndex(i)?50:140);
        if(!i)p.box(12,y,320,51,10,white,.07f);
        if(a.muted||!i||!paintLogo(p,packs::lookup(a.exe.empty()?a.appId:a.exe,a.name,a.art),21,y+13,24))
            p.glyph(a.muted?0xE74F:i?0xE8D6:0xE767,33,y+25,17,a.muted?dim:white);
        bool route=a.pid&&!a.exe.empty();
        p.text(audioLabel(a.name,route?13:29),56,y+1,route?94:202,24,13,white,false,true);
        if(route){
            Str device=L"Output";
            for(auto& d:ports[0])if(d.id==a.endpoint)device=d.name;
            p.box(151,y+2,104,22,10,white,.09f);
            p.text(audioLabel(device,13),159,y+1,77,24,11,white);
            p.glyph(0xE70D,244,y+13,9,dim);
        }
        p.text(to_wstring(lround(a.volume*100)),281,y+1,39,24,12,dim,true);
        p.box(57,y+30,252,8,4,0x555557,.9f);
        if(v>0)p.box(57,y+30,252*v,8,4,white,a.muted?.14f:.42f);
        float peak=a.muted?0:min(v,a.levelNow);
        if(peak>0){
            p.box(57,y+30,252*peak,8,4,white);
            for(int j=0;j<4;j++){float h=3+11*min(1.f,a.levelNow*(j==1?1.6f:j==2?1.1f:.7f));p.box(261+4*j,y+14-h/2,2,h,1,white);}
        }
        p.box(51+252*v,y+27,12,14,6,a.muted?dim:white);
    }
    Str msg=deviceMessage.empty()?(FAILED(sessionResult)?L"Windows blocked app audio sessions":expanded>=0?L"Choose a Windows default device":L"Icon to mute · Device to route app audio"):deviceMessage;
    p.text(msg,10,mixerH()-38,324,28,12,dim,true);
}
void mixerScroll(int step){
    if(expanded>=0)deviceScroll=clamp(deviceScroll-step,0,listCount()-visiblePorts());
    else audioStart=clamp(audioStart-step,0,(int)audio.size()-rowCount());
}
void mixerClick(int x,int y){
    for(int i=0;i<2;i++){
        if(y>=selectorY(i)&&y<selectorY(i)+40){
            expanded=expanded==i?-1:i;deviceScroll=0;deviceMessage.clear();
            audioStart=0;return;
        }
    }
    if(expanded>=0&&y>=deviceY()+3&&y<deviceY()+3+visiblePorts()*35){
        int index=(y-deviceY()-3)/35+deviceScroll;
        auto id=ports[expanded][index].id;int flow=expanded;
        expanded=-1;deviceScroll=0;
        if(id!=defaults[flow]){
            if(setDefaultPort(flow,id)){
                deviceMessage=flow?L"Default input updated":L"Default output updated";
                if(!flow){bindOutput();scanAudio();}
            }else deviceMessage=L"Windows could not switch this device";
            enumeratePorts();
        }
        return;
    }
    if(y<mixerTop())return;
    int row=(y-mixerTop())/54;
    if(row>=rowCount())return;
    int i=rowIndex(row);
    if(x>=149&&x<=256&&(y-mixerTop())%54<26&&audio[i].pid&&!audio[i].exe.empty())
        appaudio::pick(audio[i].pid,audio[i].exe);
    else if(x<53)audio[i].toggle();
    else if((y-mixerTop())%54>18){drag=i;SetCapture(pop);audio[i].level((x-57)/252.f);}
}
