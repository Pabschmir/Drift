#pragma once
// During taskbar replacement the hidden notification receiver must never
// be mistaken for Explorer by the guard, UI Automation or shell recovery.
HWND explorerTaskbar(){
    DWORD shell=0;
    GetWindowThreadProcessId(GetShellWindow(),&shell);
    HWND w=nullptr;
    while((w=FindWindowExW(nullptr,w,L"Shell_TrayWnd",nullptr))){
        DWORD pid=0;GetWindowThreadProcessId(w,&pid);
        if(shell&&pid==shell)return w;
    }
    return nullptr;
}
void mergeBatteries();
namespace trayUpdates {
struct Tip{HWND owner;Str text;};
map<pair<DWORD,DWORD>,Tip> batteryTips;
HWND receiver=nullptr;
struct Picture{HWND owner;DWORD id;Art pixels;};
map<Str,Picture> latest;
bool pending=false;
void overlay(vector<TrayItem>& list){
    erase_if(latest,[](auto& pair){return !IsWindow(pair.second.owner);});
    for(auto& app:list){
        auto it=latest.find(dockKey(app.path));
        if(it!=latest.end())app.snapshot=it->second.pixels;
    }
}
void queuePaint(){
    if(pending)return;
    pending=true;
    post(bar,[]{
        pending=false;
        if(!receiver||closing)return;
        overlay(tray);
        if(!plusui::conserve())drawBar();redrawTrayPanel();
    });
}
void update(const COPYDATASTRUCT& msg){
    // The Shell wire layout uses 32-bit fields for handles on both architectures.
    DWORD words[8]{};
    if(msg.dwData!=1||!msg.lpData||msg.cbData<sizeof(words))return;
    memcpy(words,msg.lpData,sizeof(words));
    if(words[0]!=0x34753423||words[2]<24||words[2]>msg.cbData-8)return;
    auto owner=(HWND)LongToHandle((LONG)words[3]);
    DWORD pid=0;
    if(!owner||!GetWindowThreadProcessId(owner,&pid)||!pid)return;
    if(words[1]!=NIM_ADD&&words[1]!=NIM_MODIFY&&words[1]!=NIM_DELETE)return;
    if(words[1]!=NIM_DELETE&&!(words[5]&(NIF_ICON|NIF_TIP)))return;
    auto path=processPath(pid);
    if(path.empty())return;
    auto key=dockKey(path);
    if(key.ends_with(L"wirelessbattery.exe")){
        auto id=make_pair(pid,words[4]);
        if(words[1]==NIM_DELETE)batteryTips.erase(id);
        else if((words[5]&NIF_TIP)&&words[2]>=26&&batteryTips.size()<64){
            wchar_t tip[129]{};
            memcpy(tip,(BYTE*)msg.lpData+sizeof(words),min<DWORD>(256,words[2]-24));
            batteryTips[id]={owner,tip};
        }
        post(bar,[]{mergeBatteries();if(!plusui::conserve())drawBar();redrawTrayPanel();});
    }
    if(words[1]!=NIM_DELETE&&!(words[5]&NIF_ICON))return;
    if(words[1]==NIM_DELETE||!words[7]){
        auto it=latest.find(key);
        if(it!=latest.end()&&it->second.owner==owner&&it->second.id==words[4]){
            latest.erase(it);PostMessage(bar,WM_TIMER,53,0);
        }
        return;
    }
    if(!latest.contains(key)&&latest.size()>=128)return;
    Ptr<IWICBitmap> bmp;
    if(FAILED(wic->CreateBitmapFromHICON((HICON)LongToHandle((LONG)words[7]),&bmp)))return;
    auto icon=fromWic(bmp.Get());if(!icon)return;
    auto& item=latest[key];item.owner=owner;item.id=words[4];
    if(updateIconArt(item.pixels,icon))queuePaint();
}
LRESULT CALLBACK receive(HWND w,UINT m,WPARAM a,LPARAM b){
    if(m!=WM_COPYDATA)return DefWindowProcW(w,m,a,b);
    auto task=explorerTaskbar();
    if(!task||task==w||!b)return 0;
    // Let Explorer process the original registration, menus and coordinates.
    DWORD_PTR result=0;
    if(!SendMessageTimeoutW(task,m,a,b,SMTO_ABORTIFHUNG,1200,&result))return 0;
    if(receiver==w&&!closing&&result)try{update(*reinterpret_cast<COPYDATASTRUCT*>(b));}catch(...){}
    return LRESULT(result);
}
void stop(){
    auto old=receiver;receiver=nullptr;
    if(old)DestroyWindow(old);
    latest.clear();batteryTips.clear();
}
void start(){
    if(test||closing||!replaceBar||!explorerTaskbar()||receiver)return;
    WNDCLASSW wc{};wc.lpfnWndProc=receive;wc.hInstance=GetModuleHandleW(nullptr);
    wc.lpszClassName=L"Shell_TrayWnd";
    if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return;
    receiver=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOACTIVATE,wc.lpszClassName,
        L"Drift tray",WS_POPUP,0,0,0,0,nullptr,nullptr,wc.hInstance,nullptr);
}
}
