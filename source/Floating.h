#pragma once
namespace floating {
// Separate composition targets keep pinned views alive when Start or a flyout closes.
struct View {
    PanelType type;
    PCWSTR title;
    HWND win=nullptr;
    Panel surface;
    bool pinned=false;
    int month=0,day=0,scroll=0;
    int height()const{return type==PLAYER?mini::height:type==CALENDAR?450:466;}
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
        surface.draw(344,36+height(),[&](Paint& p){
            MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mi);
            p.light=type!=PLAYER&&plusui::isLight(!(mi.dwFlags&MONITORINFOF_PRIMARY));
            p.glass(1,1,342,34,12,.96f);
            p.text(title,16,1,205,33,13,white,false,true);
            if(pinned)p.box(239,5,61,26,8,accent,.18f);
            p.text(pinned?L"Unpin":L"Pin",239,5,61,26,12,pinned?accent:dim,true,true);
            p.glyph(0xE711,321,18,12,dim);
            D2D1::Matrix3x2F original;p.dc->GetTransform(&original);
            p.dc->SetTransform(D2D1::Matrix3x2F::Translation(0,36)*original);
            if(type==PLAYER)mini::paint(p,true);
            else if(type==FORECAST)forecastPanel(p);
            else{
                Dates scope(*this);p.glass(1,1,342,height()-2,17,.94f);calendar(p);
            }
        });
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
        int x=int(GET_X_LPARAM(lp)/dpi),y=int(GET_Y_LPARAM(lp)/dpi)-36;
        if(msg==WM_KEYDOWN&&wp==VK_ESCAPE){DestroyWindow(w);return 0;}
        if(msg==WM_NCDESTROY){
            v->surface={};v->win=nullptr;SetWindowLongPtrW(w,GWLP_USERDATA,0);
            if(v->type==PLAYER&&!test&&!closing)mini::updateMeter();
        }
        if(msg==WM_MOUSEWHEEL&&v->type==CALENDAR){
            v->scroll=max(0,v->scroll+(GET_WHEEL_DELTA_WPARAM(wp)<0?1:-1));v->paint();return 0;
        }
        if(msg==WM_TIMER){v->paint();return 0;}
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
                if(x>=304)DestroyWindow(w);
                else if(x>=235)v->pin();
                else SendMessageW(w,WM_NCLBUTTONDOWN,HTCAPTION,0);
            }else if(v->type==PLAYER){if(mini::hit(x,y)!=9)mini::clickAt(x,y,w);}
            else if(v->type==FORECAST)forecastClick(x,y);
            else if(y<78)openPrefs(3);
            else {Dates scope(*v);monthClick(x,y,false);}
            v->paint();return 0;
        }
        return DefWindowProcW(w,msg,wp,lp);
    }catch(...){PostMessageW(w,WM_CLOSE,0,0);return 0;}
    void show(){
        if(win){if(!test){ShowWindow(win,SW_RESTORE);SetForegroundWindow(win);}return;}
        auto inst=GetModuleHandleW(nullptr);
        WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=inst;wc.lpszClassName=L"Drift.FloatingWidget";
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(101));RegisterClassW(&wc);
        auto get=[&](PCWSTR name,int fallback){return test?fallback:int(GetPrivateProfileIntW(key().c_str(),name,fallback,settings.c_str()));};
        pinned=get(L"Pinned",0)!=0;POINT pt{};GetCursorPos(&pt);
        int x=get(L"X",pt.x-px(172)),y=get(L"Y",pt.y-px(22)),w=px(344),h=px(height()+36);
        MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromPoint({x,y},MONITOR_DEFAULTTONEAREST),&mi);
        auto r=mi.rcWork;
        x=clamp(x,int(r.left),max(int(r.left),int(r.right)-w));
        y=clamp(y,int(r.top),max(int(r.top),int(r.bottom)-h));
        win=CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP|WS_EX_APPWINDOW|(pinned?WS_EX_TOPMOST:0),wc.lpszClassName,title,
            WS_POPUP,x,y,w,h,nullptr,nullptr,inst,this);
        if(!win)return;
        surface.attach(win);paint();
        if(test)return;
        if(type==PLAYER)mini::start();
        else SetTimer(win,1,type==CALENDAR?10000:2000,nullptr);
        ShowWindow(win,SW_SHOW);SetForegroundWindow(win);
    }
};
View player{PLAYER,L"Media player"},forecast{FORECAST,L"Weather"},dates{CALENDAR,L"Calendar"};
bool hasPlayer(){return player.win!=nullptr;}
void updatePlayer(){player.paint();}
void closeAll(){for(auto v:{&player,&forecast,&dates})if(v->win)DestroyWindow(v->win);}
void open(PanelType type){
    hidePanel();
    (type==PLAYER?player:type==CALENDAR?dates:forecast).show();
}
}
