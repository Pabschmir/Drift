// Local, opt-in synthetic WGC test. No caller-supplied HWND, file, device,
// microphone, display fallback, cursor, border permission request or hotkeys.
// Build as Drift.exe in a disposable folder beside the test DriftCapture.exe.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <objbase.h>
#include <atomic>
#include <string>
#include <filesystem>
#include <thread>
#include <deque>
#include <mutex>
#include <vector>
#include <functional>
#include <cstdio>
using namespace std;
#include "../../source/CapturePipe.h"

LRESULT CALLBACK fixture(HWND w,UINT message,WPARAM a,LPARAM b){
    if(message==WM_TIMER){InvalidateRect(w,nullptr,FALSE);return 0;}
    if(message==WM_PAINT){
        PAINTSTRUCT ps{};auto dc=BeginPaint(w,&ps);
        RECT bounds{};GetClientRect(w,&bounds);
        auto fill=[&](RECT r,COLORREF color){
            auto brush=CreateSolidBrush(color);FillRect(dc,&r,brush);DeleteObject(brush);
        };
        fill(bounds,RGB(14,39,67));
        int x=(GetTickCount64()/8)%500;
        fill({x,40,x+100,280},RGB(84,220,190));
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,255,255));
        const wchar_t title[]=L"Drift   /   Generated replay test";
        TextOutW(dc,26,315,title,int(size(title)-1));
        EndPaint(w,&ps);return 0;
    }
    return DefWindowProcW(w,message,a,b);
}
bool trial(HMONITOR screen,int mode){
    MONITORINFO bounds{sizeof(bounds)};
    if(!GetMonitorInfoW(screen,&bounds))return false;
    auto x=bounds.rcWork.left+12,y=bounds.rcWork.top+12;
    auto w=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"Drift.Replay.Fixture",L"",WS_POPUP,
        x,y,640,360,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!w)return false;
    ShowWindow(w,SW_SHOWNOACTIVATE);UpdateWindow(w);SetTimer(w,1,33,nullptr);
    DWORD pid=0;
    if(!GetWindowThreadProcessId(w,&pid)||pid!=GetCurrentProcessId()||
       MonitorFromWindow(w,MONITOR_DEFAULTTONULL)!=screen){DestroyWindow(w);return false;}
    auto folder=filesystem::current_path()/("generated-"+to_string(mode));
    auto utf8=folder.u8string();
    string path(utf8.begin(),utf8.end());
    string request="START\tDISPLAY\t"+to_string(uintptr_t(screen))+"\t640\t360\t30\tauto\t4\t5\t0\t0\t0\t0\t0\t0\t0\t100\t100\t2\t"+
        path+"\t0\t0\nOUTPUT \nMIC \nGROUP \nOPTIONS "+to_string(uintptr_t(w))+" "+
        to_string(pid+(mode==0?1:0))+" 0 0 0 4\nCONSENT @NONCE@ NO_MIC\n";
    capturePipe::Session s;
    atomic<bool> finished=false;
    bool ok=false,saved=false,ended=false,ready=false,resized=false,defaultBorder=false;
    thread worker([&]{
        capturePipe::Child child;
        int stats=0;
        ok=child.run(s,request,[&](string line){
            if(line=="BORDER DEFAULT")defaultBorder=true;
            if(line=="READY"){ready=true;s.enqueue("BORDERLESS 0");}
            if(line.starts_with("STAT ")&&++stats==2){
                if(mode==2)PostMessageW(w,WM_APP+1,0,0);
                else PostMessageW(w,WM_CLOSE,0,0);
            }
            if(line=="RESIZED")resized=true;
            if(line.starts_with("ENDED ")){
                ended=true;if(mode!=2&&mode!=0)s.enqueue("SAVE");
            }
            if(line=="WRITTEN"){saved=true;s.stop=true;}
            if(!line.starts_with("CLIP"))printf("%s\n",line.c_str());
        });
        finished=true;
    });
    auto start=GetTickCount64();
    while(!finished){
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_APP+1&&msg.hwnd==w)SetWindowPos(w,nullptr,0,0,560,320,SWP_NOMOVE|SWP_NOACTIVATE|SWP_NOZORDER);
            else DispatchMessageW(&msg);
        }
        if(GetTickCount64()-start>9500)s.stop=true;
        Sleep(6);
    }
    worker.join();
    if(IsWindow(w))DestroyWindow(w);
    if(mode==0)return !ok&&!ready&&!defaultBorder&&!saved;
    return ok&&ended&&ready&&defaultBorder&&(mode==2?resized:saved);
}
int main(){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpfnWndProc=fixture;
    wc.lpszClassName=L"Drift.Replay.Fixture";
    if(!RegisterClassW(&wc))return 2;
    vector<HMONITOR> screens;
    EnumDisplayMonitors(nullptr,nullptr,[](HMONITOR h,HDC,LPRECT,LPARAM p)->BOOL{
        reinterpret_cast<vector<HMONITOR>*>(p)->push_back(h);return TRUE;
    },LPARAM(&screens));
    if(screens.empty())return 3;
    printf("Displays %zu\n",screens.size());
    for(int mode=0;mode<4;mode++){
        printf("Trial %d\n",mode);
        if(!trial(screens[mode==3?screens.size()-1:0],mode))return 10+mode;
        printf("PASS trial %d\n",mode);
    }
}
