// Test-only Win32 substitutes. No SDK headers, handles, hooks, registry or desktop access.
#include <algorithm>
#include <chrono>
#include <thread>
#include <memory>
#include <functional>
#include <atomic>
#include <utility>
#include <array>
#include <cstdint>
#include <cwchar>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;
using UINT=unsigned;
using DWORD=uint32_t;
using LONG=int32_t;
using Str=wstring;
using HWND=int*;
using HMONITOR=int*;
using HANDLE=int*;
using HWINEVENTHOOK=int*;
using LRESULT=intptr_t;
using WPARAM=uintptr_t;
using LPARAM=intptr_t;
using DWORD_PTR=uintptr_t;
#define CALLBACK
struct MSG {};
struct COPYDATASTRUCT {};
struct RECT {int left,top,right,bottom; bool operator==(const RECT&) const=default;};
struct MONITORINFO {size_t cbSize; RECT rcWork;};
struct APPBARDATA { size_t cbSize; HWND hWnd; int uCallbackMessage,uEdge,lParam; RECT rc; };
enum { FALSE=0,TRUE=1,SW_HIDE=0,SW_SHOWNOACTIVATE=4,WAIT_TIMEOUT=258,WAIT_OBJECT_0=0,
    ABM_NEW=0,ABM_REMOVE,ABM_QUERYPOS,ABM_SETPOS,ABM_GETSTATE,ABM_SETSTATE,
    ABE_LEFT=0,ABE_TOP,ABE_RIGHT,ABE_BOTTOM,ABS_AUTOHIDE=1,APPBAR=42,
    OBJID_WINDOW=0,CHILDID_SELF=0,SYNCHRONIZE=1,EVENT_MODIFY_STATE=2,
    EVENT_OBJECT_SHOW=1,EVENT_OBJECT_HIDE=2,WINEVENT_OUTOFCONTEXT=0,WINEVENT_SKIPOWNPROCESS=1,
    QS_ALLINPUT=1,PM_REMOVE=1,SWP_NOSIZE=1,SWP_NOACTIVATE=2,SWP_NOZORDER=4,
    SWP_ASYNCWINDOWPOS=8,SWP_HIDEWINDOW=16,SWP_NOSENDCHANGING=32,SWP_NOMOVE=64,SWP_NOOWNERZORDER=128,WM_COPYDATA=74,SMTO_ABORTIFHUNG=2 };
void require(bool value,const string& msg){if(!value) throw runtime_error(msg);}

// Opaque identities. The foreign proxy always precedes the genuine primary.
int ids[32];
HWND bar=ids+1,proxy=ids+2,foreignBar=ids+3,secondary=ids+4,overflow=ids+5;
HANDLE parentHandle=ids+6,doneHandle=ids+7,readyHandle=ids+8,prefHandle=ids+9,guardHandle=ids+10;
bool test=false,closing=false,replaceBar=false;
constexpr int screenW=1920,screenH=1080,thickness=30;
constexpr UINT taskbarCreated=100;
struct {int barEdge=ABE_TOP,secondEdge=ABE_TOP;bool trayClickMenu=false;} opt;
namespace companion {
    HWND window=ids+11;
    RECT bounds{},monitor{-1080,-383,0,1537};
    int edge=-1,h=30;

}
struct State {
    bool hide=false,primary=true,second=true;
    array<RECT,2> work{{{0,0,1920,1040},{-1080,-383,0,1497}}};
};
struct World {
    // Only fixture inputs change expected. Shell calls affect actual and the ledger.
    State expected,actual;
    HWND task=ids+12;
    bool shell=true,attached=true,foreign=false,pref=false,timeout=false,dead=false;
    int reshow=0,reshowSecond=0;
    DWORD secondaryThread=1;
    bool cancelDuringHide=false,stallSecond=false; int exitCode=2;
    int delayHide=0,delayShow=0,returnAfter=0,readyCount=0,prefWrites=0,hideWrites=0,hookCount=0;
    bool dieAtHide=false,rejectShowOnce=false,pendingHide=false,pendingShow=false,failHook=false,rejectSecond=false,rejectAuto=false,stopEarly=false,loseDuringHide=false;
    bool failHide=false,failSet=false,failRemove=false,staleOverflow=false;
    bool noTarget=false,noMenu=false,roleChanged=false,dropPost=false;
    vector<Str> actions;
    int scans=0,presented=0;
    function<void()> worker,completion;
    bool rejectRelay=false,replaceInSend=false,renewReceiver=false,retireSender=false;
    bool foreignOverflow=false,missingOverflow=false,anotherOverflow=false,wrongRole=false;
    DWORD overflowThread=1,senderThread=1;
    UINT overflowDpi=96;
    RECT overflowBounds{40,50,160,180},workBounds{0,0,1920,1040};
    bool denied=false,ambiguous=false,rejectNew=false,rejectQuery=false;
    bool badBounds=false,changedDuringSet=false;
    DWORD birth=1;
    int reported=0,news=0,removes=0,sets=0;
    bool parentDead=false,aborted=false;
    string mutation;
    int generation=1,updates=0,forwards=0,retries=0,waits=0,placed=0;
    int menuGeneration=0,overflowMoves=0;
    unsigned menuRequest=0;
    array<RECT,2> nativeWork=State{}.work;
    uint64_t now=0;
    bool registered[2]{},reserved[2]{};
    map<UINT,UINT> timers;
    set<string> errors;
    vector<string> events;
    size_t cursor=0;
    ostringstream log;
    void fail(string s){errors.insert(s);log<<" !"<<s;}
    void work(int i){
        actual.work[i]=nativeWork[i];
        if(reserved[i]) actual.work[i].top+=30;
    }
    void release(int i){registered[i]=reserved[i]=false;work(i);}
    void verify(){
        if(closing && !aborted && !task) fail("unverified");
        if(pendingHide) fail("late-hide-unknown");
        if(rejectAuto&&prefWrites) fail("late-preference-unknown");
        if(actual.hide!=expected.hide) fail("preference");
        if(shell && task && actual.primary!=expected.primary) fail("visibility");
        if(attached && shell && !foreign && actual.second!=expected.second) fail("secondary");
        for(int i=0;i<2;i++){
            if(registered[i]) fail("orphan");
            if(actual.work[i]!=expected.work[i]) fail("work");
        }
    }
} sim;
HWND GetShellWindow(){return sim.shell?ids+15:nullptr;}
DWORD GetWindowThreadProcessId(HWND w,DWORD* pid){
    if(!w) return 0;
    *pid=((w==overflow && sim.foreignOverflow) || (w==proxy && !sim.ambiguous) || w==foreignBar || (w==secondary && sim.foreign))?999:DWORD(10+sim.generation);
    return w==secondary?sim.secondaryThread:w==overflow?sim.overflowThread:w==ids+19?sim.senderThread:1;
}
HWND FindWindowExW(HWND,HWND prev,const wchar_t* cls,const wchar_t*){
    if(!wcscmp(cls,L"Shell_TrayWnd")) return !prev?proxy:prev==proxy?sim.task:nullptr;
    if(!wcscmp(cls,L"TopLevelWindowForOverflowXamlIsland"))
        return !sim.shell||sim.missingOverflow||sim.wrongRole?nullptr:!prev?overflow:prev==overflow&&sim.anotherOverflow?ids+21:nullptr;
    if(!wcscmp(cls,L"NotifyIconOverflowWindow"))return nullptr;
    require(!wcscmp(cls,L"Shell_SecondaryTrayWnd"),"unexpected window class");
    return !prev?foreignBar:prev==foreignBar && sim.attached && sim.shell?secondary:nullptr;
}
int GetClassNameW(HWND w,wchar_t* name,size_t n){
    if(w==overflow){
        wcsncpy(name,sim.roleChanged?L"NotifyIconOverflowWindow":L"TopLevelWindowForOverflowXamlIsland",n);
        return !sim.missingOverflow;
    }
    if(w!=foreignBar && !(w==secondary && sim.attached && sim.shell)) return 0;
    wcsncpy(name,L"Shell_SecondaryTrayWnd",n);
    return 1;
}
LONG InterlockedExchange(LONG* p,LONG next){LONG old=*p;*p=next;return old;}
LONG InterlockedOr(LONG* p,LONG bits){return InterlockedExchange(p,*p|bits);}
LONG InterlockedCompareExchange(LONG* p,LONG next,LONG expected){
    LONG old=*p;if(old==expected)*p=next;return old;
}
void lose();
void Sleep(int ms){
    sim.now+=ms;
    require(sim.now<100000,"wait exhaustion");
    if(sim.reshow&&!sim.actual.primary){--sim.reshow;sim.actual.primary=true;}
    if(sim.reshowSecond&&!sim.actual.second){--sim.reshowSecond;sim.actual.second=true;}
    if(sim.cancelDuringHide)sim.stopEarly=true;
    if(sim.pendingHide&&!--sim.delayHide){sim.actual.primary=false;sim.pendingHide=false;}
    if(sim.pendingShow&&!--sim.delayShow){sim.actual.primary=true;sim.pendingShow=false;}
    if(!sim.shell&&sim.returnAfter&&!--sim.returnAfter){
        sim.shell=true;++sim.generation;sim.task=ids+13;
        sim.actual.primary=sim.expected.primary;sim.actual.second=sim.expected.second;
    }
}
bool IsWindowVisible(HWND w){return w==secondary?sim.actual.second:w==sim.task?sim.actual.primary:true;}
struct GuardExit {};
bool ShowWindowAsync(HWND w,int command){
    bool show=command!=SW_HIDE;
    sim.log<<" show("<<(w-ids)<<","<<show<<")";
    if(!sim.shell || (w!=sim.task && (w!=secondary || sim.foreign || !sim.attached))){
        sim.fail("owner");return false;
    }
    if(sim.mutation=="skip-show" && show && w==sim.task) return true;
    if(show&&sim.rejectShowOnce){sim.rejectShowOnce=false;return false;}
    if(!show)++sim.hideWrites;
    if(!show&&w==secondary&&sim.stallSecond)return true;
    if(!show&&sim.rejectSecond&&w==secondary)return false;
    if(w==sim.task){
        if(!show&&sim.loseDuringHide){lose();return true;}
        if(!show&&sim.delayHide){sim.pendingHide=true;return true;}
        if(show&&sim.delayShow){sim.pendingShow=true;return true;}
    }
    if(sim.failHide && !show && w==sim.task) return false;
    (w==secondary?sim.actual.second:sim.actual.primary)=show;
    if(!show&&w==sim.task&&sim.dieAtHide)throw GuardExit{};
    return true;
}
int SHAppBarMessage(int op,APPBARDATA* ab){
    if(op==ABM_GETSTATE) return sim.actual.hide;
    if(op==ABM_SETSTATE){
        if(!sim.shell || !sim.task || ab->hWnd!=sim.task){sim.fail("owner");return 0;}
        ++sim.prefWrites;if(sim.rejectAuto)return 1;
        sim.actual.hide=(ab->lParam&ABS_AUTOHIDE)!=0;
        sim.log<<" hide="<<sim.actual.hide;
        return 1;
    }
    int side=ab->hWnd==companion::window;
    require(side || ab->hWnd==bar,"unexpected bar");
    sim.log<<" ab("<<side<<","<<op<<")";
    if(!sim.shell || !sim.task) return 0;
    if(op==ABM_NEW){
        ++sim.news;if(sim.rejectNew)return 0;
        if(sim.registered[side]){sim.fail("duplicate");return 0;}
        sim.registered[side]=true;
    }else if(op==ABM_REMOVE){
        ++sim.removes;if(sim.failRemove) return 0;
        sim.release(side);
    }else{
        if(!sim.registered[side]){sim.fail("stale");return 0;}
        if(op==ABM_SETPOS){
            ++sim.sets;if(sim.failSet) return 0;
            if(sim.badBounds){ab->rc={};return 1;}
            if(side && sim.changedDuringSet){
                ++sim.birth;sim.release(0);sim.release(1);return 1;
            }
            sim.reserved[side]=true;
            auto& r=sim.actual.work[side]=sim.nativeWork[side];
            if(ab->uEdge==ABE_TOP) r.top=ab->rc.bottom;
            if(ab->uEdge==ABE_BOTTOM) r.bottom=ab->rc.top;
            if(ab->uEdge==ABE_LEFT) r.left=ab->rc.right;
            if(ab->uEdge==ABE_RIGHT) r.right=ab->rc.left;
        }else{
            require(op==ABM_QUERYPOS,"unexpected appbar operation");
            if(sim.rejectQuery)return 0;
        }
    }
    return 1;
}
bool EqualRect(const RECT* a,const RECT* b){return *a==*b;}
UINT GetDpiForWindow(HWND){return sim.overflowDpi;}
bool GetWindowRect(HWND w,RECT* rect){*rect=sim.overflowBounds;return w==overflow;}
bool GetMonitorInfoW(HMONITOR monitor,MONITORINFO* info){info->rcWork=sim.workBounds;return monitor==ids+20;}
bool IsWindow(HWND w){return w==overflow;}
bool SetWindowPos(HWND w,HWND,int x,int y,int,int,int flags){
    if(w==secondary){
        require(flags==(SWP_HIDEWINDOW|SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_NOSENDCHANGING|SWP_ASYNCWINDOWPOS),"unexpected secondary operation");
        return ShowWindowAsync(w,SW_HIDE);
    }
    require(x==5&&y==6,"wrong restore position");
    require(w==overflow,"unexpected reposition");
    ++sim.overflowMoves;
    if(sim.staleOverflow) sim.fail("stale");
    return true;
}
int SetTimer(HWND,UINT id,UINT delay,void*){
    if(id==99){
        ++sim.retries;
        require(delay>=350 && delay<=10000 && !closing,"retry bound");
    }
    sim.timers[id]=delay;
    sim.log<<" timer("<<id<<","<<delay<<")";
    return 1;
}
void KillTimer(HWND,UINT id){sim.timers.erase(id);}
uint64_t GetTickCount64(){return sim.now;}
DWORD GetCurrentProcessId(){return 77;}
constexpr int PROCESS_QUERY_LIMITED_INFORMATION=4096;
struct FILETIME {DWORD dwLowDateTime,dwHighDateTime;};
HANDLE OpenProcess(int access,int,DWORD){
    if(access==PROCESS_QUERY_LIMITED_INFORMATION)return sim.denied?nullptr:ids+18;
    return parentHandle;
}
bool GetProcessTimes(HANDLE h,FILETIME* born,FILETIME*,FILETIME*,FILETIME*){
    require(h==ids+18,"wrong process");
    *born={sim.birth,0};return true;
}
void OutputDebugStringW(const wchar_t*){++sim.reported;}
HANDLE OpenEventW(int,int,const wchar_t* name){
    return wcsstr(name,L".Ready")?readyHandle:wcsstr(name,L".AutoHide")?prefHandle:doneHandle;
}
HANDLE CreateEventW(void*,int,bool initial,const wchar_t*){sim.pref=initial;return prefHandle;}
void CloseHandle(HANDLE){}
bool SetEvent(HANDLE e);
void ResetEvent(HANDLE e){require(e==prefHandle,"reset");sim.pref=false;}
DWORD WaitForSingleObject(HANDLE e,int){
    if(e==doneHandle)return sim.stopEarly?WAIT_OBJECT_0:WAIT_TIMEOUT;
    if(e==parentHandle) return sim.parentDead?WAIT_OBJECT_0:WAIT_TIMEOUT;
    if(e==guardHandle) return sim.dead?WAIT_OBJECT_0:WAIT_TIMEOUT;
    require(e==prefHandle,"unknown event");return sim.pref?WAIT_OBJECT_0:WAIT_TIMEOUT;
}
template<class F> HWINEVENTHOOK SetWinEventHook(int,int,void*,F,int,int,int){if(sim.failHook)return nullptr;++sim.hookCount;return ids+17;}
void UnhookWinEvent(HWINEVENTHOOK){--sim.hookCount;}
bool PeekMessageW(MSG*,void*,int,int,int){return false;}
void DispatchMessageW(MSG*){}
DWORD MsgWaitForMultipleObjects(int,HANDLE*,int,DWORD,int);
void shellTrace(const wchar_t*){}
DWORD GetLastError(){return 0;}
bool GetExitCodeProcess(HANDLE,DWORD* code){*code=sim.exitCode;return true;}
vector<string> stages;
bool tracing=false;
void shellStage(const char* stage,DWORD code=0){
    stages.push_back(stage);
    if(tracing)cout<<sim.now<<" "<<stage<<" "<<code<<"\n";
}
bool shellFailure(const char* stage,DWORD code=0){shellStage(stage,code);return false;}
namespace shellGuard {
DWORD waitForGuard(DWORD count,HANDLE* events,DWORD budget){
    require(count==1,"guard handoff count");
    return WaitForSingleObject(*events,budget);
}
}
namespace utility {void tell(const Str&){}}
namespace trayUpdates {
    HWND receiver=nullptr;
    extern unsigned revision;
}
int DefWindowProcW(HWND,UINT,WPARAM,LPARAM){return 0;}
bool SendMessageTimeoutW(HWND w,UINT,WPARAM,LPARAM,int,UINT limit,DWORD_PTR* result){
    if(!sim.shell || !sim.task || w!=sim.task) sim.fail("owner");
    require(limit==1200,"relay timeout changed");
    ++sim.forwards; *result=!sim.rejectRelay;
    if(sim.replaceInSend)++sim.birth;
    if(sim.renewReceiver)++trayUpdates::revision;
    if(sim.retireSender)++sim.senderThread;
    return !sim.timeout;
}
unsigned trayRequest=0;
UINT GetDoubleClickTime(){return 250;}
void background(function<void()> worker){require(!sim.worker,"overlapping workers");sim.worker=std::move(worker);}
void post(HWND,function<void()> completion){
    require(!sim.completion,"overlapping completions");if(!sim.dropPost)sim.completion=std::move(completion);
}
void workOnce(){require(bool(sim.worker),"no worker");exchange(sim.worker,{})();}
void finishOnce(){require(bool(sim.completion),"no completion");exchange(sim.completion,{})();}
constexpr UINT WM_POWERBROADCAST=0x218,PBT_APMRESUMEAUTOMATIC=18;
bool placing=false,inMenu=false;
namespace displays {bool dirty=false;}
namespace preferencesWindow {bool visible(){return false;}}
void drawPanel(){}
void position();
#include "CurrentShell.inc"
Ticket menu;
void markOverflow(){
    adjustedTray={traySession::capture(),overflow,sim.overflowThread,{5,6,125,136},
        sim.overflowBounds,sim.workBounds,ids+20,sim.overflowDpi,1};
}


void position(){
    unsigned previous=appbars::generation;
    primary();
    if(sim.attached) companion::reserve();
    else {companion::unregisterBar();companion::bounds={};}
    reconcile(previous);
    ++sim.placed;
}
bool SetEvent(HANDLE e){
    if(e==prefHandle) sim.pref=true;
    else if(e==readyHandle){
        ++sim.readyCount;
        if(sim.mutation=="early-ready")sim.actual.primary=true;
        if(sim.actual.primary||!sim.actual.hide||(sim.attached&&sim.actual.second&&(!guardLink.state||guardLink.state->secondaryPending!=1))||sim.pendingHide||
           sim.parentDead||sim.stopEarly||!sim.shell||!sim.task) sim.fail("false-ready");
        if(sim.mutation=="early-ready")sim.actual.primary=false;
        replaceBar=true;taskbarAttempts=0;KillTimer(bar,99);
        trayUpdates::start();
        SetTimer(bar,17,3000,nullptr);
    }else require(e==doneHandle,"unknown signal");
    return true;
}
void relay(bool timeout){
    COPYDATASTRUCT packet;
    int prior=sim.updates,sent=sim.forwards;
    sim.timeout=timeout;
    bool available=sim.shell && sim.task;
    auto result=trayUpdates::receive(proxy,WM_COPYDATA,0,reinterpret_cast<LPARAM>(&packet));
    require(sim.forwards==sent+int(available),"proxy misroute");
    require(bool(result)==(available && !timeout),"relay result");
    require(sim.updates==prior+int(available && !timeout && trayUpdates::receiver && !closing),"cache write");
    sim.timeout=false;
}
void notify(){
    require(created(bar,taskbarCreated)==0 && sim.timers[4]==300,"TaskbarCreated handling");
}
void lose(){
    sim.shell=false;sim.task=nullptr;
    for(int i=0;i<2;i++) sim.release(i);
}
void arrive(bool visible){
    require(!sim.task,"return while live");
    sim.shell=true;
    sim.task=ids+12+(++sim.generation%2);
    sim.expected.primary=sim.actual.primary=visible;
    sim.actual.second=sim.expected.second;
    notify();
}
string nextEvent(){
    require(sim.cursor<sim.events.size(),"missing terminal event");
    auto event=sim.events[sim.cursor++];
    sim.log<<" |"<<event;
    return event;
}
// Supply events at the real guard wait boundary. Time advances only on explicit scans.
DWORD MsgWaitForMultipleObjects(int,HANDLE*,int,DWORD delay,int){
    require(++sim.waits<=256 && delay<=1250,"guard did not quiesce");
    while(true){
        auto e=nextEvent();
        if(e=="late-pair"){
            require(sim.actual.second&&sim.stallSecond&&sim.hideWrites==3,"bad fixture state");
            sim.stallSecond=false;
            // Both transitions occurred between visibility samples on a responsive shell.
            secondaryBars::shown(nullptr,EVENT_OBJECT_HIDE,secondary,OBJID_WINDOW,CHILDID_SELF,sim.secondaryThread,DWORD(sim.now-50));
            secondaryBars::shown(nullptr,EVENT_OBJECT_SHOW,secondary,OBJID_WINDOW,CHILDID_SELF,sim.secondaryThread,DWORD(sim.now-40));
            return WAIT_OBJECT_0+2;
        }
        if(e=="verify-pair"){
            require(!sim.actual.second&&!sim.actual.primary&&sim.hideWrites==4&&replaceBar,"secondary still visible after observed hide and re-show");
            continue;
        }
        if(e=="launch-burst"){
            sim.stallSecond=true;sim.actual.second=true;secondaryBars::dirty=true;
            return WAIT_OBJECT_0+2;
        }
        if(e=="pending-check"){
            require(!sim.actual.primary&&sim.actual.second&&sim.hideWrites==3&&replaceBar,"primary lost or duplicate hide");
            sim.stallSecond=false;sim.actual.second=false; // queued operation finally observed
            continue;
        }
        if(e=="scan"){
            sim.now+=delay;
            return WAIT_TIMEOUT;
        }
        if(e=="stop" || e=="parent-exit" || e=="stop-after-detach"){
            sim.parentDead=e!="stop";
            closing=true;
            appbars::cancel();appbars::refresh();
            if(e!="parent-exit"){
                ++trayRequest;trayActionBusy.cancel();
                restoreOverflow();
                companion::unregisterBar();
            }
            return e=="stop"?WAIT_OBJECT_0+1:WAIT_OBJECT_0;
        }
        if(e=="guard-exit"){sim.dead=true;throw GuardExit{};}
        if(e=="return-later") sim.returnAfter=4;
        else if(e=="reject-show-once")sim.rejectShowOnce=true;
        else if(e=="show-late")sim.delayShow=8;
        else if(e=="show-stuck")sim.delayShow=50;
        else if(e=="show-never")sim.delayShow=500;
        else if(e=="pid-reuse"){
            ++sim.birth;sim.release(0);sim.release(1);sim.actual.primary=sim.expected.primary=false;sim.actual.second=sim.expected.second=false;
        }
        else if(e=="no-force")require(sim.prefWrites<=1,"repeated preference forcing");
        else if(e=="lost") lose();
        else if(e=="shell-only"){require(!sim.task,"task still present");sim.shell=true;}
        else if(e=="return" || e=="return-hidden") arrive(e=="return");
        else if(e=="notice") notify();
        else if(e=="place"){KillTimer(bar,4);position();}
        else if(e=="attach" || e=="detach"){
            sim.attached=e=="attach";
            if(sim.attached) sim.actual.second=sim.expected.second;
            if(!sim.attached) {companion::unregisterBar();companion::bounds={};}
            else if(sim.shell) secondaryBars::shown(nullptr,EVENT_OBJECT_SHOW,secondary,0,0,0,0);
        }
        else if(e=="external-work"){
            sim.expected.work[0].right=1890;
            sim.expected.work[1].left=-1050;
            sim.nativeWork[0].right-=30;
            sim.nativeWork[1].left+=30;
            sim.work(0);sim.work(1);
        }
        else if(e=="external-on" || e=="external-off"){
            sim.expected.hide=sim.actual.hide=e=="external-on";
        }
        else if(e=="toggle"){sim.expected.hide=!sim.expected.hide;autoHide();}
        else if(e=="external-hidden" || e=="external-visible"){
            sim.expected.primary=sim.actual.primary=e=="external-visible";
        }
        else if(e=="flash") sim.actual.primary=true;
        else if(e=="hidden-check"){
            require(!sim.actual.primary && (!sim.attached || !sim.actual.second),"visible after guard scan");
        }
        else if(e=="owned-check"){
            require(sim.registered[0] && sim.reserved[0] && sim.actual.work[0].top==30 &&
                    sim.registered[1]==sim.attached && sim.reserved[1]==sim.attached &&
                    (!sim.attached || sim.actual.work[1].top==companion::monitor.top+30),"reservation missing");
        }
        else if(e=="reused-secondary"){sim.foreign=true;sim.attached=true;}
        else if(e=="overflow-open"){markOverflow();}
        else if(e=="overflow-close")restoreOverflow();
        else if(e.starts_with("overflow-change-")){
            if(e=="overflow-change-role")sim.roleChanged=true;
            else if(e=="overflow-change-bounds")++sim.overflowBounds.left;
            else if(e=="overflow-change-dpi")++sim.overflowDpi;
            else if(e=="overflow-change-thread")++sim.overflowThread;
            else if(e=="overflow-change-monitor")++sim.workBounds.right;
            else if(e=="overflow-change-ambiguous")sim.anotherOverflow=true;
            else if(e=="overflow-change-destroy")sim.missingOverflow=true;
            else throw runtime_error("unknown overflow change");
            sim.staleOverflow=true;
            // These cases still have the original PID. Invalidate by independent evidence.
            restoreOverflow();
        }
        else if(e=="no-move")require(!sim.overflowMoves&&!adjustedTray.window&&!sim.timers.count(46),"obsolete restoration");
        else if(e=="click")queueTrayClick({L"owned",traySession::capture()});
        else if(e=="double")doubleTray({L"owned",traySession::capture()});
        else if(e=="different-double")doubleTray({L"other",traySession::capture()});
        else if(e=="right")activateTray({L"owned",traySession::capture()},true);
        else if(e=="native")activateTray({});
        else if(e=="click-time"){sim.now+=250;dispatchSingleTray();}
        else if(e=="missing")sim.noTarget=true;
        else if(e=="unsupported")sim.noMenu=true;
        else if(e=="work")workOnce();
        else if(e=="finish")finishOnce();
        else if(e=="cancel")cancelTrayWork();
        else if(e=="expire"){sim.now+=3500;expireTrayGesture();}
        else if(e=="old-timer")expireTrayGesture();
        else if(e=="quiet")require(sim.actions.empty()&&!sim.presented,"obsolete presentation");
        else if(e=="one-left")require(sim.actions==vector<Str>{L"ownedL"},"primary delivery");
        else if(e=="one-double")require(sim.actions==vector<Str>{L"ownedD"},"double delivery");
        else if(e=="one-right")require(sim.actions==vector<Str>{L"ownedR"},"context delivery");
        else if(e=="idle")require(!trayActionBusy.busy()&&!sim.worker&&!sim.completion&&!queuedTray.request&&
                !sim.timers.count(37)&&!sim.timers.count(trayClickDelay),"unfinished gesture");
        else if(e=="overflow-reused"){sim.foreignOverflow=sim.staleOverflow=true;restoreOverflow();}
        else if(e=="relay" || e=="timeout") relay(e=="timeout");
        else if(e=="menu"){
            sim.menuGeneration=sim.generation; sim.menuRequest=++trayRequest;
            menu=make_shared<traySession::Request>(traySession::capture());
            require(trayActionBusy.begin(menu),"menu admission");
        }
        else if(e=="cancel-menu"){++trayRequest;trayActionBusy.cancel();}
        else if(e=="completion"){
            require(sim.menuGeneration!=0,"no outstanding menu");
            bool accepted=trayActionBusy.finish(menu);
            if(accepted && (!sim.shell || sim.menuGeneration!=sim.generation || sim.menuRequest!=trayRequest))
                sim.fail("stale");
            if(sim.shell && sim.menuGeneration==sim.generation && sim.menuRequest==trayRequest)
                require(accepted,"valid completion rejected");
        }
        else if(e=="lost-remove") sim.failRemove=true;
        else if(e=="reject-set") sim.failSet=true;
        else if(e=="allow-set") sim.failSet=false;
        else if(e=="check-placement"){
            if(!sim.reserved[0] || (sim.attached && !sim.reserved[1])) sim.fail("unplaced");
        }
        else throw runtime_error("unknown event "+e);
    }
}
struct Outcome {string issues,trace;};
void resetSession(){
    sim=World{};opt={};
    appbars::mainBar={};appbars::secondBar={};appbars::current={};
    appbars::attempts=appbars::generation=0;
    appbars::available=appbars::armed=false;
    secondaryBars::watchHidden=secondaryBars::dirty=false;secondaryBars::primaryTask=nullptr;
    trayUpdates::receiver=nullptr;trayUpdates::bound={};trayUpdates::revision=0;trayRequest=0;adjustedTray={};
    menu.reset();trayActionBusy={};trayBusy={};pendingTray={};queuedTray={};trayPopup={};clickDue=0;
    closing=replaceBar=false;
    companion::bounds={};companion::edge=-1;
    wantTaskbar=true;taskbarAttempts=0;
    releasePending=false;endingGuard=nullptr;releaseHints=releaseChecks=0;
    guardLink={};guardProcess=nullptr;recoveryBlocked=releasingShell=false;guardExits=0;
}
Outcome run(const vector<string>& events,const string& mutation=""){
    resetSession();
    sim.events=events;sim.mutation=mutation;
    for(;;){
        auto e=nextEvent();
        if(e=="start") break;
        if(e=="hidden") sim.expected.primary=sim.actual.primary=false;
        else if(e=="secondary-hidden") sim.expected.second=sim.actual.second=false;
        else if(e=="auto") sim.expected.hide=sim.actual.hide=true;
        else if(e=="single") sim.attached=false;
        else if(e=="no-hide") sim.failHide=true;
        else if(e=="hide-late")sim.delayHide=9;
        else if(e=="hide-stuck")sim.delayHide=50;
        else if(e=="no-hook")sim.failHook=true;
        else if(e=="no-secondary")sim.rejectSecond=true;
        else if(e=="no-auto")sim.rejectAuto=true;
        else if(e=="lose-init"){sim.loseDuringHide=true;sim.returnAfter=4;}
        else if(e=="stop-init")sim.stopEarly=true;
        else if(e=="retry"){
            lose();
            for(unsigned ms:{350,700,1400,2800,5600,10000,10000}){
                retryTaskbar();
                require(sim.timers[99]==ms && !explorerTaskbar(),"backoff or owner");
                sim.now+=ms;KillTimer(bar,99);
            }
        }
        else if(e=="retry-stop"){
            retryTaskbar();require(sim.timers.count(99),"retry missing");
            closing=true;KillTimer(bar,99);retryTaskbar();require(!sim.timers.count(99),"late retry");
            sim.aborted=true;break;
        }
        else if(e=="retry-ready"){arrive(true);KillTimer(bar,99);}
        else if(e=="interrupted"){sim.parentDead=true;break;}
        else if(e=="disabled"){wantTaskbar=false;retryTaskbar();require(!sim.timers.count(99),"disabled retry");sim.aborted=true;break;}
        else throw runtime_error("unknown startup event "+e);
    }
    if(!sim.aborted){
        if(!sim.parentDead) position();
        if(mutation=="register-twice"){APPBARDATA data{sizeof(data),bar}; SHAppBarMessage(ABM_NEW,&data);}
        if(mutation=="foreign") ShowWindowAsync(proxy,SW_HIDE);
        if(mutation=="old-event"){sim.staleOverflow=true;SetWindowPos(overflow,nullptr,5,6,0,0,0);}
        shellGuard::Journal journal{};
        journal.launch=appbars::probe();
        guardProcess=guardHandle;guardLink={&journal,doneHandle};
        try{
            int result=shellGuard::run(journal,parentHandle,doneHandle,readyHandle);
            sim.dead=true;
            bool failedStart=sim.failHide||sim.failHook||sim.rejectSecond||sim.rejectAuto||
                sim.loseDuringHide||sim.stopEarly||sim.pendingHide||find(events.begin(),events.end(),"hide-stuck")!=events.end();
            bool lostBeyondGrace=(!sim.task&&!sim.parentDead)||sim.pendingShow||sim.pendingHide||sim.rejectAuto;
            if(failedStart){
                require(sim.readyCount==0&&nextEvent()=="stop","failed initialization accepted");
                closing=true;companion::unregisterBar();
            }
            if(!failedStart&&!sim.parentDead)require(sim.readyCount==1,"missing readiness");
            int expected=(sim.parentDead&&!closing)?2:lostBeyondGrace||mutation=="skip-show"?3:failedStart?2:0;
            require(result==expected&&sim.hookCount==0,"guard result "+to_string(result)+" expected "+to_string(expected));
            if(lostBeyondGrace)require(sim.now<=3000,"unbounded restoration");
        }catch(const GuardExit&){
            watchdog(17);
            require(!replaceBar && !guardProcess && sim.timers[99]==350,"watchdog retry");
            closing=true;
            companion::unregisterBar();
        }
        if(sim.parentDead){
            // Model process teardown removing the dead process's appbars.
            sim.release(0);sim.release(1);
        }else{
            appbars::finalRelease(appbars::secondBar,companion::window);
            restoreShell();removeBar();appbars::finalRelease(appbars::mainBar,bar);
            if(sim.failRemove)require(sim.reported==2 && appbars::mainBar.removing &&
                appbars::secondBar.removing && sim.removes==4,"silent or unbounded removal failure");
            require(!guardProcess && !trayUpdates::receiver && !sim.timers.count(17),"live guard after shutdown");
        }
    }
    require(sim.cursor==sim.events.size(),"events after termination");
    if(mutation=="overwrite") sim.actual.hide=false;
    if(mutation=="leak-area") sim.actual.work[0].top+=30;
    if(!sim.staleOverflow && find(events.begin(),events.end(),"overflow-open")!=events.end()&&
        find(events.begin(),events.end(),"no-move")==events.end())
        require(sim.overflowMoves==1 && !adjustedTray.window,"overflow restore count");
    sim.verify();
    sim.log<<" final "<<sim.actual.primary<<sim.actual.second<<sim.actual.hide
           <<" "<<sim.generation<<" "<<sim.retries<<" "<<sim.placed<<" "<<sim.forwards<<" "<<sim.updates;
    for(auto& r:sim.actual.work) sim.log<<" ["<<r.left<<","<<r.top<<","<<r.right<<","<<r.bottom<<"]";
    string issues;
    for(auto& s:sim.errors) issues+=(issues.empty()?"":",")+s;
    return {issues.empty()?"ok":issues,sim.log.str()};
}


// OBS1 is data only. No native operations or guessed user intent during replay.
void observed(istream& input){
    int count;
    require(bool(input>>count) && count>0 && count<=1201,"observation count");
    long long previous=-1;
    int gaps=0,changes=0,unavailable=0;
    string initial,last;
    for(int i=0;i<count;i++){
        string kind;long long ms;
        require(bool(input>>kind>>ms) && ms>=previous && ms>=0,"time");
        previous=ms;
        if(kind=="G"){++gaps;continue;}
        int shell,task,shown,matches,others,unmatched,guard,hide,n;
        require(kind=="S","snapshot marker");
        require(bool(input>>shell>>task>>shown>>matches>>others>>unmatched>>guard>>hide>>n),"snapshot");
        require(n>0 && n<=64 && shell>=0 && task>=0 && matches>=0 && others>=0 && unmatched>=0 &&
            shown>=-1 && shown<=1 && guard>=-1 && guard<=1 && hide>=-1 && hide<=1 &&
            (task!=0)==(matches==1) && (!task || shell) && (shown>=0)==bool(task) && (hide>=0)==bool(task),"shell fields");
        if(!task) ++unavailable;
        map<int,string> screens;
        int primaryCount=0;
        for(int j=0;j<n;j++){
            int id,main,second,visible;
            RECT b,w;
            require(bool(input>>kind>>id>>main>>b.left>>b.top>>b.right>>b.bottom>>
                w.left>>w.top>>w.right>>w.bottom>>second>>visible) && kind=="M","monitor");
            require(id>0 && !screens.contains(id) && (main==0 || main==1) &&
                b.left<b.right && b.top<b.bottom && w.left<w.right && w.top<w.bottom &&
                b.left<=w.left && b.top<=w.top && b.right>=w.right && b.bottom>=w.bottom &&
                second>=0 && (visible==0 || (second && visible==1)),"monitor fields");
            primaryCount+=main;
            ostringstream row;
            row<<" M"<<id<<" primary="<<main<<" bounds="<<b.left<<","<<b.top<<","<<b.right<<","<<b.bottom
               <<" work="<<w.left<<","<<w.top<<","<<w.right<<","<<w.bottom<<" secondary="<<second<<"/"<<visible;
            screens[id]=row.str();
        }
        require(primaryCount==1,"primary monitor count");
        ostringstream row;
        row<<"shell="<<shell<<" task="<<task<<" visible="<<shown<<" matches="<<matches
           <<" other="<<others<<" unmatched="<<unmatched<<" event="<<guard<<" auto="<<hide;
        for(auto& entry:screens) row<<entry.second;
        if(last.empty()) initial=row.str();
        else if(last!=row.str()) ++changes;
        if(last!=row.str()) cout<<ms<<"ms "<<row.str()<<"\n";
        last=row.str();
    }
    string extra;
    require(!(input>>extra) && !last.empty(),"trailing data or no usable samples");
    cout<<"PASS passive trace parse samples="<<count-gaps<<" gaps="<<gaps<<" transitions="<<changes
        <<" unavailable="<<unavailable<<" equal-endpoints="<<(initial==last)<<" recovery=UNVERIFIED\n";
}
// No startup handshake here. Exercise the shared production component directly
// against the same fake shell ledger, including retries beyond a single trace.
void appbarChecks(){
    using namespace appbars;
    resetSession();wantTaskbar=false;
    position();
    for(int i=0;i<32;i++){notify();position();}
    require(generation==1 && sim.news==2 && sim.sets==2 && settled() && !armed,"duplicate churn");
    // Same PID and numeric HWNDs, different process creation time.
    sim.release(0);sim.release(1);++sim.birth;
    position();
    require(generation==2 && sim.news==4 && sim.removes==0 && settled(),"PID reuse");
    // New task window inside the current Explorer, old reservations still live.
    sim.task=ids+13;position();
    require(generation==3 && sim.news==6 && sim.removes==2 && sim.errors.empty(),"task rebuild");
    for(auto flag:{&sim.denied,&sim.ambiguous}){
        bool& invalid=*flag;
        invalid=true;replaceBar=true;position();
        require(!available && !replaceBar && mainBar.registered && !mainBar.placed &&
                secondBar.registered && armed && sim.news==6,"untrusted identity");
        invalid=false;position();
        require(settled() && !armed && sim.news==6,"reprobe");
    }
    resetSession();sim.rejectNew=true;position();
    require(!mainBar.registered && mainBar.removing && !settled() && sim.sets==0,"unconfirmed NEW");
    sim.rejectNew=false;position();
    require(settled() && sim.removes==2 && sim.errors.empty(),"NEW retry");
    sim.rejectQuery=true;position();
    require(!mainBar.placed && !secondBar.placed && sim.sets==2 && armed,"rejected query");
    sim.rejectQuery=false;position();
    require(settled() && !armed && sim.sets==4,"query recovery");
    sim.failRemove=true;opt.barEdge=ABE_LEFT;opt.secondEdge=ABE_RIGHT;position();
    require(mainBar.removing && secondBar.removing && sim.news==4 && armed,"removal before edge change");
    sim.failRemove=false;position();
    require(sim.news==6 && sim.errors.empty() && settled(),"edge retry");
    sim.attached=false;sim.failRemove=true;position();
    require(secondBar.removing && !secondBar.requested && armed,"detached obligation");
    sim.failRemove=false;position();
    require(settled() && !sim.registered[1] && !armed,"detach retry");

    resetSession();sim.badBounds=true;position();
    require(armed && !mainBar.placed && !secondBar.placed,"empty SETPOS result");
    sim.badBounds=false;position();
    require(settled() && !armed && sim.news==2,"invalid rectangle retry");
    resetSession();sim.changedDuringSet=true;position();
    require(armed && !settled() && !mainBar.registered && !secondBar.registered,"shell changed mid-layout");
    sim.changedDuringSet=false;position();
    require(settled() && !armed && sim.news==4 && sim.errors.empty(),"mid-layout recovery");
    resetSession();sim.failSet=true;position();
    for(unsigned delay:{300,600,1200,2400,4800}){
        require(armed && sim.timers.at(retry)==delay,"bounded delay");
        cancel();position();
    }
    require(!armed && !settled() && sim.news==2 && sim.sets==12,"retry cap");
    sim.failSet=false;notify();position();
    require(settled() && attempts==0 && !armed && sim.errors.empty(),"later recovery");
    taskbarAttempts=0;KillTimer(bar,99);
    for(int i=0;i<8;i++){retryTaskbar();require(sim.timers.count(99),"early cap");KillTimer(bar,99);}
    retryTaskbar();require(!sim.timers.count(99),"unbounded shell retries");

    resetSession();position();closing=true;sim.failRemove=true;
    companion::unregisterBar();removeBar();sim.failRemove=false;
    finalRelease(secondBar,companion::window);finalRelease(mainBar,bar);sim.verify();
    require(!mainBar.removing && !secondBar.removing && !armed && sim.errors.empty(),"final retry");
    for(int edge=0;edge<4;edge++)for(int extent:{6,30,38,60}){
        resetSession();refresh();
        auto r=secondBar.place(companion::window,companion::monitor,edge,extent);
        auto m=companion::monitor;
        require(r.left==(edge==ABE_RIGHT?m.right-extent:m.left) &&
                r.right==(edge==ABE_LEFT?m.left+extent:m.right) &&
                r.top==(edge==ABE_BOTTOM?m.bottom-extent:m.top) &&
                r.bottom==(edge==ABE_TOP?m.top+extent:m.bottom),"negative origin or scale");
        secondBar.release(companion::window);sim.verify();
        require(sim.errors.empty(),"negative-origin restoration");
    }
    cout<<"PASS identity, ownership, failure recovery, retry bounds and 16 edge/scale combinations\n";
}

void guardChecks(){
    using namespace shellGuard;
    stages.clear();
    resetSession();
    Journal s{};
    s.launch=appbars::probe();
    ++sim.birth;
    require(run(s,parentHandle,doneHandle,readyHandle)==2&&!sim.readyCount&&!sim.prefWrites&&
            !sim.hideWrites&&!sim.hookCount,"stale launch touched desktop");
    require(stages.front()=="guard.launch.identity","identity rejection stage");
    resetSession();s={};s.launch=appbars::probe();sim.dieAtHide=true;
    guardLink={&s,doneHandle};guardProcess=guardHandle;
    try{
        initialize(s,parentHandle,doneHandle);
        require(false,"startup death not injected");
    }catch(const GuardExit&){
        require(s.primary.stage==hiding&&!sim.readyCount,"unpublished pending request");
        sim.dead=true;restoreShell();sim.verify();
        require(!recoveryBlocked&&sim.errors.empty(),"died between request and confirmation");
    }
    resetSession();s={};s.launch=appbars::probe();
    require(initialize(s,parentHandle,doneHandle),"overlap startup");
    guardLink={&s,doneHandle};guardProcess=guardHandle;
    replaceBar=true;
    restoreShell(); // wait expired, writer still alive
    require(!sim.actual.primary&&!sim.actual.second&&sim.actual.hide&&recoveryBlocked&&
            !guardProcess&&guardLink.state==&s&&releasePending&&endingGuard==guardHandle&&!replaceBar,"parent raced live guard");
    require(!checkRelease(),"early ownership transfer");
    require(restore(s),"delayed independent cleanup");
    s.finished=1;sim.dead=true;
    require(checkRelease()&&!recoveryBlocked&&!releasePending&&!guardLink.state,"verified late handoff");
    bool on=false;
    require(!toggle(s,on),"preference accepted after release");
    sim.verify();require(sim.errors.empty(),"handoff cleanup");
    resetSession();position();KillTimer(bar,99);taskbarAttempts=0;
    for(int i=0;i<8;++i){
        s={};s.launch=appbars::probe();
        require(initialize(s,parentHandle,doneHandle),"crash-loop startup");
        guardLink={&s,doneHandle};guardProcess=guardHandle;replaceBar=true;
        sim.dead=true;watchdog(17);
        require(!replaceBar&&!guardProcess&&sim.actual.primary&&sim.actual.second&&!sim.actual.hide&&
            sim.timers.contains(99)==(i!=7),"repeated exit cap");
        KillTimer(bar,99);
    }
    resetSession();s={};s.launch=appbars::probe();
    sim.reshow=true;
    require(initialize(s,parentHandle,doneHandle)&&!sim.actual.primary&&!sim.actual.second&&
            sim.hideWrites==3&&restore(s)&&sim.actual.primary&&sim.actual.second,"startup re-show");
    resetSession();s={};s.launch=appbars::probe();
    sim.delayHide=12;
    require(initialize(s,parentHandle,doneHandle)&&!sim.actual.primary&&sim.now>240&&
            sim.now<=575&&restore(s)&&sim.actual.primary,"delayed startup");
    resetSession();s={};s.launch=appbars::probe();
    sim.delayHide=16;
    require(initialize(s,parentHandle,doneHandle)&&sim.hideWrites==2&&sim.now==575&&
            !sim.pendingHide&&restore(s),"last permitted hide lost its quiet confirmation");
    puts("PASS transient Explorer re-show and delayed visibility before readiness");
    resetSession();s={};s.launch=appbars::probe();
    sim.reshow=2;sim.reshowSecond=3;
    require(initialize(s,parentHandle,doneHandle)&&!sim.actual.primary&&!sim.actual.second&&
            sim.hideWrites==7&&sim.now<=560&&restore(s)&&sim.actual.primary&&sim.actual.second,
            "repeated confirmed taskbar re-shows abandoned startup");
    resetSession();s={};s.launch=appbars::probe();
    sim.reshow=100;
    require(!initialize(s,parentHandle,doneHandle)&&!sim.readyCount&&sim.now<=560&&
            sim.hideWrites<=18&&restore(s)&&sim.actual.primary&&sim.actual.second,
            "continuous re-show accepted or unbounded");
    require(stages.back()=="guard.visibility.unstable","missing re-show refusal stage");
    resetSession();s={};s.launch=appbars::probe();
    sim.delayHide=50;sim.cancelDuringHide=true;
    require(!initialize(s,parentHandle,doneHandle)&&!sim.readyCount&&sim.now<=35&&
            sim.hideWrites==2&&restore(s)&&!sim.pendingHide&&sim.actual.primary&&sim.now<900,
            "release while hide pending did not restore the observed late hide");
    require(stages.back()=="restore.late.compensated","late hide compensation missing");
    resetSession();s={};s.launch=appbars::probe();stages.clear();
    sim.delayHide=50;
    require(run(s,parentHandle,doneHandle,readyHandle)==2&&s.finished==1&&!sim.readyCount&&
            sim.hideWrites==2&&!sim.pendingHide&&sim.actual.primary&&sim.now<1500,"late hide not recovered");
    require(stages==vector<string>{"guard.initial.autohide","guard.hide.posted","guard.visibility.timeout",
            "restore.begin","restore.late.hide","restore.late.compensated","restore.confirmed"},"lost recovery reason");
    // A permanently stuck shell is not success. The guard must terminate
    // without stacked hide requests, false readiness or an unlimited retry.
    resetSession();s={};s.launch=appbars::probe();stages.clear();
    sim.delayShow=10000;sim.events={"stop"};
    require(run(s,parentHandle,doneHandle,readyHandle)==3&&s.finished==-1&&sim.pendingShow&&
            sim.now>=10000&&sim.now<10100,"permanent show was accepted or unbounded");
    resetSession();s={};s.launch=appbars::probe();stages.clear();
    sim.delayHide=10000;
    require(run(s,parentHandle,doneHandle,readyHandle)==3&&s.finished==-1&&!sim.readyCount&&
            sim.pendingHide&&sim.hideWrites==2&&sim.now>=10560&&sim.now<10600,"permanent hide guard");
    require(stages.back()=="restore.rejected","permanent pending hide incorrectly confirmed");
    guardLink={&s,doneHandle};guardProcess=guardHandle;sim.dead=true;wantTaskbar=true;
    restoreShell();retryTaskbar();
    require(stages.back()=="ui.retry.blocked"&&recoveryBlocked&&!sim.timers.count(99),"blocked retry trace");
    puts("PASS repeated confirmed re-shows, bounded refusal, cancellation during pending hide");
    resetSession();s={};s.launch=appbars::probe();
    sim.events={"lost","scan","scan","scan","scan","scan","scan"};
    require(run(s,parentHandle,doneHandle,readyHandle)==3&&s.finished==-1&&sim.cursor==7&&
            sim.now==15+3250&&!sim.hookCount,"missing shell did not exhaust");
    guardLink={&s,doneHandle};guardProcess=guardHandle;sim.dead=true;
    restoreShell();retryTaskbar();
    require(recoveryBlocked&&!sim.timers.count(99),"unverified retry");
    resetSession();s={};s.launch=appbars::probe();
    sim.events={"stop"};stages.clear();
    require(run(s,parentHandle,doneHandle,readyHandle)==0&&sim.readyCount==1&&
            s.finished==1&&!sim.hookCount,"ordinary release");
    require(stages==vector<string>{"guard.initial.autohide","guard.hide.posted","guard.ready",
            "guard.release","restore.begin","restore.confirmed"},"incorrect normal guard stage order");
    int writes=sim.prefWrites;
    guardLink={&s,doneHandle};guardProcess=guardHandle;sim.dead=true;
    restoreShell();restoreShell();
    require(writes==sim.prefWrites&&!guardProcess&&!guardLink.state,"duplicate release");
    cout<<"PASS stale launch, overlap, sealed intent, repeated exits, exhaustion and idempotent release\n";
}

void trayChecks(){
    using namespace traySession;
    auto send=[]{
        COPYDATASTRUCT packet{};
        return trayUpdates::receive(proxy,WM_COPYDATA,0,reinterpret_cast<LPARAM>(&packet));
    };
    resetSession();replaceBar=true;trayUpdates::start();
    for(int i=0;i<64;++i)notify();
    require(!trayUpdates::revision&&send()&&sim.updates==1,"duplicate shell churn");
    sim.ambiguous=true;
    require(!send()&&sim.forwards==1,"ambiguous proxy forwarded");
    sim.ambiguous=false;sim.denied=true;
    require(!send()&&sim.forwards==1,"unknown Explorer forwarded");
    sim.denied=false;
    require(!trayUpdates::receive(foreignBar,WM_COPYDATA,0,1)&&sim.forwards==1,"foreign receiver");
    sim.rejectRelay=true;require(!send()&&sim.updates==1,"rejected cache write");
    sim.rejectRelay=false;sim.timeout=true;require(!send()&&sim.updates==1,"timeout cache write");
    sim.timeout=false;sim.renewReceiver=true;require(send()&&sim.updates==1,"receiver reuse");
    sim.renewReceiver=false;sim.retireSender=true;require(send()&&sim.updates==1,"sender reuse");
    sim.retireSender=false;sim.replaceInSend=true;require(send()&&sim.updates==1,"shell turnover in send");
    resetSession();
    auto old=make_shared<Request>(capture());
    require(trayBusy.begin(old),"scan admission");
    ++appbars::generation;
    require(!trayBusy.finish(old),"generation mismatch accepted");
    auto next=make_shared<Request>(capture());
    require(trayBusy.begin(next)&&!trayBusy.finish(old)&&trayBusy.job==next,"stale worker consumed new slot");
    weak_ptr<Request> release=next;
    require(trayBusy.finish(next),"fresh completion");
    next.reset();require(release.expired(),"ticket leaked");
    resetSession();
    TrayItem owned{L"owned",capture()};
    owned.callback=ownerOf(ids+19);owned.process=owned.callback.app;
    owned.retired=make_shared<atomic<bool>>(false);
    require(targetLive(owned),"valid callback lost");
    activateTray(owned,true);*owned.retired=true;
    workOnce();finishOnce();
    require(sim.actions.empty()&&!trayActionBusy.busy(),"retired icon invoked");
    *owned.retired=false;++sim.senderThread;
    require(!targetLive(owned),"callback thread reuse");
    --sim.senderThread;++sim.birth;
    require(!targetLive(owned),"callback PID reuse");
    resetSession();activateTray({L"owned",capture()},true);
    for(int i=0;i<1000;++i)activateTray({to_wstring(i),capture()},true);
    workOnce();finishOnce();workOnce();finishOnce();
    require(sim.actions==vector<Str>{L"999R"}&&!trayActionBusy.busy()&&!sim.timers.count(37),"gesture bound");
    resetSession();activateTray({});workOnce();closing=true;cancelTrayWork();finishOnce();
    require(!sim.presented&&!trayActionBusy.busy()&&!sim.timers.count(37),"shutdown delivery");
    resetSession();activateTray({});sim.dropPost=true;workOnce();sim.now=4000;expireTrayGesture();
    require(!trayActionBusy.busy()&&!sim.presented&&!sim.timers.count(37),"dropped post");
    sim.dropPost=false;activateTray({});workOnce();finishOnce();
    require(sim.presented==1,"slot not reusable");
    cout<<"PASS relay isolation, reentrant turnover, stale scans, 1000 supersessions, shutdown and dropped post\n";
}

void synthetic(istream& input){
    appbarChecks();
    guardChecks();
    trayChecks();
    set<string> names;
    int known=0,permutations=0;
    uint64_t digest=14695981039346656037ULL;
    auto check=[&](const string& label,const string& expected,const vector<string>& events,const string& mutation=""){
        auto a=run(events,mutation),b=run(events,mutation);
        require(a.trace==b.trace && a.issues==b.issues,label+" non-repeatable");
        if(a.issues!=expected){
            cerr<<label<<" expected "<<expected<<" got "<<a.issues<<"\n";
            for(auto& e:events) cerr<<e<<" ";
            cerr<<"\n"<<a.trace<<"\n";
            throw runtime_error("unexpected outcome (review fixes too)");
        }
        for(unsigned char c:label+a.trace+a.issues){digest^=c;digest*=1099511628211ULL;}
    };
    int declared;
    require(bool(input>>declared) && declared>=1 && declared<=1000,"case count");
    string line;
    while(getline(input,line)){
        istringstream row(line);
        string name,expected,e;
        if(!(row>>name) || name.starts_with('#')) continue;
        require(names.insert(name).second && names.size()<=1000 && bool(row>>expected),"duplicate or incomplete case");
        vector<string> events;
        while(row>>e) events.push_back(e);
        require(!events.empty() && events.size()<=128,"case length");
        check(name,expected,events);
        if(expected!="ok"){++known;cout<<"EXPECTED "<<name<<" "<<expected<<"\n";}
    }
    require(names.size()==size_t(declared),"fixture count mismatch");
    // Each ordering changes when the shell can be contacted and which monitor is present.
    for(bool attach:{true,false}){
        vector<string> order{attach?"attach":"detach","return","toggle","external-work","relay"};
        sort(order.begin(),order.end());
        do{
            vector<string> events{attach?"single":"auto","start","lost"};
            events.insert(events.end(),order.begin(),order.end());
            events.insert(events.end(),{"scan","place","owned-check","hidden-check","stop"});
            check("order-"+to_string(++permutations),"ok",events);
        }while(next_permutation(order.begin(),order.end()));
    }
    require(permutations==240,"permutation coverage");
    const vector<string> clean{"start","toggle","stop"};
    check("control","ok",clean);
    for(auto [mutation,expected]:map<string,string>{{"register-twice","duplicate"},{"skip-show","visibility"},
            {"early-ready","false-ready"},{"foreign","owner"},{"old-event","stale"},{"overwrite","preference"},{"leak-area","work"}}){
        check(mutation,expected,clean,mutation);
        cout<<"DETECTED "<<mutation<<" "<<expected<<"\n";
    }
    cout<<"PASS synthetic fixtures="<<names.size()<<" clean="<<names.size()-known<<" expected-findings="<<known
        <<" permutations="<<permutations<<" replay=identical digest="<<hex<<digest<<"\n";
}
#include "cost.inc"
#include "recovery.inc"
void regression0112(){
    resetSession();tracing=true;position();
    shellGuard::Journal s{};s.launch=appbars::probe();
    guardLink={&s,doneHandle};guardProcess=guardHandle;
    sim.events={"launch-burst","late-pair","verify-pair","scan","hidden-check","stop"};
    sim.exitCode=shellGuard::run(s,parentHandle,doneHandle,readyHandle);
    require(!sim.exitCode&&!s.secondaryPending&&sim.actual.primary&&sim.actual.second&&sim.cursor==sim.events.size(),"incomplete restore");
    puts("PASS confirmed secondary hide and immediate re-show between samples, then clean release");
}
void regression0111(){
    resetSession();tracing=true;
    sim.actual.hide=sim.expected.hide=true;
    position();shellGuard::Journal s{};s.launch=appbars::probe();
    guardLink={&s,doneHandle};guardProcess=guardHandle;
    sim.events={"launch-burst","scan","scan","pending-check","scan","hidden-check","stop"};
    sim.exitCode=shellGuard::run(s,parentHandle,doneHandle,readyHandle);
    sim.dead=true;shellStage("guard.exit",sim.exitCode);
    if(sim.exitCode)watchdog(17);else restoreShell();
    require(!sim.exitCode&&!recoveryBlocked&&sim.readyCount==1&&sim.cursor==sim.events.size()&&
        sim.actual.primary&&sim.actual.second&&sim.actual.hide,"secondary timeout disabled primary replacement");
    puts("PASS 0111 secondary timeout during active replacement");
}
int main(int argc,char** argv){
    try{
        if(argc==2&&(string(argv[1])=="--idle"||string(argv[1])=="--cost"))return costs(argv[1]);
        if(argc==2&&string(argv[1])=="--recovery"){recoveryChecks();return 0;}
        if(argc==2&&string(argv[1])=="--0112"){regression0112();return 0;}
        if(argc==2&&string(argv[1])=="--0111"){regression0111();return 0;}
        require(argc==2,"provide one trace path");
        ifstream input(argv[1],ios::binary|ios::ate);
        require(input && input.tellg()>0 && input.tellg()<=4*1024*1024,"missing or oversized trace");
        input.seekg(0);
        string header;input>>header;
        if(header=="SYN1") synthetic(input);
        else if(header=="OBS1") observed(input);
        else throw runtime_error("unknown trace version");
        return 0;
    }catch(const exception& e){
        cerr<<"FAIL "<<e.what()<<"\n"<<sim.log.str()<<"\n";
        return 1;
    }
}
