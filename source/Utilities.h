#pragma once
#include "Units.h"
#ifdef DRIFT_LOCAL_OCR
#include <tesseract/capi.h>
#endif
#include <winrt/Windows.Media.Ocr.h>
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Graphics.Imaging.h>
extern HWND titleWindow;
namespace utility {
using namespace tiles;
constexpr UINT mint=0x74E0CB;
constexpr const wchar_t* shortName[]={L"CPU",L"RAM",L"MEM",L"DISK",L"NET",L"GPU"};
ULONGLONG awakeEnd=0;
bool muted=false;
vector<Str> restoreMics;
void tell(const Str& s){if(!test)MessageBoxW(bar,s.c_str(),L"Drift",MB_OK|MB_TOPMOST|MB_ICONINFORMATION);}
bool microphone(bool toggle){
    Ptr<IMMDeviceCollection> list;UINT n=0;
    if(!devices||FAILED(devices->EnumAudioEndpoints(eCapture,DEVICE_STATE_ACTIVE,&list))||FAILED(list->GetCount(&n)))return false;
    struct Entry{Str id;Ptr<IAudioEndpointVolume> endpoint;BOOL off;};
    vector<Entry> entries;bool all=true;
    for(UINT i=0;i<n;i++){
        Ptr<IMMDevice> dev;Entry a{};LPWSTR name=nullptr;
        if(FAILED(list->Item(i,&dev))||FAILED(dev->Activate(__uuidof(IAudioEndpointVolume),CLSCTX_ALL,nullptr,(void**)a.endpoint.GetAddressOf()))||
           FAILED(a.endpoint->GetMute(&a.off))||FAILED(dev->GetId(&name)))continue;
        a.id=name;CoTaskMemFree(name);entries.push_back(a);all&=bool(a.off);
    }
    muted=all&&!entries.empty()&&entries.size()==n;
    if(!toggle)return muted;
    if(entries.empty()){tell(L"No active microphone was found.");return false;}
    if(all&&entries.size()!=n){tell(L"Could not verify every input. Check Windows sound settings.");return muted;}
    if(all&&restoreMics.empty()){
        Ptr<IMMDevice> dev;LPWSTR name=nullptr;
        if(SUCCEEDED(devices->GetDefaultAudioEndpoint(eCapture,eMultimedia,&dev))&&SUCCEEDED(dev->GetId(&name))){
            restoreMics.push_back(name);CoTaskMemFree(name);
        }
    }
    bool failed=entries.size()!=n,changed=false;
    for(auto& a:entries){
        if(all&&find(restoreMics.begin(),restoreMics.end(),a.id)==restoreMics.end())continue;
        if(!all&&a.off)continue;
        if(FAILED(a.endpoint->SetMute(!all,nullptr)))failed=true;
        else{changed=true;if(!all)restoreMics.push_back(a.id);}
    }
    if(all)restoreMics.clear();
    microphone(false);
    if(failed||!changed||(!all&&!muted))tell(L"Some microphone controls were unavailable. Check Windows sound settings.");
    return muted;
}
bool topState(){return IsWindow(titleWindow)&&(GetWindowLongPtrW(titleWindow,GWL_EXSTYLE)&WS_EX_TOPMOST);}
bool lit(int id){
    return (id==Reticle&&crosshair::active)||(id==Awake&&awakeEnd)||(id==tiles::Microphone&&muted)||(id==Topmost&&topState());
}
wchar_t glyph(int id){
    constexpr wchar_t icons[]={0xE722,0xE8D2,0xE70B,0xF2B7,0,0xE7F4,0xE718,0xE77F,0xE720,0xE8EF,0xE707};
    if(id==tiles::Microphone&&muted)return 0xEC54;
    return id>=Shot&&id<Count?icons[id-Shot]:0xE10C;
}
void pulse(){
    bool update=false;
    if(awakeEnd&&GetTickCount64()>=awakeEnd){SetThreadExecutionState(ES_CONTINUOUS);awakeEnd=0;update=true;}
    if((opt.visible(ui::ToolMicrophone)&&!plusui::conserve())||panel==CENTER){
        bool old=muted;microphone(false);update|=old!=muted;
    }
    if(update){drawBar();if(panel==CENTER)drawPanel();}
}
void meter(Paint& p,int id,float x,float y,float r,bool strip){
    int values[]={stats.cpu,stats.ram,stats.ram,stats.storage,stats.networkLoad,stats.gpuLoad};
    UINT colors[]={0x75DECA,0x94BCFF,0xB9A6FF,0x91DCEE,0x81D5F9,0xA8DF99};
    int i=id-Cpu;
    static motion::Value smooth[2][6];
    float level=smooth[strip][i].display(max(0,values[i]),strip,300)/100.f;
    float width=strip?2:3;
    p.dc->DrawEllipse(D2D1::Ellipse({x,y},r,r),p.ink(white,.14f),width);
    auto point=[=](float t){return D2D1::Point2F(x+r*sinf(t*6.283185f),y-r*cosf(t*6.283185f));};
    if(level>=.999f)p.dc->DrawEllipse(D2D1::Ellipse({x,y},r,r),p.ink(colors[i]),width);
    else if(level>.001f){
        Ptr<ID2D1Factory> factory;p.dc->GetFactory(&factory);
        Ptr<ID2D1PathGeometry> arc;Ptr<ID2D1GeometrySink> path;
        if(SUCCEEDED(factory->CreatePathGeometry(&arc))&&SUCCEEDED(arc->Open(&path))){
            path->BeginFigure(point(0),D2D1_FIGURE_BEGIN_HOLLOW);
            path->AddArc(D2D1::ArcSegment(point(level),{r,r},0,D2D1_SWEEP_DIRECTION_CLOCKWISE,
                level>.5f?D2D1_ARC_SIZE_LARGE:D2D1_ARC_SIZE_SMALL));
            path->EndFigure(D2D1_FIGURE_END_OPEN);
            if(SUCCEEDED(path->Close())){
                p.dc->DrawGeometry(arc.Get(),p.ink(colors[i]),width);
                for(auto end:{point(0),point(level)})p.dc->FillEllipse(D2D1::Ellipse(end,width*.5f,width*.5f),p.ink(colors[i]));
            }
        }
    }
    p.text(shortName[i],x-r,y-r,2*r,2*r,strip?(id==Disk?7:8):r<17?8:10,white,true,true);
}
void barIcon(Paint& p,int id,int x,int y,int w){
    if(id==Reticle){p.aimMark(x,y,16,lit(id)?mint:white);return;}
    if(id>=Shot){p.glyph(glyph(id),x,y,16,lit(id)?mint:white);return;}
    meter(p,id,w?x:15,y,11.5,true);
    if(!w)return;
    int values[]={stats.cpu,stats.ram,stats.ram,stats.storage,stats.networkLoad,stats.gpuLoad};
    Str val=id==Traffic?stats.network:id==Memory?stats.memory:percentText(values[id-Cpu]);
    p.text(val,x+16,0,w-33,30,id==Traffic?10:12,white,true);
}
void caffeine(){
    vector<Str> options{L"Off",L"15 minutes",L"30 minutes",L"1 hour",L"2 hours",L"Until I turn it off"};
    int minutes[]={0,15,30,60,120,0};
    int pick=::choose(options,L"");
    if(pick<0)return;
    if(!SetThreadExecutionState(ES_CONTINUOUS|(pick?ES_SYSTEM_REQUIRED|ES_DISPLAY_REQUIRED:0))){tell(L"Unable to keep this PC awake.");return;}
    awakeEnd=pick==5?ULLONG_MAX:pick?GetTickCount64()+60000ull*minutes[pick]:0;
}
Str hint(int id){
    if(id==tiles::Microphone)return muted?L"Mic muted · Unmute":L"Mute microphones";
    if(id==Clip)return L"Search clipboard history";
    if(id==Topmost&&topState())return L"Remove always on top";
    if(id==Awake&&!awakeEnd)return L"Keeps your computer awake while enabled.";
    if(id==Topmost)return L"Keep the active window above other apps.";
    if(id==Ocr)return L"Copy text from an area of your screen.";
    if(id==Reticle)return L"Set up an aiming mark on your screen.";
    if(id==Awake&&awakeEnd)return awakeEnd==ULLONG_MAX?L"Caffeine · On":L"Awake · "+to_wstring((awakeEnd-min(awakeEnd,GetTickCount64())+59999)/60000)+L" min";
    if(id==Traffic)return stats.network;
    if(id>=Cpu&&id<=Gpu){
        int values[]={stats.cpu,stats.ram,stats.ram,stats.storage,stats.networkLoad,stats.gpuLoad};
        return Str(names[id])+L" · "+(id==Memory?stats.memory:percentText(values[id-Cpu]));
    }
    return names[id];
}

#include "QuickPads.h"
namespace scan {
bool pin=false,qrScan=false;
Str decodeQR(const vector<uint8_t>& bgra,int width,int height){
    unique_ptr<quirc,decltype(&quirc_destroy)> q(quirc_new(),quirc_destroy);
    if(!q||quirc_resize(q.get(),width,height)<0)return {};
    auto mono=quirc_begin(q.get(),nullptr,nullptr);
    for(int i=0;i<width*height;i++)mono[i]=(bgra[4*i]*29+bgra[4*i+1]*150+bgra[4*i+2]*77)>>8;
    quirc_end(q.get());
    for(int i=0;i<quirc_count(q.get());i++){
        quirc_code code{};quirc_data data{};quirc_extract(q.get(),i,&code);
        if(quirc_decode(&code,&data)){quirc_flip(&code);if(quirc_decode(&code,&data))continue;}
        return utf16(string((char*)data.payload,data.payload_len));
    }
    return {};
}
POINT start{},last{};bool dragging=false;
RECT area(){
    return {min(start.x,last.x),min(start.y,last.y),max(start.x,last.x),max(start.y,last.y)};
}
Str windowsText(const vector<uint8_t>& pixels,int width,int height){
    using namespace winrt::Windows::Graphics::Imaging;
    using namespace winrt::Windows::Media::Ocr;
    auto engine=OcrEngine::TryCreateFromUserProfileLanguages();
    if(!engine)throw std::runtime_error("No OCR language");
    winrt::Windows::Storage::Streams::DataWriter writer;
    writer.WriteBytes(winrt::array_view<const uint8_t>(pixels));
    auto image=SoftwareBitmap::CreateCopyFromBuffer(writer.DetachBuffer(),BitmapPixelFormat::Bgra8,width,height,BitmapAlphaMode::Ignore);
    auto result=engine.RecognizeAsync(image).get();Str text;
    for(auto line:result.Lines()){if(!text.empty())text+=L"\r\n";text+=line.Text().c_str();}
    return text;
}
Str recognize(const vector<uint8_t>& pixels,int width,int height){
    if(width<=0||height<=0||pixels.size()!=size_t(width)*height*4)return {};
    try{
        auto text=windowsText(pixels,width,height);if(!text.empty())return text;
    }catch(...){
#ifndef DRIFT_LOCAL_OCR
        throw;
#endif
    }
#ifdef DRIFT_LOCAL_OCR
    // No installed OCR language, or Windows found no text. The model and
    // grayscale input stay in memory, including on the portable build.
    static mutex gate;
    lock_guard guard(gate);
    auto resource=FindResourceW(nullptr,MAKEINTRESOURCEW(114),RT_RCDATA);
    auto model=static_cast<const char*>(LockResource(LoadResource(nullptr,resource)));
    int bytes=SizeofResource(nullptr,resource);
    unique_ptr<TessBaseAPI,decltype(&TessBaseAPIDelete)> api(TessBaseAPICreate(),TessBaseAPIDelete);
    if(!api||!model||!bytes||TessBaseAPIInit5(api.get(),model,bytes,"eng",tesseract::OEM_LSTM_ONLY,
          nullptr,0,nullptr,nullptr,0,FALSE))throw std::runtime_error("OCR model unavailable");
    int zoom=width<=1500&&height<=1000?2:1,w=width*zoom,h=height*zoom;
    vector<uint8_t> mono(w*h);
    uint64_t total=0;
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        const auto* b=pixels.data()+4*((y/zoom)*width+x/zoom);
        total+=mono[y*w+x]=(29*b[0]+150*b[1]+77*b[2])>>8;
    }
    if(total<mono.size()*114)for(auto& v:mono)v=255-v;
    TessBaseAPISetPageSegMode(api.get(),tesseract::PSM_SINGLE_BLOCK);
    TessBaseAPISetImage(api.get(),mono.data(),w,h,1,w);
    TessBaseAPISetSourceResolution(api.get(),96*zoom);
    unique_ptr<char,decltype(&TessDeleteText)> raw(TessBaseAPIGetUTF8Text(api.get()),TessDeleteText);
    Str text;if(raw)for(auto ch:utf16(raw.get())){if(ch=='\n')text+=L'\r';text+=ch;}
    while(!text.empty()&&iswspace(text.back()))text.pop_back();
    return text;
#else
    return {};
#endif
}
void capture(RECT r){
    int width=r.right-r.left,height=r.bottom-r.top;
    if(width<4||height<4)return;
    if(max(width,height)>4096){tell(L"Select an area up to 4096 pixels on each side.");return;}
    DwmFlush();
    HDC screen=GetDC(nullptr),dc=CreateCompatibleDC(screen);
    BITMAPINFO info{};info.bmiHeader={sizeof(BITMAPINFOHEADER),width,-height,1,32,BI_RGB};
    void* bits=nullptr;HBITMAP bmp=CreateDIBSection(screen,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    auto old=SelectObject(dc,bmp);
    auto data=make_shared<vector<uint8_t>>();
    if(bits&&old&&BitBlt(dc,0,0,width,height,screen,r.left,r.top,SRCCOPY|CAPTUREBLT)){
        GdiFlush();auto p=static_cast<uint8_t*>(bits);data->assign(p,p+4*width*height);
    }
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);ReleaseDC(nullptr,screen);
    if(data->empty()){tell(L"Could not capture this area.");return;}
    if(qrScan){
        background([data,width,height,to=bar]{
            Str text;try{text=decodeQR(*data,width,height);}catch(...){}
            post(to,[text]{if(text.empty())tell(L"No readable QR code. Select the entire code and a small margin.");else{
                pad::open(Ocr,text);auto& result=pad::ocr;
                if(result.win){
                    SetWindowTextW(result.win,L"QR result");SetWindowTextW(GetDlgItem(result.win,16),L"QR result");
                    result.info(L"Scanned locally");
                }
            }});
        });return;
    }
    if(pin){plusui::capturePin(data,width,height);return;}
    background([data,width,height,to=bar]{
        Str text;
        try{text=recognize(*data,width,height);}
        catch(...){post(to,[]{tell(L"Windows could not read this area. Check your installed OCR languages.");});return;}
        post(to,[text]{if(text.empty())tell(L"No text found. Try selecting a larger area.");else pad::open(Ocr,text);});
    });
}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
    if(msg==WM_LBUTTONDOWN){SetCapture(w);dragging=true;start=last=pt;return 0;}
    if(msg==WM_MOUSEMOVE&&dragging){last=pt;InvalidateRect(w,nullptr,FALSE);return 0;}
    if(msg==WM_LBUTTONUP&&dragging){
        dragging=false;last=pt;auto box=area();MapWindowPoints(w,nullptr,(POINT*)&box,2);
        ReleaseCapture();DestroyWindow(w);capture(box);return 0;
    }
    if(msg==WM_KILLFOCUS||msg==WM_RBUTTONDOWN||(msg==WM_KEYDOWN&&wp==VK_ESCAPE)||(msg==WM_CAPTURECHANGED&&dragging)){
        dragging=false;DestroyWindow(w);return 0;
    }
    if(msg==WM_PAINT){
        PAINTSTRUCT ps{};auto dc=BeginPaint(w,&ps);
        FillRect(dc,&ps.rcPaint,(HBRUSH)GetStockObject(BLACK_BRUSH));
        if(dragging){
            auto r=area();auto brush=(HBRUSH)GetStockObject(DC_BRUSH);SetDCBrushColor(dc,RGB(1,2,3));FillRect(dc,&r,brush);
            SetDCBrushColor(dc,RGB(104,255,226));FrameRect(dc,&r,brush);
        }else{
            POINT tip{};GetCursorPos(&tip);ScreenToClient(w,&tip);
            SetTextColor(dc,RGB(255,255,255));SetBkMode(dc,TRANSPARENT);SelectObject(dc,pad::font?pad::font:GetStockObject(DEFAULT_GUI_FONT));
            Str hint=qrScan?L"Drag around a QR code  ·  Esc to cancel":L"Drag to read text  ·  Esc to cancel";
            RECT bounds{};GetClientRect(w,&bounds);
            TextOutW(dc,max(0L,min(tip.x-90,bounds.right-px(250))),max(0L,min(tip.y+24,bounds.bottom-px(35))),hint.c_str(),int(hint.size()));
        }
        EndPaint(w,&ps);return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
void begin(bool sticky=false,bool qr=false){
    qrScan=qr;
    pin=sticky;
    auto inst=GetModuleHandle(nullptr);dragging=false;
    WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.lpszClassName=L"Drift.ScreenOCR";wc.hInstance=inst;
    wc.hCursor=LoadCursor(nullptr,IDC_CROSS);RegisterClassW(&wc);
    HWND w=CreateWindowExW(WS_EX_TOPMOST|WS_EX_LAYERED|WS_EX_TOOLWINDOW,wc.lpszClassName,L"Screen OCR",WS_POPUP,
        GetSystemMetrics(SM_XVIRTUALSCREEN),GetSystemMetrics(SM_YVIRTUALSCREEN),
        GetSystemMetrics(SM_CXVIRTUALSCREEN),GetSystemMetrics(SM_CYVIRTUALSCREEN),nullptr,nullptr,inst,nullptr);
    if(!w){tell(L"Unable to start text selection.");return;}
    SetLayeredWindowAttributes(w,RGB(1,2,3),130,LWA_ALPHA|LWA_COLORKEY);
    ShowWindow(w,SW_SHOW);SetForegroundWindow(w);SetFocus(w);
}
}
// Keep executable choices local to this PC, outside layout presets.
Str captureApp;
void loadCapture(){
    wchar_t file[4096]{};
    GetPrivateProfileStringW(L"LocalTools",L"Screenshot",L"",file,4096,settings.c_str());
    captureApp=file;
}
bool isShareX(const Str& file){return !_wcsicmp(PathFindFileNameW(file.c_str()),L"ShareX.exe");}
Str shotName(){
    return captureApp.empty()?L"Snipping Tool":isShareX(captureApp)?L"ShareX · Region":label(captureApp);
}
void chooseScreenshot(){
    int i=::choose({L"Snipping Tool",L"ShareX · Region",L"Choose app…"},shotName());
    if(i<0)return;
    Str file;
    if(i==1){
        if(isShareX(captureApp)&&PathFileExistsW(captureApp.c_str()))return;
        for(auto folder:{L"ProgramFiles",L"LOCALAPPDATA",L"ProgramFiles(x86)"}){
            wchar_t dir[4096]{};
            if(!GetEnvironmentVariableW(folder,dir,4096))continue;
            for(auto suffix:{L"\\ShareX\\ShareX.exe",L"\\Programs\\ShareX\\ShareX.exe"})
                if(PathFileExistsW((Str(dir)+suffix).c_str()))file=Str(dir)+suffix;
        }
    }
    if(i&&file.empty()){
        file=chooseFile(i==1?L"Locate ShareX.exe":L"Choose a screenshot app",L"Applications\0*.exe\0\0");
        if(file.empty())return;
        if(!lower(file).ends_with(L".exe")||PathIsUNCW(file.c_str())||(i==1&&!isShareX(file))){
            tell(L"Choose a local application executable.");return;
        }
    }
    captureApp=file;
    WritePrivateProfileStringW(L"LocalTools",L"Screenshot",file.c_str(),settings.c_str());
}
void screenshot(){
    if(test)return;
    if(captureApp.empty()){run(L"ms-screenclip:");return;}
    if(!lower(captureApp).ends_with(L".exe")||PathIsUNCW(captureApp.c_str())||!PathFileExistsW(captureApp.c_str())||
       (INT_PTR)ShellExecuteW(nullptr,L"open",captureApp.c_str(),isShareX(captureApp)?L"-RectangleRegion":nullptr,nullptr,SW_SHOWNORMAL)<=32)
        tell(L"Could not start the screenshot app. Choose another in Quick tools.");
}
void perform(int id){
    if(test)return;
    if(id==Reticle){showPanel(RETICLE);return;}
    if(id>=Cpu&&id<=Gpu){openPrefs(7);return;}
    HWND target=titleWindow;hidePanel();
    switch(id){
    case Shot:screenshot();break;
    case Ocr:scan::begin();break;
    case Notes:case Convert:case Translate:pad::open(id);break;
    case Awake:caffeine();break;
    case Topmost:{
        DWORD pid=0;GetWindowThreadProcessId(target,&pid);
        wchar_t cls[128]{};GetClassNameW(target,cls,128);
        if(!pid||pid==GetCurrentProcessId()||!IsWindowVisible(target)||IsIconic(target)||target==GetShellWindow()||
           Str(cls)==L"WorkerW"||Str(cls)==L"Progman"||Str(cls).starts_with(L"Shell_")){
            tell(L"Focus an app window first, then select Always on top.");break;
        }
        bool on=GetWindowLongPtrW(target,GWL_EXSTYLE)&WS_EX_TOPMOST;
        if(!SetWindowPos(target,on?HWND_NOTOPMOST:HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE))
            tell(L"Windows did not allow changing this window.");
        break;
    }
    case Clip:plusui::openHub(L"clip ");break;
    case tiles::Microphone:microphone(true);break;
    }
    drawBar();
}
}
