#define NOMINMAX
#include <windows.h>
#include <dwmapi.h>
#include <map>
#include <cassert>
using namespace std;
#include "../source/Navigation.h"
int main(){
    using namespace navigation;
    HMONITOR a=(HMONITOR)1,b=(HMONITOR)2;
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
