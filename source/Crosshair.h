#pragma once
#include "ReticleBounds.h"
namespace chrome {
void slider(Paint& p,float x,float y,float width,float ratio,bool held=false){
    float fill=width*clamp(ratio,0.f,1.f);
    p.box(x,y-2,width,4,2,themeUI::active()?themeUI::literal(themeUI::Track):white,themeUI::active()?1.f:.18f);
    if(fill>0)p.box(x,y-2,fill,4,2,themeUI::active()?themeUI::literal(themeUI::Fill):accent,.92f);
    if(held)p.box(x+fill-11,y-11,22,22,11,white,.18f);
    p.box(x+fill-7,y-6,14,14,7,0,.24f);
    p.box(x+fill-7,y-7,14,14,7,accent);
}
void toggle(Paint& p,float x,float y,bool on,int key){
    float t=motion::toggles[key].display(on?1.f:0.f);
    p.box(x,y,38,22,11,white,.17f);
    if(t>0)p.box(x,y,38,22,11,themeUI::active()?themeUI::literal(themeUI::Toggle):accent,.96f*t);
    p.box(x+3+16*t,y+3,16,16,8,t>.5f?night:white);
}
}
namespace crosshair {
int created=0,uploads=0,positions=0;
HWND overlay=nullptr;
bool active=false;
int held=-1;
HMONITOR display=nullptr;
constexpr int height=490;
constexpr UINT palette[]={0xFAFAFA,0x8EFFAF,0x6CDFFB,0xFFDB69,0xFF746F,0xEE93FF};
const vector<Str> styles={L"Cross",L"Dot",L"Circle",L"Triangle",L"Inverted triangle",L"Chevron",L"Image"};
constexpr int lo[]={3,0,1,10,-100,-100},hi[]={48,18,10,100,100,100};
int& value(int i){return opt.aim[i];}
UINT color(){return opt.aimColor==6?UINT(opt.aimRGB):palette[opt.aimColor];}
Art image;
Str loaded;
void load(){
    if(loaded==opt.aimImage)return;
    loaded=opt.aimImage;
    image=loaded.empty()||PathIsUNCW(loaded.c_str())?Art{}:readStartArt(loaded);
}
float segment(float x,float y,float ax,float ay,float bx,float by){
    float dx=bx-ax,dy=by-ay;
    float t=clamp(((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy),0.f,1.f);
    return hypotf(x-ax-t*dx,y-ay-t*dy);
}
float distanceToMark(float x,float y){
    float r=value(0),g=value(1),t=value(2)*.5f;
    float d=1000;
    switch(opt.aimStyle){
        case 0:{
            float a=abs(x),b=abs(y);
            d=min(max(max(g-a,a-g-r),b-t),max(max(g-b,b-g-r),a-t));break;
        }
        case 1:d=hypotf(x,y)-r*.33f;break;
        case 2:d=abs(hypotf(x,y)-r)-t;break;
        case 3:case 4:case 5:{
            if(opt.aimStyle==4)y=-y;
            d=segment(abs(x),y,0,-r*.75f,r,r*.75f)-t;
            if(opt.aimStyle!=5)d=min(d,segment(x,y,-r,r*.75f,r,r*.75f)-t);
            break;
        }
    }
    if(opt.aimDot)d=min(d,hypotf(x,y)-max(1.f,t));
    return d;
}
// Use the same premultiplied bitmap for the preview and click-through overlay.
Art raster(){
    static Art cache;
    auto key=make_tuple(opt.aimStyle,color(),value(0),value(1),value(2),opt.aimDot,opt.aimOutline,image);
    static decltype(key) previous;
    if(cache&&key==previous)return cache;
    previous=key;
    int n=2*(value(0)+value(1)+9)+1;
    cache=make_shared<Pixels>();cache->w=cache->h=n;cache->data.resize(n*n*4);
    auto rgb=color();
    for(int j=0;j<n;j++)for(int i=0;i<n;i++){
        float x=i-n/2,y=j-n/2;auto pixel=cache->data.data()+4*(j*n+i);
        if(opt.aimStyle==6&&image){
            float scale=2.f*value(0)/max(image->w,image->h);
            int u=int(floorf(x/scale+image->w*.5f)),v=int(floorf(y/scale+image->h*.5f));
            if(u>=0&&v>=0&&UINT(u)<image->w&&UINT(v)<image->h)
                memcpy(pixel,image->data.data()+4*(v*image->w+u),4);
        }
        float d=distanceToMark(x,y);
        float fill=clamp(.5f-d,0.f,1.f);
        float coverage=clamp((opt.aimOutline?1.5f:.5f)-d,0.f,1.f);
        if(coverage<=0)continue;
        for(int c=0;c<3;c++)pixel[c]=BYTE(lround(((rgb>>(8*c))&255)*fill+pixel[c]*(1-coverage)));
        pixel[3]=BYTE(lround(255*coverage+pixel[3]*(1-coverage)));
    }
    return cache;
}
Panel gpu;
bool composed=false;
Art shown;
int opacity=-1;
POINT placed{};SIZE extent{};
bool presented=false;
void destroy(){
    presented=false;gpu={};shown.reset();opacity=-1;plusui::reticlePriority=false;
    if(overlay)DestroyWindow(exchange(overlay,nullptr));
}
LRESULT CALLBACK overlayProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_NCHITTEST)return HTTRANSPARENT;
    if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    if(msg==WM_CLOSE)return 0;
    return DefWindowProcW(w,msg,wp,lp);
}
bool createOverlay(bool useGPU){
    if(overlay&&composed==useGPU)return true;
    destroy();
    WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpfnWndProc=overlayProc;
    wc.lpszClassName=L"Drift.Reticle";RegisterClassW(&wc);
    DWORD flags=WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT|
                (useGPU?WS_EX_NOREDIRECTIONBITMAP:WS_EX_LAYERED);
    overlay=CreateWindowExW(flags,wc.lpszClassName,L"Drift crosshair",WS_POPUP|WS_DISABLED,
        0,0,1,1,nullptr,nullptr,wc.hInstance,nullptr);
    ++created;composed=useGPU;
    if(!overlay)return false;
    if(useGPU)gpu.attach(overlay);
    return true;
}
bool upload(Art art,reticle::Bounds box,POINT dest,bool useGPU)try{
    if(!createOverlay(useGPU))return false;
    int w=box.w,h=box.h;
    if(shown!=art||opacity!=value(3)){
        ++uploads;
        if(useGPU){
            bool drawn=false;
            // Device pixels, one commit per visual change. Moving only changes the HWND.
            gpu.draw(w-.01f,h-.01f,[&](Paint& p){
                if(auto bmp=iconBitmap(p,art)){
                    p.dc->DrawBitmap(bmp,D2D1::RectF(0,0,w,h),value(3)*.01f,
                        D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR,
                        D2D1::RectF(box.x,box.y,box.x+w,box.y+h));
                    drawn=true;
                }
            },1.f/dpi);
            if(!drawn||FAILED(comp->Commit()))return false;
        }else{
            POINT src{};SIZE sz{w,h};BITMAPINFO bi{};
            bi.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
            void* bits=nullptr;HDC dc=CreateCompatibleDC(nullptr);
            HBITMAP bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
            bool ok=false;
            if(bitmap&&dc){
                for(int row=0;row<h;row++)memcpy((BYTE*)bits+row*w*4,art->data.data()+((box.y+row)*art->w+box.x)*4,w*4);
                auto old=SelectObject(dc,bitmap);
                BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(value(3)*255/100),AC_SRC_ALPHA};
                ok=UpdateLayeredWindow(overlay,nullptr,&dest,&sz,dc,&src,0,&blend,ULW_ALPHA);
                SelectObject(dc,old);
            }
            if(bitmap)DeleteObject(bitmap);if(dc)DeleteDC(dc);
            if(!ok)return false;
        }
        shown=art;opacity=value(3);
    }
    if(presented&&dest.x==placed.x&&dest.y==placed.y&&extent.cx==w&&extent.cy==h)return true;
    ++positions;
    if(!SetWindowPos(overlay,test?nullptr:HWND_TOPMOST,dest.x,dest.y,w,h,SWP_NOACTIVATE|(test?SWP_NOZORDER:SWP_SHOWWINDOW)))return false;
    placed=dest;extent={w,h};presented=true;return true;
}catch(...){destroy();return false;}
// Include borderless and secondary-monitor games without changing the user's gaming profile.
bool foregroundGame(){
    if(!active||!overlay)return false;
    HWND fg=GetForegroundWindow();
    if(!fg||fg==GetShellWindow()||fg==GetDesktopWindow()||MonitorFromWindow(fg,MONITOR_DEFAULTTONEAREST)!=display)return false;
    DWORD pid=0;GetWindowThreadProcessId(fg,&pid);
    if(pid==GetCurrentProcessId())return false;
    wchar_t name[64]{};GetClassNameW(fg,name,64);
    if(!wcscmp(name,L"Progman")||!wcscmp(name,L"WorkerW"))return false;
    RECT rect{};MONITORINFO info{sizeof(info)};
    if(GetClientRect(fg,&rect)&&GetMonitorInfoW(display,&info)){
        auto r=info.rcMonitor;
        if(rect.right>=r.right-r.left-2&&rect.bottom>=r.bottom-r.top-2)return true;
    }
    static HWND last=nullptr;static DWORD lastPid=0;static Str path;
    if(fg!=last||lastPid!=pid){last=fg;lastPid=pid;path=processPath(pid);}
    return gameApp(path);
}
// raster() publishes a new immutable image whenever any pixel input changes.
reticle::Bounds inkBounds(const Art& art){
    static weak_ptr<Pixels> previous;
    static reticle::Bounds box{};
    if(previous.lock()!=art){
        box=reticle::bounds(art->data.data(),art->w,art->h);
        previous=art;
    }
    return box;
}
void sync(){
    if(test&&!GetEnvironmentVariableW(L"DRIFT_STABILITY",nullptr,0))return;
    if(!active){
        if(presented&&overlay&&!test)ShowWindow(overlay,SW_HIDE);
        presented=false;plusui::reticlePriority=false;return;
    }
    load();
    if(opt.aimStyle==6&&!image){active=false;destroy();return;}
    MONITORINFO info{sizeof(info)};
    if(!GetMonitorInfoW(display,&info)){
        display=MonitorFromWindow(bar,MONITOR_DEFAULTTOPRIMARY);GetMonitorInfoW(display,&info);
    }
    auto r=info.rcMonitor;
    auto art=raster();int n=int(art->w);
    auto box=inkBounds(art);
    if(!box.w){destroy();return;}
    POINT dest{(r.right+r.left)/2-n/2+(r.right-r.left-n)*value(4)/200+box.x,
               (r.top+r.bottom)/2-n/2+(r.bottom-r.top-n)*value(5)/200+box.y};
    if(studioPrefs::gpuReticle&&upload(art,box,dest,true))return;
    if(!upload(art,box,dest,false)){active=false;destroy();}
}
void toggle(){
    if(test)return;
    if(!active){
        HWND target=GetForegroundWindow();
        display=MonitorFromWindow(panel==NONE&&target?target:pop,MONITOR_DEFAULTTONEAREST);
    }
    active=!active;sync();if(!fullscreen)drawBar();
    if(opt.aimStyle==6&&!image)showPanel(RETICLE);
}
bool usable(int n){return n!=1?!(n==2&&(opt.aimStyle==1||opt.aimStyle==6)&&!opt.aimDot):opt.aimStyle==0;}
void paint(Paint& p){
    p.glass(1,1,342,height-2,17,clamp(tint(),.88f,.97f));
    for(int i=0;i<3;++i)for(int j=0;j<2;++j)p.box(14+4*j,20+i*4,2,2,1,dim);
    p.text(L"Crosshair",28,6,96,38,16,white,false,true);
    p.box(125,10,113,30,10,white,.08f);
    p.text(studioPrefs::gpuReticle?(active&&!composed?L"Fallback":L"GPU"):L"Standard",131,10,80,30,12,white,true,true);
    p.glyph(0xE70D,223,25,11,dim);
    chrome::toggle(p,249,14,active,901);p.glyph(0xE711,315,25,13,dim);
    p.box(16,49,312,80,11,0x10151C,.94f);
    for(int k=-2;k<=2;k++)p.box(172+48*k,49,1,80,0,0xffffff,.06f);
    for(int k=-1;k<=1;k++)p.box(16,89+24*k,312,1,0,0xffffff,.06f);
    auto art=raster();float size=min(76.f,float(art->w));
    if(opt.aimStyle==6&&!image)p.text(L"Choose an image below",16,49,312,80,13,0xffffff,true);
    else if(auto bmp=iconBitmap(p,art))
        p.dc->DrawBitmap(bmp,D2D1::RectF(172-size/2,89-size/2,172+size/2,89+size/2),value(3)*.01f,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
    p.box(16,136,198,32,9,white,.07f);p.text(styles[opt.aimStyle],28,136,154,32,13,white,false,true);
    p.glyph(0xE70D,195,152,11,dim);
    p.box(220,136,108,32,9,white,.07f);p.glyph(0xEB9F,239,152,14);
    p.text(L"Image…",254,136,72,32,12);
    for(int i=0;i<7;i++){
        int x=37+i*45;
        if(i==6)paintLogo(p,wheel::disk(),x-10,179,20);
        else wheel::swatch(p,x,189,9,palette[i]);
        if(i==opt.aimColor){
            p.box(x-12,177,24,24,12,white,.86f,true);
            if(i==6)wheel::swatch(p,x,189,6,color());
        }
    }
    p.text(L"Center dot",20,208,94,34,13);chrome::toggle(p,117,214,opt.aimDot,902);
    p.text(L"Outline",185,208,86,34,13);chrome::toggle(p,286,214,opt.aimOutline,903);
    const wchar_t* labels[]={L"Length",L"Gap",L"Thickness",L"Opacity",L"Horizontal",L"Vertical"};
    for(int i=0;i<6;i++){
        int cy=260+i*32;
        p.text(!i&&opt.aimStyle?L"Size":labels[i],20,cy-14,88,28,12.5f,dim);
        if(!usable(i)){p.text(L"—",272,cy-14,52,28,12,dim,true);continue;}
        chrome::slider(p,110,cy,150,float(value(i)-lo[i])/(hi[i]-lo[i]),held==i);
        p.text(to_wstring(value(i))+(i>=3?L"%":L" px"),268,cy-14,56,28,12,white,false,true,false,true);
    }
    p.box(18,440,308,1,0,white,.1f);
    p.text(L"Reset",20,448,67,30,12,dim,false,true);
    p.text(L"Center",93,448,66,30,12,dim,false,true);
    p.text(active?L"Move to this screen":L"Enable on this screen",156,448,168,30,12,accent,false,true,false,true);
}
void slide(int x){
    int n=lo[held]+lround(clamp((x-110)/150.f,0.f,1.f)*(hi[held]-lo[held]));
    if(value(held)==n)return;
    value(held)=n;sync();motion::request();
}
bool pickImage(){
    auto file=chooseFile(L"Choose a crosshair",L"Images\0*.png;*.jpg;*.jpeg;*.bmp;*.gif\0\0");
    if(file.empty())return false;
    auto art=PathIsUNCW(file.c_str())?Art{}:readStartArt(file);
    if(!art){MessageBoxW(pop,L"Choose a readable local image. A transparent PNG works best.",L"Crosshair",MB_OK);return false;}
    image=art;loaded=opt.aimImage=file;opt.aimStyle=6;return true;
}
void click(int x,int y){
    if(y<46&&x>=296){hidePanel();return;}
    if(y<46&&x>=125&&x<239){
        const vector<Str> modes={L"Standard · Layered",L"GPU · DirectComposition"};
        int mode=choose(modes,modes[studioPrefs::gpuReticle]);if(mode<0)return;
        studioPrefs::gpuReticle=mode;studioPrefs::io(true);sync();drawPanel();return;
    }
    if((y<46&&x>=239)||(y>=445&&x>=156)){
        if(!active||y>=445)display=MonitorFromWindow(pop,MONITOR_DEFAULTTONEAREST);
        active=y>=445||!active;
    }else if(y>=136&&y<168){
        if(x>=220){if(!pickImage())return;}
        else{
            int k=choose(styles,styles[opt.aimStyle]);if(k<0)return;
            if(k==6&&!image&&!pickImage())return;
            opt.aimStyle=k;
        }
    }else if(y>=173&&y<=205&&x>=15&&x<330){
        int k=(x-15)/45;
        if(k==6){int c=wheel::chooseColor(color());if(c<0)return;opt.aimRGB=c;}
        opt.aimColor=k;
    }else if(y>=208&&y<242){
        if(x<166)opt.aimDot=!opt.aimDot;else opt.aimOutline=!opt.aimOutline;
    }else if(y>=244&&y<436&&x>=98&&x<=272){
        int i=(y-244)/32;if(!usable(i))return;
        held=i;SetCapture(pop);slide(x);return;
    }else if(y>=445&&x<88){
        opt.aim={10,3,2,95,0,0};opt.aimColor=1;opt.aimStyle=0;opt.aimDot=false;opt.aimOutline=true;
    }else if(y>=445&&x<156)value(4)=value(5)=0;
    else return;
    sync();drawBar();drawPanel();opt.profile(true);
}
}
