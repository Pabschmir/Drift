#define NOMINMAX
#include <windows.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <cstdio>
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
bool visible=true,maximized=false;
int focusReads=0,cursorReads=0;
POINT cursor{-200,400};
bool cursorPos(POINT* p){++cursorReads;*p=cursor;return true;}
HMONITOR point(POINT pt,DWORD){return pt.x<0&&attached?external:primary;}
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
#define GetForegroundWindow() (++fake::focusReads,fake::foreground)
#define GetCurrentProcessId() 1
#define GetWindowThreadProcessId(w,p) fake::identify(w,p)
#define GetWindowRect(w,r) fake::rect(w,r)
#define IsWindowVisible(w) fake::visible
#define IsZoomed(w) fake::maximized
#define IsIconic(w) ((w)==fake::game&&fake::minimized)
#define GetWindowLongPtrW(w,i) (fake::maximized?WS_CAPTION:0)
#define DwmGetWindowAttribute(w,i,v,z) (*(v)=DWORD(fake::cloaked),S_OK)
#define GetDesktopWindow() nullptr
#define GetShellWindow() nullptr
#define GetClassNameW(w,b,n) (wcscpy(b,L"TestClient"),10)
#define MonitorFromWindow(w,d) fake::monitor(w)
#define MonitorFromPoint(...) fake::point(__VA_ARGS__)
#define GetCursorPos(p) fake::cursorPos(p)
#define GetMonitorInfoW(h,m) fake::info(h,m)
#include "../source/Navigation.h"
using Str=wstring;
struct Options{int startKeyboard=0,dockEdge=ABE_BOTTOM;Str startScreen;}opt;
namespace displays {
struct Screen{Str key,name;bool primary;HMONITOR handle;};
using Screens=vector<Screen>;
Screens connected{{L"First",L"Studio",true,fake::primary},{L"Second",L"Game",false,fake::external}};
bool dirty=false;
Screens scan(){auto copy=connected;if(!fake::attached)copy.pop_back();return copy;}
}
namespace dockScreen {bool secondary=false;}
int screenW=3440,screenH=1440;
RECT desktopArea{0,0,3440,1440};
float dpi=1;
int dxp(int x){return x;}
#include "../source/StartDisplay.h"
#ifdef DRIFT_TEST_START_ENTRY
// Run the real invocation functions, with the popup sink and current dock
// supplied by this private fixture. The native host suite tests the real scopes.
constexpr int START_APPS=1;
int panel=0;
HWND pop=fake::launcher,dock=fake::browser;
namespace outputs {
    struct Surface{};
    HMONITOR bound=fake::primary;
    HMONITOR monitor(){return bound;}
    struct Scope{
        HMONITOR before=bound;
        explicit Scope(Surface*){bound=fake::primary;}
        ~Scope(){bound=before;}
    };
}
void hidePanel(){panel=0;startDisplay::clear();}
void showPanel(int type,int widget,bool nested,HMONITOR target){
    assert(type==START_APPS&&widget==-1&&!nested&&outputs::bound==fake::primary);
    bool same=panel==START_APPS&&startDisplay::same(target);
    hidePanel();
    if(!same){panel=type;navigation::startMonitor=target;}
}
#include "StartEntry.inc"
void dispatchCases(){
    auto a=fake::primary,b=fake::external;
    fake::foreground=fake::chat;opt.startKeyboard=startDisplay::Primary;
    showStart();assert(navigation::startMonitor==a);
    dock=fake::chat;outputs::bound=b;
    showDockStart();assert(navigation::startMonitor==b&&outputs::bound==b);
    showStart();assert(navigation::startMonitor==a);
    showStart();assert(!navigation::startMonitor);
    outputs::bound=a;showDockStart();assert(navigation::startMonitor==b);
    hidePanel();showStart();assert(navigation::startMonitor==a);
    hidePanel();opt.startKeyboard=startDisplay::Active;
    showStart();assert(navigation::startMonitor==b);
    fake::foreground=pop;showStart();assert(!navigation::startMonitor);
    fake::foreground=fake::chat;dock=fake::browser;
    showDockStart();assert(navigation::startMonitor==a);
    hidePanel();opt.startKeyboard=startDisplay::Primary;
    puts("PASS Host Start entry points, live dock HWND priority, toggles, retargeting and no secondary inheritance");
}
#endif
void targetCases(){
    namespace sd=startDisplay;
    auto a=fake::primary,b=fake::external;
    fake::gameMonitor=b;
    for(int i=0;i<100;++i){
        fake::foreground=fake::chat;
        fake::cursor={-50,60};
        opt.startKeyboard=sd::Primary;
        fake::cursorReads=fake::focusReads=0;
        assert(sd::keyboard()==a);
        assert(sd::dockTarget(b,a,a)==b);
        navigation::startMonitor=b;navigation::wasTucked=true;
        sd::current=sd::fit(fake::secondBounds,fake::secondBounds,1.5f,ABE_LEFT,84);
        assert(sd::keyboard()==a&&!sd::same(a)&&sd::same(b));
        sd::clear();
        assert(!navigation::startMonitor&&!navigation::wasTucked&&!sd::current.scale);
        assert(sd::keyboard()==a&&fake::cursorReads==0&&fake::focusReads==0);
        opt.startKeyboard=sd::Cursor;
        assert(sd::keyboard()==b&&fake::focusReads==0);
        fake::cursor={25,60};assert(sd::keyboard()==a);
        opt.startKeyboard=sd::Active;
        assert(sd::keyboard()==b);
        fake::foreground=fake::browser;assert(sd::keyboard()==a);
        fake::foreground=fake::launcher;assert(sd::keyboard()==a);
        fake::foreground=fake::game;
        fake::minimized=true;assert(sd::keyboard()==a);fake::minimized=false;
        fake::cloaked=true;assert(sd::keyboard()==a);fake::cloaked=false;
        fake::visible=false;assert(sd::keyboard()==a);fake::visible=true;
        fake::maximized=true;navigation::sample();assert(!navigation::hidden(b)&&sd::keyboard()==b);
        opt.startKeyboard=sd::Primary;assert(sd::keyboard()==a);
        fake::maximized=false;navigation::sample();assert(navigation::hidden(b)&&sd::keyboard()==a);
        navigation::startMonitor=sd::keyboard();assert(navigation::hidden(b));
        opt.startKeyboard=sd::Active;navigation::startMonitor=sd::keyboard();
        assert(navigation::startMonitor==b&&!navigation::hidden(b)&&navigation::hidden(b,true,false));
        sd::clear();assert(navigation::hidden(b));
        navigation::games.clear();
        opt.startKeyboard=sd::Specific;opt.startScreen=L"Second";
        assert(sd::keyboard()==b);
        displays::dirty=true;fake::attached=false;assert(sd::keyboard()==a);
        fake::attached=true;assert(sd::keyboard()==b);
        displays::dirty=false;opt.startScreen=L"missing";assert(sd::keyboard()==a);
    }
    fake::gameMonitor=a;fake::foreground=fake::game;
}
int main(){
    using namespace navigation;
#ifdef DRIFT_TEST_START_ENTRY
    dispatchCases();
#endif
    targetCases();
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
    puts("PASS 100 Start routing cycles, focus changes, minimized, cloaked, maximized, fullscreen, cursor, reconnect and per-monitor coverage");
}
