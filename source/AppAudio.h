#pragma once
int choose(const vector<Str>&,Str);
namespace appaudio {
// Windows 11 internal policy ABI. Only use the known IID and render roles.
// See EarTrumpet's IAudioPolicyConfigFactoryVariantFor21H2.
struct Policy:IInspectable{
    virtual HRESULT STDMETHODCALLTYPE reserved0()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved1()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved2()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved3()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved4()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved5()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved6()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved7()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved8()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved9()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved10()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved11()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved12()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved13()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved14()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved15()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved16()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved17()=0;
    virtual HRESULT STDMETHODCALLTYPE reserved18()=0;
    virtual HRESULT STDMETHODCALLTYPE set(UINT32,EDataFlow,ERole,HSTRING)=0;
    virtual HRESULT STDMETHODCALLTYPE get(UINT32,EDataFlow,ERole,HSTRING*)=0;
};
Ptr<Policy> factory(){
    constexpr GUID iid{0xab3d4648,0xe242,0x459f,{0xb0,0x2f,0x54,0x1c,0x70,0x30,0x63,0x24}};
    winrt::hstring cls(L"Windows.Media.Internal.AudioPolicyConfig");
    Ptr<Policy> policy;
    RoGetActivationFactory((HSTRING)winrt::get_abi(cls),iid,(void**)policy.GetAddressOf());
    return policy;
}
Str packed(Str id){
    return id.empty()?Str{}:LR"(\\?\SWD#MMDEVAPI#)"+id+L"#{e6327cad-dcec-4949-ae8a-991e976a79d2}";
}
HRESULT read(Policy* p,DWORD pid,ERole role,Str& value){
    HSTRING h=nullptr;
    auto hr=p->get(pid,eRender,role,&h);
    value=h?Str(winrt::hstring(h,winrt::take_ownership_from_abi).c_str()):Str{};
    return hr==HRESULT_FROM_WIN32(ERROR_NOT_FOUND)?S_OK:hr;
}
bool set(Policy* p,DWORD pid,Str id){
    Str old,other;
    if(FAILED(read(p,pid,eMultimedia,old))||FAILED(read(p,pid,eConsole,other)))return false;
    auto send=[&](ERole role,Str value){
        winrt::hstring h(value);
        return SUCCEEDED(p->set(pid,eRender,role,value.empty()?nullptr:(HSTRING)winrt::get_abi(h)));
    };
    if(!send(eMultimedia,packed(id)))return false;
    if(send(eConsole,packed(id)))return true;
    send(eMultimedia,old);return false;
}
void pick(DWORD pid,Str exe){
    auto policy=factory();Str current;
    if(!policy||FAILED(read(policy.Get(),pid,eMultimedia,current))){
        ShellExecuteW(nullptr,L"open",L"ms-settings:apps-volume",nullptr,nullptr,SW_SHOW);return;
    }
    enumeratePorts();
    vector<Str> labels{L"System default"},ids{L""};
    Str selected=current.empty()?labels.front():L"";
    for(auto& d:ports[0]){
        Str name=d.name;
        if(count_if(ports[0].begin(),ports[0].end(),[&](auto& v){return v.name==name;})>1)
            name+=L" ("+to_wstring(ids.size())+L")";
        if(_wcsicmp(current.c_str(),packed(d.id).c_str())==0)selected=name;
        labels.push_back(name);ids.push_back(d.id);
    }
    int n=choose(labels,selected);
    if(n<0)return;
    if(exe.empty()||processPath(pid)!=exe){deviceMessage=L"App closed. Select an active session.";return;}
    deviceMessage=set(policy.Get(),pid,ids[n])?L"Output saved · Restart app if needed":L"Windows could not route this app";
}
}
