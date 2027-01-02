#include "Data.h"
#include "RuntimePolicy.h"
struct Stats{
    int cpu=-1,ram=-1,gpuLoad=-1,storage=-1;
    int networkLoad=-1;
    Str network=L"Measuring",memory=L"—",speed=L"—";
    bool mic=false,camera=false;
} stats;
bool capabilityActive(const Str& kind){
    Str path=L"Software\\Microsoft\\Windows\\CurrentVersion\\CapabilityAccessManager\\ConsentStore\\"+kind;
    for(auto suffix:{L"",L"\\NonPackaged"}){
        HKEY root=nullptr;if(RegOpenKeyExW(HKEY_CURRENT_USER,(path+suffix).c_str(),0,KEY_READ,&root))continue;
        for(DWORD i=0;i<1024;i++){
            wchar_t key[1024]{};DWORD n=1024;
            if(RegEnumKeyExW(root,i,key,&n,nullptr,nullptr,nullptr,nullptr)!=ERROR_SUCCESS)break;
            uint64_t start=0,end=0;DWORD bytes=8;
            if(!RegGetValueW(root,key,L"LastUsedTimeStart",RRF_RT_REG_QWORD,nullptr,&start,&bytes)&&start&&
               !RegGetValueW(root,key,L"LastUsedTimeStop",RRF_RT_REG_QWORD,nullptr,&end,&bytes)&&!end){
                RegCloseKey(root);return true;
            }
        }
        RegCloseKey(root);
    }
    return false;
}
Str percentText(int p){return p<0?L"—":to_wstring(p)+L"%";}
struct Counters {
    PDH_HQUERY query=nullptr;PDH_HCOUNTER gpuCounter=nullptr;
    double peakKB=128;
    uint64_t idle=0,total=0,rx=0,tx=0,tick=0;
    void releaseGpu(){
        if(query)PdhCloseQuery(query);
        query=nullptr;gpuCounter=nullptr;
    }
    ~Counters(){releaseGpu();}
    void read(Stats& s,runtimePolicy::Demand need){
        FILETIME a{},b{},c{};
        auto wide=[](FILETIME f){return ((uint64_t)f.dwHighDateTime<<32)|f.dwLowDateTime;};
        if(need.cpu&&GetSystemTimes(&a,&b,&c)){
            auto sum=wide(b)+wide(c);
            if(sum>total&&total)s.cpu=clamp(100-int(100*(wide(a)-idle)/(sum-total)),0,100);
            idle=wide(a);total=sum;
        }
        MEMORYSTATUSEX mem{sizeof(mem)};
        if(need.ram&&GlobalMemoryStatusEx(&mem)){
            s.ram=mem.dwMemoryLoad;
            wchar_t usage[40];swprintf_s(usage,L"%.1f GB",double(mem.ullTotalPhys-mem.ullAvailPhys)/1073741824.);
            s.memory=usage;
        }
        ULARGE_INTEGER free{},size{};
        if(need.disk&&GetDiskFreeSpaceExW(sysFile(L"").c_str(),nullptr,&size,&free)&&size.QuadPart)
            s.storage=100-(int)(100*free.QuadPart/size.QuadPart);
        MIB_IF_TABLE2* table=nullptr;
        if(!need.network){tick=0;peakKB=128;}
        if(need.network&&GetIfTable2(&table)==NO_ERROR&&table){
            uint64_t down=0,up=0,now=GetTickCount64();
            for(ULONG i=0;i<table->NumEntries;i++){
                auto& row=table->Table[i];
                if(row.OperStatus!=IfOperStatusUp||row.Type==IF_TYPE_SOFTWARE_LOOPBACK||!row.InterfaceAndOperStatusFlags.HardwareInterface)continue;
                down+=row.InOctets;up+=row.OutOctets;
            }
            FreeMibTable(table);
            if(tick&&now>tick&&down>=rx&&up>=tx){
                auto rate=[&](uint64_t bytes){
                    double kb=double(bytes)*1000/(now-tick)/1024;
                    wchar_t buf[32]{};
                    if(kb>=1024)swprintf_s(buf,kb>=10240?L"%.0fM":L"%.1fM",kb/1024.);
                    else swprintf_s(buf,L"%.0fK",kb);
                    return Str(buf);
                };
                double speed=double(down-rx+up-tx)*1000/(now-tick)/1024;
                peakKB=max({128.,peakKB*.96,speed});
                s.networkLoad=clamp(int(round(100*speed/peakKB)),0,100);
                s.speed=L"↓"+rate(down-rx)+L" ↑"+rate(up-tx);
                s.network=s.speed+L" B/s";
            }
            rx=down;tx=up;tick=now;
        }
        if(!need.cpu)total=idle=0;
        if(!need.gpu){releaseGpu();return;}
        if(!query&&PdhOpenQueryW(nullptr,0,&query)==0)
            PdhAddEnglishCounterW(query,L"\\GPU Engine(*)\\Utilization Percentage",0,&gpuCounter);
        if(!gpuCounter||PdhCollectQueryData(query))return;
        DWORD bytes=0,count=0;
        PdhGetFormattedCounterArrayW(gpuCounter,PDH_FMT_DOUBLE,&bytes,&count,nullptr);
        if(!bytes||bytes>8388608)return;
        vector<BYTE> buffer(bytes);
        auto rows=(PDH_FMT_COUNTERVALUE_ITEM_W*)buffer.data();
        if(PdhGetFormattedCounterArrayW(gpuCounter,PDH_FMT_DOUBLE,&bytes,&count,rows)!=0)return;
        map<Str,double> engines;
        for(DWORD i=0;i<count;i++)if(rows[i].FmtValue.CStatus<=1&&rows[i].szName){
            Str key=rows[i].szName;auto pos=key.find(L"luid_");
            engines[pos==Str::npos?key:key.substr(pos)]+=rows[i].FmtValue.doubleValue;
        }
        for(auto& pair:engines)s.gpuLoad=max(s.gpuLoad,clamp((int)lround(pair.second),0,100));
    }
};
// The UI owns the subscription. A worker keeps its own reference until it
// finishes, so close never races a PDH read or blocks the window thread.
bool sampling=false;
shared_ptr<Counters> pcCounters;
void suspendPC(){
    if(pcCounters)background([retired=std::move(pcCounters)]{});
}
void samplePC(bool open=false,bool header=false){
    if(test)return;
    auto need=runtimePolicy::demand(opt,open,header);
    if(!need.metrics())suspendPC();
    if(sampling||(!need.metrics()&&!need.privacy))return;
    if(need.metrics()&&!pcCounters)pcCounters=make_shared<Counters>();
    sampling=true;
    background([to=bar,need,counters=pcCounters]{
        Stats s;
        if(need.privacy){s.mic=capabilityActive(L"microphone");s.camera=capabilityActive(L"webcam");}
        if(counters)counters->read(s,need);
        post(to,[s]{
            sampling=false;
            bool changed=runtimePolicy::demand(opt,false).changed(stats,s);
            stats=s;if(changed)drawBar();
            void repaintStats();repaintStats();
        });
    });
}
// Windows' WMI provider is used for built-in displays only, on open or release.
// Fixed commands, with an integer clamped to 0..100 as the only variable.
int light=-1,lightDraft=-1;
bool lightBusy=false;
void brightness(int target=-1){
    static ULONGLONG lastCheck=0;
    if(test||lightBusy||(target<0&&lastCheck&&GetTickCount64()-lastCheck<45000))return;
    lastCheck=GetTickCount64();
    lightBusy=true;
    auto program=sysFile(L"WindowsPowerShell\\v1.0\\powershell.exe");
    background([to=bar,program,target]{
        Str args=L"\""+program+L"\" -NoLogo -NoProfile -NonInteractive -Command \"$ErrorActionPreference='Stop'; try { ";
        if(target>=0)args+=L"$m=Get-WmiObject -Namespace root/wmi -Class WmiMonitorBrightnessMethods | Where-Object Active | Select-Object -First 1; if ($m.WmiSetBrightness(0,"+to_wstring(clamp(target,0,100))+L").ReturnValue -ne 0) { exit 255 }; ";
        args+=L"$b=Get-WmiObject -Namespace root/wmi -Class WmiMonitorBrightness | Where-Object Active | Select-Object -First 1; if ($null -eq $b) {exit 255}; exit ([int]$b.CurrentBrightness + 110) } catch { exit 255 }\"";
        STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};DWORD code=255;
        if(CreateProcessW(program.c_str(),args.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi)){
            CloseHandle(pi.hThread);if(WaitForSingleObject(pi.hProcess,12000)==WAIT_OBJECT_0)GetExitCodeProcess(pi.hProcess,&code);
            CloseHandle(pi.hProcess);
        }
        post(to,[=]{lightBusy=false;light=code>=110&&code<=210?int(code)-110:-1;drawPanel();});
    });
}
void checkUpdates(){
    if(test)return;
    Str exe=expandPath(L"%LOCALAPPDATA%\\Microsoft\\WindowsApps\\winget.exe");
    if(!PathFileExistsW(exe.c_str())){MessageBoxW(bar,L"Install App Installer to use WinGet.",L"Drift",MB_OK);return;}
    Str cmd=sysFile(L"cmd.exe");
    Str args=L"\""+cmd+L"\" /d /k \"\""+exe+L"\" list --upgrade-available --disable-interactivity\"";
    STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};
    if(CreateProcessW(cmd.c_str(),args.data(),nullptr,nullptr,FALSE,CREATE_NEW_CONSOLE,nullptr,nullptr,&si,&pi)){
        CloseHandle(pi.hProcess);CloseHandle(pi.hThread);
    }
}
#include "SignIn.h"
