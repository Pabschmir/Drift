// Passive snapshots only. Emit small process-local ordinals, never handles or PIDs.
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <utility>
#include <vector>

using Key = std::pair<DWORD,HWND>;
static std::map<Key,int> keys;
static int token(HWND w,DWORD pid){
    if(!w || !pid) return 0;
    return keys.try_emplace({pid,w},int(keys.size()+1)).first->second;
}
static DWORD owner(HWND w){
    DWORD pid=0;
    if(w) GetWindowThreadProcessId(w,&pid);
    return pid;
}
struct Screen { HMONITOR handle; MONITORINFO info; int token; int secondary=0,visible=0; };
static BOOL CALLBACK collect(HMONITOR h,HDC,LPRECT,LPARAM data){
    static std::map<HMONITOR,int> ids;
    MONITORINFO info{sizeof(info)};
    if(!GetMonitorInfoW(h,&info)) return FALSE;
    auto id=ids.try_emplace(h,int(ids.size()+1)).first->second;
    reinterpret_cast<std::vector<Screen>*>(data)->push_back({h,info,id});
    return TRUE;
}
static bool sample(ULONGLONG start){
    auto shell=GetShellWindow();
    DWORD pid=owner(shell);
    std::vector<Screen> screens;
    if(!EnumDisplayMonitors(nullptr,nullptr,collect,reinterpret_cast<LPARAM>(&screens)) ||
       screens.empty() || screens.size()>64) return false;
    HWND task=nullptr;
    int matches=0,other=0,unmatched=0;
    for(HWND w=nullptr;(w=FindWindowExW(nullptr,w,L"Shell_TrayWnd",nullptr));){
        if(pid && owner(w)==pid){task=w; ++matches;}
        else ++other;
    }
    for(HWND w=nullptr;(w=FindWindowExW(nullptr,w,L"Shell_SecondaryTrayWnd",nullptr));){
        const auto display=MonitorFromWindow(w,MONITOR_DEFAULTTONULL);
        bool found=false;
        if(pid && owner(w)==pid) for(auto& s:screens) if(display==s.handle){
            s.secondary=token(w,pid);
            s.visible=IsWindowVisible(w)!=FALSE;
            found=true;
            break;
        }
        if(!found) ++unmatched;
    }
    if(matches!=1) task=nullptr;
    int hide=-1;
    if(task && owner(task)==pid){
        APPBARDATA ab{sizeof(ab)};
        ab.hWnd=task;
        // The only shell call is a query. Zero may also mean query failure.
        hide=(SHAppBarMessage(ABM_GETSTATE,&ab)&ABS_AUTOHIDE)!=0;
    }
    // A release event is only a hint. Do not signal it or retain a reference.
    int guard=-1;
    if(auto drift=FindWindowExW(nullptr,nullptr,L"Drift.NativePreview.01",nullptr)){
        wchar_t name[64]{};
        swprintf(name,64,L"Local\\Drift.Shell.%lu",owner(drift));
        if(auto event=OpenEventW(SYNCHRONIZE,FALSE,name)){
            guard=1;
            CloseHandle(event);
        }else if(GetLastError()==ERROR_FILE_NOT_FOUND) guard=0;
    }
    // A changing shell during enumeration invalidates this snapshot.
    if(GetShellWindow()!=shell || owner(shell)!=pid || (task && owner(task)!=pid)) return false;
    printf("S %llu %d %d %d %d %d %d %d %d %zu\n",
        GetTickCount64()-start,token(shell,pid),token(task,pid),task?int(IsWindowVisible(task)!=FALSE):-1,
        matches,other,unmatched,guard,hide,screens.size());
    for(auto& s:screens){
        RECT b=s.info.rcMonitor,r=s.info.rcWork;
        printf("M %d %d %ld %ld %ld %ld %ld %ld %ld %ld %d %d\n",
            s.token,int((s.info.dwFlags&MONITORINFOF_PRIMARY)!=0),
            b.left,b.top,b.right,b.bottom,r.left,r.top,r.right,r.bottom,s.secondary,s.visible);
    }
    fflush(stdout);
    return true;
}
int main(int argc,char** argv){
    if(argc!=2) return 2;
    char* end=nullptr;
    long seconds=strtol(argv[1],&end,10);
    if(*end || seconds<1 || seconds>600) return 2;
    // Coordinate awareness affects only this observer thread.
    if(!SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)) return 3;
    auto start=GetTickCount64();
    printf("OBS1 %ld\n",seconds*2+1);
    for(long i=0;i<=seconds*2;i++){
        auto now=GetTickCount64(),due=start+500*i;
        if(due>now) Sleep(DWORD(due-now));
        if(!sample(start)) printf("G %llu\n",GetTickCount64()-start);
    }
}
