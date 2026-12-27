// Core Audio endpoint enumeration. Only a direct selection writes a Windows default.
struct AudioPeak : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetPeakValue(float*)=0;
    virtual HRESULT STDMETHODCALLTYPE GetMeteringChannelCount(UINT*)=0;
    virtual HRESULT STDMETHODCALLTYPE GetChannelsPeakValues(UINT,float*)=0;
    virtual HRESULT STDMETHODCALLTYPE QueryHardwareSupport(DWORD*)=0;
};
constexpr GUID peakId={0xc02216f6,0x8c67,0x4b5b,{0x9d,0x00,0xd0,0x08,0xe7,0x3e,0x00,0x64}};
// IPolicyConfig is a Windows desktop COM interface without a public SDK contract.
// Leave the communications role untouched. Never call unrelated policy operations.
struct AudioPolicy : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetMixFormat(PCWSTR,WAVEFORMATEX**)=0;
    virtual HRESULT STDMETHODCALLTYPE GetDeviceFormat(PCWSTR,int,WAVEFORMATEX**)=0;
    virtual HRESULT STDMETHODCALLTYPE ResetDeviceFormat(PCWSTR)=0;
    virtual HRESULT STDMETHODCALLTYPE SetDeviceFormat(PCWSTR,WAVEFORMATEX*,WAVEFORMATEX*)=0;
    virtual HRESULT STDMETHODCALLTYPE GetProcessingPeriod(PCWSTR,int,INT64*,INT64*)=0;
    virtual HRESULT STDMETHODCALLTYPE SetProcessingPeriod(PCWSTR,INT64*)=0;
    virtual HRESULT STDMETHODCALLTYPE GetShareMode(PCWSTR,void*)=0;
    virtual HRESULT STDMETHODCALLTYPE SetShareMode(PCWSTR,void*)=0;
    virtual HRESULT STDMETHODCALLTYPE GetPropertyValue(PCWSTR,const PROPERTYKEY&,PROPVARIANT*)=0;
    virtual HRESULT STDMETHODCALLTYPE SetPropertyValue(PCWSTR,const PROPERTYKEY&,const PROPVARIANT*)=0;
    virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(PCWSTR,ERole)=0;
};
constexpr GUID policyClass={0x870af99c,0x171d,0x4f9e,{0xaf,0x0d,0xe6,0x3d,0xf4,0x0c,0x2b,0xc9}};
constexpr GUID policyId={0xf8679f50,0x850a,0x41cf,{0x9c,0x72,0x43,0x0f,0x29,0x02,0x90,0xc8}};
constexpr PROPERTYKEY friendlyKey={{0xa45c254e,0xdf1c,0x4efd,{0x80,0x20,0x67,0xd1,0x46,0xa8,0x50,0xe0}},14};
struct AudioPort{Str name,id;};
vector<AudioPort> ports[2];
Str defaults[2],deviceMessage;
int expanded=-1,deviceScroll=0;
Str deviceId(IMMDevice* d){
    LPWSTR id=nullptr;
    if(!d||FAILED(d->GetId(&id)))return {};
    Str value=id;CoTaskMemFree(id);return value;
}
Str defaultId(int flow,ERole role=eMultimedia){
    Ptr<IMMDevice> d;
    if(devices)devices->GetDefaultAudioEndpoint(flow?eCapture:eRender,role,&d);
    return deviceId(d.Get());
}
void enumeratePorts(){
    for(int flow=0;flow<2;flow++){
        ports[flow].clear();defaults[flow]=defaultId(flow);
        Ptr<IMMDeviceCollection> all;
        if(!devices||FAILED(devices->EnumAudioEndpoints(flow?eCapture:eRender,DEVICE_STATE_ACTIVE,&all)))continue;
        UINT count=0;all->GetCount(&count);
        for(UINT i=0;i<count;i++){
            Ptr<IMMDevice> d;Ptr<IPropertyStore> props;
            if(FAILED(all->Item(i,&d)))continue;
            auto id=deviceId(d.Get());if(id.empty())continue;
            Str name;PROPVARIANT val{};
            if(SUCCEEDED(d->OpenPropertyStore(STGM_READ,&props))&&SUCCEEDED(props->GetValue(friendlyKey,&val))&&val.vt==VT_LPWSTR&&val.pwszVal)name=val.pwszVal;
            PropVariantClear(&val);
            if(name.empty())name=Str(flow?L"Input ":L"Output ")+to_wstring(i+1);
            ports[flow].push_back({name,id});
        }
    }
}
Str portName(int flow){
    for(auto& d:ports[flow])if(d.id==defaults[flow])return d.name;
    return ports[flow].empty()?L"No device available":L"Select a device";
}
bool setDefaultPort(int flow,Str id){
    if(test||!devices||flow<0||flow>1||id.empty())return false;
    Ptr<IMMDevice> d;Ptr<IMMEndpoint> endpoint;DWORD state=0;EDataFlow actual=eAll;
    if(FAILED(devices->GetDevice(id.c_str(),&d))||FAILED(d->GetState(&state))||state!=DEVICE_STATE_ACTIVE||
       FAILED(d.As(&endpoint))||FAILED(endpoint->GetDataFlow(&actual))||actual!=(flow?eCapture:eRender))return false;
    Ptr<AudioPolicy> policy;
    if(FAILED(CoCreateInstance(policyClass,nullptr,CLSCTX_INPROC_SERVER,policyId,(void**)policy.GetAddressOf())))return false;
    Str old=defaultId(flow,eConsole);
    if(FAILED(policy->SetDefaultEndpoint(id.c_str(),eConsole)))return false;
    if(FAILED(policy->SetDefaultEndpoint(id.c_str(),eMultimedia))){
        if(!old.empty())policy->SetDefaultEndpoint(old.c_str(),eConsole);
        return false;
    }
    return true;
}
int listCount(){return expanded<0?0:(int)ports[expanded].size();}
int visiblePorts(){return min(listCount(),clamp((int)((bottom-top)/dpi-303)/35,1,6));}
int deviceHeight(){return expanded<0?0:max(1,visiblePorts())*35+8;}
int selectorY(int flow){return 48+44*flow+(flow==1&&expanded==0?deviceHeight():0);}
int deviceY(){return selectorY(expanded)+42;}
Str audioLabel(Str name,int maxChars){
    if((int)name.size()>maxChars)name=name.substr(0,maxChars-1)+L"\u2026";return name;
}
void deviceUI(Paint& p){
    float height=motion::dropHeight.display(deviceHeight());
    for(int k=0;k<2;k++){
        float y=selectorY(k)-(k==1&&expanded==0?deviceHeight()-height:0);
        p.box(13,y,318,40,9,white,(expanded==k?.14f:.073f)+.055f*motion::hover(k,13,y,318,40));
        p.glyph(k?0xE720:0xE767,34,y+20,15);
        p.text(k?L"Input":L"Output",53,y,55,40,12,dim);
        p.text(audioLabel(portName(k),26),108,y,185,40,13,white,false,true);
        p.glyph(expanded==k?0xE70E:0xE70D,311,y+20,12,dim);
    }
    if(expanded<0)return;
    int topY=deviceY();
    deviceScroll=clamp(deviceScroll,0,listCount()-visiblePorts());
    if(height<=2)return;
    p.dc->PushAxisAlignedClip(D2D1::RectF(12,topY,332,topY+height),D2D1_ANTIALIAS_MODE_ALIASED);
    p.box(13,topY,318,deviceHeight()-2,9,0x111112,.82f);
    if(!listCount())p.text(L"No active devices",25,topY,290,40,13,dim);
    for(int r=0;r<visiblePorts();r++){
        auto& d=ports[expanded][deviceScroll+r];int y=topY+3+35*r;
        bool on=d.id==defaults[expanded];
        if(on){p.box(17,y,308,33,7,white,.1f);p.glyph(0xE73E,33,y+16,13);}
        p.text(audioLabel(d.name,39),49,y,264,33,13,white,false,on);
    }
    p.dc->PopAxisAlignedClip();
    if(height>=deviceHeight()-1&&listCount()>visiblePorts()){
        float unit=(deviceHeight()-10.f)/listCount();
        p.box(324,topY+4+unit*deviceScroll,2,visiblePorts()*unit,1,dim);
    }
}
