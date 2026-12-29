#pragma once
// Read on demand, off the launcher thread. Never query a public IP service.
namespace machine {
using Facts=vector<pair<Str,Str>>;
Str capacity(ULONGLONG bytes){
    auto tenths=(bytes*10+(1ull<<29))>>30;
    return to_wstring(tenths/10)+L"."+to_wstring(tenths%10)+L" GiB";
}
Str registryText(const wchar_t* key,const wchar_t* name){
    wchar_t text[512]{};DWORD bytes=sizeof(text);
    return RegGetValueW(HKEY_LOCAL_MACHINE,key,name,RRF_RT_REG_SZ,nullptr,text,&bytes)==ERROR_SUCCESS?Str(text):Str{};
}
Facts addresses(const Str& cmd){
    Facts out;
    ULONG bytes=16384;
    vector<BYTE> buf;
    for(int attempt=0;attempt<3;attempt++){
        buf.resize(bytes);
        auto head=reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buf.data());
        auto status=GetAdaptersAddresses(AF_UNSPEC,GAA_FLAG_INCLUDE_GATEWAYS|GAA_FLAG_SKIP_ANYCAST|
            GAA_FLAG_SKIP_MULTICAST,nullptr,head,&bytes);
        if(status==ERROR_BUFFER_OVERFLOW)continue;
        if(status!=NO_ERROR)break;
        for(int family:{AF_INET,AF_INET6})for(auto a=head;a;a=a->Next){
            if(a->OperStatus!=IfOperStatusUp||a->IfType==IF_TYPE_SOFTWARE_LOOPBACK)continue;
            auto append=[&](SOCKET_ADDRESS addr){
                if(!addr.lpSockaddr||addr.lpSockaddr->sa_family!=family)return;
                wchar_t text[64]{};
                auto raw=family==AF_INET?(void*)&reinterpret_cast<sockaddr_in*>(addr.lpSockaddr)->sin_addr:
                    (void*)&reinterpret_cast<sockaddr_in6*>(addr.lpSockaddr)->sin6_addr;
                if(InetNtopW(family,raw,text,64))
                    out.emplace_back(text,Str(a->FriendlyName?a->FriendlyName:L"Network")+
                        (family==AF_INET?L" · IPv4":L" · IPv6")+
                        (cmd==L"ip"?L" · Local":cmd==L"dns"?L" · DNS":L" · Gateway"));
            };
            if(cmd==L"dns"){for(auto p=a->FirstDnsServerAddress;p;p=p->Next)append(p->Address);}
            else if(cmd==L"gateway"){for(auto p=a->FirstGatewayAddress;p;p=p->Next)append(p->Address);}
            else for(auto p=a->FirstUnicastAddress;p;p=p->Next)append(p->Address);
        }
        break;
    }
    return out;
}
Facts read(const Str& cmd){
    if(cmd==L"ip"||cmd==L"dns"||cmd==L"gateway")return addresses(cmd);
    Facts out;
    if(cmd==L"drives"){
        DWORD mask=GetLogicalDrives();
        for(int i=0;i<26;i++)if(mask&(1u<<i)){
            wchar_t root[]={wchar_t(L'A'+i),L':',L'\\',0};
            ULARGE_INTEGER avail{},total{};
            if(GetDriveTypeW(root)==DRIVE_FIXED&&GetDiskFreeSpaceExW(root,&avail,&total,nullptr))
                out.emplace_back(Str(root)+L"   "+capacity(avail.QuadPart)+L" free",capacity(total.QuadPart)+L" total");
        }
    }else if(cmd==L"monitors"){
        DISPLAY_DEVICEW d{sizeof(d)};
        for(DWORD i=0;EnumDisplayDevicesW(nullptr,i,&d,0);++i){
            if(!(d.StateFlags&DISPLAY_DEVICE_ATTACHED_TO_DESKTOP))continue;
            DEVMODEW mode{};mode.dmSize=sizeof(mode);
            if(!EnumDisplaySettingsW(d.DeviceName,ENUM_CURRENT_SETTINGS,&mode))continue;
            Str title=to_wstring(mode.dmPelsWidth)+L" × "+to_wstring(mode.dmPelsHeight);
            if(mode.dmDisplayFrequency>1)title+=L" · "+to_wstring(mode.dmDisplayFrequency)+L" Hz";
            out.emplace_back(title,Str(d.DeviceName)+(d.StateFlags&DISPLAY_DEVICE_PRIMARY_DEVICE?L" · Primary":L""));
        }
    }else{
        if(cmd==L"specs"){
            auto model=registryText(L"HARDWARE\\DESCRIPTION\\System\\BIOS",L"SystemProductName");
            if(!model.empty())out.emplace_back(model,L"Computer model");
            auto cpu=registryText(L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",L"ProcessorNameString");
            if(!cpu.empty())out.emplace_back(cpu,L"CPU · "+to_wstring(GetActiveProcessorCount(ALL_PROCESSOR_GROUPS))+L" logical processors");
            Ptr<IDXGIFactory1> factory;
            if(SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))){
                for(UINT i=0;;i++){
                    Ptr<IDXGIAdapter1> adapter;DXGI_ADAPTER_DESC1 desc{};
                    if(FAILED(factory->EnumAdapters1(i,&adapter)))break;
                    if(SUCCEEDED(adapter->GetDesc1(&desc))&&!(desc.Flags&DXGI_ADAPTER_FLAG_SOFTWARE))
                        out.emplace_back(desc.Description,L"GPU · "+capacity(desc.DedicatedVideoMemory)+L" dedicated");
                }
            }
        }
        if(cmd==L"specs"||cmd==L"ram"){
            MEMORYSTATUSEX m{sizeof(m)};
            if(GlobalMemoryStatusEx(&m)){
                out.emplace_back(capacity(m.ullTotalPhys),L"Usable RAM · "+to_wstring(m.dwMemoryLoad)+L"% in use");
                out.emplace_back(capacity(m.ullAvailPhys),L"Available RAM");
                if(cmd==L"ram")out.emplace_back(capacity(m.ullTotalPhys-m.ullAvailPhys),L"RAM in use");
            }
        }
        if(cmd==L"specs"||cmd==L"winver"){
            auto key=L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";
            auto build=registryText(key,L"CurrentBuildNumber");
            if(!build.empty())out.emplace_back(registryText(key,L"EditionID")+L" · "+registryText(key,L"DisplayVersion")+L" · Build "+build,L"Windows");
        }
    }
    return out;
}
void show(Str cmd){
    add(L"Checking this PC…",L"Windows");
    if(test)return;
    background([cmd,id=revision.load(),to=bar]{
        auto facts=read(cmd);
        post(to,[cmd,id,facts=std::move(facts)]{
            if(!active||id!=revision.load())return;
            rows.clear();selected=scroll=0;over=-1;
            for(auto& [value,label]:facts)
                add(value,label+L" · Enter to copy",[text=value]{if(picker::copy(text))hidePanel();});
            if(facts.empty())add(L"No information available",L"Enter to retry",[cmd]{set(L">"+cmd);});
            if(cmd==L"specs")add(L"Open System Information",L"Full hardware and software details",[]{hidePanel();run(sysFile(L"msinfo32.exe"));});
            drawPanel();
        });
    });
}
}
