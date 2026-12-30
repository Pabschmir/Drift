// Render scripted inputs against the production editor, without system input or capture.
void editorFixture(){
    namespace c=center;
    panel=NONE;
    page=15;prefQuery.clear();preferencesWindow::open();
    auto window=preferencesWindow::window;
    if(!window||window==pop||IsWindowVisible(window))throw E_FAIL;
    for(auto mode:{START_APPS,CENTER,NONE}){
        panel=mode;preferencesWindow::paint();
        if(page!=15||!IsWindow(window))throw E_FAIL;
    }
    preferencesWindow::close();prefsW=prefsH=0;
    c::reset();c::ensure();c::enter();
    c::book.pages.push_back({L"Sound",1,{}});
    auto before=c::serialize(c::book);
    c::editClick(64,118);c::move(190,64);c::move(70,175);
    if(c::book.index!=1||c::book.current().items.size()!=1)throw E_FAIL;
    c::finish(true);
    wchar_t work[MAX_PATH]{};
    if(!GetTempPathW(MAX_PATH,work))throw E_FAIL;
    wchar_t path[MAX_PATH]{};if(!GetTempFileNameW(work,L"drf",0,path))throw E_FAIL;
    auto saved=c::book;saved.pages[1].name=L"Studio 2";
    saved.current().items.front().flags=3;
    auto encoded=c::serialize(saved);
    wchar_t restored[8192]{};
    bool ok=WritePrivateProfileStringW(L"ControlCenter",L"Board0",encoded.c_str(),path)&&
        GetPrivateProfileStringW(L"ControlCenter",L"Board0",L"",restored,8192,path);
    DeleteFileW(path);
    c::Book recovered;
    if(!ok||!c::deserialize(restored,recovered)||c::serialize(recovered)!=encoded)throw E_FAIL;
    if(c::serialize(c::book)!=before)throw E_FAIL;
    c::editClick(320,146);c::move(85,216);c::finish(false);
    auto m=c::book.current().items.front();
    if(m.w!=1||m.h!=2)throw E_FAIL;
    c::history(false);
    if(c::serialize(c::book)!=before)throw E_FAIL;
    if(GetEnvironmentVariableW(L"DRIFT_SOAK",nullptr,0)){
        auto report=_wfopen(L"editor-stability.txt",L"w");if(!report)throw E_FAIL;
        for(float factor:{1.f,1.25f,1.5f,2.f}){
            companion::opened=true;companion::monitor={-1920,-1080,0,0};companion::popupScale=factor;
            if(c::height()>int(1080/factor)-92)throw E_FAIL;
            for(int x:{16,96,176,256})if(abs(lround(x*factor)/factor-x)>1)throw E_FAIL;
        }
        companion::opened=false;
        for(int n=0;n<6;n++){
            for(int i=0;i<1000;i++){
                c::editClick(64,118);c::move(90,280+i%120);c::finish(false);c::history(false);
                if(c::serialize(c::book)!=before)throw E_FAIL;
            }
            PROCESS_MEMORY_COUNTERS_EX mem{sizeof(mem)};DWORD handles=0;
            GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&mem,sizeof(mem));
            GetProcessHandleCount(GetCurrentProcess(),&handles);
            fprintf(report,"%d gestures, %.2f MiB private, %lu handles\n",(n+1)*1000,mem.PrivateUsage/1048576.,handles);
        }
        auto ticks=[](){
            FILETIME created,exit,k,u;GetProcessTimes(GetCurrentProcess(),&created,&exit,&k,&u);
            return (ULONGLONG(k.dwHighDateTime)+u.dwHighDateTime)*4294967296ull+k.dwLowDateTime+u.dwLowDateTime;
        };
        auto t=ticks();Sleep(5000);
        fprintf(report,"Hidden test process CPU during five-second idle %.3f%% of one core. Synthetic secondary bounds and DPI passed.\n",(ticks()-t)/500000.);
        fclose(report);
    }
    c::reset();
    if(!GetEnvironmentVariableW(L"DRIFT_DEMO",nullptr,0))return;
    auto file=_wfopen(L"center.bgra",L"wb");if(!file)throw E_FAIL;
    Ptr<ID2D1DeviceContext> dc;check(d2->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE,&dc));
    Ptr<ID2D1Bitmap1> surface,readback;
    auto fmt=D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED);
    auto desc=D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET,fmt);
    check(dc->CreateBitmap(D2D1::SizeU(344,704),nullptr,0,&desc,&surface));
    desc.bitmapOptions=D2D1_BITMAP_OPTIONS_CPU_READ|D2D1_BITMAP_OPTIONS_CANNOT_DRAW;
    check(dc->CreateBitmap(D2D1::SizeU(344,704),nullptr,0,&desc,&readback));
    dc->SetTarget(surface.Get());Paint p(dc.Get());desktopArea={0,0,1920,px(1080)};
    c::ensure();c::book={};auto& data=c::book;
    c::add(data,c::VolumeControl,4);c::add(data,tiles::Brightness,4);
    c::add(data,c::MediaControl,4,2);c::add(data,c::Connections,2,2);
    c::add(data,tiles::Night,2);c::add(data,tiles::Quiet,2);c::resolve(data.current());
    data.pages.push_back({L"Sound",1,{}});
    track={L"Evening drive",L"Sample artist",L"Spotify",true};
    light=53;motion::enabled=true;design::intensity=80;
    for(int f=0;f<240;++f){
        motion::fixtureTime=1000+f*1000./30;
        if(f==21)c::enter();
        if(f==36)c::editClick(320,146);
        if(f>=37&&f<=72)c::move(320-(f-36)*7,146+max(0,f-62)*7);
        if(f==73)c::finish(false);
        if(f==93)c::history(false);
        if(f==110)c::toggleGallery();
        if(f==133)c::editClick(65,148);
        if(f>133&&f<=165)c::move(65+(f-133)*5,148+(f-133)*10);
        if(f==166)c::finish(false);
        if(f==183)c::selectPage(1);
        if(f==203)c::selectPage(0);
        if(f==220)c::leave(false);
        dc->BeginDraw();dc->Clear(D2D1::ColorF(0x515151));
        p.glass(1,1,342,c::height()-2,19,.91f);centerUI(p);
        check(dc->EndDraw());check(readback->CopyFromBitmap(nullptr,surface.Get(),nullptr));
        D2D1_MAPPED_RECT bits{};check(readback->Map(D2D1_MAP_OPTIONS_READ,&bits));
        for(int y=0;y<704;y++)if(fwrite(bits.bits+bits.pitch*y,1,344*4,file)!=344*4)throw E_FAIL;
        readback->Unmap();
    }
    fclose(file);motion::fixtureTime=0;motion::enabled=false;c::reset();
}
