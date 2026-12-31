// Windows kernel-object test only. No production names, Explorer or taskbar APIs.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <string>
using Str=std::wstring;
namespace appbars {
struct Identity {HWND desktop{},task{};DWORD pid{},low{},high{};};
}
#include "../source/ShellTrace.h"
#include "../source/GuardLink.h"

using namespace shellGuard;
Str testName(DWORD pid){return L"Local\\Drift.TestOnly.Link."+std::to_wstring(pid);}
int main(int argc,char** argv){
    if(argc==3&&std::string(argv[1])=="--guard"){
        DWORD pid=std::stoul(argv[2]);
        Str name=testName(pid);
        Link link;
        if(!link.attach((name+L".Lease").c_str(),name,pid))return 2;
        InterlockedExchange(&link.state->started,1);
        if(!SetEvent(link.ready))return 3;
        if(link.state->launch.low==3)return 4; // normal process return before acknowledgement
        if(WaitForSingleObject(link.done,4000)!=WAIT_OBJECT_0)return 5;
        InterlockedExchange(&link.state->finished,1);
        return 0;
    }
    if(argc!=1)return 1;
    wchar_t path[4096]{};
    DWORD length=GetModuleFileNameW(nullptr,path,4096);
    if(!length||length>=4096)return 6;
    DWORD pid=GetCurrentProcessId(),before{},after{};
    Str name=testName(pid),lease=name+L".Lease";
    for(auto suffix:{L"",L".Ready"}){
        HANDLE prior=CreateEventW(nullptr,TRUE,FALSE,(name+suffix).c_str());
        Link duplicate;
        if(!prior||duplicate.create(lease.c_str(),name,{})||WaitForSingleObject(prior,0)!=WAIT_TIMEOUT)return 14;
        CloseHandle(prior);
    }
    for(int i=0;i<=16;++i){
        if(i==1&&!GetProcessHandleCount(GetCurrentProcess(),&before))return 7;
        Link parent,other;
        int mode=i%4;
        appbars::Identity token{};
        token.low=DWORD(mode); // test-only metadata keeps the production launch argument shape
        if(!parent.create(lease.c_str(),name,token)||other.create(lease.c_str(),name,{}))return 8;
        other.close();
        if(mode==1)++parent.state->low;
        Str cmd=L"\""+Str(path)+L"\" --guard "+std::to_wstring(pid);
        PROCESS_INFORMATION pi{};
        STARTUPINFOW si{sizeof(si)};si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
        if(!CreateProcessW(path,cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))return 9;
        CloseHandle(pi.hThread);
        InterlockedExchange(&parent.state->child,LONG(mode==2?pid:pi.dwProcessId));
        HANDLE events[]={parent.ready,pi.hProcess};
        auto signal=WaitForMultipleObjects(2,events,FALSE,4000);
        SetEvent(parent.done);
        DWORD code{};
        bool exited=WaitForSingleObject(pi.hProcess,4000)==WAIT_OBJECT_0&&GetExitCodeProcess(pi.hProcess,&code);
        CloseHandle(pi.hProcess);
        if(!exited)return 10;
        if(mode==1||mode==2){
            if(signal!=WAIT_OBJECT_0+1||code!=2||parent.state->started)return 11;
        }else if(signal!=WAIT_OBJECT_0||!parent.state->started||code!=(mode==3?4u:0u)||
                 parent.state->finished!=(mode==3?0:1))return 12;
    }
    if(!GetProcessHandleCount(GetCurrentProcess(),&after)||before!=after)return 13;
    std::printf("PASS native test-only IPC, 16 cycles after warmup, parent handles %lu -> %lu, journal %zu bytes\n",
                before,after,sizeof(Journal));
}
