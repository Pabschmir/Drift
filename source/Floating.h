#pragma once
#include "Studio.h"
namespace floating {
void snapTo(HWND,RECT&);
// Separate composition targets keep pinned views alive when Start or a flyout closes.
struct View {
    PanelType type;
    PCWSTR title;
    HWND win=nullptr;
    Panel surface;
    bool pinned=false,collapsed=false,hovering=false,through=false;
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
        int n=choose({L"Opacity 100%",L"Opacity 85%",L"Opacity 70%",L"Reset size",L"Pin & click through · reopen to undo"},L"");
        if(n<0||!win)return;
        if(n<3){opacity=100-n*15;store(L"Opacity",opacity);paint();}
        if(n==3){scale=1;lyricW=422;lyricH=414;store(L"Scale",100);store(L"Width",422);store(L"Height",414);resize();}
        if(n==4)input(true);
    }
    int month=0,day=0,scroll=0;
    int lyricW=422,lyricH=414;
    int width()const{return type==LYRICVIEW?lyricW:344;}
    int height()const{if(type>=SHELFVIEW)return studio::height(type);return type==PLAYER?mini::playerHeight(true):type==COUNTDOWN?242:type==SPEEDVIEW?216:type==LYRICVIEW?lyricH:type==QRVIEW?366:type==CALENDAR?450:466;}
    Str key()const{return Str(L"Floating-")+title;}
    void store(PCWSTR name,int value){
        if(!test)WritePrivateProfileStringW(key().c_str(),name,to_wstring(value).c_str(),settings.c_str());
    }
    struct Dates {
        View& v;
        int savedHeight;
        void exchangeDates(){swap(monthDelta,v.month);swap(chosenDay,v.day);swap(agendaScroll,v.scroll);}
        explicit Dates(View& item):v(item),savedHeight(popHeight){exchangeDates();popHeight=v.height();}
        ~Dates(){exchangeDates();popHeight=savedHeight;}
    };
    void paint(){
        if(!win||closing||!surface.visual||IsIconic(win))return;
        surface.draw(width(),total(),[&](Paint& p){
            MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mi);
            p.light=type!=PLAYER&&plusui::isLight(!(mi.dwFlags&MONITORINFOF_PRIMARY));
            p.surfaceOpacity=opacity*.01f;
            p.glass(1,1,width()-2,total()-2,18,.975f);p.joined=true;
            p.text(title,16,1,width()/2-38,33,13,white,false,true);
            for(int k=-2;k<=2;k++)p.box(width()/2+6*k,16,3,3,1.5f,dim,.65f);
            if(hovering||pinned||collapsed){
            p.glyph(0xE712,width()-125,18,15,dim);
            if(pinned)p.box(width()-105,5,61,26,8,accent,.18f);
            p.text(pinned?L"Unpin":L"Pin",width()-105,5,61,26,12,pinned?accent:dim,true,true);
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
        if(msg==WM_KEYDOWN&&wp==VK_ESCAPE){DestroyWindow(w);return 0;}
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
        if(msg==WM_TIMER){
            if(v->type>=SHELFVIEW)studio::tick(v->type);
            if(v->type==COUNTDOWN&&(!plusui::due||plusui::shutdownDue)){DestroyWindow(w);return 0;}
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
                if(x>=v->width()-40)DestroyWindow(w);
                else if(x>=v->width()-109)v->pin();
                else if(x>=v->width()-142)v->options();
                else SendMessageW(w,WM_NCLBUTTONDOWN,HTCAPTION,0);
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
        if(win){input(false);if(collapsed){collapsed=false;resize();}paint();if(!test){ShowWindow(win,SW_RESTORE);SetForegroundWindow(win);}return;}
        auto inst=GetModuleHandleW(nullptr);
        WNDCLASSW wc{};wc.style=CS_DBLCLKS;wc.lpfnWndProc=proc;wc.hInstance=inst;wc.lpszClassName=L"Drift.FloatingWidget";
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(101));RegisterClassW(&wc);
        auto get=[&](PCWSTR name,int fallback){return test?fallback:int(GetPrivateProfileIntW(key().c_str(),name,fallback,settings.c_str()));};
        collapsed=hovering=through=false;
        scale=type==LYRICVIEW?1:clamp(get(L"Scale",100),75,200)*.01f;
        opacity=clamp(get(L"Opacity",100),70,100);
        pinned=get(L"Pinned",0)!=0;POINT pt{};GetCursorPos(&pt);
        if(type==LYRICVIEW){
            lyricW=clamp(get(L"Width",422),344,8192);lyricH=clamp(get(L"Height",414),246,8192);
        }
        int x=get(L"X",pt.x-px(width()/2)),y=get(L"Y",pt.y-px(22)),w=pixels(width()),h=pixels(total());
        MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromPoint({x,y},MONITOR_DEFAULTTONEAREST),&mi);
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
        else if(type>=SHELFVIEW)SetTimer(win,1,type==VISUALVIEW?45:type==GAMEVIEW?1500:type==DEVICEVIEW?1000:400,nullptr);
        else if(type!=QRVIEW)SetTimer(win,1,type==CALENDAR?10000:type==FORECAST?2000:250,nullptr);
        ShowWindow(win,SW_SHOW);SetForegroundWindow(win);
    }
};
View player{PLAYER,L"Media player"},forecast{FORECAST,L"Weather"},dates{CALENDAR,L"Calendar"};
View timer{COUNTDOWN,L"Timer"},speed{SPEEDVIEW,L"Network speed"},qr{QRVIEW,L"QR code"},words{LYRICVIEW,L"Lyrics"};
View shelf{SHELFVIEW,L"Smart file shelf"},focus{FOCUSVIEW,L"Focus"},games{GAMEVIEW,L"Gaming dashboard"},
    visual{VISUALVIEW,L"Audio visualizer"},devices{DEVICEVIEW,L"Device hub"};
bool hasPlayer(){return player.win!=nullptr||words.win!=nullptr;}
void updatePlayer(){player.paint();if(lyrics::browseAt<0&&track.playing)words.paint();}
View* views[]={&player,&forecast,&dates,&timer,&speed,&qr,&words,&shelf,&focus,&games,&visual,&devices};
void closeAll(){for(auto v:views)if(v->win)DestroyWindow(v->win);}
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
