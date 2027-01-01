// Private, unswitched desktop. Never install hooks, inject input or call Explorer.
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <map>
#include <memory>
#include <atomic>
#include <cmath>
#include <cstdio>
#include "../source/Layout.h"
#include "../source/ShellWait.h"
using namespace std;
using Str=wstring;
using Art=shared_ptr<int>;
namespace ui=layout;
bool test=false,closing=false,replaceBar=false,autoDock=true,fullscreen=false,inMenu=false;
HWND bar{},dock{},pop{};
namespace appbars {
struct Identity { HWND desktop{},task{};DWORD pid{};bool operator==(const Identity&)const=default; };
Identity current;
Identity probe(){return current;}
DWORD owner(HWND w){DWORD pid=0;GetWindowThreadProcessId(w,&pid);return pid;}
unsigned generation=1;
bool available=true,placed=false,scheduled=false;
void refresh(){}
bool settled(){return available&&placed;}
void schedule(){scheduled=true;}
void cancel(){scheduled=false;}
unsigned attempts=0;
}
#include "../source/TraySession.h"
namespace shellGuard {
struct Journal {LONG child{},finished=1,secondaryPending{},secondaryRetry{};appbars::Identity launch;};
LONG read(LONG& value){return value;}
bool restore(Journal&){return false;}
bool canVerify=false;
bool verifyRelease(Journal&){return canVerify;}
struct Link {
    Journal journal{};
    Journal* state=&journal;
    HANDLE done{},ready{};
    bool create(int,Str,appbars::Identity id){
        journal.launch=id;
        ready=CreateEventW(nullptr,TRUE,FALSE,nullptr);done=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        return ready&&done;
    }
    void close(){if(ready)CloseHandle(ready);if(done)CloseHandle(done);done=ready=nullptr;}
};
}
constexpr int guardLease=0;
Str guardName(DWORD){return {};}
Str controlHint;
extern shellGuard::Link guardLink;
bool failReady=true,failLaunch=false;
BOOL fakeProcess(PCWSTR app,PCWSTR command,BOOL inherit,DWORD flags,STARTUPINFOW* si,PROCESS_INFORMATION* out){
    wchar_t path[4096]{};
    if(!GetModuleFileNameW(nullptr,path,4096)||wcscmp(path,app)||inherit||flags!=CREATE_NO_WINDOW||
       !(si->dwFlags&STARTF_USESHOWWINDOW)||si->wShowWindow!=SW_HIDE||
       L"\""+Str(path)+L"\" --guard "+to_wstring(GetCurrentProcessId())!=command)return FALSE;
    if(failLaunch){SetLastError(ERROR_ACCESS_DENIED);return FALSE;}
    out->hThread=CreateEventW(nullptr,TRUE,TRUE,nullptr);
    out->hProcess=CreateEventW(nullptr,TRUE,failReady,nullptr);
    if(!failReady)SetEvent(guardLink.ready);
    return TRUE;
}
namespace trayUpdates {
void start();void stop();
LRESULT CALLBACK receive(HWND,UINT,WPARAM,LPARAM){return 0;}
}
int scans=0;
void scanTray(){++scans;}
void cancelTrayWork(){}
namespace health{bool safe=false;}
void shellTrace(const wchar_t*){}
vector<string> stages;
DWORD launchError=0;
void shellStage(const char* stage,DWORD code=0){
    stages.push_back(stage);
    if(stages.back()=="ui.launch.failed")launchError=code;
}
bool shellFailure(const char* stage,DWORD code=0){shellStage(stage,code);return false;}
Str lower(Str s){for(auto& ch:s)ch=towlower(ch);return s;}
Str dockKey(Str s){return lower(s);}
Str label(Str path){return path.substr(0,path.rfind(L'.'));}
struct TrayButton {Str name,help;};
struct {int barEdge=ABE_TOP,dockEdge=ABE_BOTTOM;bool winStart=true;} opt;
namespace studioPrefs {bool altTab=false;}
namespace appearance {int sensitivity=2,hideDelay=200;}
namespace dockScreen {bool secondary=false;RECT other{-1080,-347,0,1537};}
RECT desktopArea{0,30,3440,1440};
int screenH=1440,shelfWidth=420;
int scale=100;
int dxp(float value){return lround(value*scale/100);}
bool dockSide(){return opt.dockEdge==ABE_LEFT||opt.dockEdge==ABE_RIGHT;}
struct Composition {void Commit(){}} composition;
auto comp=&composition;
namespace motion {int scaledDuration(int ms){return ms;}}
namespace attention {ULONGLONG holdUntil=0;}
bool movingDock=false,sideGesture=false;
void hidePreview(){}
bool previewOpen(){return false;}
void magnify(int){}
void syncGlass(){}
void dockSides(){}
int slides=0;
void dockSlide(float,bool show){if(show)++slides;}
POINT cursor{1400,800};
int masked=0;
bool allowHook=true;
HHOOK fakeHook(){return allowHook?reinterpret_cast<HHOOK>(1):nullptr;}
UINT fakeSend(INPUT* keys){
    if(keys[0].ki.wVk!=0xE8||!(keys[2].ki.dwFlags&KEYEVENTF_KEYUP))return 0;
    ++masked;return 3;
}
HWND relayWindow(){return CreateWindowExW(0,L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);}
#define CreateProcessW(a,b,c,d,e,f,g,h,i,j) fakeProcess(a,b,e,f,i,j)
#define RegisterClassW(a) 1
#define CreateWindowExW(...) relayWindow()
#define SetWindowsHookExW(...) fakeHook()
#define UnhookWindowsHookEx(...) ((void)0)
HWND mockMenu{};
int fixturePopupClass(HWND w,wchar_t* text,int n){
    if(w==mockMenu&&n>=7){wcscpy(text,L"#32768");return 6;}
    return GetClassNameW(w,text,n);
}
int heldKey=0;
#define GetAsyncKeyState(k) (int(k)==heldKey?0x8000:0)
#define CallNextHookEx(...) 0
#define SendInput(n,k,s) fakeSend(k)
#define GetCursorPos(p) (*(p)=cursor)
#define GetDpiForWindow(w) ((w)==dock?UINT(96*scale/100):(::GetDpiForWindow)(w))
#define GetMessagePos() MAKELONG(cursor.x,cursor.y)
int warnings=0;
#define MessageBoxW(...) (++warnings)
#include "CurrentDesktop.inc"
#undef MessageBoxW
#undef CreateProcessW
#undef RegisterClassW
#undef CreateWindowExW
#undef GetCursorPos
#undef GetMessagePos

#define CHECK(x) do{if(!(x)){printf("FAIL line %d, %s (error %lu)\n",__LINE__,#x,GetLastError());return 1;}}while(0)
DWORD WINAPI syncWorker(void* target){
    return SendMessageW((HWND)target,WM_GETTEXTLENGTH,0,0)==4?0:1;
}
int exercise(){
    auto instance=GetModuleHandleW(nullptr);
    auto make=[&](PCWSTR cls){
        WNDCLASSW wc{};wc.lpfnWndProc=fixtureProc;wc.hInstance=instance;wc.lpszClassName=cls;
        if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return HWND{};
        return CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,cls,L"test",WS_POPUP,0,0,80,70,
                               nullptr,nullptr,instance,nullptr);
    };
    bar=make(L"DriftFixture");dock=make(L"DriftFixture");pop=make(L"DriftFixture");
    edge=make(L"DriftFixture");
    CHECK(bar&&dock&&pop&&edge);
    SetWindowLongPtrW(edge,GWL_EXSTYLE,GetWindowLongPtrW(edge,GWL_EXSTYLE)|WS_EX_LAYERED);
    CHECK(SetLayeredWindowAttributes(edge,0,1,LWA_ALPHA));
    // Old wait cannot complete when the other thread needs a sent reply.
    HANDLE worker=CreateThread(nullptr,0,syncWorker,bar,0,nullptr);
    CHECK(worker&&WaitForMultipleObjects(1,&worker,FALSE,120)==WAIT_TIMEOUT);
    CHECK(shellGuard::waitForGuard(1,&worker,1000)==WAIT_OBJECT_0);
    DWORD code=1;CHECK(GetExitCodeThread(worker,&code)&&!code);
    CloseHandle(worker);
    puts("PASS blocked wait control and synchronous reply during guard handoff");
    appbars::current={bar,pop,GetCurrentProcessId()};
    wantTaskbar=true;startReplacement();
    CHECK(appbars::scheduled&&!replaceBar&&!guardProcess);
    CHECK(stages.back()=="ui.placement.pending");
    appbars::placed=true;failLaunch=true;
    CHECK(!launchGuard()&&!guardProcess&&launchError==ERROR_ACCESS_DENIED);
    guardLink.close();failLaunch=false;stages.clear();
    startReplacement();
    CHECK(wantTaskbar&&!replaceBar&&!guardProcess&&!trayUpdates::receiver&&scans==1&&!recoveryBlocked);
    CHECK(stages.size()>=3&&stages[1]=="ui.launched"&&stages[2]=="ui.child.early.exit");
    for(int pct:{100,125,150,200}){
        int gap=MulDiv(54,pct,100);
        CHECK(nativeDockBottom(1440,1440,true,false,gap)==1440);
        CHECK(nativeDockBottom(1440,1380,true,false,gap)==1380);
        CHECK(nativeDockBottom(1440,1440,false,false,gap)==1440-gap);
        CHECK(nativeDockBottom(1440,1440,false,true,gap)==1440);
    }
    puts("PASS 16 dock clearances, replacement pending, coexistence, low dock, work reservation");
    desktopArea.bottom=1386;resetEdge();
    RECT rect{};CHECK(GetWindowRect(edge,&rect)&&rect.top==1384&&rect.bottom==1440);
    auto region=CreateRectRgn(0,0,0,0);
    CHECK(GetWindowRgn(edge,region)!=ERROR&&PtInRegion(region,10,0)&&!PtInRegion(region,10,10)&&PtInRegion(region,10,55));
    DeleteObject(region);
    CHECK(WindowFromPoint({100,1384})==edge&&WindowFromPoint({100,1400})!=edge&&WindowFromPoint({100,1439})==edge);
    // Both approaches must reveal while the native taskbar still owns the gap.
    for(LONG y:{1439,1384}){
        checkEdge();CHECK(tucked);
        ShowWindow(dock,SW_HIDE);
        auto target=WindowFromPoint({100,y});
        CHECK(target==edge);
        SendMessageW(target,WM_MOUSEMOVE,0,MAKELPARAM(100,y-rect.top));
        CHECK(!tucked&&IsWindowVisible(dock)&&!replaceBar);
    }
    CHECK(slides==2);slides=0;
    autoDock=false;resetEdge();
    CHECK(!IsWindowVisible(edge)&&IsWindowVisible(dock));
    autoDock=true;resetEdge();
    CHECK(IsWindowVisible(edge));
    stages.clear();failReady=false;startReplacement();
    CHECK(guardProcess&&replaceBar&&trayUpdates::receiver&&trayUpdates::bound.current()&&scans==2);
    CHECK((stages==vector<string>{"ui.placed","ui.launched","ui.ready","ui.active","tray.active"}));
    puts("PASS distinct launch error, immediate exit, placement and receiver stage order");
    puts("PASS pending appbar, guard exit before ready, inactive edge, retry, receiver and rescan");
    desktopArea.bottom=1440;
    for(bool second:{false,true})for(int factor:{100,125,150})for(int side:{ABE_BOTTOM,ABE_LEFT,ABE_TOP,ABE_RIGHT}){
        dockScreen::secondary=second;opt.dockEdge=side;scale=factor;
        resetEdge();
        CHECK(IsWindowVisible(edge)&&GetWindowRect(edge,&rect));
        auto expected=appbars::stripRect(dockArea(),side,max(1,MulDiv(2,GetDpiForWindow(dock),96)));
        CHECK(EqualRect(&rect,&expected));
        if(side==ABE_BOTTOM)CHECK(rect.bottom-rect.top==(factor==100?2:3));
        POINT hit{(rect.left+rect.right)/2,(rect.top+rect.bottom)/2};
        CHECK(WindowFromPoint(hit)==edge);
        for(int i=0;i<20;++i){
            // Interrupt a tuck before its hide timer, then exercise a completed hide.
            checkEdge();CHECK(tucked);
            if(i%2)ShowWindow(dock,SW_HIDE);
            POINT at=i%3==0?hit:i%3==1?POINT{rect.left,rect.top}:POINT{rect.right-1,rect.bottom-1};
            auto target=WindowFromPoint(at);
            CHECK(target==edge);
            for(int repeat=0;repeat<2;++repeat)
                SendMessageW(target,WM_MOUSEMOVE,0,MAKELPARAM(at.x-rect.left,at.y-rect.top));
            auto bounds=dockBounds(shelfWidth);
            RECT actual{};
            CHECK(!tucked&&IsWindowVisible(dock)&&GetWindowRect(dock,&actual)&&EqualRect(&actual,&bounds));
            CHECK(GetWindowLongPtrW(dock,GWL_EXSTYLE)&WS_EX_TOPMOST);
        }
        dockFullscreen=true;resetEdge();
        CHECK(!IsWindowVisible(edge)&&!IsWindowVisible(dock));
        dockFullscreen=false;resetEdge();
        CHECK(IsWindowVisible(edge)&&IsWindowVisible(dock));
    }
    CHECK(slides==480);
    puts("PASS 2 inactive and 480 active paired dock deliveries (corners and interrupted hides), real HWND bounds, visibility and topmost, synthetic topology and scale");
    auto key=[](DWORD v,bool down){
        KBDLLHOOKSTRUCT k{};k.vkCode=v;
        return onStartKey(HC_ACTION,down?WM_KEYDOWN:WM_KEYUP,LPARAM(&k));
    };
    allowHook=false;CHECK(!bindStartKey(true)&&opt.winStart);allowHook=true;CHECK(bindStartKey(true));
    MSG msg{};
    for(int i=0;i<20;++i)for(int vk:{VK_LWIN,VK_RWIN}){
        CHECK(!key(vk,true));
        heldKey=vk;CHECK(!key(vk,true));heldKey=0;
        CHECK(key(vk,false)==1);
        CHECK(PeekMessageW(&msg,bar,openLauncher,openLauncher,PM_REMOVE));
        CHECK(!PeekMessageW(&msg,bar,openLauncher,openLauncher,PM_REMOVE));
    }
    for(int modifier:{VK_CONTROL,VK_SHIFT,VK_MENU}){
        heldKey=modifier;
        CHECK(!key(VK_LWIN,true)&&!key(VK_LWIN,false));
    }
    heldKey=0;
    for(auto k:{'E','R','D','L'}){
        CHECK(!key(VK_RWIN,true)&&!key(k,true)&&!key(k,false)&&!key(VK_RWIN,false));
    }
    opt.winStart=false;CHECK(!key(VK_LWIN,true)&&!key(VK_LWIN,false)&&masked==40);
    CHECK(bindStartKey(false)&&!startHook&&!PeekMessageW(&msg,bar,openLauncher,openLauncher,PM_REMOVE));
    puts("PASS hook failure, 40 standalone Win dispatches with repeats, modifiers, E/R/D/L chords and disabled passthrough, synthetic keys only");
    vector<TrayItem> items{{L"fixture",L"obs64"},{L"other",L"other"}};
    CHECK(trayArtwork(items,{L"OBS Studio",L"other"})==&items[0]);
    vector<TrayItem> ambiguous{{L"a",L"same"},{L"b",L"same"}};
    CHECK(!trayArtwork(ambiguous,{L"same",L""}));
    auto owner=traySession::ownerOf(bar);
    CHECK(owner.valid());
    auto& item=items[0];item.liveName=L"OBS Studio";
    auto& image=trayUpdates::latest[item.path];
    image.owner=owner;image.pixels=make_shared<int>(9);image.retired=make_shared<atomic<bool>>(false);
    trayUpdates::overlay(items);
    CHECK(item.snapshot==image.pixels&&!item.callback.window);
    item.process=owner.app;image.pixels=make_shared<int>(11);
    trayUpdates::overlay(items);
    CHECK(item.snapshot==image.pixels&&item.callback==owner);
    auto changed=item.process;changed.low++;item.process=changed;
    image.pixels=make_shared<int>(12);trayUpdates::overlay(items);CHECK(*item.snapshot==11);
    vector<TrayItem> only{{L"uia:obs studio",L"OBS",L"",L"",{},L"OBS Studio"}};
    trayUpdates::latest[L"obs64.exe"]=image;
    trayUpdates::overlay(only);
    CHECK(only.front().snapshot==image.pixels&&!only.front().callback.window);
    trayUpdates::latest[L"obs32.exe"]=image;
    trayUpdates::overlay(only);
    CHECK(!only.front().snapshot);
    cursor={-1060,-370};captureTrayPoint(item);
    cursor={800,100};captureTrayPoint(item);
    auto at=trayMenuOrigin(item.click,{-1080,-347,0,1537},320,500,4);
    CHECK(at.x==-1060&&at.y==-343);
    auto overflow=make(L"NotifyIconOverflowWindow");CHECK(overflow);
    ShowWindow(overflow,SW_SHOWNOACTIVATE);
    auto scope=traySession::capture();
    showOverflowHere(overflow,scope,{150,120});
    CHECK(adjustedTray.window==overflow&&adjustedTray.matches());
    ShowWindow(overflow,SW_HIDE);restoreOverflow();
    CHECK(GetWindowRect(overflow,&rect)&&rect.left==0&&rect.top==0);
    DestroyWindow(overflow);
    // Only the class string is substituted. No real menu, input or Explorer.
    auto menu=make(L"DriftFixture");CHECK(menu);
    ShowWindow(menu,SW_SHOWNOACTIVATE);
    item.callback=owner;item.scope=scope;item.anchored=true;item.click={150,120};
    auto request=make_shared<traySession::Request>(scope);
    expectTrayPopup(item,request);
    CHECK(trayPopup.invoked);
    *request->invoked=500;
    auto unmoved=[&]{return GetWindowRect(menu,&rect)&&rect.left==0&&rect.top==0&&trayPopup.invoked;};
    positionTrayPopup(menu,501);CHECK(unmoved()); // unowned
    SetWindowLongPtrW(menu,GWLP_HWNDPARENT,LONG_PTR(bar));
    CHECK(GetWindow(menu,GW_OWNER)==bar);
    positionTrayPopup(menu,501);CHECK(unmoved()); // custom class
    mockMenu=menu;
    positionTrayPopup(menu,499);CHECK(unmoved());
    positionTrayPopup(menu,1701);CHECK(unmoved());
    ++appbars::generation;
    positionTrayPopup(menu,501);CHECK(unmoved());
    --appbars::generation;
    ++trayPopup.work.top;
    positionTrayPopup(menu,501);CHECK(unmoved());
    --trayPopup.work.top;
    auto origin=trayMenuOrigin(item.click,trayPopup.work,80,70,4);
    positionTrayPopup(menu,501);
    CHECK(!trayPopup.invoked&&GetWindowRect(menu,&rect)&&rect.left==origin.x&&rect.top==origin.y);
    CHECK(DestroyWindow(menu));
    puts("PASS owned surrogate popup movement, unrelated/custom/stale/late and changed work area rejected");
    puts("PASS tray artwork refresh, ambiguous and stale process, signed click, owned overflow placement and restore");
    guardLink.journal.secondaryPending=1;
    manualTaskbarRetry();
    CHECK(guardLink.journal.secondaryRetry==1&&replaceBar&&trayUpdates::receiver);
    SetEvent(guardProcess);restoreShell();
    CHECK(!replaceBar&&!trayUpdates::receiver&&!guardProcess&&!recoveryBlocked);
    recoveryBlocked=releasePending=true;
    guardLink.journal.finished=-1;
    guardExits=taskbarAttempts=8;
    manualTaskbarRetry();
    CHECK(warnings==1&&recoveryBlocked&&releasePending&&wantTaskbar&&!guardProcess&&taskbarAttempts==8);
    shellGuard::canVerify=true;
    manualTaskbarRetry();
    CHECK(!recoveryBlocked&&!releasePending&&wantTaskbar&&taskbarAttempts==1&&!guardExits&&!guardProcess);
    KillTimer(bar,taskbarRetry);
    puts("PASS manual Retry refused unverified release and armed one verified attempt without toggling intent");
    for(auto window:{edge,dock,pop,bar})DestroyWindow(window);
    return 0;
}
int main(){
    auto name=L"Drift.Test.Desktop."+to_wstring(GetCurrentProcessId())+L"."+to_wstring(GetTickCount64());
    auto original=GetThreadDesktop(GetCurrentThreadId());
    auto desktop=CreateDesktopW(name.c_str(),nullptr,nullptr,0,DESKTOP_CREATEWINDOW|DESKTOP_READOBJECTS|DESKTOP_WRITEOBJECTS,nullptr);
    CHECK(desktop&&desktop!=original&&SetThreadDesktop(desktop));
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    int result=exercise();
    if(result)return result; // process exit also destroys any windows from a failed case
    CHECK(SetThreadDesktop(original)&&CloseDesktop(desktop));
    return result;
}
