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
    constexpr wchar_t icons[]={0xE722,0xE8D2,0xE70B,0xF2B7,0xE8D6,0xE7F4,0xE718,0xE77F,0xE720,0xE8EF,0xE707};
    if(id==tiles::Microphone&&muted)return 0xEC54;
    return id>=Shot&&id<Count?icons[id-Shot]:0xE10C;
}
void pulse(){
    bool update=false;
    if(awakeEnd&&GetTickCount64()>=awakeEnd){SetThreadExecutionState(ES_CONTINUOUS);awakeEnd=0;update=true;}
    if(opt.visible(ui::ToolMicrophone)||(panel==CENTER&&opt.center.has(tiles::Microphone))){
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
    HMENU menu=CreatePopupMenu();
    for(int i=0;i<6;i++)AppendMenuW(menu,MF_STRING,i+1,options[i].c_str());
    POINT point{};GetCursorPos(&point);inMenu=true;
    int pick=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,point.x,point.y,0,bar,nullptr)-1;
    DestroyMenu(menu);inMenu=false;
    if(pick<0)return;
    if(!SetThreadExecutionState(ES_CONTINUOUS|(pick?ES_SYSTEM_REQUIRED|ES_DISPLAY_REQUIRED:0))){tell(L"Unable to keep this PC awake.");return;}
    awakeEnd=pick==5?ULLONG_MAX:pick?GetTickCount64()+60000ull*minutes[pick]:0;
}
Str hint(int id){
    if(id==tiles::Microphone)return muted?L"Mic muted · Unmute":L"Mute microphones";
    if(id==Clip)return L"Clipboard history · Win + V";
    if(id==Topmost&&topState())return L"Remove always on top";
    if(id==Shazam)return L"Shazam · Open web";
    if(id==Awake&&awakeEnd)return awakeEnd==ULLONG_MAX?L"Caffeine · On":L"Awake · "+to_wstring((awakeEnd-min(awakeEnd,GetTickCount64())+59999)/60000)+L" min";
    if(id==Traffic)return stats.network;
    if(id>=Cpu&&id<=Gpu){
        int values[]={stats.cpu,stats.ram,stats.ram,stats.storage,stats.networkLoad,stats.gpuLoad};
        return Str(names[id])+L" · "+(id==Memory?stats.memory:percentText(values[id-Cpu]));
    }
    return names[id];
}

// Single lightweight utility window. Notes are local and never sent to other tools.
namespace pad {
HWND win=nullptr,input=nullptr,action=nullptr,status=nullptr,category=nullptr,fromBtn=nullptr,toBtn=nullptr;
HBRUSH bg=nullptr,field=nullptr;HFONT font=nullptr;
int mode=0,kind=0,a=0,b=1,lang=0;
Str result;
map<Str,double> rates;
Str rateDate;
bool loading=false,dirty=false;
ULONGLONG fetched=0;
const vector<Str> categories{L"Length",L"Mass",L"Temperature",L"Speed",L"Volume",L"Area",L"Currency"};
const vector<Str> langs{L"English",L"Indonesian",L"Japanese",L"Korean",L"Chinese",L"Spanish",L"French",L"German",L"Portuguese",L"Thai",L"Vietnamese",L"Italian",L"Arabic"};
const wchar_t* codes[]={L"en",L"id",L"ja",L"ko",L"zh-CN",L"es",L"fr",L"de",L"pt",L"th",L"vi",L"it",L"ar"};
Str notePath(){return (fs::path(settings).parent_path()/L"Drift-notes.txt").wstring();}
Str read(){
    Str s(GetWindowTextLengthW(input)+1,0);s.resize(GetWindowTextW(input,s.data(),int(s.size())));return s;
}
void info(Str text){SetWindowTextW(status,text.c_str());}
bool save(){
    if(!dirty||mode!=Notes)return true;
    bool ok=recorder::saveFile(notePath(),winrt::to_string(winrt::hstring(read())),true);
    dirty=!ok;info(ok?L"Saved locally":L"Could not save · Copy your text");return ok;
}
void compute(){
    if(!win||mode!=Convert)return;
    const auto& u=units::groups[kind];
    SetWindowTextW(category,categories[kind].c_str());SetWindowTextW(fromBtn,u[a].name);SetWindowTextW(toBtn,u[b].name);
    result.clear();auto s=read();replace(s.begin(),s.end(),L',',L'.');
    wchar_t* end=nullptr;double n=wcstod(s.c_str(),&end);
    if(end==s.c_str()||*end||!isfinite(n)){info(L"Enter a number");return;}
    if(kind==6){
        if(!rates.contains(u[a].name)||!rates.contains(u[b].name)){
            info(loading?L"Getting reference rates…":L"No rate · Retry Currency");return;
        }
        n=n/rates[u[a].name]*rates[u[b].name];
    }else n=units::convert(n,u[a],u[b]);
    if(!isfinite(n)){info(L"Value out of range");return;}
    wchar_t buf[360]{};swprintf_s(buf,kind==6?L"%.2f":L"%.10g",abs(n)<1e-12?0.:n);
    result=buf;info(result+L" "+u[b].name);
    SetWindowTextW(GetDlgItem(win,18),kind==6?(L"Frankfurter · Reference rates  "+rateDate).c_str():L"Use a decimal point or comma");
}
void fetchRates(){
    if(loading||(fetched&&GetTickCount64()-fetched<3600000))return;
    loading=true;
    background([to=bar]{
        map<Str,double> data;Str date;
        try{
            Str query=L"/v2/rates?base=USD&quotes=";
            for(auto unit:units::groups.back())if(Str(unit.name)!=L"USD"){if(query.back()!=L'=')query+=L",";query+=unit.name;}
            auto rows=winrt::Windows::Data::Json::JsonArray::Parse(utf16(getJsonBytes(L"api.frankfurter.dev",query)));
            for(auto value:rows){
                auto row=value.GetObject();double r=row.GetNamedNumber(L"rate");
                if(r<=0||!isfinite(r)||row.GetNamedString(L"base")!=L"USD")continue;
                data[row.GetNamedString(L"quote").c_str()]=r;
                Str day=row.GetNamedString(L"date").c_str();if(date.empty()||day<date)date=day;
            }
        }catch(...){data.clear();}
        post(to,[data,date]{
            loading=false;if(!data.empty()){rates=data;rates[L"USD"]=1;rateDate=date;fetched=GetTickCount64();}
            if(win&&mode==Convert&&kind==6)compute();
        });
    });
}
int menu(HWND button,const vector<Str>& values,int selected){
    HMENU list=CreatePopupMenu();
    for(int i=0;i<int(values.size());i++)AppendMenuW(list,MF_STRING|(selected==i?MF_CHECKED:0),i+1,values[i].c_str());
    RECT r{};GetWindowRect(button,&r);
    int k=TrackPopupMenu(list,TPM_RETURNCMD|TPM_NONOTIFY,r.left,r.bottom,0,win,nullptr);
    DestroyMenu(list);return k?k-1:selected;
}
void command(int id){
    if(id==2){SendMessageW(win,WM_CLOSE,0,0);return;}
    if(id==10){
        if(mode==Notes){dirty=true;SetTimer(win,1,400,nullptr);}
        if(mode==Convert)compute();
        return;
    }
    if(id==11){
        if(mode==Translate){lang=menu(category,langs,lang);SetWindowTextW(category,langs[lang].c_str());return;}
        int next=menu(category,categories,kind);if(next!=kind){kind=next;a=0;b=1;}
        if(kind==6)fetchRates();compute();return;
    }
    if(id==12||id==14){
        vector<Str> labels;for(auto item:units::groups[kind])labels.push_back(item.name);
        auto& index=id==12?a:b;index=menu(GetDlgItem(win,id),labels,index);compute();return;
    }
    if(id==13){swap(a,b);compute();return;}
    if(id!=15)return;
    auto text=mode==Convert?result:read();if(text.empty())return;
    if(mode==Translate){
        Str url=Str(L"https://translate.google.com/?sl=auto&tl=")+codes[lang]+L"&op=translate&text=";
        for(unsigned char c:winrt::to_string(winrt::hstring(text))){
            if(isalnum(c)||c=='-'||c=='.')url+=wchar_t(c);
            else{wchar_t hex[5]{};swprintf_s(hex,L"%%%02X",unsigned(c));url+=hex;}
        }
        if(url.size()>1980){info(L"Shorten the text to open it in your browser.");return;}
        run(url);return;
    }
    if(picker::copy(text)){SetWindowTextW(action,L"Copied");SetTimer(win,2,1000,nullptr);}
}

LRESULT CALLBACK proc(HWND w,UINT m,WPARAM wp,LPARAM lp){
    if(m==WM_CLOSE){
        if(!save()&&MessageBoxW(w,L"Your note could not be saved. Close and discard these edits?",L"Drift",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return 0;
        DestroyWindow(w);return 0;
    }
    if(m==WM_DESTROY){win=nullptr;input=nullptr;dirty=false;return 0;}
    if(m==WM_TIMER){
        KillTimer(w,wp);
        if(wp==1)save();else SetWindowTextW(action,L"Copy");
        return 0;
    }
    if(m==WM_COMMAND&&input){
        if(HIWORD(wp)==EN_CHANGE||HIWORD(wp)==BN_CLICKED)command(LOWORD(wp));return 0;
    }
    if(m==WM_CTLCOLORSTATIC||m==WM_CTLCOLOREDIT){
        bool edit=m==WM_CTLCOLOREDIT;
        SetBkColor((HDC)wp,edit?RGB(46,47,51):RGB(27,28,31));
        SetTextColor((HDC)wp,(HWND)lp==status&&mode==Convert?RGB(117,225,200):RGB(230,231,236));
        return (LRESULT)(edit?field:bg);
    }
    if(m==WM_DRAWITEM){
        auto& d=*(DRAWITEMSTRUCT*)lp;
        int old=SaveDC(d.hDC);bool primary=d.CtlID==15;
        FillRect(d.hDC,&d.rcItem,bg);
        SelectObject(d.hDC,GetStockObject(NULL_PEN));SelectObject(d.hDC,GetStockObject(DC_BRUSH));
        SetDCBrushColor(d.hDC,(d.itemState&ODS_SELECTED)?RGB(126,160,159):primary?RGB(200,244,232):RGB(52,54,59));
        RoundRect(d.hDC,0,0,d.rcItem.right,d.rcItem.bottom,px(17),px(17));
        SelectObject(d.hDC,font);SetBkMode(d.hDC,TRANSPARENT);SetTextColor(d.hDC,primary?RGB(19,36,37):RGB(240,241,243));
        wchar_t title[80]{};GetWindowTextW(d.hwndItem,title,80);
        DrawTextW(d.hDC,title,-1,&d.rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        RestoreDC(d.hDC,old);return TRUE;
    }
    if(m==WM_LBUTTONDOWN){SendMessageW(w,WM_NCLBUTTONDOWN,HTCAPTION,0);return 0;}
    if(m==WM_KEYDOWN&&wp==VK_ESCAPE){SendMessageW(w,WM_CLOSE,0,0);return 0;}
    return DefWindowProcW(w,m,wp,lp);
}
void open(int tool,Str value={}){
    if(win&&mode==tool&&tool!=Ocr){ShowWindow(win,SW_RESTORE);SetForegroundWindow(win);SetFocus(input);return;}
    if(win){SendMessageW(win,WM_CLOSE,0,0);if(win)return;}
    mode=tool;bool convert=mode==Convert,translate=mode==Translate;
    auto inst=GetModuleHandle(nullptr);
    if(!font){
        font=CreateFontW(-px(14),0,0,0,FW_MEDIUM,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        bg=CreateSolidBrush(RGB(27,28,31));field=CreateSolidBrush(RGB(46,47,51));
        WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.lpszClassName=L"Drift.QuickPad";wc.hInstance=inst;
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=bg;RegisterClassW(&wc);
    }
    if(tool==Notes)value=utf16(localBytes(notePath(),1024*1024));
    if(convert)value=L"1";
    POINT pt{};GetCursorPos(&pt);MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&mi);
    auto r=mi.rcWork;int h=convert?246:translate?320:282;
    int x=clamp(int(pt.x)-px(184),int(r.left)+8,max(int(r.left)+8,int(r.right)-px(368)-8));
    int y=clamp(int(pt.y)+px(16),int(r.top)+8,max(int(r.top)+8,int(r.bottom)-px(h)-8));
    win=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST,L"Drift.QuickPad",names[mode],WS_POPUP|WS_CLIPCHILDREN,
        x,y,px(368),px(h),nullptr,nullptr,inst,nullptr);
    if(!win)return;
    SetWindowRgn(win,CreateRoundRectRgn(0,0,px(368)+1,px(h)+1,px(30),px(30)),FALSE);
    auto add=[&](PCWSTR type,int id,PCWSTR text,int left,int top,int width,int height,DWORD style=0){
        HWND ctl=CreateWindowExW(0,type,text,WS_CHILD|WS_VISIBLE|style,px(left),px(top),px(width),px(height),win,(HMENU)(INT_PTR)id,inst,nullptr);
        SendMessageW(ctl,WM_SETFONT,(WPARAM)font,TRUE);return ctl;
    };
    auto button=[&](int id,PCWSTR text,int left,int top,int width){
        return add(L"BUTTON",id,text,left,top,width,33,BS_OWNERDRAW|WS_TABSTOP);
    };
    add(L"STATIC",16,names[mode],18,10,140,33,SS_CENTERIMAGE|SS_NOTIFY);button(2,L"×",316,10,36);
    input=add(L"EDIT",10,value.c_str(),16,55,336,convert?36:160,WS_TABSTOP|(convert?ES_AUTOHSCROLL:ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN|WS_VSCROLL));
    SendMessageW(input,EM_SETLIMITTEXT,convert?28:180000,0);
    if(!convert){RECT area{px(9),px(7),px(308),px(155)};SendMessageW(input,EM_SETRECT,0,(LPARAM)&area);}
    else SendMessageW(input,EM_SETMARGINS,EC_LEFTMARGIN,px(9));
    if(convert||translate)category=button(11,translate?langs[lang].c_str():categories[kind].c_str(),161,10,145);
    if(convert){
        fromBtn=button(12,L"",16,105,131);button(13,L"⇄",155,105,58);toBtn=button(14,L"",221,105,131);
        add(L"STATIC",18,L"Use a decimal point or comma",17,196,334,30,SS_CENTERIMAGE);
    }
    status=add(L"STATIC",17,convert?L"":translate?L"Opens this text in Google Translate":mode==Ocr?L"Recognized on this PC":L"Saved locally",17,translate?219:h-90+(convert?0:40),convert?230:translate?330:220,33,SS_CENTERIMAGE|SS_NOPREFIX);
    action=button(15,translate?L"Open Google Translate":L"Copy",translate?16:253,convert?156:h-51,translate?336:99);
    if(convert){if(kind==6)fetchRates();compute();SendMessageW(input,EM_SETSEL,0,-1);}
    dirty=false;if(test)return;
    ShowWindow(win,SW_SHOW);SetForegroundWindow(win);SetFocus(input);
}
}

bool padKey(MSG m){
    if(!pad::win||m.message!=WM_KEYDOWN||!IsChild(pad::win,m.hwnd))return false;
    if(m.wParam==VK_ESCAPE){SendMessageW(pad::win,WM_CLOSE,0,0);return true;}
    if(m.wParam==VK_TAB){
        SetFocus(GetNextDlgTabItem(pad::win,m.hwnd,GetKeyState(VK_SHIFT)<0));return true;
    }
    if(m.hwnd==pad::input&&m.wParam=='A'&&GetKeyState(VK_CONTROL)<0){
        SendMessageW(pad::input,EM_SETSEL,0,-1);return true;
    }
    if(m.wParam==VK_RETURN&&m.hwnd!=pad::input){SendMessageW(m.hwnd,BM_CLICK,0,0);return true;}
    return false;
}

namespace scan {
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
            Str hint=L"Drag to read text  ·  Esc to cancel";
            RECT bounds{};GetClientRect(w,&bounds);
            TextOutW(dc,max(0L,min(tip.x-90,bounds.right-px(250))),max(0L,min(tip.y+24,bounds.bottom-px(35))),hint.c_str(),int(hint.size()));
        }
        EndPaint(w,&ps);return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
void begin(){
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
void perform(int id){
    if(test)return;
    if(id==Reticle){showPanel(RETICLE);return;}
    if(id>=Cpu&&id<=Gpu){openPrefs(7);return;}
    HWND target=titleWindow;hidePanel();
    switch(id){
    case Shot:run(L"ms-screenclip:");break;
    case Ocr:scan::begin();break;
    case Notes:case Convert:case Translate:pad::open(id);break;
    case Shazam:run(L"https://www.shazam.com/");break;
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
    case Clip:if(IsWindow(target))SetForegroundWindow(target);sendKey('V',true);break;
    case tiles::Microphone:microphone(true);break;
    }
    drawBar();
}
}
