#define NOMINMAX
#include <windows.h>
#include <dwmapi.h>
#include <map>
#include <cassert>
using namespace std;
// Feed the production sampler a two-display desktop. No input, system
// focus changes, real games, real accounts or live shell objects.
namespace fake {
const HMONITOR primary=(HMONITOR)1,external=(HMONITOR)2;
const HWND game=(HWND)10,launcher=(HWND)11,chat=(HWND)12,browser=(HWND)13;
RECT mainBounds{0,0,3440,1440},secondBounds{-1080,-383,0,1537};
HWND foreground=game;
bool attached=true,cloaked=false,minimized=false;
DWORD gamePid=40;
HMONITOR gameMonitor=primary;
DWORD identify(HWND w,DWORD* pid){
    *pid=w==game?gamePid:w==launcher?1:50;return 1;
}
HMONITOR monitor(HWND w){return w==game?gameMonitor:w==chat?external:primary;}
bool info(HMONITOR h,MONITORINFO* m){
    m->rcMonitor=h==primary?mainBounds:secondBounds;
    return h==primary||attached;
}
bool rect(HWND w,RECT* r){
    if(w==game)*r=gameMonitor==primary?mainBounds:secondBounds;
    else *r=w==chat?RECT{-800,0,-100,720}:RECT{50,50,1400,900};
    return true;
}
}
#define GetForegroundWindow() fake::foreground
#define GetCurrentProcessId() 1
#define GetWindowThreadProcessId(w,p) fake::identify(w,p)
#define GetWindowRect(w,r) fake::rect(w,r)
#define IsWindowVisible(w) true
#define IsZoomed(w) false
#define IsIconic(w) ((w)==fake::game&&fake::minimized)
#define GetWindowLongPtrW(w,i) 0
#define DwmGetWindowAttribute(w,i,v,z) (*(v)=DWORD(fake::cloaked),S_OK)
#define GetDesktopWindow() nullptr
#define GetShellWindow() nullptr
#define GetClassNameW(w,b,n) (wcscpy(b,L"TestClient"),10)
#define MonitorFromWindow(w,d) fake::monitor(w)
#define MonitorFromPoint(...) fake::primary
#define GetMonitorInfoW(h,m) fake::info(h,m)
#include "../source/Navigation.h"
int main(){
    using namespace navigation;
    HMONITOR a=(HMONITOR)1,b=(HMONITOR)2;
    sample();assert(hidden(a)&&!hidden(b));
    for(int i=0;i<100;i++){
        startMonitor=a;fake::foreground=fake::launcher;sample();
        assert(!hidden(a)&&!hidden(b));
        startMonitor=nullptr;sample();assert(hidden(a));
        fake::foreground=fake::chat;sample();assert(hidden(a)&&!hidden(b));
        fake::foreground=fake::browser;sample();assert(!hidden(a)&&!hidden(b));
        fake::foreground=fake::game;sample();assert(hidden(a));
    }
    fake::gameMonitor=b;sample();assert(!hidden(a)&&hidden(b));
    fake::foreground=fake::chat;fake::attached=false;sample();assert(games.empty());
    fake::attached=true;fake::foreground=fake::game;sample();assert(hidden(b));
    fake::cloaked=true;sample();assert(games.empty());fake::cloaked=false;
    sample();fake::minimized=true;sample();assert(games.empty());fake::minimized=false;
    sample();fake::foreground=fake::launcher;fake::gamePid++;sample();assert(games.empty());
    games[a]={}; // already running at startup
    assert(hidden(a)&&!hidden(b));
    startMonitor=a; // Start is now foreground, even without an external WinEvent
    assert(!hidden(a)&&!hidden(b)&&hidden(a,true,false));
    startMonitor=nullptr;
    assert(hidden(a)&&!hidden(b)); // dismiss, then interact on a different monitor
    games[b]={};startMonitor=b;
    assert(hidden(a)&&!hidden(b));
    games.erase(a);startMonitor=nullptr;
    assert(!hidden(a)&&hidden(b)&&!hidden(b,false));
    RECT screen{-1440,-240,0,2320};
    assert(covers(screen,screen,true,false));
    assert(!covers(screen,screen,true,true));
    assert(!covers({-1440,-240,0,2250},screen,false,false));
}
