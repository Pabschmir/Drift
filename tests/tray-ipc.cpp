// Test-only, same-thread WM_COPYDATA. All windows are HWND_MESSAGE children.
// No notification-area registration, Explorer lookup, UIA or input injection.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <memory>
using namespace std;
bool closing=false;
void shellTrace(const wchar_t*){}
namespace appbars {
struct Identity {
    HWND desktop{},task{};
    DWORD pid{},low{},high{};
    bool operator==(const Identity&)const=default;
};
Identity shell;
unsigned generation=1;
Identity probe(){return shell;}
DWORD owner(HWND w){DWORD pid=0;GetWindowThreadProcessId(w,&pid);return pid;}
}
#include "../source/TraySession.h"
namespace trayUpdates {
HWND receiver{};
unsigned revision{};
traySession::Scope bound;
int updates=0;
HWND explorerTaskbar(){return appbars::shell.task;}
void update(const COPYDATASTRUCT& packet){
    if(packet.cbData==32)++updates;
}
void update(const COPYDATASTRUCT& packet,const traySession::Owner&){update(packet);}
#include "CurrentRelay.inc"
}
int calls=0;
bool accept=true;
LRESULT CALLBACK target(HWND w,UINT msg,WPARAM a,LPARAM b){
    if(msg!=WM_COPYDATA)return DefWindowProcW(w,msg,a,b);
    auto packet=reinterpret_cast<COPYDATASTRUCT*>(b);
    if(!packet||packet->cbData!=32||!packet->lpData||packet->dwData!=1)return 0;
    ++calls;
    return accept;
}
HWND makeWindow(const wchar_t* name,WNDPROC handler){
    WNDCLASSW wc{};wc.lpfnWndProc=handler;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=name;
    if(!RegisterClassW(&wc))return nullptr;
    return CreateWindowExW(0,name,nullptr,0,0,0,0,0,HWND_MESSAGE,nullptr,wc.hInstance,nullptr);
}
int main(){
    HWND sink=makeWindow(L"Drift.TestOnly.Sink",target);
    HWND relay=makeWindow(L"Drift.TestOnly.Relay",trayUpdates::receive);
    if(!sink||!relay)return 1;
    appbars::shell={sink,sink,GetCurrentProcessId()};
    trayUpdates::bound=traySession::capture();trayUpdates::receiver=relay;
    BYTE mask[32]{};
    HICON icon=CreateIcon(nullptr,16,16,1,1,mask,mask);
    if(!icon)return 2;
    auto send=[&]{
        DWORD words[]={0x34753423,1,24,DWORD(HandleToLong(sink)),7,2,0,DWORD(HandleToLong(icon))};
        COPYDATASTRUCT packet{1,sizeof(words),words};
        return SendMessageW(relay,WM_COPYDATA,WPARAM(sink),LPARAM(&packet));
    };
    accept=false;
    if(send()||trayUpdates::updates||calls!=1)return 3;
    accept=true;
    for(int i=0;i<100;++i)if(!send())return 4;
    DWORD before{},after{};
    if(!GetProcessHandleCount(GetCurrentProcess(),&before))return 5;
    array<double,40> times{};
    for(auto& batch:times){
        auto start=chrono::steady_clock::now();
        for(int i=0;i<100;++i)if(!send())return 6;
        batch=chrono::duration<double,micro>(chrono::steady_clock::now()-start).count()/100;
    }
    if(!GetProcessHandleCount(GetCurrentProcess(),&after)||before!=after||calls!=4101||trayUpdates::updates!=4100)return 7;
    if(!DestroyIcon(icon)||!DestroyWindow(relay)||!DestroyWindow(sink))return 8;
    sort(times.begin(),times.end());
    printf("PASS owned local relay, 4100 accepted + 1 rejected, handles %lu -> %lu, batch mean median %.3f p95 %.3f us/message\n",
           before,after,(times[19]+times[20])/2,times[37]);
}
