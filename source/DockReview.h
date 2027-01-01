#pragma once
// Compiled only in the test runner. Hidden HWNDs, sample applications,
// separate settings path, no shell reservation, hooks or input synthesis.
namespace dockReview {
using namespace outputs;
void verify(bool value,int line){if(!value){ofstream("review-failure.txt")<<line;throw E_FAIL;}}
#define DOCK_CHECK(x) verify((x),__LINE__)
template<class Draw> void renderReview(const Str& name,UINT w,UINT h,Draw draw){
    Ptr<ID2D1DeviceContext> dc;check(d2->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE,&dc));
    Ptr<ID2D1Bitmap1> surface,readback;
    auto format=D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED);
    auto desc=D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET,format);
    check(dc->CreateBitmap(D2D1::SizeU(w,h),nullptr,0,&desc,&surface));
    dc->SetTarget(surface.Get());dc->BeginDraw();
    dc->Clear(D2D1::ColorF(0x223543));
    dc->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    Paint p(dc.Get());
    for(UINT y=0;y<h;++y)p.box(0,y,w,1,0,appearance::blend(0x273952,0x396157,100*y/h));
    draw(p,dc);
    check(dc->EndDraw());dc->SetTarget(nullptr);
    desc.bitmapOptions=D2D1_BITMAP_OPTIONS_CPU_READ|D2D1_BITMAP_OPTIONS_CANNOT_DRAW;
    check(dc->CreateBitmap(D2D1::SizeU(w,h),nullptr,0,&desc,&readback));
    check(readback->CopyFromBitmap(nullptr,surface.Get(),nullptr));
    D2D1_MAPPED_RECT map{};check(readback->Map(D2D1_MAP_OPTIONS_READ,&map));
    Ptr<IWICStream> file;Ptr<IWICBitmapEncoder> encoder;Ptr<IWICBitmapFrameEncode> frame;
    check(wic->CreateStream(&file));
    check(file->InitializeFromFilename(name.c_str(),GENERIC_WRITE));
    check(wic->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder));
    check(encoder->Initialize(file.Get(),WICBitmapEncoderNoCache));check(encoder->CreateNewFrame(&frame,nullptr));
    check(frame->Initialize(nullptr));check(frame->SetSize(w,h));auto fmt=GUID_WICPixelFormat32bppBGRA;
    check(frame->SetPixelFormat(&fmt));check(frame->WritePixels(h,map.pitch,h*map.pitch,map.bits));
    check(frame->Commit());check(encoder->Commit());readback->Unmap();
}
void capture(int mode,Surface& s){
    renderReview(mode==Mirror?L"mirror.png":mode==Local?L"local.png":L"independent.png",960,800,[&](Paint& p,auto& dc){
        const int w=960;
        page=2;prefsW=808;prefsH=606;pageScroll=navScroll=0;
        dockUI::selection=s.key;personal::wizard=-1;
        p.area=personal::Settings;
        dc->SetTransform(D2D1::Matrix3x2F::Translation(76,34));settingsUI(p);
        Scope scope(&s);
        magnify(-1,true);
        float factor=1.35f,x=(w-factor*shelfWidth)*.5f,y=646;
        dc->SetTransform(D2D1::Matrix3x2F(factor,0,0,factor,x,y));
        shelfBackground(p);
        for(size_t i=0;i<items.size();i++){
            auto& sprite=sprites[i];float k=sprite.goal;
            float cx=x+factor*(sprite.x1/(dpi*dockFactor())+32-32*k);
            dc->SetTransform(D2D1::Matrix3x2F(factor*k,0,0,factor*k,cx,y+factor*(67-64*k)));
            paintItem(p,items[i]);
            if(items[i].hwnd){
                dc->SetTransform(D2D1::Matrix3x2F(factor,0,0,factor,x,y));
                p.box(slot(int(i))-2,71,4,3,1.5,white);
            }
        }
    });
}
void pump(DWORD ms){
    auto end=GetTickCount64()+ms;
    for(;;){
        MSG msg;
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
        auto now=GetTickCount64();if(now>=end)break;
        MsgWaitForMultipleObjects(0,nullptr,FALSE,DWORD(end-now),QS_ALLINPUT);
    }
}
ULONGLONG cpu(){
    FILETIME creation,exit,kernel,user;
    GetProcessTimes(GetCurrentProcess(),&creation,&exit,&kernel,&user);
    return (ULONGLONG(kernel.dwHighDateTime+user.dwHighDateTime)<<32)+kernel.dwLowDateTime+user.dwLowDateTime;
}
void measure(int mode){
    comp->WaitForCommitCompletion();pump(550);
    ofstream("idle.flag")<<mode;
    double start=motion::nowMs();auto before=cpu();pump(4500);
    double ms=motion::nowMs()-start,used=(cpu()-before)*.0001;
    PROCESS_MEMORY_COUNTERS_EX mem{};mem.cb=sizeof mem;
    DOCK_CHECK(GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&mem),sizeof mem));
    DeleteFileW(L"idle.flag");
    vector<double> frames;
    for(int i=0;i<160;++i){
        auto t=motion::nowMs();
        magnify(i%int(items.size()));
        for(auto& [key,s]:surfaces){Scope scope(s.get());if(!items.empty())magnify(i%int(items.size()));}
        frames.push_back(motion::nowMs()-t);
    }
    sort(frames.begin(),frames.end());
    double t=motion::nowMs();size_t total=0;
    for(int i=0;i<500;++i){
        total+=windowList().size();
        for(auto& [key,s]:surfaces){Scope scope(s.get());total+=windowList().size();}
    }
    auto projection=(motion::nowMs()-t)*2;
    ofstream file("measure-"+to_string(mode)+".csv");
    file<<"mode,ms,cpu_ms,private_bytes,working_bytes,p50_submit_ms,p95_submit_ms,project_us,items\n"
        <<mode<<","<<ms<<","<<used<<","<<mem.PrivateUsage<<","<<mem.WorkingSetSize<<","
        <<frames[80]<<","<<frames[151]<<","<<projection<<","<<total/500<<"\n";
}
#include "DockRegression.h"
#include "../tests/ReviewProfile.h"
#include "../tests/ReviewIntegration.h"
#include "../tests/StartMonitors.h"
#include "../tests/WidgetReview.h"
void run(int mode){
    DOCK_CHECK(test&&settings.empty());
    dpi=1;screenW=3440;screenH=1440;desktopArea={0,32,screenW,screenH};
    displays::connected={
        {L"Screen1",L"Studio",{0,0,3440,1440},true,(HMONITOR)1,100},
        {L"Screen2",L"Desk",{3440,0,5360,1080},false,(HMONITOR)2,100},
        {L"Screen3",L"Portrait",{-1440,-210,0,2350},false,(HMONITOR)3,150},
        {L"Screen4",L"Above",{0,-1080,1920,0},false,(HMONITOR)4,125}};
    int count=mode==5?4:mode==4?3:mode==0?1:2;
    displays::connected.resize(count);mainMonitor=(HMONITOR)1;
    pins={startTarget,L"drift:calendar",L"drift:center",L"drift:mixer",L"drift:tray"};
    folders={{L"Tools",{L"drift:calendar",L"drift:center"}}};
    reconcileDock();shelfOrder.separate(2);
    vector<HWND> windows;
    wchar_t sys[MAX_PATH];GetSystemDirectoryW(sys,MAX_PATH);
    for(int i=0;i<6;++i){
        HWND w=CreateWindowW(L"STATIC",L"Fixture",WS_POPUP,0,0,1,1,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        DOCK_CHECK(w);windows.push_back(w);
        PCWSTR files[]={L"notepad.exe",L"calc.exe",L"Taskmgr.exe",L"notepad.exe",L"cmd.exe",L"notepad.exe"};
        Str path=Str(sys)+L"\\"+files[i];
        addDockApp(inventory,path,dockKey(path),w);
        locations[w]={HMONITOR(uintptr_t(count==1?1:i==0?1:i==4?count:2)),GetCurrentProcessId()};
        auto image=fileArt(path);iconCache[{path,w}]=image;iconCache[{path,nullptr}]=image;
    }
    rebuild(true);
    for(int i=1;i<count;++i){
        auto d=displays::connected[i];auto& profile=profiles[d.key];
        profile.enabled=true;profile.mode=mode==2?Independent:mode==3||i==2?Local:Mirror;
        profile.layout.shortcuts={L"drift:music",L"drift:calendar",L"drift:notifications"};
        profile.layout.groups={{L"Work",{L"drift:weather",L"drift:music"}}};
        profile.running=Pins;
        auto s=make_unique<Surface>();s->profile=&profile;s->key=d.key;
        s->configure(d,d.rect);s->create();auto ptr=s.get();surfaces[d.key]=std::move(s);
        Scope scope(ptr);rebuild(true);
        DOCK_CHECK(shelf.visual&&items.size()==sprites.size());
        if(profile.mode==Mirror)DOCK_CHECK(items==ptr->entries);
        if(profile.mode==Local)DOCK_CHECK(all_of(items.begin(),items.end(),[](auto& it){return it.hwnd&&!it.pinned;}));
        if(profile.mode==Independent)DOCK_CHECK(pins==vector<Str>({L"drift:music",L"drift:calendar",L"drift:notifications"}));
    }
    bool widgetCheck=mode==5&&GetEnvironmentVariableW(L"DRIFT_REVIEW_WIDGETS",nullptr,0);
    if(widgetCheck)reviewWidgets();
    else if(mode==5&&GetEnvironmentVariableW(L"DRIFT_REVIEW_MONITORS",nullptr,0))startMonitors();
    else if(GetEnvironmentVariableW(L"DRIFT_REVIEW_PROFILE",nullptr,0))lab_measure(mode);
    else if(GetEnvironmentVariableW(L"DRIFT_REVIEW_GALLERY",nullptr,0))reviewIntegration();
    else if(GetEnvironmentVariableW(L"DRIFT_REVIEW_PIPE",nullptr,0))reviewPipe();
    else {
        measure(mode);
        if(mode>=1&&mode<=3)capture(profiles.at(L"Screen2").mode,*surfaces.at(L"Screen2"));
    }
    if(mode==5&&!widgetCheck)regression(windows);
    closeAll();
    for(auto w:windows)DestroyWindow(w);
}
#undef DOCK_CHECK
}
