// Default mode uses no desktop or registry. PASSIVE only reads Explorer's
// existing tree. No Invoke, overflow activation, input or shell replacement.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <tlhelp32.h>
#include <uiautomation.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <map>
#include <memory>
#include <utility>
#include <vector>
#include "Layout.h"
using namespace std;
using Str=wstring;
namespace ui=layout;
template<class T>using Ptr=Microsoft::WRL::ComPtr<T>;
void shellTrace(const wchar_t*){}
void shellStage(const char*,DWORD=0){}
bool closing=false;
#ifndef PASSIVE
#include "tray-label-stubs.inc"
#endif
#include "production.inc"
#ifdef PASSIVE
int main(){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return 1;
    vector<TrayItem> rows;
    for(int n=0;n<3;n++){
        auto start=chrono::steady_clock::now();
        auto request=make_shared<traySession::Request>(traySession::capture());
        if(!request->valid())return 2;
        rows=liveTray(rows);
        TrayItem eject;
        mergeLiveTray(rows,eject,false,request);
        if(!request->valid())return 3;
        unsigned recovered=0,anonymous=0,warp=0,exposed=0;
        for(auto& i:rows){
            auto text=tooltip(i);
            if(i.name==L"Cloudflare WARP"&&i.snapshot)++warp;
#ifdef BEFORE
            if(i.liveName.size()==160&&i.path.starts_with(L"uia:")&&text.size()==47)++exposed;
#else
            if(!i.rejectedName.empty()){
                if(i.unidentified())++anonymous;
                else if(i.name==L"Cloudflare WARP"&&text==i.name&&i.snapshot&&i.actionName()!=text)++recovered;
                if(i.runtime.empty()||!i.host||i.actionName()!=i.rejectedName)return 4;
            }
            if(trayLabel::malformed(i.name)||trayLabel::malformed(text)||trayLabel::malformed(i.tip))++exposed;
#endif
        }
        printf("passive sample %d rows=%zu WARP_logo=%u WARP_recovered=%u anonymous=%u exposed=%u discovery_ms=%.2f\n",
               n+1,rows.size(),warp,recovered,anonymous,exposed,
               chrono::duration<double,milli>(chrono::steady_clock::now()-start).count());
#ifndef BEFORE
        if(exposed)return 5;
#endif
    }
    CoUninitialize();
    return 0;
}
#else
#include "tray-label-cases.inc"
#endif
