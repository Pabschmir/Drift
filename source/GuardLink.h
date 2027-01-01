#pragma once
namespace shellGuard {
// One pagefile-backed lease per session. Only the launched child writes the
// ledger until its process is signalled. The UI can change preference atomically.
enum Stage : LONG { untouched, hiding, hidden, showing };
struct Window {
    HWND hwnd{};
    LONG stage{};
    DWORD thread{};
    bool deferred=false,retried=false;
    unsigned writes{};
    uint64_t burstStart{},postedAt{};
    DWORD hiddenAt{};
    bool sawHide=false,sawReturn=false;
};
enum Preference : LONG { originalOff, originalOn, forcing, forced, externalOff, externalOn, userOff, userOn };
struct Journal {
    DWORD parent{},low{},high{};
    LONG child{};
    appbars::Identity launch{},owner{};
    Window primary{},others[64]{};
    LONG preference{},started{},finished{},secondaryPending{},secondaryRetry{};
};
LONG read(LONG& field){return InterlockedCompareExchange(&field,0,0);}
bool born(HANDLE process,DWORD& low,DWORD& high){
    FILETIME start{},end{},kernel{},user{};
    if(!GetProcessTimes(process,&start,&end,&kernel,&user))return false;
    low=start.dwLowDateTime;high=start.dwHighDateTime;
    return true;
}
struct Link {
    HANDLE mapping{},parent{},done{},ready{};
    Journal* state{};
    Link()=default;
    Link(const Link&)=delete;
    Link& operator=(const Link&)=delete;
    void close(){
        if(state){UnmapViewOfFile(state);state=nullptr;}
        for(auto h:{mapping,parent,done,ready})if(h)CloseHandle(h);
        mapping=parent=done=ready=nullptr;
    }
    ~Link(){close();}
    bool map(){
        if(!mapping)return shellFailure("link.mapping.failed",GetLastError());
        state=static_cast<Journal*>(MapViewOfFile(mapping,FILE_MAP_WRITE,0,0,sizeof(Journal)));
        if(!state)return shellFailure("link.view.failed",GetLastError());
        return true;
    }
    bool create(const wchar_t* lease,const Str& name,appbars::Identity launch){
        mapping=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(Journal),lease);
        if(mapping&&GetLastError()==ERROR_ALREADY_EXISTS)return shellFailure("ui.lease.busy");
        if(!map())return false;
        *state={};
        state->parent=GetCurrentProcessId();state->launch=launch;
        if(!born(GetCurrentProcess(),state->low,state->high))return shellFailure("ui.birth.failed",GetLastError());
        done=CreateEventW(nullptr,TRUE,FALSE,name.c_str());
        if(!done||GetLastError()==ERROR_ALREADY_EXISTS)return shellFailure("ui.done.failed",GetLastError());
        auto readyName=name+L".Ready";
        ready=CreateEventW(nullptr,TRUE,FALSE,readyName.c_str());
        if(!ready||GetLastError()==ERROR_ALREADY_EXISTS)return shellFailure("ui.ready.failed",GetLastError());
        shellStage("ui.link.created");
        return true;
    }
    bool attach(const wchar_t* lease,const Str& name,DWORD pid){
        parent=OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
        if(!parent)return shellFailure("guard.parent.open",GetLastError());
        mapping=OpenFileMappingW(FILE_MAP_WRITE,FALSE,lease);
        if(!map())return false;
        // CreateProcess can schedule us before the parent publishes our PID.
        for(int i=0;i<20&&!read(state->child);++i)
            if(WaitForSingleObject(parent,10)!=WAIT_TIMEOUT)return shellFailure("guard.parent.gone");
        DWORD low,high;
        if(DWORD(read(state->child))!=GetCurrentProcessId())return shellFailure("guard.child.mismatch");
        if(state->parent!=pid)return shellFailure("guard.parent.mismatch");
        if(!born(parent,low,high))return shellFailure("guard.birth.failed",GetLastError());
        if(low!=state->low||high!=state->high)return shellFailure("guard.birth.mismatch");
        done=OpenEventW(SYNCHRONIZE,FALSE,name.c_str());
        if(!done)return shellFailure("guard.done.open",GetLastError());
        auto readyName=name+L".Ready";
        ready=OpenEventW(EVENT_MODIFY_STATE,FALSE,readyName.c_str());
        if(!ready)return shellFailure("guard.ready.open",GetLastError());
        if(WaitForSingleObject(parent,0)!=WAIT_TIMEOUT)return shellFailure("guard.parent.gone");
        shellStage("guard.attached");
        return true;
    }
};
}
