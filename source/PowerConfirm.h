#pragma once
// Shared by the bar, launcher, account menu and shutdown timer.
constexpr int promptW=302,promptH=181;
int buttonAt(int x,int y){
    if(y<119||y>=161)return -1;
    return x>=19&&x<146?0:x>=156&&x<283?1:-1;
}
void paintConfirm(Paint& p,int action,int focus,int hot,int down){
    p.glass(1,1,promptW-2,promptH-2,21,.985f);
    const UINT fills[]={0x104D9A,0x98273B};
    const UINT inks[]={0xFFFFFF,0xFFFFFF};
    const UINT tones[]={p.light?0x104D9Au:0x74ACEDu,p.light?0x98273Bu:0xF37D8Bu};
    int tone=action>=3?1:0;
    p.box(128,19,46,46,23,tones[tone],.15f);
    p.glyph(icons[action],151,42,21,tones[tone]);
    p.text(Str(labels[action])+L"?",12,69,278,37,20,white,true,true);
    for(int i=0;i<2;i++){
        int x=19+137*i;
        p.box(x,119,127,42,13,fills[i],.96f);
        if(hot==i||down==i)p.box(x,119,127,42,13,inks[i],down==i?.16f:.08f);
        if(focus==i)p.box(x-1.5f,117.5f,130,45,14.5f,white,.46f,true);
        p.glyph(i?0xE711:0xE73E,x+42,140,11,inks[i]);
        p.text(i?L"No":L"Yes",x+52,119,40,42,14,inks[i],true,true);
    }
}
bool confirm(int action){
    if(test||inMenu||closing||action<0||action>=int(size(labels)))return false;
    POINT pt{};GetCursorPos(&pt);
    MONITORINFO mi{sizeof(mi)};
    if(!GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&mi))return false;
    auto a=mi.rcWork;
    int w=px(promptW),h=px(promptH);
    Str title=Str(labels[action])+L"?";
    inMenu=true;
    auto win=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOREDIRECTIONBITMAP,
        L"STATIC",title.c_str(),WS_POPUP,(a.left+a.right-w)/2,(a.top+a.bottom-h)/2,w,h,
        nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    bool yes=false;
    if(win)try{
        int focus=1,hot=-1,down=-1;
        Panel panel;panel.attach(win);
        auto paint=[&]{
            panel.draw(promptW,promptH,[&](Paint& p){
                p.light=plusui::isLight(!(mi.dwFlags&MONITORINFOF_PRIMARY));
                paintConfirm(p,action,focus,hot,down);
            });
            check(comp->Commit());
        };
        paint();ShowWindow(win,SW_SHOW);SetForegroundWindow(win);SetFocus(win);SetCapture(win);
        MSG m{};
        while(!closing&&GetCapture()==win&&GetForegroundWindow()==win){
            if(GetMessageW(&m,nullptr,0,0)<=0){PostQuitMessage(int(m.wParam));break;}
            if(GetForegroundWindow()!=win||GetCapture()!=win||closing)break;
            if(m.message==WM_KEYDOWN){
                if(m.lParam&(1LL<<30))continue;
                if(m.wParam==VK_ESCAPE)break;
                if(m.wParam==VK_RETURN||m.wParam==VK_SPACE){yes=focus==0;break;}
                if(m.wParam==VK_LEFT||m.wParam==VK_RIGHT||m.wParam==VK_TAB){
                    focus=m.wParam==VK_TAB?1-focus:m.wParam==VK_RIGHT?1:0;
                    paint();
                }
                continue;
            }
            if(m.message==WM_RBUTTONDOWN||m.message==WM_CANCELMODE)break;
            if(m.message==WM_LBUTTONDOWN||m.message==WM_LBUTTONUP||m.message==WM_MOUSEMOVE){
                auto pos=m.pt;ScreenToClient(win,&pos);
                int at=buttonAt(int(pos.x/dpi),int(pos.y/dpi));
                if(m.message==WM_LBUTTONDOWN){
                    if(at<0)break;
                    down=at;paint();
                }else if(m.message==WM_LBUTTONUP&&down>=0){
                    yes=down==0&&at==0;break;
                }
                if(at!=hot){hot=at;paint();}
                continue;
            }
            TranslateMessage(&m);DispatchMessageW(&m);
        }
    }catch(...){yes=false;}
    if(win&&GetCapture()==win)ReleaseCapture();
    if(win&&IsWindow(win))DestroyWindow(win);
    inMenu=false;
    return yes;
}
