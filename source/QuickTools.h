// Screen picker. Capture only while engaged. The selected HEX value stays local.
namespace picker {
bool active=false;
COLORREF sample=CLR_INVALID;
Str hex(COLORREF color){
    wchar_t out[12];swprintf_s(out,L"#%02X%02X%02X",GetRValue(color),GetGValue(color),GetBValue(color));return out;
}
bool copy(const Str& value){
    size_t bytes=(value.size()+1)*sizeof(wchar_t);
    auto data=GlobalAlloc(GMEM_MOVEABLE,bytes);if(!data)return false;
    void* memory=GlobalLock(data);
    if(!memory){GlobalFree(data);return false;}
    memcpy(memory,value.c_str(),bytes);GlobalUnlock(data);
    bool ok=false;
    if(OpenClipboard(pop)){ok=EmptyClipboard()&&SetClipboardData(CF_UNICODETEXT,data);CloseClipboard();}
    if(!ok)GlobalFree(data);
    return ok;
}
void update(){
    POINT pt{};GetCursorPos(&pt);
    MONITORINFO mi{sizeof(mi)};if(!GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&mi))return;
    auto r=mi.rcMonitor;
    int x=pt.x+px(18),y=pt.y+px(20);
    if(x+px(176)>r.right)x=pt.x-px(194);
    if(y+px(74)>r.bottom)y=pt.y-px(94);
    RECT old{};GetWindowRect(tip,&old);
    if(PtInRect(&old,pt)&&IsWindowVisible(tip)){ShowWindow(tip,SW_HIDE);DwmFlush();}
    HDC dc=GetDC(nullptr);sample=GetPixel(dc,pt.x,pt.y);ReleaseDC(nullptr,dc);
    auto rgb=RGB(GetBValue(sample),GetGValue(sample),GetRValue(sample));
    tooltip.draw(176,74,[&](Paint& p){
        p.box(1,1,174,72,12,night);p.box(1,1,174,72,12,white,.25f,true);
        p.box(13,12,35,35,8,rgb);p.box(13,12,35,35,8,white,.28f,true);
        p.text(sample==CLR_INVALID?L"Unavailable":hex(sample),59,7,114,42,17,white,false,true);
        p.text(L"Click to copy   ·   Esc to exit",3,47,170,21,11,dim,true);
    });
    check(comp->Commit());
    SetWindowPos(tip,HWND_TOPMOST,x,y,px(176),px(74),SWP_NOACTIVATE|SWP_SHOWWINDOW);
    SetCursor(LoadCursor(nullptr,IDC_CROSS));
}
void stop(bool save=false){
    if(!active)return;
    if(save)update();
    active=false;KillTimer(pop,61);hideTip();
    if(GetCapture()==pop)ReleaseCapture();
    ShowWindow(pop,SW_HIDE);SetCursor(LoadCursor(nullptr,IDC_ARROW));
    if(save&&(sample==CLR_INVALID||!copy(hex(sample))))MessageBoxW(bar,L"Could not copy this color.",L"Drift",MB_OK);
}
void start(){
    if(test)return;
    hidePanel();
    // A foreground capture owner receives the next click without a tinted overlay.
    SetWindowPos(pop,HWND_TOPMOST,GetSystemMetrics(SM_XVIRTUALSCREEN)-8,0,1,1,SWP_SHOWWINDOW);
    SetForegroundWindow(pop);SetFocus(pop);SetCapture(pop);
    active=true;
    if(GetCapture()!=pop||GetForegroundWindow()!=pop){stop();return;}
    SetTimer(pop,61,25,nullptr);update();
}
}
namespace powerMenu {
constexpr const wchar_t* labels[]={L"Lock",L"Sleep",L"Restart",L"Shut down"};
constexpr wchar_t icons[]={0xE72E,0xE708,0xE777,0xE7E8};
void paint(Paint& p){
    p.text(L"Power",20,7,210,38,18,white,false,true);p.glyph(0xE711,315,26,13,dim);
    for(int i=0;i<4;i++){
        int y=53+i*46;
        p.box(14,y,316,41,10,white,.075f+.08f*motion::hover(i,14,y,316,41));
        p.glyph(icons[i],37,y+20,16,i==3?0xff9999:white);
        p.text(labels[i],60,y,240,41,14,white,false,true);
    }
}
void execute(int i);
void click(int x,int y){
    if(test)return;
    if(y<48&&x>287){hidePanel();return;}
    if(x<14||x>=330||y<53||y>=237||(y-53)%46>=41)return;
    execute((y-53)/46);
}
void execute(int i){
    if(test||i<0||i>3)return;
    hidePanel();
    if(!i){LockWorkStation();return;}
    Str question=Str(labels[i])+L" this PC now?"+(i>=2?L" Save your work first.":L"");
    if(MessageBoxW(bar,question.c_str(),L"Drift",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES)return;
    bool ok=false;
    if(i==1){
        auto lib=LoadLibraryExW(L"powrprof.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(lib){
            auto sleep=(BOOLEAN(WINAPI*)(BOOLEAN,BOOLEAN,BOOLEAN))GetProcAddress(lib,"SetSuspendState");
            if(sleep)ok=sleep(FALSE,FALSE,FALSE);
            FreeLibrary(lib);
        }
    }else ok=(INT_PTR)ShellExecuteW(nullptr,L"open",sysFile(L"shutdown.exe").c_str(),i==2?L"/r /t 0":L"/s /t 0",nullptr,SW_HIDE)>32;
    if(!ok)MessageBoxW(bar,L"Windows could not complete this power action.",L"Drift",MB_OK);
}
}
