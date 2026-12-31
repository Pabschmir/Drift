// Interactive test account only. No hooks, input injection, capture or shell replacement.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <shellapi.h>
#include <cstdio>
#include <cwchar>

namespace {
NOTIFYICONDATAW icon{sizeof(icon)};
unsigned leftClicks{},doubleClicks{},rightClicks{},changes{},shown{};
bool tracking=false;
constexpr UINT callback=WM_APP+1;
bool testSession(){
    DWORD session=0;
    if(!ProcessIdToSessionId(GetCurrentProcessId(),&session)||!session||
       session!=WTSGetActiveConsoleSessionId())return false;
    WCHAR computer[MAX_COMPUTERNAME_LENGTH+1]{},account[64]{},domain[256]{};
    DWORD size=ARRAYSIZE(computer),bytes=SECURITY_MAX_SID_SIZE,n=ARRAYSIZE(domain);
    if(!GetComputerNameW(computer,&size))return false;
    swprintf_s(account,L"%ls\\DriftTest",computer);
    SID_NAME_USE type{};
    alignas(DWORD) BYTE sid[SECURITY_MAX_SID_SIZE]{};
    if(!LookupAccountNameW(nullptr,account,sid,&bytes,domain,&n,&type)||type!=SidTypeUser)return false;
    HANDLE token{};
    if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token))return false;
    alignas(TOKEN_USER) BYTE user[sizeof(TOKEN_USER)+SECURITY_MAX_SID_SIZE]{};
    TOKEN_ELEVATION_TYPE elevation{};
    bool ok=GetTokenInformation(token,TokenUser,user,sizeof(user),&bytes)&&
        EqualSid(sid,reinterpret_cast<TOKEN_USER*>(user)->User.Sid)&&
        GetTokenInformation(token,TokenElevationType,&elevation,sizeof(elevation),&bytes)&&
        elevation==TokenElevationTypeDefault;
    CloseHandle(token);
    bytes=sizeof(sid);BOOL admin=TRUE;
    return ok&&CreateWellKnownSid(WinBuiltinAdministratorsSid,nullptr,sid,&bytes)&&
        CheckTokenMembership(nullptr,sid,&admin)&&!admin;
}
void showMenu(HWND w){
    HMENU menu=CreatePopupMenu();
    if(!menu)return;
    AppendMenuW(menu,MF_STRING|MF_DISABLED,0,L"DriftTest notification icon");
    AppendMenuW(menu,MF_STRING,1,L"Dismiss");
    AppendMenuW(menu,MF_STRING,2,L"Exit fixture");
    NOTIFYICONIDENTIFIER id{sizeof(id),w,1};
    RECT box{};POINT pt{};
    if(SUCCEEDED(Shell_NotifyIconGetRect(&id,&box))){pt.x=box.left;pt.y=box.top;}
    else if(!GetCursorPos(&pt)){DestroyMenu(menu);return;}
    printf("requested %ld,%ld\n",pt.x,pt.y);
    SetForegroundWindow(w);
    tracking=true;
    SetTimer(w,2,300,nullptr);
    int result=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,w,nullptr);
    KillTimer(w,2);tracking=false;
    DestroyMenu(menu);
    PostMessageW(w,result==2?WM_CLOSE:WM_NULL,0,0);
}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM key,LPARAM value){
    if(msg==callback){
        if(value==WM_LBUTTONUP)++leftClicks;
        if(value==WM_LBUTTONDBLCLK)++doubleClicks;
        if(value==WM_RBUTTONUP&&!tracking){++rightClicks;showMenu(w);}
        return 0;
    }
    if(msg==WM_TIMER&&key==2){
        KillTimer(w,2);
        // Check only this thread's actual popup, after any placement correction.
        EnumThreadWindows(GetCurrentThreadId(),[](HWND m,LPARAM owner)->BOOL{
            WCHAR cls[32]{};RECT r{};
            if(GetWindow(m,GW_OWNER)==reinterpret_cast<HWND>(owner)&&IsWindowVisible(m)&&
               GetClassNameW(m,cls,ARRAYSIZE(cls))&&!wcscmp(cls,L"#32768")&&GetWindowRect(m,&r)){
                ++shown;printf("visible %ld,%ld to %ld,%ld\n",r.left,r.top,r.right,r.bottom);
            }
            return TRUE;
        },reinterpret_cast<LPARAM>(w));
        return 0;
    }
    if(msg==WM_TIMER&&key==1){
        icon.hIcon=LoadIconW(nullptr,(changes%2)?IDI_INFORMATION:IDI_WARNING);
        if(!Shell_NotifyIconW(NIM_MODIFY,&icon))PostMessageW(w,WM_CLOSE,0,0);
        else ++changes;
        return 0;
    }
    if(msg==WM_TIMER&&key==3){
        KillTimer(w,3);if(tracking)EndMenu();PostMessageW(w,WM_CLOSE,0,0);return 0;
    }
    if(msg==WM_DESTROY){
        Shell_NotifyIconW(NIM_DELETE,&icon);PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(w,msg,key,value);
}
}
int main(){
    if(!testSession())return 2;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW c{};c.lpfnWndProc=proc;c.hInstance=GetModuleHandleW(nullptr);c.lpszClassName=L"Drift.Test.NativeTray";
    if(!RegisterClassW(&c))return 3;
    HWND w=CreateWindowExW(WS_EX_TOOLWINDOW,c.lpszClassName,L"DriftTest",WS_POPUP,0,0,0,0,nullptr,nullptr,c.hInstance,nullptr);
    if(!w)return 4;
    icon.hWnd=w;icon.uID=1;icon.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;icon.uCallbackMessage=callback;
    icon.hIcon=LoadIconW(nullptr,IDI_INFORMATION);wcscpy_s(icon.szTip,L"DriftTest fixture");
    if(!SetTimer(w,3,300000,nullptr)||!SetTimer(w,1,3000,nullptr)||!Shell_NotifyIconW(NIM_ADD,&icon)){
        DestroyWindow(w);return 5;
    }
    puts("DriftTest fixture active for five minutes. Right-click to exit.");
    MSG m{};
    while(GetMessageW(&m,nullptr,0,0)>0)DispatchMessageW(&m);
    printf("left-up=%u double=%u right=%u updates=%u visible-samples=%u\n",leftClicks,doubleClicks,rightClicks,changes,shown);
}
