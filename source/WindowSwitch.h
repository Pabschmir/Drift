#pragma once
// A transient top-level surface. Windows owns the live previews.
namespace windowSwitch {
struct Entry{
    HWND window; Str title,app;
    float ratio;
    HTHUMBNAIL thumb=nullptr;
    int x=0,y=0,w=0,page=0;
};
HWND wnd=nullptr,origin=nullptr;
Panel layer;
vector<Entry> entries;
vector<int> visible;
Str query;
bool active=false,held=false;
int selected=0,hovered=-1,height=0,width=0,picture=0,shownPage=-1;
RECT area{};
float factor=1;
int unit(float n){return int(lround(n*factor));}
void release(Entry& e){if(e.thumb)DwmUnregisterThumbnail(exchange(e.thumb,nullptr));}
void clear(){for(auto& e:entries)release(e);entries.clear();visible.clear();}
void dismiss(bool commit,bool restore=true){
    if(!active)return;
    active=false;
    HWND dest=commit&&!visible.empty()?entries[visible[selected]].window:origin;
    ShowWindow(wnd,SW_HIDE);clear();
    if(restore&&dest&&IsWindow(dest)&&dest!=wnd)focusDockWindow(dest);
}
void shutdown(){dismiss(false,false);layer={};if(wnd)DestroyWindow(exchange(wnd,nullptr));}
BOOL CALLBACK gather(HWND w,LPARAM){
    if(!IsWindowVisible(w)||w==wnd||w==GetShellWindow()||w==bar||w==dock||w==pop)return TRUE;
    auto ex=GetWindowLongPtrW(w,GWL_EXSTYLE);
    if((ex&WS_EX_NOACTIVATE)||(!(ex&WS_EX_APPWINDOW)&&((ex&WS_EX_TOOLWINDOW)||GetWindow(w,GW_OWNER))))return TRUE;
    DWORD cloaked=0;DwmGetWindowAttribute(w,DWMWA_CLOAKED,&cloaked,sizeof cloaked);if(cloaked)return TRUE;
    wchar_t title[512]{};if(!GetWindowTextW(w,title,512))return TRUE;
    RECT r{};GetWindowRect(w,&r);
    if(IsIconic(w)){WINDOWPLACEMENT placement{sizeof(placement)};if(GetWindowPlacement(w,&placement))r=placement.rcNormalPosition;}
    Str app;
    for(auto& item:items)if(find(item.windows.begin(),item.windows.end(),w)!=item.windows.end()){app=item.name;break;}
    entries.push_back({w,title,app,float(max(1L,r.right-r.left))/max(1L,r.bottom-r.top)});
    return TRUE;
}
void layout(int availableW,int availableH){
    visible.clear();hovered=-1;shownPage=-1;auto needle=lower(query);
    for(int i=0;i<int(entries.size());i++){
        auto& e=entries[i];release(e);
        if(IsWindow(e.window)&&(needle.empty()||desk::fuzzy(lower(e.title+L" "+e.app),needle)))visible.push_back(i);
    }
    int limit=max(200,min(1430,availableW-52)),maxH=max(180,availableH-70);
    int rows=0;
    for(picture=clamp(availableH/5,80,190);;picture=max(68,picture-12)){
        int x=0;rows=1;
        for(int i:visible){
            auto& e=entries[i];
            e.w=min(limit-32,clamp(int(picture*e.ratio)+20,144,picture*2+34));
            if(x+e.w>limit-32){x=0;rows++;}
            e.x=x;e.y=rows-1;x+=e.w+9;
        }
        if(rows*(picture+51)+52<=maxH||picture==68)break;
    }
    int perPage=max(1,(maxH-52)/(picture+51));
    vector<int> lengths(rows);
    for(int i:visible){auto& e=entries[i];lengths[e.y]=e.x+e.w;}
    width=min(limit,max(310,32+*max_element(lengths.begin(),lengths.end())));
    height=visible.empty()?130:min(perPage,rows)*(picture+51)+52;
    for(int i:visible){
        auto& e=entries[i];e.x+=(width-lengths[e.y])/2;e.page=e.y/perPage;e.y=15+e.y%perPage*(picture+51);
    }
    selected=0;
}
int page(){return visible.empty()?0:entries[visible[selected]].page;}
void draw(){
    if(!active)return;
    int current=page();
    layer.draw(width,height,[&](Paint& p){
        p.light=plusui::isLight(false);
        p.glass(1,1,width-2,height-2,21,.97f);
        if(visible.empty())p.text(L"No matching windows",12,22,width-24,40,15,white,true);
        for(int n=0;n<int(visible.size());n++){
            auto& e=entries[visible[n]];if(e.page!=current)continue;
            bool hot=n==selected;int x=e.x,y=e.y,w=e.w;
            p.box(x,y,w,picture+42,13,hot?accent:white,hot?.16f:n==hovered?.10f:.05f);
            if(hot)p.box(x,y,w,picture+42,13,accent,.88f,true);
            p.text(to_wstring(n+1),x+6,y+3,21,26,11,hot?accent:dim,true,true);
            p.text(compact(e.title,max(9,(w-57)/7)),x+31,y+3,w-60,26,12,white,false,true);
            if(n==hovered||hot)p.glyph(0xE711,x+w-16,y+16,10,dim);
            if(shownPage==current&&!e.thumb)p.glyph(0xE737,x+w/2,y+33+picture/2,22,dim);
        }
        p.glyph(0xE721,26,height-24,13,dim);
        Str hint=query.empty()?(held?L"Type to filter  ·  Release Alt to switch":L"Type to filter  ·  Enter to switch"):query;
        p.text(compact(hint,(width-120)/7),42,height-38,width-117,28,12,query.empty()?dim:white);
        p.text(visible.empty()?L"0":to_wstring(selected+1)+L" / "+to_wstring(visible.size()),width-78,height-38,62,28,12,dim,false,false,false,true);
    },factor/dpi);
    check(comp->Commit());
    if(shownPage==current)return;
    shownPage=current;
    int w=unit(width),h=unit(height);
    SetWindowPos(wnd,HWND_TOPMOST,(area.left+area.right-w)/2,(area.top+area.bottom-h)/2,w,h,SWP_NOACTIVATE);
    for(auto& e:entries)release(e);
    for(int i:visible){
        auto& e=entries[i];if(e.page!=current)continue;
        if(FAILED(DwmRegisterThumbnail(wnd,e.window,&e.thumb)))continue;
        SIZE s{};if(FAILED(DwmQueryThumbnailSourceSize(e.thumb,&s))||s.cx<=0||s.cy<=0){release(e);continue;}
        float scale=min((e.w-18.f)/s.cx,float(picture)/s.cy);
        float a=scale*s.cx/2,b=scale*s.cy/2,cx=e.x+e.w*.5f,cy=e.y+32+picture*.5f;
        DWM_THUMBNAIL_PROPERTIES d{};d.dwFlags=DWM_TNP_VISIBLE|DWM_TNP_RECTDESTINATION;d.fVisible=TRUE;
        d.rcDestination={unit(cx-a),unit(cy-b),unit(cx+a),unit(cy+b)};
        if(FAILED(DwmUpdateThumbnailProperties(e.thumb,&d)))release(e);
    }
}
void filter(){
    layout(int((area.right-area.left)/factor),int((area.bottom-area.top)/factor));draw();
}
void advance(int by){
    int n=int(visible.size());if(!n)return;
    selected=(n+selected+by)%n;hovered=-1;draw();
}
void vertical(int by){
    if(visible.empty())return;
    auto& a=entries[visible[selected]];int best=INT_MAX,choice=-1;
    for(int n=0;n<int(visible.size());n++){
        auto& b=entries[visible[n]];
        if(b.page!=a.page||b.y!=a.y+by*(picture+51))continue;
        int dist=abs(2*(a.x-b.x)+a.w-b.w);if(dist<best){choice=n;best=dist;}
    }
    if(choice>=0){selected=choice;draw();}else advance(by);
}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp)try{
    if(!active)return msg==WM_CLOSE?0:DefWindowProcW(w,msg,wp,lp);
    if(msg==WM_ACTIVATE&&LOWORD(wp)==WA_INACTIVE){dismiss(false,false);return 0;}
    if(msg==WM_CLOSE){dismiss(false);return 0;}
    if(msg==WM_MOUSEWHEEL){advance(GET_WHEEL_DELTA_WPARAM(wp)>0?-1:1);return 0;}
    if(msg==WM_LBUTTONUP||msg==WM_MOUSEMOVE){
        int x=int(GET_X_LPARAM(lp)/factor),y=int(GET_Y_LPARAM(lp)/factor),hit=-1;
        for(int n=0;n<int(visible.size());n++){
            auto& e=entries[visible[n]];if(e.page!=page()||x<e.x||x>=e.x+e.w||y<e.y||y>=e.y+picture+42)continue;
            hit=n;
            if(msg==WM_LBUTTONUP){
                if(x>e.x+e.w-30&&y<e.y+32){auto target=e.window;dismiss(false,false);PostMessageW(target,WM_CLOSE,0,0);}
                else{selected=n;dismiss(true);}return 0;
            }
        }
        if(hovered!=hit){hovered=hit;draw();}
        return 0;
    }
    if(msg==WM_KEYDOWN||msg==WM_SYSKEYDOWN){
        if(wp==VK_ESCAPE)dismiss(false);
        else if(wp==VK_RETURN)dismiss(true);
        else if(wp==VK_TAB)advance(GetKeyState(VK_SHIFT)<0?-1:1);
        else if(wp==VK_LEFT||wp==VK_RIGHT)advance(wp==VK_LEFT?-1:1);
        else if(wp==VK_UP||wp==VK_DOWN)vertical(wp==VK_UP?-1:1);
        else if(wp==VK_BACK&&!query.empty()){query.pop_back();filter();}
        return 0;
    }
    if(msg==WM_CHAR||msg==WM_SYSCHAR){
        if(query.empty()&&wp>='1'&&wp<='9'&&wp-'1'<visible.size()){selected=int(wp-'1');dismiss(true);}
        else if(wp>=32&&wp<65535&&query.size()<80){query+=wchar_t(wp);filter();}
        return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}catch(...){dismiss(false);return 0;}
bool prepare(){
    if(!wnd){
        WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"Drift.WindowSwitch";wc.lpfnWndProc=proc;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
        RegisterClassW(&wc);
        wnd=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOREDIRECTIONBITMAP,wc.lpszClassName,L"Switch windows",WS_POPUP,0,0,0,0,nullptr,nullptr,wc.hInstance,nullptr);
        if(!wnd)return false;
        layer.attach(wnd);
    }
    return true;
}
void show(bool reverse,bool waitForAlt)try{
    if(active){advance(reverse?-1:1);return;}
    if(!prepare())return;
    origin=GetForegroundWindow();if(panel!=NONE)hidePanel();
    MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(origin,MONITOR_DEFAULTTOPRIMARY),&mi);
    area=mi.rcWork;auto monitorDpi=GetDpiForWindow(origin);factor=monitorDpi?monitorDpi/96.f:dpi;
    clear();query.clear();held=waitForAlt;EnumWindows(gather,0);
    if(entries.empty())return;
    active=true;
    layout(int((area.right-area.left)/factor),int((area.bottom-area.top)/factor));
    if(reverse)selected=int(entries.size())-1;
    else if(entries.front().window==origin&&entries.size()>1)selected=1;
    draw();ShowWindow(wnd,SW_SHOW);SetForegroundWindow(wnd);
}catch(...){dismiss(false);}
}