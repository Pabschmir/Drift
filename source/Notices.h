// Windows owns notification consent.
enum class NoticeAccess{Portable,Ready,Ask,Denied,Pending,Paused,Error};
NoticeAccess permission=NoticeAccess::Portable;
bool noticesLoaded=false;
long long lastArrival=0;
deque<Alert> bannerQueue;
void nextToast();
unsigned noticeGeneration=0;
bool dismissingAll=false;
HWND toast=nullptr;
Panel toastSurface;
Alert currentToast;
bool hasIdentity(){
    using GetName=LONG(WINAPI*)(UINT32*,PWSTR);
    auto get=(GetName)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"GetCurrentPackageFullName");
    UINT32 n=512;wchar_t full[512]{};
    return get&&get(&n,full)==ERROR_SUCCESS;
}
bool openSource(Str id);
bool leavingToast=false;
void closeToast(){
    leavingToast=false;
    bannerQueue.clear();
    if(!toast)return;
    KillTimer(bar,42);ShowWindow(toast,SW_HIDE);currentToast={};
}
struct ToastMove{bool captured=false,moved=false;POINT down{},origin{};} toastMove;
int toastTop(){return top+barHeightPx()+px(8);}
int toastRangeX(){return max(0,screenW-px(344));}
int toastRangeY(){return max(0,bottom-toastTop()-px(96));}
bool toastInput(UINT msg,int x,int y){
    if(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK){
        if(leavingToast){leavingToast=false;toastSurface.visual->SetOffsetY(0.f);comp->Commit();}
        if(x>292&&y<44){nextToast();return true;}
        KillTimer(bar,42);toastMove={};toastMove.captured=true;
        GetCursorPos(&toastMove.down);ClientToScreen(toast,&toastMove.origin);SetCapture(toast);
    }else if(msg==WM_MOUSEMOVE&&toastMove.captured){
        POINT pt;GetCursorPos(&pt);
        int dx=pt.x-toastMove.down.x,dy=pt.y-toastMove.down.y;
        if(!toastMove.moved&&abs(dx)+abs(dy)<px(5))return true;
        toastMove.moved=true;
        int left=clamp(int(toastMove.origin.x)+dx,0,toastRangeX());
        int up=toastTop()+clamp(int(toastMove.origin.y)+dy-toastTop(),0,toastRangeY());
        SetWindowPos(toast,HWND_TOPMOST,left,up,0,0,SWP_NOSIZE|SWP_NOACTIVATE);
    }else if(msg==WM_LBUTTONUP&&toastMove.captured){
        toastMove.captured=false;ReleaseCapture();
        if(toastMove.moved){
            RECT r{};GetWindowRect(toast,&r);opt.anchor=3;
            opt.customX=clamp(MulDiv(r.left,10000,max(1,toastRangeX())),0,10000);
            opt.customY=clamp(MulDiv(r.top-toastTop(),10000,max(1,toastRangeY())),0,10000);
            persist();drawPanel();SetTimer(bar,42,2200,nullptr);
        }else{
            auto source=currentToast.source;nextToast();markApp(source);
            if(source.starts_with(L"drift.note."))sticky::open(_wtoi(source.c_str()+11));
            else if(source==L"drift.timer")return true;
            else if(source==L"drift.demo")openSource(source);else if(!openSource(source))PostMessage(bar,WM_APP+56,0,0);
        }
    }else if(msg==WM_CAPTURECHANGED&&toastMove.captured){
        toastMove.captured=false;SetTimer(bar,42,1800,nullptr);
    }else return false;
    return true;
}
// Only suppress a toast surface while a real Drift replacement is visible.
void hideDuplicate(HWND w){
    if(!opt.hideNative||notifyPaused||!opt.banners||plusui::quiet()||fullscreen||!toast||!IsWindowVisible(toast)||
       currentToast.source.empty()||currentToast.source==L"drift.demo"||!w||!IsWindowVisible(w))return;
    wchar_t clsName[96]{},title[96]{};
    if(!GetClassNameW(w,clsName,96)||wcscmp(clsName,L"Windows.UI.Core.CoreWindow"))return;
    if(!GetWindowTextW(w,title,96))return;
    auto label=lower(title);
    if(label!=L"new notification"&&label!=L"new notification from "+lower(currentToast.app))return;
    DWORD pid=0;GetWindowThreadProcessId(w,&pid);
    Str exe=lower(processPath(pid));
    if(exe.ends_with(L"\\shellexperiencehost.exe")||exe.ends_with(L"\\shellhost.exe"))ShowWindowAsync(w,SW_HIDE);
}
void paintBanner(Paint& p,const Alert& a){
    p.component=11;
    p.light=plusui::isLight(false);p.glass(1,1,342,94,18,.93f);
    p.box(15,18,40,40,12,white,.11f);
    if(!paintLogo(p,packs::lookup(a.source,a.app,a.logo),21,24,28))p.glyph(0xEA8F,35,38,20);
    p.text(a.app,67,10,228,22,design::type::secondary,dim);
    p.glyph(0xE711,318,22,11,dim);
    p.text(a.title,67,32,261,24,design::type::label,white,false,true);
    p.text(a.body,67,56,261,24,design::type::description,dim);
}
void banner(const Alert& a,bool demo=false,bool withChime=true){
    if(((test||!toast)&&!appearance::auditChimes)||(!demo&&(!opt.banners||plusui::quiet()||noticeOpen||fullscreen)))return;
    if(toastMove.captured)return;
    if(withChime)appearance::chime(a.source==L"drift.demo"?studioPrefs::voices[studioPrefs::Reminder]:studioPrefs::selectSound(a.source));
    if(test)return;
    currentToast=a;
    toastSurface.draw(344,96,[&](Paint& p){
        paintBanner(p,a);
    });
    int w=px(344),x=opt.anchor==0?px(10):opt.anchor==1?(screenW-w)/2:screenW-w-px(10);
    if(opt.barEdge==ABE_LEFT&&opt.anchor==0)x+=barHeightPx();
    if(opt.barEdge==ABE_RIGHT&&opt.anchor==2)x-=barHeightPx();
    int y=toastTop();if(opt.anchor==3){x=MulDiv(opt.customX,toastRangeX(),10000);y+=MulDiv(opt.customY,toastRangeY(),10000);}
    leavingToast=false;
    if(motion::enabled&&design::intensity)toastSurface.visual->SetOffsetY(tween(-px(22),0,.14f).Get());
    else toastSurface.visual->SetOffsetY(0.f);
    comp->Commit();
    SetWindowPos(toast,HWND_TOPMOST,x,y,w,px(96),SWP_NOACTIVATE|SWP_SHOWWINDOW);
    if(!demo)hideDuplicate(FindWindowW(L"Windows.UI.Core.CoreWindow",L"New notification"));
    SetTimer(bar,42,a.source==L"drift.demo"?14000:5200,nullptr);
}
#include "Inbox.h"
void nextToast(){
    leavingToast=false;
    if(toast){KillTimer(bar,42);ShowWindow(toast,SW_HIDE);}currentToast={};
    while(!bannerQueue.empty()){
        auto item=bannerQueue.front();bannerQueue.pop_front();
        if(pendingAlert(item)){banner(item);return;}
    }
}
void expireToast(){
    if(!leavingToast&&motion::enabled&&design::intensity&&toast&&IsWindowVisible(toast)&&!toastMove.captured){
        leavingToast=true;
        toastSurface.visual->SetOffsetY(tween(0.f,-px(96),.085f).Get());comp->Commit();
        if(SetTimer(bar,42,UINT(ceil(motion::scaledDuration(85))),nullptr))return;
    }
    nextToast();
}
void forceNotice(){
    if(test)return;
    FILETIME f{};GetSystemTimeAsFileTime(&f);long long stamp=((long long)f.dwHighDateTime<<32)|f.dwLowDateTime;
    erase_if(alerts,[](auto& a){return a.source==L"drift.demo";});
    alerts.insert(alerts.begin(),{0,stamp,L"Drift",L"drift.demo",L"Test notification",L"Drag me to choose a position."});
    banner(alerts.front(),true);drawBar();drawPanel();
}
void testWindowsToast(){
    if(test||!hasIdentity())return;
    try{
        winrt::Windows::Data::Xml::Dom::XmlDocument xml;
        xml.LoadXml(L"<toast><visual><binding template=\"ToastGeneric\"><text>Drift test</text><text>Sent through Windows notifications</text></binding></visual></toast>");
        notice::ToastNotificationManager::CreateToastNotifier().Show(notice::ToastNotification(xml));
        SetTimer(bar,47,1000,nullptr);
    }catch(...){MessageBoxW(pop,L"Windows could not send a test from this app identity.",L"Drift",MB_OK);}
}
Str noticeAction(){
    switch(permission){
    case NoticeAccess::Portable:return L"Set up access";
    case NoticeAccess::Pending:return L"Waiting for Windows";
    case NoticeAccess::Denied:return L"Review permissions";
    case NoticeAccess::Error:return L"Check again";
    case NoticeAccess::Ready:return L"Disconnect";
    case NoticeAccess::Paused:return L"Reconnect";
    default:return L"Allow access";
    }
}
void connectNotices(bool prompt);
void disconnectNotices(){
    KillTimer(bar,100);
    ++noticeGeneration;dismissingAll=false;notifyPaused=true;notifyEnabled=false;noticeBusy=false;
    alerts.clear();inbox::reset();syncDockBadges();KillTimer(bar,15);closeToast();stopNotices();noticesLoaded=false;lastArrival=0;readApp.clear();
    permission=NoticeAccess::Paused;noticeStatus=L"Sync paused";persist();drawBar();drawPanel();
}
void accessClick(){
    if(test||permission==NoticeAccess::Pending)return;
    if(permission==NoticeAccess::Ready){disconnectNotices();return;}
    if(permission==NoticeAccess::Portable){
        Str folder=appPath();folder.resize(folder.find_last_of(L'\\')+1);
        auto setup=folder+L"Drift-Setup.exe";
        if(PathFileExistsW((folder+L"AppxManifest.xml").c_str())&&PathFileExistsW(setup.c_str())){
            ShellExecuteW(nullptr,L"open",setup.c_str(),L"/register",nullptr,SW_SHOWNORMAL);
            return;
        }
        MessageBoxW(pop,L"Portable Drift has no package identity. Exit Drift, install the signed MSIX from the Drift release page and launch Drift from Start. You can test banners without registration.",L"Windows notifications",MB_OK|MB_ICONINFORMATION);
        return;
    }
    if(permission==NoticeAccess::Denied){run(L"ms-settings:privacy-notifications");return;}
    notifyPaused=false;connectNotices(true);
}
