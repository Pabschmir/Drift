#pragma once
void packs::load(Str path,bool save){
    auto ticket=++revision;
    if(test)return;
    if(path.empty()){
        images.clear();personal::pack.clear();if(save)personal::io(true);
        rebuild(true);drawPanel();return;
    }
    background([to=bar,ticket,path,save]{
        map<Str,Art> decoded;
        WIN32_FIND_DATAW file{};
        HANDLE h=PathIsUNCW(path.c_str())?INVALID_HANDLE_VALUE:FindFirstFileW((path+L"\\*").c_str(),&file);
        if(h!=INVALID_HANDLE_VALUE){
            int scanned=0;
            do{
                if(++scanned>8192||decoded.size()>=256)break;
                if(file.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)||file.nFileSizeHigh||file.nFileSizeLow>4194304)continue;
                auto ext=PathFindExtensionW(file.cFileName);
                if(_wcsicmp(ext,L".png")&&_wcsicmp(ext,L".ico"))continue;
                if(auto art=readStartArt(path+L"\\"+file.cFileName))decoded[key(file.cFileName)]=art;
            }while(FindNextFileW(h,&file));
            FindClose(h);
        }
        post(to,[ticket,path,save,decoded=std::move(decoded)]()mutable{
            if(closing||ticket!=revision)return;
            if(decoded.empty()&&save){utility::tell(L"Choose a local folder with PNG or ICO icons up to 4 MB each.");return;}
            personal::pack=path;images=std::move(decoded);
            if(save)personal::io(true);
            rebuild(true);drawPanel();
        });
    });
}
namespace plusui {
struct Picture{shared_ptr<vector<uint8_t>> data;int w,h;};
LRESULT CALLBACK pictureProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    auto pic=(Picture*)GetWindowLongPtrW(w,GWLP_USERDATA);
    if(msg==WM_NCCREATE){
        SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)((CREATESTRUCT*)lp)->lpCreateParams);return TRUE;
    }
    if(!pic)return DefWindowProcW(w,msg,wp,lp);
    switch(msg){
    case WM_NCDESTROY:SetWindowLongPtrW(w,GWLP_USERDATA,0);delete pic;break;
    case WM_RBUTTONUP:DestroyWindow(w);return 0;
    case WM_KEYDOWN:if(wp==VK_ESCAPE)DestroyWindow(w);return 0;
    case WM_LBUTTONDOWN:SendMessage(w,WM_NCLBUTTONDOWN,HTCAPTION,0);return 0;
    case WM_MOUSEWHEEL:{
        RECT r{};GetWindowRect(w,&r);
        double k=GET_WHEEL_DELTA_WPARAM(wp)>0?1.12:1./1.12;
        int width=clamp(int((r.right-r.left)*k),60,4096);
        SetWindowPos(w,nullptr,0,0,width,clamp(MulDiv(width,pic->h,pic->w),1,4096),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
        InvalidateRect(w,nullptr,FALSE);return 0;
    }
    case WM_PAINT:{
        PAINTSTRUCT ps{};auto dc=BeginPaint(w,&ps);RECT r{};GetClientRect(w,&r);
        BITMAPINFO bi{};bi.bmiHeader={sizeof(BITMAPINFOHEADER),pic->w,-pic->h,1,32,BI_RGB};
        SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,nullptr);
        StretchDIBits(dc,0,0,r.right,r.bottom,0,0,pic->w,pic->h,pic->data->data(),&bi,DIB_RGB_COLORS,SRCCOPY);
        EndPaint(w,&ps);return 0;
    }}
    return DefWindowProcW(w,msg,wp,lp);
}
void capturePin(shared_ptr<vector<uint8_t>> data,int width,int height){
    WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"Drift.Picture";wc.lpfnWndProc=pictureProc;
    wc.hCursor=LoadCursorW(nullptr,IDC_SIZEALL);RegisterClassW(&wc);
    POINT pt{};GetCursorPos(&pt);MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&mi);
    auto r=mi.rcWork;float scale=min({1.f,(r.right-r.left)*.75f/width,(r.bottom-r.top)*.75f/height});
    int x=max(1,int(width*scale)),y=max(1,int(height*scale));
    auto w=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW,wc.lpszClassName,L"Drift • Scroll to resize, right-click to close",WS_POPUP,
        (r.left+r.right-x)/2,(r.top+r.bottom-y)/2,x,y,nullptr,nullptr,wc.hInstance,new Picture{data,width,height});
    if(w){DWORD round=3;DwmSetWindowAttribute(w,33,&round,sizeof(round));ShowWindow(w,SW_SHOWNOACTIVATE);}
}
struct Display{HMONITOR handle;Str key;RECT work;};
vector<Display> screens(){
    vector<Display> result;
    EnumDisplayMonitors(nullptr,nullptr,[](HMONITOR h,HDC,LPRECT,LPARAM param)->BOOL{
        MONITORINFOEXW m{};m.cbSize=sizeof(m);if(GetMonitorInfoW(h,&m)){
            DISPLAY_DEVICEW dev{};dev.cb=sizeof(dev);
            Str key=m.szDevice;
            if(EnumDisplayDevicesW(m.szDevice,0,&dev,EDD_GET_DEVICE_INTERFACE_NAME)&&dev.DeviceID[0])key=dev.DeviceID;
            ((vector<Display>*)param)->push_back({h,key,m.rcWork});
        }return TRUE;
    },(LPARAM)&result);
    return result;
}
const vector<Str> layouts{L"Off",L"Two equal columns",L"Three columns",L"Four quarters",L"Wide left • 2 to 1",L"Wide right • 1 to 2",L"Two rows",L"Center • 1 to 2 to 1"};
int layout(const Display& d){return clamp(int(GetPrivateProfileIntW(L"Zones",d.key.c_str(),1,settings.c_str())),0,int(layouts.size())-1);}
void screenSettings(){
    auto all=screens();vector<Str> labels;
    for(int i=0;i<int(all.size());i++){
        auto& d=all[i];labels.push_back(L"Screen "+to_wstring(i+1)+L"   ·   "+to_wstring(d.work.right-d.work.left)+L" px   ·   "+layouts[layout(d)]);
    }
    int n=::choose(labels,L"");if(n<0)return;
    auto& d=all[n];int mode=::choose(layouts,layouts[layout(d)]);
    if(mode>=0)WritePrivateProfileStringW(L"Zones",d.key.c_str(),to_wstring(mode).c_str(),settings.c_str());
}
RECT zone(RECT r,int mode,POINT pt){
    int rows=mode==3||mode==6?2:1;
    vector<int> splits=mode==2?vector<int>{0,2,4,6}:mode==4?vector<int>{0,4,6}:mode==5?vector<int>{0,2,6}:
        mode==6?vector<int>{0,6}:mode==7?vector<int>{0,1,3,4}:vector<int>{0,3,6};
    int width=r.right-r.left,height=r.bottom-r.top;
    if(rows==2){if(pt.y<r.top+height/2)r.bottom=r.top+height/2;else r.top+=height/2;}
    for(int i=1;i<int(splits.size());i++){
        int end=r.left+width*splits[i]/splits.back();
        if(pt.x<end||i+1==int(splits.size())){r.right=end;r.left+=width*splits[i-1]/splits.back();break;}
    }
    InflateRect(&r,-4,-4);return r;
}
HWND moving=nullptr,ghost=nullptr;RECT zoneRect{};
HWINEVENTHOOK snapHook=nullptr;
void previewZone(bool finish=false){
    if(!moving)return;
    POINT pt{};GetCursorPos(&pt);
    int mode=0;RECT work{};
    if(snap&&!fullscreen&&(GetAsyncKeyState(VK_SHIFT)&0x8000)&&IsWindow(moving)){
        static HMONITOR previous=nullptr;static Display current{};static int selected=0;
        auto h=MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST);
        if(h!=previous||!ghost){previous=h;selected=0;for(auto& d:screens())if(h==d.handle){current=d;selected=layout(d);}}
        mode=selected;work=current.work;
    }
    if(mode)zoneRect=zone(work,mode,pt);
    if(finish||!mode){
        if(ghost){DestroyWindow(ghost);ghost=nullptr;}
        if(finish){
            KillTimer(bar,101);auto target=exchange(moving,nullptr);
            if(mode){
                if(IsZoomed(target))ShowWindowAsync(target,SW_RESTORE);
                SetWindowPos(target,nullptr,zoneRect.left,zoneRect.top,zoneRect.right-zoneRect.left,zoneRect.bottom-zoneRect.top,
                    SWP_ASYNCWINDOWPOS|SWP_NOACTIVATE|SWP_NOZORDER);
            }
        }
        return;
    }
    if(!ghost){
        ghost=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_LAYERED,L"STATIC",nullptr,WS_POPUP|SS_WHITERECT,0,0,0,0,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        SetLayeredWindowAttributes(ghost,0,55,LWA_ALPHA);
    }
    SetWindowPos(ghost,HWND_TOPMOST,zoneRect.left,zoneRect.top,zoneRect.right-zoneRect.left,zoneRect.bottom-zoneRect.top,SWP_NOACTIVATE|SWP_SHOWWINDOW);
}
void CALLBACK dragWindow(HWINEVENTHOOK,DWORD event,HWND w,LONG,LONG,DWORD,DWORD){
    if(event==EVENT_SYSTEM_MOVESIZEEND){if(w==moving)previewZone(true);return;}
    if(!snap||closing||!w||!IsWindowVisible(w)||GetAncestor(w,GA_ROOT)!=w||!(GetWindowLongPtrW(w,GWL_STYLE)&WS_THICKFRAME))return;
    if(GetAsyncKeyState(VK_LBUTTON)&0x8000){moving=w;SetTimer(bar,101,33,nullptr);}
}
void sampleGlass(){
    if(test||(!adaptive&&!personal::wallpaper))return;
    static unsigned revision=0;
    background([to=bar,ticket=++revision]{
        array<bool,2> result{};UINT hue=0;bool found=false;
        Ptr<IDesktopWallpaper> desktop;
        if(FAILED(CoCreateInstance(CLSID_DesktopWallpaper,nullptr,CLSCTX_INPROC_SERVER|CLSCTX_LOCAL_SERVER,IID_PPV_ARGS(&desktop))))return;
        Ptr<IWICImagingFactory> factory;
        if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))))return;
        UINT count=0;desktop->GetMonitorDevicePathCount(&count);
        for(UINT i=0;i<count;i++){
            PWSTR id=nullptr,path=nullptr;RECT r{};
            if(FAILED(desktop->GetMonitorDevicePathAt(i,&id)))continue;
            desktop->GetMonitorRECT(id,&r);desktop->GetWallpaper(id,&path);CoTaskMemFree(id);
            Str file=path?path:L"";CoTaskMemFree(path);
            COLORREF bg=0;desktop->GetBackgroundColor(&bg);
            int luma=(3*GetRValue(bg)+6*GetGValue(bg)+GetBValue(bg))/10;
            Ptr<IWICBitmapDecoder> reader;Ptr<IWICBitmapFrameDecode> frame;Ptr<IWICBitmapScaler> scaler;Ptr<IWICBitmapSource> gray;
            BYTE samples[256]{};
            if(!file.empty()&&!PathIsUNCW(file.c_str())&&SUCCEEDED(factory->CreateDecoderFromFilename(file.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&reader))&&
              SUCCEEDED(reader->GetFrame(0,&frame))&&SUCCEEDED(factory->CreateBitmapScaler(&scaler))&&SUCCEEDED(scaler->Initialize(frame.Get(),16,16,WICBitmapInterpolationModeLinear))&&
              SUCCEEDED(WICConvertBitmapSource(GUID_WICPixelFormat8bppGray,scaler.Get(),&gray))&&SUCCEEDED(gray->CopyPixels(nullptr,16,256,samples))){
                int total=0;for(BYTE n:samples)total+=n;luma=total/256;
                if(!r.left&&!r.top){
                    BYTE rgb[768]{};Ptr<IWICBitmapSource> colors;
                    if(SUCCEEDED(WICConvertBitmapSource(GUID_WICPixelFormat24bppRGB,scaler.Get(),&colors))&&
                       SUCCEEDED(colors->CopyPixels(nullptr,48,sizeof(rgb),rgb))){
                        hue=personal::dominant(rgb,256);found=true;
                    }
                }
            }
            if(!found&&!r.left&&!r.top){hue=RGB(GetBValue(bg),GetGValue(bg),GetRValue(bg));found=true;}
            result[r.left!=0||r.top!=0]=luma>=156;
        }
        post(to,[result,hue,found,ticket]{
            if(closing||ticket!=revision)return;
            bool changed=personal::wallpaper&&found&&(!personal::sampled||personal::hue!=hue);
            if(found){personal::sampled=true;personal::hue=hue;}
            if(adaptive&&(light[0]!=result[0]||light[1]!=result[1])){light[0]=result[0];light[1]=result[1];changed=true;}
            if(changed){drawBar();rebuild(true);floating::refreshTheme();drawPanel();}
        });
    });
}
void cycleAudio(){
    enumeratePorts();auto& list=ports[0];
    if(list.size()<2){showPanel(MIX);return;}
    auto it=find_if(list.begin(),list.end(),[](auto& d){return d.id==defaults[0];});
    if(it==list.end()||++it==list.end())it=list.begin();
    if(setDefaultPort(0,it->id)){bindOutput();drawBar();}else showPanel(MIX);
}
bool appVolume(Str app,float level,bool relative){
    vector<Channel> channels;scanAudio(channels,true);bool ok=false;
    auto key=shelfui::mediaToken(app);
    if(key.empty())return false;
    for(auto& channel:channels)if(channel.pid&&channel.ctl){
        auto actual=shelfui::mediaToken(processPath(channel.pid));
        if(actual==key||lower(channel.name)==lower(app)){channel.level(relative?channel.volume+level:level);ok=true;}
    }
    return ok;
}
vector<Channel> wheelSessions;
int adjustApp(vector<Channel>& sessions,const Str& exe,const Str& appId,float delta){
    int result=-1;bool live=false;
    for(auto& c:sessions){
        if(!c.pid||!c.ctl)continue; // Never fall back to the master channel.
        bool same=!exe.empty()&&!_wcsicmp(c.exe.c_str(),exe.c_str());
        if(!appId.empty()&&!c.appId.empty())same=appId==c.appId;
        else if(!same&&(exe==spotifyTarget||exe==whatsAppTarget))same=dockKey(c.exe)==exe;
        if(!same)continue;
        float v=0;
        if(FAILED(c.ctl->GetMasterVolume(&v)))continue;
        v=clamp(v+delta,0.f,1.f);
        if(FAILED(c.ctl->SetMasterVolume(v,nullptr)))continue;
        if(!live){result=int(lround(v*100));live=c.live;}
    }
    return result;
}
void wheelApp(int i,int delta,bool control,bool shift){
    if(i<0||i>=int(items.size())||items[i].kind!=APP||test||movingDock)return;
    auto item=items[i];
    if(shelfui::volumeGesture(scrollVolume,control,shift)){
        if(widgetIndex(item.path)>=0||item.path==startTarget)return;
        auto path=item.hwnd?windowExe(item.hwnd):item.path;
        auto id=item.hwnd?lower(packageId(item.hwnd)):Str{};
        auto& sessions=wheelSessions;
        static ULONGLONG expires=0;
        if(GetTickCount64()>=expires){
            scanAudio(sessions,true);expires=GetTickCount64()+650;
            SetTimer(bar,116,700,nullptr);
        }
        int percent=adjustApp(sessions,path,id,delta*(.04f/WHEEL_DELTA));
        if(!tip||i>=int(sprites.size()))return;
        hidePreview();
        const int width=188;
        tooltip.draw(width,48,[&](Paint& p){
            p.light=isLight(false);p.glass(1,1,width-2,46,13,.94f);
            p.glyph(0xE767,19,18,14,accent);
            p.text(compact(item.name,16),34,4,100,27,12,white,false,true);
            if(percent<0)p.text(L"No audio session",34,25,138,19,11,dim);
            else{
                p.text(to_wstring(percent)+L"%",133,4,42,27,12,white,false,true,false,true);
                p.box(14,33,160,4,2,white,.17f);
                if(percent)p.box(14,33,1.6f*percent,4,2,accent);
            }
        });
        check(comp->Commit());
        auto pt=byDock(int(lround(sprites[i].x1))+dxp(shelfui::pivot(item)),px(width),px(48));
        SetWindowPos(tip,HWND_TOPMOST,pt.x,pt.y,px(width),px(48),SWP_NOACTIVATE|SWP_SHOWWINDOW);
        dockTipVisible=true;SetTimer(bar,43,1000,nullptr);
        return;
    }
    int step=delta>0?1:-1;
    auto& group=item.windows;if(group.size()<2)return;
    static map<Str,HWND> recent;
    auto it=find(group.begin(),group.end(),GetForegroundWindow());
    if(it==group.end())it=find(group.begin(),group.end(),recent[item.key]);
    int n=int(group.size()),at=it==group.end()?0:(int(it-group.begin())-step+n)%n;
    hidePreview();recent[item.key]=group[at];focusDockWindow(group[at]);
}
}
