#pragma once
// UI thread owns the sample history. Network workers only read the atomic switch.
namespace health {
bool safe=false;
atomic<bool> blockLookups{false};
struct Guard {
    unsigned high=0,low=0;
    bool saving=false;
    void observe(unsigned cpu,unsigned mib){
        // Percent of one logical processor, independent of machine core count.
        high=(cpu>=35||mib>=384)?min(3u,high+1):0;
        low=(cpu<18&&mib<320)?min(5u,low+1):0;
        if(high==3)saving=true;
        if(low==5)saving=false;
    }
};
Guard guard;
unsigned cpu=0,mib=0,peak=0;
bool sample(){
    FILETIME start,end,kernel,user;
    PROCESS_MEMORY_COUNTERS_EX mem{};
    if(!GetProcessTimes(GetCurrentProcess(),&start,&end,&kernel,&user)||
       !GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&mem),sizeof(mem)))return false;
    auto ticks=[](FILETIME t){return (uint64_t(t.dwHighDateTime)<<32)|t.dwLowDateTime;};
    static uint64_t last=0,used=0,nextTrim=0;
    uint64_t now=GetTickCount64(),total=ticks(kernel)+ticks(user);
    mib=unsigned(mem.PrivateUsage>>20);peak=max(peak,mib);
    if(last&&now>last){
        cpu=unsigned((total-used)/((now-last)*100));
        guard.observe(cpu,mib);
    }
    last=now;used=total;
    if(guard.saving&&mib>=384&&now>=nextTrim){nextTrim=now+60000;return true;}
    return false;
}
bool confirm(const Str& question){
    bool previous=exchange(inMenu,true);
    int answer=MessageBoxW(pop,question.c_str(),L"Drift",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2);
    inMenu=previous;return answer==IDYES;
}
void startup(){
    if(test)return;
    if(safe){
        settings+=L".safe.ini";
        blockLookups=true;
        return;
    }
    blockLookups=GetPrivateProfileIntW(L"Safety",L"BlockLookups",0,settings.c_str())!=0;
    // Snapshot the last session before startup writes. Keep the previous copy on failure.
    if(GetFileAttributesW(settings.c_str())==INVALID_FILE_ATTRIBUTES)return;
    auto temp=settings+L".backup.tmp",backup=settings+L".bak";
    if(CopyFileW(settings.c_str(),temp.c_str(),TRUE)&&
       !MoveFileExW(temp.c_str(),backup.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        DeleteFileW(temp.c_str());
}
}
