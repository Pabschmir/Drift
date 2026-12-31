#pragma once
// Shell identity is probed on either apartment. Generation, lanes and UI
// resources are owned by the message thread. Workers only read their ticket.
namespace traySession {
struct Scope {
    appbars::Identity shell{};
    unsigned generation{};
    bool operator==(const Scope&)const=default;
    bool live()const{return shell.task&&shell==appbars::probe();}
    bool current()const{return !closing&&generation==appbars::generation&&live();}
};
Scope capture(){return {appbars::probe(),appbars::generation};}
struct Process {
    DWORD pid{},low{},high{};
    bool operator==(const Process&)const=default;
};
Process process(DWORD pid){
    if(!pid)return {};
    HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!h)return {};
    FILETIME born{},end{},kernel{},user{};
    bool ok=GetProcessTimes(h,&born,&end,&kernel,&user)!=0;
    CloseHandle(h);
    return ok?Process{pid,born.dwLowDateTime,born.dwHighDateTime}:Process{};
}
struct Owner {
    HWND window{};
    DWORD thread{};
    Process app{};
    bool operator==(const Owner&)const=default;
    bool valid()const{
        DWORD pid=0;
        return window&&app.pid&&GetWindowThreadProcessId(window,&pid)==thread&&pid==app.pid&&process(pid)==app;
    }
};
Owner ownerOf(HWND w){
    DWORD pid=0;
    DWORD thread=w?GetWindowThreadProcessId(w,&pid):0;
    return {w,thread,process(pid)};
}
struct Request {
    Scope scope;
    uint64_t deadline;
    atomic<bool> cancelled{false};
    shared_ptr<atomic<DWORD>> invoked=make_shared<atomic<DWORD>>(0);
    explicit Request(Scope s):scope(s),deadline(GetTickCount64()+3500){}
    bool active()const{return !cancelled&&GetTickCount64()<deadline;}
    bool valid()const{return active()&&scope.live()&&active();}
};
using Ticket=shared_ptr<Request>;
// One outstanding provider per lane, even when its deadline expires. A dropped
// worker/post leaves no other reference and the next submission can reclaim it.
struct Lane {
    Ticket job;
    bool busy()const{return job&&job.use_count()>1;}
    explicit operator bool()const{return busy()&&job->active();}
    void cancel(){if(job)job->cancelled=true;}
    bool begin(const Ticket& request){
        if(busy()||!request->active())return false;
        job=request;return true;
    }
    bool finish(const Ticket& request){
        if(job!=request)return false;
        job.reset();
        return request->active()&&request->scope.current();
    }
};
int role(HWND w){
    wchar_t name[64]{};
    if(!GetClassNameW(w,name,size(name)))return 0;
    if(!wcscmp(name,L"TopLevelWindowForOverflowXamlIsland"))return 1;
    return !wcscmp(name,L"NotifyIconOverflowWindow")?2:0;
}
HWND overflow(const appbars::Identity& id,bool hidden=false){
    if(!id.task)return nullptr;
    HWND match=nullptr;
    for(auto role:{L"TopLevelWindowForOverflowXamlIsland",L"NotifyIconOverflowWindow"}){
        int count=0;
        for(HWND w=nullptr;(w=FindWindowExW(nullptr,w,role,nullptr));){
            if(++count>32)return nullptr;
            if(appbars::owner(w)!=id.pid||(!hidden&&!IsWindowVisible(w)))continue;
            if(match)return nullptr;
            match=w;
        }
    }
    return match;
}
struct Placement {
    Scope scope{};
    HWND window{};
    DWORD thread{};
    RECT original{},expected{},work{};
    HMONITOR monitor{};
    UINT dpi{};
    int originalRole{};
    uint64_t until{};
    bool matches()const{
        DWORD pid=0;
        MONITORINFO info{sizeof(info)};
        RECT rect{};
        return window&&scope.generation==appbars::generation&&scope.live()&&
            originalRole&&role(window)==originalRole&&overflow(scope.shell,true)==window&&
            GetWindowThreadProcessId(window,&pid)==thread&&
            pid==scope.shell.pid&&GetDpiForWindow(window)==dpi&&
            GetMonitorInfoW(monitor,&info)&&EqualRect(&work,&info.rcWork)&&
            GetWindowRect(window,&rect)&&EqualRect(&rect,&expected);
    }
};
}
