#pragma once
#include <optional>
// Loaded only through the local compiler overlay. No changes to shipping
// binaries. CPU time is thread-local. Logical read totals span the process,
// so overlapping operations can have identical read deltas.
#ifdef DRIFT_DISTRIBUTION
#error Runtime tracing requires a non-distribution test binary
#endif
namespace runtimeTrace {
inline unsigned long long ticks(FILETIME t){
    return (static_cast<unsigned long long>(t.dwHighDateTime)<<32)|t.dwLowDateTime;
}
struct Sample {
    ULONGLONG time=GetTickCount64();
    IO_COUNTERS io{};
    FILETIME created{},exited{},kernel{},user{};
    bool valid=GetThreadTimes(GetCurrentThread(),&created,&exited,&kernel,&user)&&
               GetProcessIoCounters(GetCurrentProcess(),&io);
};
struct Scope {
    const char* site;
    UINT code;
    Sample before{};
    Scope(const char* name,UINT id):site(name),code(id){}
    ~Scope(){
        DWORD saved=GetLastError();
        Sample after;
        if(before.valid&&after.valid){
            auto cpu=(ticks(after.kernel)+ticks(after.user)-ticks(before.kernel)-ticks(before.user))/10000;
            auto reads=after.io.ReadOperationCount-before.io.ReadOperationCount;
            auto kb=(after.io.ReadTransferCount-before.io.ReadTransferCount)>>10;
            if(cpu>=15||kb>=16384){
                char message[92];
                auto label=site;
                for(auto s=site;*s;++s)if(*s=='/'||*s=='\\')label=s+1;
                snprintf(message,sizeof message,"rt %.22s %u %lu %llu %llu %llu %llu",
                         label,code,GetCurrentThreadId(),after.time-before.time,cpu,reads,kb);
                shellStage(message);
            }
        }
        SetLastError(saved);
    }
};
}
