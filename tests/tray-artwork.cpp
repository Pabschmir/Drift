// Two owned message-only providers. No Explorer lookup, Shell_NotifyIcon, hooks or input.
#define _WIN32_WINNT 0x0A00
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <atomic>
#include <cstdio>
#include <map>
#include <memory>
#include "../source/Layout.h"
using namespace std;
using Str=wstring;
namespace ui=layout;
template<class T>using Ptr=Microsoft::WRL::ComPtr<T>;
Ptr<IWICImagingFactory> wic;
bool closing=false;
HWND bar{};
namespace appbars {
struct Identity{HWND desktop{},task{};DWORD pid{};bool operator==(const Identity&)const=default;};
Identity probe(){return {bar,bar,GetCurrentProcessId()};}
unsigned generation=1;
DWORD owner(HWND w){DWORD p=0;GetWindowThreadProcessId(w,&p);return p;}
}
#include "../source/TraySession.h"
Str label(const Str&){return L"fixture";}
Str dockKey(Str path){return path;}
Str processPath(DWORD pid){
    wchar_t path[MAX_PATH]{};DWORD size=MAX_PATH;
    auto h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!h)return {};
    bool ok=QueryFullProcessImageNameW(h,0,path,&size);
    CloseHandle(h);return ok?path:L"";
}
int paints=0,scans=0;
#define SetTimer(...) (++scans)
#include "CurrentArtwork.inc"
#undef SetTimer
#define CHECK(x) do{if(!(x)){printf("FAIL artwork line %d %s\n",__LINE__,#x);return 1;}}while(0)

Str providerClass(DWORD id){return L"Drift.TestOnly.Art."+to_wstring(id);}
HICON icons[2]{};
LRESULT CALLBACK callback(HWND w,UINT m,WPARAM a,LPARAM b){
    if(m==WM_APP&&a<2){if(b)Sleep(30);return LRESULT(icons[a]);}
    if(m==WM_TIMER||m==WM_CLOSE){PostQuitMessage(0);return 0;}
    return DefWindowProcW(w,m,a,b);
}
int provider(){
    auto cls=providerClass(GetCurrentProcessId());
    WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpfnWndProc=callback;wc.lpszClassName=cls.c_str();
    CHECK(RegisterClassW(&wc));
    auto w=CreateWindowExW(0,cls.c_str(),L"same",0,0,0,0,0,HWND_MESSAGE,nullptr,wc.hInstance,nullptr);
    CHECK(w&&SetTimer(w,1,10000,nullptr));
    BYTE mask[32]{},bits[32]{};
    for(auto& icon:icons){
        icon=CreateIcon(nullptr,16,16,1,1,mask,bits);CHECK(icon);
        memset(bits,255,sizeof(bits));
    }
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0)DispatchMessageW(&msg);
    for(auto icon:icons)CHECK(DestroyIcon(icon));
    CHECK(DestroyWindow(w));return 0;
}
struct Child{
    HWND w{};PROCESS_INFORMATION pi{};
    bool open(){
        auto path=processPath(GetCurrentProcessId());
        auto cmd=L"\""+path+L"\" --provider";
        STARTUPINFOW si{sizeof(si)};
        if(path.empty()||!CreateProcessW(path.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,
                                         nullptr,nullptr,&si,&pi))return false;
        CloseHandle(pi.hThread);
        auto cls=providerClass(pi.dwProcessId);
        for(int i=0;i<200&&WaitForSingleObject(pi.hProcess,10)==WAIT_TIMEOUT;++i){
            w=FindWindowExW(HWND_MESSAGE,nullptr,cls.c_str(),nullptr);
            if(w&&appbars::owner(w)==pi.dwProcessId)return true;
        }
        return false;
    }
    bool close(){
        if(!pi.hProcess)return true;
        if(w&&appbars::owner(w)==pi.dwProcessId)PostMessageW(w,WM_CLOSE,0,0);
        DWORD code=1;
        bool ok=WaitForSingleObject(pi.hProcess,2000)==WAIT_OBJECT_0&&GetExitCodeProcess(pi.hProcess,&code)&&!code;
        CloseHandle(pi.hProcess);pi.hProcess=nullptr;return ok;
    }
    ~Child(){close();}
};
int exercise(){
    Child a,b;
    CHECK(a.open()&&b.open());
    auto path=processPath(a.pi.dwProcessId);
    CHECK(!path.empty()&&path==processPath(b.pi.dwProcessId)&&a.pi.dwProcessId!=b.pi.dwProcessId);
    auto packet=[](HWND w,DWORD verb,int variant=0,bool delay=false){
        DWORD_PTR icon=0;
        if(verb!=NIM_DELETE&&!SendMessageTimeoutW(w,WM_APP,variant,delay,SMTO_ABORTIFHUNG,1000,&icon))return false;
        DWORD words[]={0x34753423,verb,24,DWORD(HandleToLong(w)),7,NIF_ICON,0,DWORD(icon)};
        COPYDATASTRUCT data{1,sizeof(words),words};
        auto owner=trayUpdates::packetOwner(data);
        if(!owner.valid())return false;
        trayUpdates::update(data,owner);return true;
    };
    // First two rows exercise exact attribution. The third has the ambiguous
    // process ID that liveTray supplies for a shared executable.
    vector<TrayItem> rows(3);
    for(auto& item:rows){item.path=path;item.liveName=L"same";}
    rows[0].process=traySession::process(a.pi.dwProcessId);
    rows[1].process=traySession::process(b.pi.dwProcessId);
    CHECK(packet(a.w,NIM_ADD));trayUpdates::overlay(rows);
    auto first=rows[0].snapshot;
    CHECK(first&&rows[0].callback.window==a.w&&!rows[1].callback.window&&paints==1&&scans==1);
    CHECK(rows[2].snapshot==first&&!rows[2].callback.window&&targetLive(rows[0]));
    CHECK(packet(a.w,NIM_MODIFY)&&paints==1);
    CHECK(packet(a.w,NIM_MODIFY,1,true));trayUpdates::overlay(rows);
    CHECK(paints==2&&scans==1&&rows[0].snapshot->data!=first->data&&!*rows[0].retired);
    CHECK(packet(b.w,NIM_ADD));trayUpdates::overlay(rows);
    CHECK(*rows[0].retired&&rows[1].callback.window==b.w&&rows[1].snapshot&&!*rows[1].retired);
    CHECK(!targetLive(rows[0])&&targetLive(rows[1])&&!rows[2].callback.window&&rows[2].snapshot==rows[1].snapshot);
    CHECK(packet(a.w,NIM_DELETE)&&trayUpdates::latest.size()==1&&scans==2);
    CHECK(a.close()&&!rows[0].callback.valid()&&rows[1].callback.valid());
    CHECK(packet(b.w,NIM_DELETE)&&trayUpdates::latest.empty()&&*rows[1].retired&&scans==3);
    CHECK(!targetLive(rows[1])&&b.close());
    puts("PASS 2 message-only provider processes, same path/label/id, WIC changes, delayed reply, retirement and late delete");
    return 0;
}
int main(int argc,char** argv){
    if(argc==2&&!strcmp(argv[1],"--provider"))return provider();
    CHECK(argc==1&&SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)));
    CHECK(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic))));
    int result=exercise();
    wic.Reset();CoUninitialize();return result;
}
