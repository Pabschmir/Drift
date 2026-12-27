#pragma once
namespace chrome {
void slider(Paint& p,float x,float y,float width,float ratio,bool held=false){
    float fill=width*clamp(ratio,0.f,1.f);
    p.box(x,y-2,width,4,2,white,.18f);
    if(fill>0)p.box(x,y-2,fill,4,2,white,.92f);
    if(held)p.box(x+fill-11,y-11,22,22,11,white,.18f);
    p.box(x+fill-7,y-6,14,14,7,0,.24f);
    p.box(x+fill-7,y-7,14,14,7,white);
}
void toggle(Paint& p,float x,float y,bool on,int key){
    float t=motion::toggles[key].display(on?1.f:0.f);
    p.box(x,y,38,22,11,white,.17f+.78f*t);
    p.box(x+3+16*t,y+3,16,16,8,t>.5f?night:white);
}
}
namespace crosshair {
HWND overlay=nullptr;
bool active=false;
int held=-1;
HMONITOR display=nullptr;
constexpr UINT palette[]={0xFAFAFA,0x8EFFAF,0x6CDFFB,0xFFDB69,0xFF746F,0xEE93FF};
constexpr int lo[]={3,0,1,10},hi[]={26,12,6,100};
int& value(int i){return opt.aim[i];}
constexpr COLORREF clearKey=RGB(1,2,3);
LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){
    if(m==WM_NCHITTEST)return HTTRANSPARENT;
    if(m!=WM_PAINT)return DefWindowProcW(w,m,a,b);
    PAINTSTRUCT ps{};auto dc=BeginPaint(w,&ps);RECT client;GetClientRect(w,&client);
    auto brush=CreateSolidBrush(clearKey);FillRect(dc,&client,brush);DeleteObject(brush);
    int c=client.right/2,r=value(0),gap=value(1),t=value(2);
    UINT rgb=palette[opt.aimColor];
    for(int edge=1;edge>=0;--edge){
        auto color=edge?RGB(12,15,16):RGB((rgb>>16)&255,(rgb>>8)&255,rgb&255);
        auto pen=CreatePen(PS_SOLID,t+edge*2,color);
        auto fill=CreateSolidBrush(color);
        auto oldPen=SelectObject(dc,pen);auto oldBrush=SelectObject(dc,GetStockObject(NULL_BRUSH));
        if(opt.aimStyle==2)Ellipse(dc,c-r,c-r,c+r+1,c+r+1);
        else if(opt.aimStyle==1){
            SelectObject(dc,fill);int radius=max(1,r/3);
            Ellipse(dc,c-radius,c-radius,c+radius+1,c+radius+1);
        }else{
            int l=c-t/2-edge,h=l+t+2*edge;
            for(RECT part:{RECT{c-gap-r-edge,l,c-gap+edge,h},RECT{c+gap-edge,l,c+gap+r+edge,h},
                           RECT{l,c-gap-r-edge,h,c-gap+edge},RECT{l,c+gap-edge,h,c+gap+r+edge}})FillRect(dc,&part,fill);
        }
        SelectObject(dc,oldBrush);SelectObject(dc,oldPen);DeleteObject(pen);DeleteObject(fill);
    }
    EndPaint(w,&ps);return 0;
}
void sync(){
    if(test)return;
    if(!active){if(overlay)ShowWindow(overlay,SW_HIDE);return;}
    if(!overlay){
        WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"Drift.Aim";
        RegisterClassW(&wc);
        overlay=CreateWindowExW(WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT,
            wc.lpszClassName,L"",WS_POPUP,0,0,96,96,nullptr,nullptr,wc.hInstance,nullptr);
    }
    MONITORINFO info{sizeof(info)};
    if(!GetMonitorInfoW(display,&info)){
        display=MonitorFromWindow(bar,MONITOR_DEFAULTTOPRIMARY);GetMonitorInfoW(display,&info);
    }
    auto r=info.rcMonitor;
    if(!overlay||!SetLayeredWindowAttributes(overlay,clearKey,BYTE(value(3)*255/100),LWA_COLORKEY|LWA_ALPHA)){active=false;return;}
    SetWindowPos(overlay,HWND_TOPMOST,(r.right+r.left)/2-48,(r.top+r.bottom)/2-48,96,96,SWP_NOACTIVATE|SWP_SHOWWINDOW);
    InvalidateRect(overlay,nullptr,FALSE);
}
void paint(Paint& p){
    p.glass(1,1,342,396,19,clamp(tint(),.84f,.94f));
    p.text(L"Crosshair",19,8,178,39,18,white,false,true);
    chrome::toggle(p,249,17,active,901);p.glyph(0xE711,315,28,13,dim);
    p.box(15,54,314,93,14,0x0C1011,.58f);
    float x=172,y=100,r=value(0),g=value(1),t=value(2),a=value(3)*.01f;
    for(int i=-1;i<=1;++i){
        p.box(x+54*i,y-46,1,92,0,white,.045f);p.box(x-156,y+29*i,312,1,0,white,.045f);
    }
    UINT color=palette[opt.aimColor];
    if(opt.aimStyle==0){
        for(int i:{-1,1}){
            float off=i<0?-r-g:g;
            p.box(x+off,y-t/2,r,t,0,color,a);p.box(x-t/2,y+off,t,r,0,color,a);
        }
    }else if(opt.aimStyle==1){float d=max(1.f,floorf(r/3))+t/2;p.box(x-d,y-d,d*2,d*2,d,color,a);}
    else p.dc->DrawEllipse(D2D1::Ellipse({x,y},r,r),p.ink(color,a),t);
    for(int i=0;i<3;i++){
        p.box(15+106*i,155,102,30,10,white,i==opt.aimStyle?.18f:.055f);
        p.text(i==0?L"Cross":i==1?L"Dot":L"Ring",15+106*i,155,102,30,13,white,true,i==opt.aimStyle);
    }
    for(int i=0;i<6;i++){
        int cx=42+i*52;p.box(cx-9,199,18,18,9,palette[i]);
        if(i==opt.aimColor)p.box(cx-12,196,24,24,12,white,.85f,true);
    }
    const wchar_t* labels[]={L"Size",L"Gap",L"Thickness",L"Opacity"};
    for(int i=0;i<4;i++){
        int cy=244+33*i;
        if(i==1&&opt.aimStyle)continue;
        p.text(labels[i],21,cy-14,88,28,13,dim);
        chrome::slider(p,110,cy,157,float(value(i)-lo[i])/(hi[i]-lo[i]),held==i);
        p.text(to_wstring(value(i))+(i==3?L"%":L" px"),277,cy-14,47,28,12,white,false,true,false,true);
    }
    p.text(L"Reset",20,360,68,27,12,white,false,true);
    p.text(active?L"Move to this screen":L"Enable on this screen",139,360,183,27,12,white,false,true,false,true);
}
void slide(int x){
    int n=lo[held]+lround(clamp((x-110)/157.f,0.f,1.f)*(hi[held]-lo[held]));
    if(value(held)==n)return;
    value(held)=n;sync();motion::request();
}
void click(int x,int y){
    if(y<49&&x>=296){hidePanel();return;}
    if((y<49&&x>=239)||(y>=359&&x>=139)){
        if(!active||y>=359)display=MonitorFromWindow(pop,MONITOR_DEFAULTTONEAREST);
        active=y>=359||!active;
    }else if(y>=155&&y<185&&x>=15&&x<329)opt.aimStyle=(x-15)/106;
    else if(y>=191&&y<=225&&x>=16&&x<328)opt.aimColor=(x-16)/52;
    else if(y>=228&&y<360&&x>=100&&x<=278){
        int i=(y-228)/33;if(i==1&&opt.aimStyle)return;
        held=i;SetCapture(pop);slide(x);return;
    }else if(y>=360&&x<85){opt.aim={10,3,2,95};opt.aimColor=1;opt.aimStyle=0;}
    else return;
    sync();drawBar();drawPanel();opt.profile(true);
}
}
