// Real asynchronous window queues on a fresh, never switched desktop.
// No Explorer windows, desktop switching, global hooks, settings or injection.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
#include <shellapi.h>
#include <atomic>
#include <cstdio>
#include <string>
#include <vector>
using namespace std;
using Str=wstring;
#define CHECK(x) do{if(!(x)){printf("FAIL line %d %s error %lu\n",__LINE__,#x,GetLastError());return 9;}}while(0)
HDESK desk;
HWND primary{},secondary{};
HANDLE gate{},woke{},done{},ready{},parent{};
DWORD guardThread;
atomic<int> writes{},scans{};
atomic<bool> pending{};
ULONGLONG origin;
void shellStage(const char* stage,DWORD arg=0){
    if(!strcmp(stage,"guard.secondary.deferred"))pending=true;
    if(!strcmp(stage,"guard.secondary.resolved"))pending=false;
    printf("%llu %s %lu\n",GetTickCount64()-origin,stage,arg);
}
bool shellFailure(const char* what,DWORD code=0){shellStage(what,code);return false;}
HWND ownedFind(HWND,HWND after,LPCWSTR cls,LPCWSTR){
    if(after)return nullptr;
    if(!wcscmp(cls,L"Shell_TrayWnd")){++scans;return primary;}
    return !wcscmp(cls,L"Shell_SecondaryTrayWnd")?secondary:nullptr;
}
int privateClass(HWND w,wchar_t* name,int n){
    if(w!=secondary)return GetClassNameW(w,name,n);
    return swprintf(name,n,L"Shell_SecondaryTrayWnd");
}
bool posted(HWND w,int cmd){
    DWORD pid{};
    if((w!=primary&&w!=secondary)||!GetWindowThreadProcessId(w,&pid)||pid!=GetCurrentProcessId())return false;
    ++writes;return ShowWindowAsync(w,cmd);
}
bool positionOwned(HWND w,HWND insert,int x,int y,int width,int height,UINT flags){
    DWORD pid{};
    if(w!=secondary||!GetWindowThreadProcessId(w,&pid)||pid!=GetCurrentProcessId())return false;
    ++writes;return SetWindowPos(w,insert,x,y,width,height,flags);
}
WINEVENTPROC callback{};
LRESULT dispatch(MSG* m){
    if(m->message==WM_APP+2){
        callback(nullptr,EVENT_OBJECT_SHOW,(HWND)m->wParam,OBJID_WINDOW,CHILDID_SELF,0,0);
        return 0;
    }
    return DispatchMessageW(m);
}
#define GetShellWindow() primary
#define GetClassNameW privateClass
#define FindWindowExW ownedFind
#define ShowWindowAsync ::posted
#define SetWindowPos positionOwned
#define SHAppBarMessage(op,ab) ((op)==ABM_GETSTATE?ABS_AUTOHIDE:0)
#define SetWinEventHook(a,b,c,fn,d,e,f) (callback=fn)
#define UnhookWinEvent(h) ((void)0)
#undef DispatchMessage
#define DispatchMessage dispatch
#include "Active.inc"
bool coversDisplay(HWND w,RECT screen){
    RECT r{};
    return GetWindowRect(w,&r)&&covers(r,screen,IsZoomed(w),(GetWindowLongPtrW(w,GWL_STYLE)&WS_CAPTION)==WS_CAPTION);
}
#include "../source/GuardLink.h"
#include "../source/ShellGuard.h"
#undef SetWindowPos
shellGuard::Journal journal;
DWORD WINAPI guard(void*){
    CHECK(SetThreadDesktop(desk));
    MSG msg{};PeekMessageW(&msg,nullptr,0,0,PM_NOREMOVE);
    return shellGuard::run(journal,parent,done,ready);
}
struct Owner {HANDLE built=CreateEventW(nullptr,TRUE,FALSE,nullptr);HWND* target;DWORD tid;HANDLE thread;};
DWORD WINAPI own(void* param){
    CHECK(SetThreadDesktop(desk));
    auto& owner=*(Owner*)param;
    HWND w=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"STATIC",L"Queue test",WS_POPUP|WS_VISIBLE,
        1,2,110,32,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    CHECK(w);*owner.target=w;SetEvent(owner.built);
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0){
        if(msg.message==WM_APP+1){
            ShowWindow(w,SW_SHOWNOACTIVATE);
            PostThreadMessageW(guardThread,WM_APP+2,(WPARAM)w,0);
            SetEvent(woke);
            if(msg.wParam)CHECK(WaitForSingleObject(gate,16000)==WAIT_OBJECT_0);
        }else DispatchMessageW(&msg);
    }
    DestroyWindow(w);return 0;
}
bool sameDesk(const wchar_t* name){
    wchar_t actual[128]{};DWORD bytes{};
    return GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,actual,sizeof(actual),&bytes)
        &&wcsncmp(name,L"Drift.Queue.",12)==0&&!wcscmp(name,actual);
}
int app(const wchar_t* desktop){
    CHECK(sameDesk(desktop));
    auto w=CreateWindowExW(WS_EX_TOOLWINDOW,L"STATIC",L"Test settings",WS_OVERLAPPEDWINDOW,10,10,300,170,
                           nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    CHECK(w);ShowWindow(w,SW_SHOWNOACTIVATE);
    RECT r{0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)};
    CHECK(!coversDisplay(w,r));
    ShowWindow(w,SW_MAXIMIZE);CHECK(IsZoomed(w)&&!coversDisplay(w,r));
    ShowWindow(w,SW_RESTORE);CHECK(!IsZoomed(w));
    SetWindowLongPtrW(w,GWL_STYLE,WS_POPUP|WS_VISIBLE);
    CHECK(SetWindowPos(w,nullptr,0,0,r.right,r.bottom,SWP_NOZORDER|SWP_FRAMECHANGED)&&coversDisplay(w,r));
    CHECK(SetWindowPos(w,nullptr,10,10,300,170,SWP_NOZORDER)&&!coversDisplay(w,r));
    CHECK(DestroyWindow(w));return 0;
}
int apps(wstring& name,int n){
    wchar_t path[4096]{};CHECK(GetModuleFileNameW(nullptr,path,4096));
    vector<HANDLE> handles;
    for(int i=0;i<n;++i){
        STARTUPINFOW si{sizeof(si)};si.lpDesktop=name.data();PROCESS_INFORMATION p{};
        auto cmd=L"\""+wstring(path)+L"\" --app "+name;
        CHECK(CreateProcessW(path,cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&p));
        CloseHandle(p.hThread);handles.push_back(p.hProcess);
    }
    for(auto h:handles){
        DWORD code=1;CHECK(WaitForSingleObject(h,5000)==WAIT_OBJECT_0&&GetExitCodeProcess(h,&code)&&!code);
        CloseHandle(h);
    }
    return 0;
}
struct Reading {
    ULONGLONG t=GetTickCount64(),cpu{},cycles{};
    PROCESS_MEMORY_COUNTERS_EX mem{};
    int probes=scans.load(),ops=writes.load();
    Reading(){
        FILETIME a,b,k,u;
        auto value=[](FILETIME f){return (ULONGLONG(f.dwHighDateTime)<<32)+f.dwLowDateTime;};
        GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u);cpu=value(k)+value(u);
        QueryProcessCycleTime(GetCurrentProcess(),&cycles);
        GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&mem,sizeof(mem));
    }
    void report(const char* phase){
        Reading after;
        printf("%s wall_ms=%llu cpu_ms=%.3f cycles=%llu private_KiB=%zu->%zu working_KiB=%zu->%zu probes=%d writes=%d\n",
               phase,after.t-t,double(after.cpu-cpu)/10000,after.cycles-cycles,mem.PrivateUsage/1024,after.mem.PrivateUsage/1024,
               mem.WorkingSetSize/1024,after.mem.WorkingSetSize/1024,after.probes-probes,after.ops-ops);
    }
};
int wmain(int argc,wchar_t** argv){
    if(argc==3&&!wcscmp(argv[1],L"--app"))return app(argv[2]);
    CHECK(argc==1);
    auto name=L"Drift.Queue."+to_wstring(GetCurrentProcessId())+L"."+to_wstring(GetTickCount64());
    auto original=GetThreadDesktop(GetCurrentThreadId());
    desk=CreateDesktopW(name.c_str(),nullptr,nullptr,0,DESKTOP_CREATEWINDOW|DESKTOP_READOBJECTS|DESKTOP_WRITEOBJECTS,nullptr);
    CHECK(desk&&desk!=original&&SetThreadDesktop(desk)&&sameDesk(name.c_str()));
    origin=GetTickCount64();
    for(auto h:{&gate,&woke,&done,&ready,&parent}){*h=CreateEventW(nullptr,TRUE,FALSE,nullptr);CHECK(*h);}
    Owner a{},b{};a.target=&primary;b.target=&secondary;
    for(auto o:{&a,&b}){
        o->thread=CreateThread(nullptr,0,own,o,0,&o->tid);
        CHECK(o->thread&&WaitForSingleObject(o->built,3000)==WAIT_OBJECT_0);
    }
    journal.launch=appbars::probe();CHECK(journal.launch.task==primary);
    auto guardHandle=CreateThread(nullptr,0,guard,nullptr,0,&guardThread);
    CHECK(guardHandle&&WaitForSingleObject(ready,3000)==WAIT_OBJECT_0);
    CHECK(!IsWindowVisible(primary)&&!IsWindowVisible(secondary));
    Reading idle;Sleep(15000);idle.report("idle");
    for(int i=0;i<4;++i){
        CHECK(!apps(name,i%2?6:1));
        ResetEvent(woke);
        CHECK(PostThreadMessageW(b.tid,WM_APP+1,0,0)&&WaitForSingleObject(woke,2000)==WAIT_OBJECT_0);
        for(int j=0;j<100&&IsWindowVisible(secondary);++j)Sleep(20);
        CHECK(!IsWindowVisible(primary)&&!IsWindowVisible(secondary));
        Sleep(80);
    }
    puts("PASS 14 private app processes, normal / maximize / restore / fullscreen / close, four secondary re-shows");
    ResetEvent(woke);Reading stalled;
    CHECK(PostThreadMessageW(b.tid,WM_APP+1,1,0)&&WaitForSingleObject(woke,2000)==WAIT_OBJECT_0);
    Sleep(11700);
    bool held=pending&&!IsWindowVisible(primary)&&IsWindowVisible(secondary)&&WaitForSingleObject(guardHandle,0)==WAIT_TIMEOUT;
    stalled.report("stalled");SetEvent(gate);
    for(int i=0;i<100&&pending;++i)Sleep(25);
    bool recovered=!pending&&!IsWindowVisible(primary)&&!IsWindowVisible(secondary);
    SetEvent(done);CHECK(WaitForSingleObject(guardHandle,12000)==WAIT_OBJECT_0);
    DWORD code{};CHECK(GetExitCodeThread(guardHandle,&code));CloseHandle(guardHandle);
    Sleep(100);bool restored=IsWindowVisible(primary)&&IsWindowVisible(secondary);
    printf("held=%d recovered=%d restored=%d exit=%lu\n",held,recovered,restored,code);
    for(auto o:{&a,&b}){
        PostThreadMessageW(o->tid,WM_QUIT,0,0);CHECK(WaitForSingleObject(o->thread,2000)==WAIT_OBJECT_0);
        CloseHandle(o->thread);CloseHandle(o->built);
    }
    for(auto h:{gate,woke,done,ready,parent})CloseHandle(h);
    CHECK(SetThreadDesktop(original)&&CloseDesktop(desk));
    CHECK(held&&recovered&&restored&&!code);
    puts("PASS private asynchronous queue stall and release");
    return 0;
}
