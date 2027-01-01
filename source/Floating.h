#pragma once
#include "Studio.h"
namespace floating {
void snapTo(HWND,RECT&);
bool editingDesktop=false;
void changeEdit(bool);
// A temporary alignment guide exists only during a desktop widget drag.
namespace guide {
HWND wnd=nullptr;Panel grid;HMONITOR screen=nullptr;
void close(){grid={};if(wnd)DestroyWindow(exchange(wnd,nullptr));screen=nullptr;}
void show(HWND owner,const RECT& r){
    if(test)return;
    auto m=MonitorFromRect(&r,MONITOR_DEFAULTTONEAREST);if(screen==m&&wnd)return;
    close();MONITORINFO info{sizeof(info)};if(!GetMonitorInfoW(m,&info))return;
    auto a=info.rcWork;int w=a.right-a.left,h=a.bottom-a.top;
    if(w<=0||h<=0||w>8192||h>8192)return;
    wnd=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_NOREDIRECTIONBITMAP,L"STATIC",L"Drift grid",WS_POPUP|WS_DISABLED,a.left,a.top,w,h,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!wnd)return;
    screen=m;grid.attach(wnd);grid.draw(w/dpi,h/dpi,[&](Paint& p){
        int step=max(1,px(24));
        for(int x=0;x<w;x+=step)p.box(x/dpi,0,1,h/dpi,0,accent,.16f);
        for(int y=0;y<h;y+=step)p.box(0,y/dpi,w/dpi,1,0,accent,.16f);
    });
    comp->Commit();SetWindowPos(wnd,owner,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE|SWP_SHOWWINDOW);
}
}
void alignGrid(RECT& r){
    MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromRect(&r,MONITOR_DEFAULTTONEAREST),&mi);
    int step=max(1,px(24));
    auto delta=[&](LONG n){return LONG(round(double(n)/step))*step-n;};
    OffsetRect(&r,delta(r.left-mi.rcWork.left),delta(r.top-mi.rcWork.top));
}
// Separate composition targets keep pinned views alive when Start or a flyout closes.
struct View {
    PanelType type;
    PCWSTR title;
    HWND win=nullptr;
    Panel surface;
    bool desktop=false;
    void layer(bool on){
        desktop=on;store(L"Desktop",on);
        if(!win)return;
        if(on){pinned=false;store(L"Pinned",0);input(false);}
        auto ex=GetWindowLongPtrW(win,GWL_EXSTYLE)&~LONG_PTR(WS_EX_TOOLWINDOW|WS_EX_APPWINDOW|WS_EX_NOACTIVATE);
        SetWindowLongPtrW(win,GWL_EXSTYLE,ex|(on?(WS_EX_TOOLWINDOW|(editingDesktop?0:WS_EX_NOACTIVATE)):WS_EX_APPWINDOW));
        SetWindowPos(win,on?(editingDesktop?HWND_TOPMOST:HWND_BOTTOM):HWND_NOTOPMOST,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE|SWP_FRAMECHANGED);
        paint();
    }
    bool slowVisual=false,pinned=false,collapsed=false,hovering=false,through=false;
    float scale=1;
    int opacity=100;
    int total()const{return collapsed?36:36+height();}
    int pixels(int n)const{return px(n*scale);}
    void resize(){
        SetWindowPos(win,nullptr,0,0,pixels(width()),pixels(total()),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
        paint();
    }
    void input(bool pass){
        if(!win||through==pass)return;
        auto flags=GetWindowLongPtrW(win,GWL_EXSTYLE);
        if(pass){
            if(!pinned)pin();
            SetWindowLongPtrW(win,GWL_EXSTYLE,flags|WS_EX_TRANSPARENT|WS_EX_LAYERED);
            SetLayeredWindowAttributes(win,0,255,LWA_ALPHA);
        }else SetWindowLongPtrW(win,GWL_EXSTYLE,flags&~(WS_EX_TRANSPARENT|WS_EX_LAYERED));
        through=pass;hovering=false;paint();
    }
    void options(){
        int n=choose({L"Opacity 100%",L"Opacity 85%",L"Opacity 70%",L"Reset size",L"Pin & click through · reopen to undo",desktop?L"Return to floating":L"Place on desktop",editingDesktop?L"Finish desktop editing":L"Edit desktop grid"},L"");
        if(n<0||!win)return;
        if(n<3){opacity=100-n*15;store(L"Opacity",opacity);paint();}
        if(n==3){scale=1;lyricW=422;lyricH=414;store(L"Scale",100);store(L"Width",422);store(L"Height",414);resize();}
        if(n==4)input(true);
        if(n==5)layer(!desktop);
        if(n==6){if(!desktop)layer(true);changeEdit(!editingDesktop);}
    }
    int month=0,day=0,scroll=0;
    int lyricW=422,lyricH=414;
    int width()const{return type==LYRICVIEW?lyricW:344;}
    int height()const{if(type>=SHELFVIEW)return studio::height(type);return type==PLAYER?mini::playerHeight(true):type==COUNTDOWN?242:type==SPEEDVIEW?216:type==LYRICVIEW?lyricH:type==QRVIEW?366:type==CALENDAR?450:466;}
    Str key()const{return Str(L"Floating-")+title;}
    void store(PCWSTR name,int value){
        if(!test)WritePrivateProfileStringW(key().c_str(),name,to_wstring(value).c_str(),settings.c_str());
    }
    Str agendaDate;vector<ui::Event> eventsCache;vector<int> notesCache;
    struct Dates {
        View& v;
        int savedHeight;
        void exchangeDates(){swap(monthDelta,v.month);swap(chosenDay,v.day);swap(agendaScroll,v.scroll);swap(agendaDay,v.agendaDate);swap(appointments,v.eventsCache);swap(appointmentNote,v.notesCache);}
        explicit Dates(View& item):v(item),savedHeight(popHeight){exchangeDates();popHeight=v.height();}
        ~Dates(){exchangeDates();popHeight=savedHeight;}
    };
    void paint(){
        if(!win||closing||!surface.visual||IsIconic(win))return;
        surface.draw(width(),total(),[&](Paint& p){
            p.area=personal::Widgets;
            MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mi);
            p.light=type!=PLAYER&&plusui::isLight(!(mi.dwFlags&MONITORINFOF_PRIMARY));
            p.surfaceOpacity=opacity*.01f;
            p.glass(1,1,width()-2,total()-2,18,.975f);p.joined=true;
            p.text(title,16,1,width()/2-38,33,13,white,false,true);
            for(int k=-2;k<=2;k++)p.box(width()/2+6*k,16,3,3,1.5f,dim,.65f);
            if(desktop&&editingDesktop){
                for(int col=12;col<width();col+=24)p.box(col,33,3,3,1,accent);
                p.box(2,2,width()-4,3,1,accent);
            }
            if(hovering||pinned||collapsed||desktop){
            p.glyph(0xE712,width()-125,18,15,dim);
            if(pinned)p.box(width()-105,5,61,26,8,accent,.18f);
            p.text(desktop?(editingDesktop?L"Done":L"Edit"):pinned?L"Unpin":L"Pin",width()-105,5,61,26,12,pinned?accent:dim,true,true);
            p.glyph(0xE711,width()-23,18,12,dim);
            }
            if(collapsed)return;
            p.box(16,35,width()-32,1,0,white,.075f);
            if(hovering)p.glyph(0xe784,width()-12,total()-12,10,dim);
            D2D1::Matrix3x2F original;p.dc->GetTransform(&original);
            p.dc->SetTransform(D2D1::Matrix3x2F::Translation(0,36)*original);
            if(type>=SHELFVIEW)studio::paint(p,type,scroll);
            else if(type==PLAYER)mini::paint(p,true);
            else if(type==LYRICVIEW)lyrics::paint(p,0,true,width(),height());
            else if(type==COUNTDOWN||type==SPEEDVIEW||type==QRVIEW)extras::paint(p,type,height());
            else if(type==FORECAST)forecastPanel(p);
            else{
                Dates scope(*this);p.glass(1,1,342,height()-2,17,.94f);calendar(p);
            }
        },scale);
        check(comp->Commit());
    }
    void pin(){
        if(desktop)layer(false);
        if(SetWindowPos(win,pinned?HWND_NOTOPMOST:HWND_TOPMOST,0,0,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOMOVE)){
            pinned=!pinned;store(L"Pinned",pinned);paint();
        }
    }
    static LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp)try{
        auto v=reinterpret_cast<View*>(GetWindowLongPtrW(w,GWLP_USERDATA));
        if(msg==WM_NCCREATE){
            v=static_cast<View*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
            SetWindowLongPtrW(w,GWLP_USERDATA,LONG_PTR(v));
        }
        if(!v)return DefWindowProcW(w,msg,wp,lp);
        if(msg==WM_NCCALCSIZE)return 0;
        if(msg==WM_NCHITTEST&&v->through)return HTTRANSPARENT;
        if(v->desktop&&!editingDesktop){
            if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
            if(msg==WM_WINDOWPOSCHANGING){
                auto pos=reinterpret_cast<WINDOWPOS*>(lp);
                if(!(pos->flags&SWP_NOZORDER))pos->hwndInsertAfter=HWND_BOTTOM;
                pos->flags|=SWP_NOACTIVATE;
            }
            if(msg==WM_NCHITTEST)return HTCLIENT;
        }
        if((msg==WM_EXITSIZEMOVE||msg==WM_CANCELMODE||msg==WM_NCDESTROY)&&guide::wnd)guide::close();
        if(msg==WM_MOVING&&v->desktop&&editingDesktop){
            auto& r=*reinterpret_cast<RECT*>(lp);
            if(GetKeyState(VK_MENU)<0)guide::close();else{guide::show(w,r);alignGrid(r);}
            return TRUE;
        }
        if(msg==WM_MOVING&&plusui::snap){snapTo(w,*reinterpret_cast<RECT*>(lp));return TRUE;}
        if(msg==WM_MOUSEMOVE&&!v->hovering){
            v->hovering=true;TRACKMOUSEEVENT e{sizeof(e),TME_LEAVE,w,0};TrackMouseEvent(&e);v->paint();
        }
        if(msg==WM_MOUSELEAVE){v->hovering=false;v->paint();}
        if(v->collapsed&&msg==WM_NCHITTEST)return HTCLIENT;
        if(v->type!=LYRICVIEW){
            if(msg==WM_NCHITTEST){
                RECT r;GetWindowRect(w,&r);
                return GET_X_LPARAM(lp)>=r.right-px(20)&&GET_Y_LPARAM(lp)>=r.bottom-px(20)?HTBOTTOMRIGHT:HTCLIENT;
            }
            if(msg==WM_SIZING){
                auto& r=*reinterpret_cast<RECT*>(lp);
                float k=clamp((r.right-r.left)/(344*dpi),.75f,2.f);
                r.right=r.left+px(344*k);r.bottom=r.top+px(v->total()*k);return TRUE;
            }
            if(msg==WM_SIZE&&wp!=SIZE_MINIMIZED&&v->win){
                v->scale=clamp(LOWORD(lp)/(344*dpi),.75f,2.f);v->paint();return 0;
            }
            if(msg==WM_EXITSIZEMOVE)v->store(L"Scale",int(lround(v->scale*100)));
        }
        if(v->type==LYRICVIEW&&!v->collapsed){
            if(msg==WM_GETMINMAXINFO){
                reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize={px(344),px(282)};return 0;
            }
            if(msg==WM_NCHITTEST){
                RECT r{};GetWindowRect(w,&r);
                int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp),b=px(6);
                bool l=x<r.left+b,rgt=x>=r.right-b;
                if(x>=r.right-px(22)&&y>=r.bottom-px(22))return HTBOTTOMRIGHT;
                if(y<r.top+b)return l?HTTOPLEFT:rgt?HTTOPRIGHT:HTTOP;
                if(y>=r.bottom-b)return l?HTBOTTOMLEFT:rgt?HTBOTTOMRIGHT:HTBOTTOM;
                return l?HTLEFT:rgt?HTRIGHT:HTCLIENT;
            }
            if(msg==WM_SIZE&&wp!=SIZE_MINIMIZED){
                v->lyricW=max(344,int(lround(LOWORD(lp)/dpi)));
                v->lyricH=max(246,int(lround(HIWORD(lp)/dpi))-36);
                v->paint();return 0;
            }
            if(msg==WM_EXITSIZEMOVE){v->store(L"Width",v->width());v->store(L"Height",v->height());}
        }
        int x=int(GET_X_LPARAM(lp)/(dpi*v->scale)),y=int(GET_Y_LPARAM(lp)/(dpi*v->scale))-36;
        if(msg==WM_LBUTTONDBLCLK&&y<0&&x<v->width()-142){v->collapsed=!v->collapsed;v->resize();return 0;}
        if(msg==WM_RBUTTONUP&&y<0){v->options();return 0;}
        if(msg==WM_KEYDOWN&&wp==VK_ESCAPE&&editingDesktop){changeEdit(false);return 0;}
        if(msg==WM_CLOSE||(msg==WM_KEYDOWN&&wp==VK_ESCAPE)){v->store(L"Desktop",0);DestroyWindow(w);return 0;}
        if(msg==WM_NCDESTROY){
            if(v->type==VISUALVIEW)studio::releaseMeter();
            v->surface={};v->win=nullptr;SetWindowLongPtrW(w,GWLP_USERDATA,0);
            if((v->type==PLAYER||v->type==LYRICVIEW)&&!test&&!closing)mini::updateMeter();
        }
        if(msg==WM_MOUSEWHEEL&&(v->type==LYRICVIEW||(v->type==PLAYER&&lyrics::detached))){
            lyrics::scroll(GET_WHEEL_DELTA_WPARAM(wp)>0?-1:1);v->paint();return 0;
        }
        if(msg==WM_DROPFILES&&v->type==SHELFVIEW){studio::drop(HDROP(wp));v->scroll=0;v->paint();return 0;}
        if(msg==WM_MOUSEWHEEL&&(v->type==CALENDAR||v->type==SHELFVIEW||v->type==DEVICEVIEW)){
            v->scroll=max(0,v->scroll+(GET_WHEEL_DELTA_WPARAM(wp)<0?1:-1));v->paint();return 0;
        }
        if(msg==WM_SIZE&&v->type==FORECAST&&wp!=SIZE_MINIMIZED&&v->win==w)v->paint();
        if(msg==WM_TIMER){
            if(v->type==COUNTDOWN&&(!plusui::due||plusui::shutdownDue)){DestroyWindow(w);return 0;}
            bool idle=IsIconic(w)||v->collapsed||!IsWindowVisible(w)||(plusui::conserve()&&(v->type==VISUALVIEW||v->type==GAMEVIEW||v->type==DEVICEVIEW));
            if(v->type==VISUALVIEW&&idle!=v->slowVisual){
                SetTimer(w,1,idle?500:45,nullptr);
                v->slowVisual=idle;
            }
            if(idle)return 0;
            if(v->type>=SHELFVIEW)studio::tick(v->type);
            v->paint();return 0;
        }
        if(msg==WM_EXITSIZEMOVE){
            RECT r;GetWindowRect(w,&r);v->store(L"X",r.left);v->store(L"Y",r.top);
        }
        if(v->type==PLAYER&&mini::held){
            if(msg==WM_MOUSEMOVE&&GetCapture()==w){mini::slide(x);v->paint();return 0;}
            if(msg==WM_LBUTTONUP||msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE){
                mini::release(msg!=WM_LBUTTONUP);if(GetCapture()==w)ReleaseCapture();v->paint();return 0;
            }
        }
        if(msg==WM_LBUTTONDOWN){
            if(y<0){
                if(x>=v->width()-40){v->store(L"Desktop",0);DestroyWindow(w);}
                else if(x>=v->width()-109){if(v->desktop)changeEdit(!editingDesktop);else v->pin();}
                else if(x>=v->width()-142)v->options();
                else if(!v->desktop||editingDesktop)SendMessageW(w,WM_NCLBUTTONDOWN,HTCAPTION,0);
            }else if(v->type>=SHELFVIEW)studio::click(w,v->type,v->scroll,x,y);
            else if(v->type==PLAYER){
                auto old=v->height();
                if(mini::hit(x,y)!=9)mini::clickAt(x,y,w);
                if(v->height()!=old){
                    RECT r;GetWindowRect(w,&r);MONITORINFO mi{sizeof(mi)};
                    GetMonitorInfoW(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&mi);
                    int h=v->pixels(v->total());
                    SetWindowPos(w,nullptr,r.left,max(mi.rcWork.top,min(r.top,mi.rcWork.bottom-h)),v->pixels(344),h,SWP_NOZORDER|SWP_NOACTIVATE);
                }
            }
            else if(v->type==LYRICVIEW){lyrics::click(x,y,v->width(),v->height());}
            else if(v->type==QRVIEW){if(y>=320)extras::copyQR(w);}
            else if(v->type==COUNTDOWN){if(y>=194){plusui::due=0;KillTimer(bar,104);DestroyWindow(w);return 0;}}
            else if(v->type==SPEEDVIEW){if(y>=166)extras::speed();}
            else if(v->type==FORECAST)forecastClick(x,y);
            else if(y<78)openPrefs(3);
            else {Dates scope(*v);monthClick(x,y,false);}
            v->paint();return 0;
        }
        return DefWindowProcW(w,msg,wp,lp);
    }catch(...){PostMessageW(w,WM_CLOSE,0,0);return 0;}
    void show(){
        if(win){if(desktop&&!editingDesktop)changeEdit(true);input(false);if(collapsed){collapsed=false;resize();}paint();if(!test){ShowWindow(win,SW_RESTORE);SetForegroundWindow(win);}return;}
        auto inst=GetModuleHandleW(nullptr);
        WNDCLASSW wc{};wc.style=CS_DBLCLKS;wc.lpfnWndProc=proc;wc.hInstance=inst;wc.lpszClassName=L"Drift.FloatingWidget";
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(101));RegisterClassW(&wc);
        auto get=[&](PCWSTR name,int fallback){return test?fallback:int(GetPrivateProfileIntW(key().c_str(),name,fallback,settings.c_str()));};
        slowVisual=collapsed=hovering=through=false;
        scale=type==LYRICVIEW?1:clamp(get(L"Scale",100),75,200)*.01f;
        opacity=clamp(get(L"Opacity",100),70,100);
        desktop=get(L"Desktop",0)!=0;pinned=!desktop&&get(L"Pinned",0)!=0;POINT pt{};GetCursorPos(&pt);
        if(type==LYRICVIEW){
            lyricW=clamp(get(L"Width",422),344,8192);lyricH=clamp(get(L"Height",414),246,8192);
        }
        int x=get(L"X",pt.x-px(width()/2)),y=get(L"Y",pt.y-px(22)),w=pixels(width()),h=pixels(total());
        // A popup near a monitor seam may extend across it. Choose the invoking
        // monitor on first open, then respect a saved position if still attached.
        POINT anchor{x,y};
        if(type==FORECAST&&(get(L"X",INT_MAX)==INT_MAX||!MonitorFromPoint(anchor,MONITOR_DEFAULTTONULL)))anchor=pt;
        MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromPoint(anchor,MONITOR_DEFAULTTONEAREST),&mi);
        auto r=mi.rcWork;
        if(type==LYRICVIEW){w=min(w,int(r.right-r.left));h=min(h,int(r.bottom-r.top));}
        if(type!=LYRICVIEW){
            scale=min({scale,(r.right-r.left)/(344*dpi),(r.bottom-r.top)/(total()*dpi)});
            w=pixels(width());h=pixels(total());
        }
        x=clamp(x,int(r.left),max(int(r.left),int(r.right)-w));
        y=clamp(y,int(r.top),max(int(r.top),int(r.bottom)-h));
        win=CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP|WS_EX_APPWINDOW|(pinned?WS_EX_TOPMOST:0),wc.lpszClassName,title,
            WS_POPUP|WS_THICKFRAME,x,y,w,h,nullptr,nullptr,inst,this);
        if(!win)return;
        if(type==SHELFVIEW)DragAcceptFiles(win,TRUE);
        if(!test&&type>=SHELFVIEW)studio::tick(type,true);
        surface.attach(win);paint();
        if(test)return;
        if(type==PLAYER)mini::start();
        else if(type>=SHELFVIEW)SetTimer(win,1,type==VISUALVIEW?45:type==GAMEVIEW?1500:type==DEVICEVIEW?1000:type==SHELFVIEW?2000:500,nullptr);
        else if(type!=QRVIEW&&type!=FORECAST)SetTimer(win,1,type==CALENDAR?10000:type==LYRICVIEW||type==COUNTDOWN?1000:250,nullptr);
        if(desktop){layer(true);ShowWindow(win,SW_SHOWNOACTIVATE);}
        else{ShowWindow(win,SW_SHOW);SetForegroundWindow(win);}
    }
};
View player{PLAYER,L"Media player"},forecast{FORECAST,L"Weather"},dates{CALENDAR,L"Calendar"};
View timer{COUNTDOWN,L"Timer"},speed{SPEEDVIEW,L"Network speed"},qr{QRVIEW,L"QR code"},words{LYRICVIEW,L"Lyrics"};
View shelf{SHELFVIEW,L"Smart file shelf"},focus{FOCUSVIEW,L"Focus"},games{GAMEVIEW,L"Gaming dashboard"},
    visual{VISUALVIEW,L"Audio visualizer"},devices{DEVICEVIEW,L"Device hub"};
bool visiblePlayer(){return player.win&&!player.collapsed&&IsWindowVisible(player.win)&&!IsIconic(player.win);}
bool visibleLyrics(){return words.win&&!words.collapsed&&IsWindowVisible(words.win)&&!IsIconic(words.win);}
bool hasPlayer(){return visiblePlayer()||visibleLyrics();}
void updatePlayer(){
    if(visiblePlayer())player.paint();
    static ULONGLONG next=0;
    if(visibleLyrics()&&lyrics::browseAt<0&&track.playing&&GetTickCount64()>=next){next=GetTickCount64()+125;words.paint();}
}
View* views[]={&player,&forecast,&dates,&timer,&speed,&qr,&words,&shelf,&focus,&games,&visual,&devices};
void changeEdit(bool active){
    guide::close();editingDesktop=active;
    for(auto v:views)if(v->win&&v->desktop)v->layer(true);
}
void restoreDesktop(){
    for(auto v:views)if(v!=&timer&&GetPrivateProfileIntW(v->key().c_str(),L"Desktop",0,settings.c_str())){
        if(v==&words)lyrics::ensure();
        v->show();
    }
}
void manage(){
    vector<Str> choices{editingDesktop?L"Finish editing":L"Edit desktop · 24 px grid"};
    vector<View*> targets;
    for(auto v:views)if(v!=&timer){
        targets.push_back(v);choices.push_back(Str(v->win&&v->desktop?L"Remove · ":L"Add · ")+v->title);
    }
    int n=choose(choices,L"");if(n<0)return;hidePanel();
    if(!n){changeEdit(!editingDesktop);return;}
    auto v=targets[n-1];
    if(v->win&&v->desktop){SendMessageW(v->win,WM_CLOSE,0,0);return;}
    changeEdit(true);if(v==&words)lyrics::ensure();
    v->store(L"Desktop",1);v->show();v->layer(true);
}
void closeAll(){guide::close();for(auto v:views)if(v->win)DestroyWindow(v->win);}
void restoreInput(){for(auto v:views)v->input(false);}
void refreshTheme(){for(auto v:views)if(v->win)v->paint();}
void snapTo(HWND win,RECT& r){
    if(GetKeyState(VK_MENU)&0x8000)return;
    MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromRect(&r,MONITOR_DEFAULTTONEAREST),&mi);
    auto a=mi.rcWork;
    auto shift=[](LONG a,LONG b){return abs(a-b)<px(12)?b-a:0L;};
    LONG dx=shift(r.left,a.left+px(8)),dy=shift(r.top,a.top+px(8));
    if(!dx)dx=shift(r.right,a.right-px(8));
    if(!dy)dy=shift(r.bottom,a.bottom-px(8));
    for(auto v:views)if(v->win&&v->win!=win&&IsWindowVisible(v->win)&&!IsIconic(v->win)){
        RECT b{};GetWindowRect(v->win,&b);
        if(r.top<b.bottom&&r.bottom>b.top){
            if(!dx)dx=shift(r.left,b.right+px(8));
            if(!dx)dx=shift(r.right,b.left-px(8));
        }
        if(r.left<b.right&&r.right>b.left){
            if(!dy)dy=shift(r.top,b.bottom+px(8));
            if(!dy)dy=shift(r.bottom,b.top-px(8));
        }
    }
    OffsetRect(&r,dx,dy);
}
void open(PanelType type){
    hidePanel();
    for(auto v:{&shelf,&focus,&games,&visual,&devices})if(v->type==type){v->show();return;}
    if(type==LYRICVIEW){lyrics::ensure();mini::updateMeter();}
    (type==COUNTDOWN?timer:type==SPEEDVIEW?speed:type==QRVIEW?qr:type==LYRICVIEW?words:type==PLAYER?player:type==CALENDAR?dates:forecast).show();
    if(type==LYRICVIEW)mini::updateMeter();
}
}
