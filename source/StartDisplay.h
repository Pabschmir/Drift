#pragma once
// One decision per invocation. No previous popup, preview or dock context is a
// keyboard input. Only the explicitly chosen display identity survives a close.
namespace startDisplay {
enum Mode {Primary,Cursor,Active,Specific};
const vector<Str> modes={L"Primary monitor",L"Monitor with cursor",L"Active window monitor",L"Specific monitor"};
Str name(const displays::Screen& d,int index){
    return (d.primary?Str(L"Primary"):L"Display "+to_wstring(index+1))+L" · "+d.name;
}
Str selected(){
    auto& screens=displays::connected;
    for(int i=0;i<int(screens.size());++i)
        if(!opt.startScreen.empty()&&screens[i].key==opt.startScreen)return name(screens[i],i);
    return L"Offline · using primary";
}

HMONITOR specific(const displays::Screens& screens,const Str& key){
    if(key.empty())return nullptr;
    HMONITOR found=nullptr;
    for(auto& d:screens)if(d.key==key){
        if(found)return nullptr;
        found=d.handle;
    }
    return found;
}
struct Window {
    HMONITOR monitor{};
    bool visible=false,minimized=false,internal=false;
};
template<class Pointer,class Foreground,class Lookup>
HMONITOR keyboard(int mode,HMONITOR primary,Pointer cursor,Foreground active,Lookup lookup){
    HMONITOR choice=nullptr;
    if(mode==Cursor)choice=cursor();
    if(mode==Active){
        auto w=active();
        if(w.visible&&!w.minimized&&!w.internal)choice=w.monitor;
    }
    if(mode==Specific)choice=lookup();
    return choice?choice:primary;
}
HMONITOR keyboard(){
    return keyboard(opt.startKeyboard,navigation::primary(),[]()->HMONITOR{
        POINT pt{};
        return GetCursorPos(&pt)?MonitorFromPoint(pt,MONITOR_DEFAULTTONULL):nullptr;
    },[]()->Window{
        auto w=GetForegroundWindow();
        DWORD pid=0,cloaked=0;
        if(!w||!GetWindowThreadProcessId(w,&pid)||w==GetShellWindow()||w==GetDesktopWindow())return {};
        DwmGetWindowAttribute(w,DWMWA_CLOAKED,&cloaked,sizeof cloaked);
        return {MonitorFromWindow(w,MONITOR_DEFAULTTONULL),bool(IsWindowVisible(w)&&!cloaked),
                bool(IsIconic(w)),pid==GetCurrentProcessId()};
    },[](){
        // During the display-change debounce Windows can already have recycled
        // an HMONITOR. Resolve the saved key from the new topology in that gap.
        if(displays::dirty)return specific(displays::scan(),opt.startScreen);
        return specific(displays::connected,opt.startScreen);
    });
}
HMONITOR dockTarget(HMONITOR window,HMONITOR bound,HMONITOR primary){
    return window?window:bound?bound:primary;
}
bool same(HMONITOR next){return next&&navigation::startMonitor==next;}

struct Viewport {
    RECT screen{},area{};
    float scale=0,nativeScale=0;
    int edge=-1;
    int pixels(float n)const{return int(lround(n*scale));}
    int bottom()const{return int(area.bottom)-pixels(14);}
    int top()const{return int(area.top)+pixels(12);}
    int left()const{return int(area.left)+pixels(12);}
    int right()const{return int(area.right)-pixels(12);}
    int width(int size)const{
        int available=max(347,int((right()-left())/scale)-8);
        int base=32+clamp((int((screen.right-screen.left)/scale)-48)/105,3,7)*105;
        return clamp(base*size/100,347,available);
    }
    int defaultTop(int size)const{
        int available=int((bottom()-area.top)/scale);
        int old=pixels(clamp(available-86,356,628)*size/100);
        int centered=int(screen.top)+(int(screen.bottom-screen.top)-old)/2+pixels(52);
        return clamp(centered,top(),max(top(),bottom()-old));
    }
    int capacity(int size)const{return max(1,int(floor((bottom()-defaultTop(size))/scale)));}
    int x(int w,int placement)const{
        int end=max(left(),right()-pixels(w));
        if(!placement)return clamp(int(screen.left)+(int(screen.right-screen.left)-pixels(w))/2,left(),end);
        return placement==4?left():placement==5?end:left()+(end-left())/2;
    }
    int y(int h,int placement,int size)const{
        int end=max(top(),bottom()-pixels(h));
        if(!placement)return clamp(defaultTop(size),top(),end);
        return placement==2?top():placement==3?end:top()+(end-top())/2;
    }
};
void reserve(RECT& area,int edge,int gap){
    if(edge==ABE_LEFT)area.left+=gap;
    if(edge==ABE_RIGHT)area.right-=gap;
    if(edge==ABE_TOP)area.top+=gap;
    if(edge==ABE_BOTTOM)area.bottom-=gap;
}
Viewport fit(RECT screen,RECT work,float scale,int edge,int inset){
    RECT area{};
    if(!IntersectRect(&area,&screen,&work))area=screen;
    auto inner=area;
    reserve(inner,edge,inset);
    if(inner.right-inner.left>=128&&inner.bottom-inner.top>=128)area=inner;
    // Preserve a usable logical grid on short, high-DPI and portrait displays.
    // The margin includes rounding room when converting back to device pixels.
    float units=min({scale,(area.right-area.left)/376.f,(area.bottom-area.top)/520.f});
    return {screen,area,units>0?units:1.f,scale,edge};
}
Viewport current;
void clear(){
    navigation::startMonitor=nullptr;
    navigation::wasTucked=false;
    current={};
}
float scale(){return current.scale?current.scale:dpi;}
int pixels(float n){return int(lround(n*scale()));}
Viewport layout(){
    if(current.scale)return current;
    // The hidden renderer and layout previews can measure Start before opening it.
    return fit({0,0,screenW,screenH},desktopArea,dpi,dockScreen::secondary?-1:opt.dockEdge,dxp(56));
}
}
