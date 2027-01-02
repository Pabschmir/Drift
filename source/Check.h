// Hidden smoke test. Render a separate contact sheet using sample mixer values.
// Only Drift's own surfaces are drawn. No desktop capture, launches or volume changes.
void contactSheet(bool widgets=false,bool settingsPreview=false,int samplePage=1){
    Ptr<ID2D1DeviceContext> dc;check(d2->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE,&dc));
    Ptr<ID2D1Bitmap1> surface,readback;
    UINT w=samplePage==26?1280:samplePage==24?1280:samplePage==25?1200:samplePage==22?1100:samplePage==21?1100:samplePage==20?656:samplePage==18?1104:samplePage==17?1136:samplePage==16?1104:settingsPreview?840:widgets?2330:1120,h=samplePage==26?672:samplePage==24?UINT(88*((size(design::symbols)+7)/8)):samplePage==25?800:samplePage==23?996:samplePage==22?620:samplePage==21?740:samplePage==20?216:samplePage==18?998:samplePage==17?347:samplePage==16?724:settingsPreview?884:widgets?1750:908;
    auto format=D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED);
    auto desc=D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET,format);
    check(dc->CreateBitmap(D2D1::SizeU(w,h),nullptr,0,&desc,&surface));
    dc->SetTarget(surface.Get());dc->BeginDraw();dc->Clear(D2D1::ColorF(0x344553));
    dc->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    Paint p(dc.Get());barWidth=w;
    // Sample wallpaper gradient only in the preview, behind the actual translucent controls.
    for(int i=0;i<int(w);++i){
        float t=i/1119.f;
        int r=85+int(45*t),g=r,b=r+1;
        p.box(i,0,1,h,0,(r<<16)|(g<<8)|b);
    }
    if(samplePage!=25){
    track={L"Evening drive",L"Sample artist",L"Spotify",true};
    wifi=1;bluetooth=1;replaceBar=true;notifyEnabled=true;
    switches::state[0]=1;switches::state[1]=0;
    networks.current=L"Home 5G";connectedBluetooth=L"Headphones";light=65;
    networks.rows={{L"Home 5G",L"Home",{},96,true,true},{L"Studio",L"Studio",{},83,false,true},{L"Guest",L"Guest",{},64,false,true},{L"Hotspot",L"",{},38,false,true}};
    trayExpanded=true;tray.clear();
    for(auto& path:folderApps())tray.push_back({path,label(path),L""});
    alerts={{31,8,L"WhatsApp",L"",L"Venue team",L"The floor plan is ready for review."},
        {30,7,L"ChatGPT",L"",L"Your file is ready",L"Open the draft running order."},
        {28,4,L"Spotify",L"",L"New releases",L"Your Friday playlist is ready."}};
    alerts[0].source=L"5319275A.WhatsAppDesktop_cv1g1gvanyjgm!App";
    alerts[1].source=L"OpenAI.Codex_2p2nqsd0c76g0!App";
    wchar_t spotify[2048]={};ExpandEnvironmentStringsW(L"%APPDATA%\\Spotify\\Spotify.exe",spotify,2048);
    alerts[2].source=spotify;
    std::thread loadIcons([]{
    winrt::init_apartment();
    for(auto& n:alerts){
        winrt::Windows::ApplicationModel::AppDisplayInfo display{nullptr};
        if(n.id!=28)try{auto app=winrt::Windows::ApplicationModel::AppInfo::GetFromAppUserModelId(n.source);if(app)display=app.DisplayInfo();}catch(...){}
        n.logo=logoFor(display,n.source);
    }
    winrt::uninit_apartment();
    });loadIcons.join();
    battery={62,1,false,L"4h 18m left"};trayPins=pins;
    foregroundTitle=L"ChatGPT";hot=FRONTAPP;
    ejectItem={L"explorer.exe",L"Eject devices",{},L"",{},L"",true};
    paintBar(p);
    // Illustrative levels only. The normal flyout samples live Core Audio meters.
    ports[0]={{L"Headphones (USB DAC)",L"out1"},{L"Speakers (Realtek Audio)",L"out2"}};
    ports[1]={{L"Microphone array",L"in1"}};
    defaults[0]=L"out1";defaults[1]=L"in1";
    audio={{L"Master volume",{},.74f},{L"Spotify",{},.60f},{L"WhatsApp",{},.84f},{L"ChatGPT",{},.42f}};
    for(int i=1;i<4;i++){
        audio[i].pid=i;audio[i].exe=audio[i].name;audio[i].endpoint=i==1?L"out1":L"out2";
    }
    audio[0].levelNow=.47f;audio[1].levelNow=.39f;audio[2].levelNow=.21f;
    audio[1].art=alerts[2].logo;audio[2].art=alerts[0].logo;audio[3].art=alerts[1].logo;
    expanded=0;deviceScroll=0;audioStart=0;
    }
    auto at=[&](float x,float y){dc->SetTransform(D2D1::Matrix3x2F::Translation(x,y));};
    if(samplePage==26){
        dc->Clear(D2D1::ColorF(0x232427));
        for(int i=0;i<4;i++)for(int mode=0;mode<2;mode++){
            float scale=1+i*.25f;
            dc->SetTransform(D2D1::Matrix3x2F::Scale(scale,scale)*D2D1::Matrix3x2F::Translation(mode*640.f,i*168.f));
            p.light=mode;p.box(0,0,640/scale,168/scale,0,mode?0xf4f5f9:0x18191c);
            p.text(to_wstring(100+25*i)+L"%   ·   Onest",20,6,230,25,14,white,false,true);
            categoryTile(p,8,36,59,33);
            p.text(L"Wireless devices",65,33,191,26,15,white,false,true);
            p.text(L"Headphones connected",65,57,190,20,12,dim);
            chrome::toggle(p,274,47,true,8);
        }
    }else if(samplePage==24){
        at(0,0);dc->Clear(D2D1::ColorF(0x15161a));
        for(int i=0;i<int(size(design::symbols));i++){
            int x=i%8*160,y=i/8*88;
            auto& s=design::symbols[i];
            p.box(x,y,160,88,0,0x15161a);
            p.box(x+103,y+9,45,44,12,0xf2f3f4);
            p.solidSymbols=false;p.glyph(s.key,x+24,y+31,14);
            p.solidSymbols=true;p.glyph(s.key,x+70,y+31,25);
            p.glyph(s.key,x+125,y+31,29,0x191a1d);
            p.text(s.name,x+4,y+53,152,27,12,white,true);
        }
    }else if(samplePage==25){
        at(0,0);dc->Clear(D2D1::ColorF(0x232427));int oldW=prefsW,oldH=prefsH,oldPage=page;
        prefsW=1200;prefsH=800;page=15;pageScroll=0;p.light=plusui::isLight(false);settingsUI(p);
        prefsW=oldW;prefsH=oldH;page=oldPage;
    }else if(samplePage==23){
        at(0,0);
        for(int y=0;y<int(h);y++){
            for(int x=0;x<int(w);x+=4){
                float a=sin(x*.006f+y*.011f),b=cos(y*.009f-x*.005f);
                UINT shade=appearance::blend(0x192434,0x7c95ae,int(48+44*a));
                p.box(x,y,4,1,0,appearance::blend(shade,0xb77968,int(22+21*b)));
            }
        }
        p.area=personal::Panels;p.light=false;
        int i=0;for(int finish:{personal::Matte,personal::Satin,personal::Smoked,personal::Frost,personal::Liquid,personal::Clear}){
            personal::material[p.area]=finish;float left=24+(i%3)*362,top=(i/3)*498;
            at(left,top+98);
            p.text(personal::names[finish],0,-54,342,40,19,white,true,true);
            int offset=0;studio::paint(p,FOCUSVIEW,offset);
            at(left,top+394);
            p.glass(1,1,342,62,20,.93f);
            p.glyph(0xE916,34,32,21,accent);p.text(L"Focus session",62,8,190,24,14,white,false,true);
            p.text(L"18 min left",62,29,175,23,12,dim);p.box(231,28,89,5,2,white,.16f);p.box(231,28,28,5,2,accent);
            i++;
        }
        personal::material[p.area]=0;
    }else if(samplePage==22){
        dc->Clear(D2D1::ColorF(0x3a4d55));
        int n=0;for(int id:{appearance::Obsidian,appearance::Sage,appearance::Rose,appearance::Midnight,appearance::Graphite,appearance::Lavender}){
            appearance::preset(id);plusui::adaptive=false;
            at(16+(n%3)*362,16+(n/3)*303);
            p.light=plusui::isLight(false);p.glass(1,1,342,278,18,.975f);
            p.text(appearance::themes[id],17,1,135,33,13,white,false,true);
            for(int k=-2;k<=2;k++)p.box(172+6*k,16,3,3,1.5f,dim,.65f);
            p.text(L"Pin",239,5,61,26,12,dim,true,true);p.glyph(0xe711,321,18,12,dim);
            p.box(16,35,312,1,0,white,.075f);p.joined=true;
            at(16+(n%3)*362,52+(n/3)*303);
            int off=0;studio::paint(p,FOCUSVIEW,off);p.joined=false;++n;
        }
        appearance::preset(0);appearance::color=0;plusui::adaptive=true;
    }else if(samplePage==21){
        dc->Clear(D2D1::ColorF(0x344553));
        int offset=0;
        plusui::stash={L"C:\\Design\\Draft.png",L"C:\\Clips\\Preview.mp4"};
        accessories={{L"Wireless mouse 8K",L"80%",true},{L"Controller 1",L"Medium",true}};
        at(16,16);studio::paint(p,SHELFVIEW,offset);
        at(378,16);studio::paint(p,FOCUSVIEW,offset);
        at(740,16);studio::paint(p,DEVICEVIEW,offset);
        at(16,404);studio::paint(p,GAMEVIEW,offset);
        for(int i=0;i<48;i++)studio::history[i]=.5f+.4f*sinf(i*.4f);
        at(378,404);studio::paint(p,VISUALVIEW,offset);
        plusui::stash.clear();
    }else if(samplePage==20){
        dc->Clear(D2D1::ColorF(0x344553));
        at(17,17);powerMenu::paintConfirm(p,2,1,-1,-1);
        at(337,17);p.light=true;powerMenu::paintConfirm(p,3,1,-1,-1);
    }else if(samplePage==18){
        dc->Clear(D2D1::ColorF(0x3A4956));
        auto saved=opt;opt.barEdge=ABE_TOP;opt.seconds=true;opt.widgets=ui::Layout{};
        degrees=L"27°C";conditions=L"Partly cloudy";
        track.duration=221;track.position=78;track.tint=0x83D8FF;for(auto& e:track.enabled)e=true;
        for(int mode=0;mode<4;mode++){
            plusui::island=mode;notch::update();at(0,16+mode*45);paintBar(p);
            if(hitBar(int(buttons.back().x+4))==EMPTY)throw E_FAIL;
        }
        // Exercise real HWND mask geometry without sending input or touching a window.
        design::visibility[0]=1;design::visibility[2]=2;notch::update();
        auto mask=islandRegion(barHeightPx());
        int mid=bx(barWidth/2);
        bool valid=PtInRegion(mask,bx(46),bx(1))&&!PtInRegion(mask,bx(46),bx(14))&&
                   PtInRegion(mask,mid,bx(14))&&!PtInRegion(mask,bx(barWidth-120),bx(14));
        DeleteObject(mask);
        if(!valid)throw E_FAIL;
        design::visibility[0]=design::visibility[2]=0;plusui::island=0;notch::update();
        opt.center=tiles::Config{};for(int k:{tiles::Shot,tiles::Notes,tiles::Reticle,tiles::Convert})opt.center.order.push_back(k);
        panel=CENTER;center::reset();popHeight=extraHeight();at(16,205);paintPanel(p);
        lyrics::key=lyrics::current();lyrics::expanded=true;
        lyrics::lines={{70,L"Streetlights flicker in the rain"},{77,L"We race the morning home"},{81,L"Windows down, we count the stars"},{87,L"One more turn to go"}};
        at(380,205);mini::paint(p);
        lyrics::expanded=false;lyrics::lines.clear();
        panel=POWER_LIST;popHeight=extraHeight();at(744,205);paintPanel(p);
        plusui::timerLength=600000;plusui::due=GetTickCount64()+343000;
        at(744,476);extras::paint(p,COUNTDOWN,242);plusui::due=0;
        at(16,903);for(int i=0;i<6;i++)weatherIcon(p,27+i*58,36,1.7f,vector<Str>{L"Clear",L"Partly cloudy",L"Rain",L"Thunderstorms",L"Snow",L"Clear"}[i],i==5);
        auto previous=active;active=bar;opt.dockEdge=ABE_BOTTOM;
        vector<Item> demo{{startTarget,L"Start"},{pins[0],dockName(pins[0]),bar},{pins[1],dockName(pins[1]),pop}};
        for(auto& tile:demo)if(tile.hwnd)iconCache[{tile.path,tile.hwnd}]=fitAppIcon(fileArt(tile.path));
        shelfui::layoutLabels(demo,800);
        int span=36;for(auto& tile:demo)span+=shelfui::span(tile);
        int left=(1104-span)/2;
        at(left,735);p.glass(0,28,span,49,14,tint());left+=18;
        for(auto& tile:demo){
            int center=left+shelfui::span(tile)/2;
            if(tile.labelWidth){
                at(left+2,738);paintItem(p,tile);
                at(center,735);p.box(-6,70,12,3,1.5,tile.owns(active)?accent:dim);
            }else{at(center,735);icon(p,tile.path,-14,38,28);}
            left+=shelfui::span(tile);
        }
        active=previous;opt=saved;
    }else if(samplePage==17){
        dc->Clear(D2D1::ColorF(0x38404b));
        auto showPad=[&](HWND win,int x,int y){
            RECT r{};GetClientRect(win,&r);
            BITMAPINFO bi{};auto& b=bi.bmiHeader;b.biSize=sizeof(b);b.biWidth=r.right;b.biHeight=-r.bottom;b.biPlanes=1;b.biBitCount=32;
            HDC mem=CreateCompatibleDC(nullptr);void* bytes=nullptr;
            auto bmp=CreateDIBSection(mem,&bi,DIB_RGB_COLORS,&bytes,nullptr,0);
            if(!bmp)throw E_FAIL;
            auto old=SelectObject(mem,bmp);
            SendMessageW(win,WM_PRINT,(WPARAM)mem,PRF_CLIENT|PRF_CHILDREN|PRF_ERASEBKGND);GdiFlush();
            // Single-line Win32 edits can skip WM_PRINT while their parent is hidden.
            if(win==utility::pad::converter.win){
                auto edit=GetDlgItem(win,10);
                RECT bounds{};GetWindowRect(edit,&bounds);MapWindowPoints(nullptr,win,(POINT*)&bounds,2);
                int state=SaveDC(mem);auto& pad=utility::pad::converter;
                SelectObject(mem,(HFONT)SendMessageW(edit,WM_GETFONT,0,0));
                FillRect(mem,&bounds,pad.field);SetBkMode(mem,TRANSPARENT);SetTextColor(mem,pad.ink);
                DrawTextW(mem,pad.read().c_str(),-1,&bounds,DT_SINGLELINE|DT_NOPREFIX);RestoreDC(mem,state);
                GdiFlush();
            }
            auto region=CreateRectRgn(0,0,1,1);GetWindowRgn(win,region);
            auto pixels=(UINT*)bytes;
            for(int j=0;j<r.bottom;j++)for(int i=0;i<r.right;i++,pixels++)*pixels=PtInRegion(region,i,j)?(*pixels|0xff000000):0;
            Ptr<ID2D1Bitmap1> bitmap;
            auto hr=dc->CreateBitmap(D2D1::SizeU(r.right,r.bottom),bytes,r.right*4,D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE,format),&bitmap);
            SelectObject(mem,old);DeleteObject(bmp);DeleteObject(region);DeleteDC(mem);check(hr);
            dc->DrawBitmap(bitmap.Get(),D2D1::RectF(x,y,x+r.right/dpi,y+r.bottom/dpi),1,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
            DestroyWindow(win);
        };
        using namespace utility::pad;
        open(tiles::Notes,L"Weekend plans\r\n\r\nPick up the bikes at 9\r\nMeet Ana at the coffee shop");
        notes[0].pin();showPad(notes[0].win,16,20);
        open(tiles::Convert);SetWindowTextW(converter.input,L"12.5");showPad(converter.win,400,20);
        at(782,20);track.source=L"F0DC299D809B9700";track.youtube=true;track.duration=265;track.position=78;
        for(int i=0;i<24;++i)mini::levels[i]=.42f+.34f*sinf(i*1.4f);
        for(auto& enabled:track.enabled)enabled=true;
        mini::outputMeter=true;mini::paint(p);mini::outputMeter=false;
    }else if(samplePage==16){
        dc->Clear(D2D1::ColorF(0x38404b));p.light=false;
        auto saved=opt;
        opt.center=tiles::Config{};
        for(int k:{tiles::Clip,tiles::Shot,tiles::Notes,tiles::Reticle,tiles::Convert})opt.center.order.push_back(k);
        center::reset();at(16,20);panel=CENTER;popHeight=extraHeight();paintPanel(p);
        opt.aimStyle=5;opt.aim={16,3,2,95,0,0};opt.aimDot=true;opt.aimColor=2;
        at(380,20);crosshair::paint(p);
        at(761,20);wheel::draw(p,wheel::HSV(0x63DAF8));
        at(739,337);track.source=L"F0DC299D809B9700";paintDockWeather(p);
        at(857,337);paintDockMusic(p);
        at(731,426);dc->SetTransform(D2D1::Matrix3x2F(.89f,0,0,.89f,731,426));weatherSummary(p);opt=saved;
    }else if(settingsPreview){
        dc->Clear(D2D1::ColorF(0x414143));
        int originalHeight=screenH;screenH=px(1050);
        auto saved=opt.widgets;
        opt.widgets=ui::Layout{};
        opt.widgets.zone[ui::Monitor]=1;
        opt.widgets.zone[ui::World]=2;
        page=samplePage==19?16:samplePage;pageScroll=0;at(16,16);
        int originalColor=appearance::color;
        if(page==15){appearance::color=1;p.light=true;}
        settingsUI(p);appearance::color=originalColor;
        opt.widgets=saved;screenH=originalHeight;
    }else if(widgets){
        desktopArea={0,0,px(1200),px(1000)};bottom=px(1000);top=0;
        opt.center=tiles::Config{};
        for(int id:{15,9,14,10,11,12,13,23,16,17,18,19,20,21,22,24})opt.center.order.push_back(id);
        opt.center.resize(13,2);
        stats.cpu=27;stats.ram=54;stats.memory=L"17.3 GB";stats.storage=83;
        stats.gpuLoad=63;stats.speed=L"↓3.8M ↑40K";stats.network=stats.speed+L" B/s";stats.networkLoad=71;
        at(20,48);panel=CENTER;popHeight=extraHeight();paintPanel(p);
        track.enabled[1]=track.enabled[2]=track.enabled[3]=true;track.tint=0x9BE6CE;track.position=90;track.duration=244;
        for(int i=0;i<24;i++)mini::levels[i]=.13f+float((i*11)%17)/22;
        mini::envelope=.57f;
        at(390,48);panel=PLAYER;popHeight=mini::height;paintPanel(p);
        at(410,312);paintDockMusic(p);
        track.playing=false;at(572,312);paintDockMusic(p);track.playing=true;
        desktopArea.bottom=px(438);center::ensure();center::scroll=center::extent();
        at(390,388);panel=CENTER;popHeight=extraHeight();paintPanel(p);
        desktopArea.bottom=px(1000);opt.center=tiles::Config{};
        center::scroll=0;center::editing=center::gallery=true;
        at(756,48);popHeight=extraHeight();paintPanel(p);
        center::reset();
        int previewH=screenH;screenH=px(1150);desktopArea.bottom=px(1150);
        at(1126,48);panel=START_APPS;popHeight=extraHeight();
        launcher::apps.clear();
        launcher::apps.push_back({L"Utilities",L"utilities",{},{},true,L"",true});
        for(Str name:{L"Calculator",L"Calendar",L"Camera",L"ChatGPT",L"Clock",L"Drift",L"File Explorer",L"Media Player",L"Notepad",L"Paint",L"Photos",L"Settings",L"Spotify",L"Claude"})
            launcher::apps.push_back({name,lower(name)});
        thread icons([]{
            try{
                winrt::init_apartment();
                auto catalog=launcher::catalog();
                for(auto& a:launcher::apps)for(auto& entry:catalog)if(entry.name==a.name&&!entry.folder){
                    a.image=launcher::artwork(entry.item);break;
                }
                winrt::uninit_apartment();
            }catch(...){}
        });icons.join();
        for(int j:{1,2,3,4}){auto entry=launcher::apps[j];entry.parent=L"Utilities/";launcher::apps.push_back(entry);}
        opt.zenSites=opt.windowsRecent=true;
        launcher::tab=1;launcher::suggestions={{L"GitHub",L"https://github.com/",0},{L"YouTube",L"https://www.youtube.com/",0},
            {L"ChatGPT",L"https://chatgpt.com/",0},{L"Spotify",L"https://open.spotify.com/",0}};
        for(auto& s:launcher::suggestions)s.kind=1;
        launcher::pinned={launcher::apps[0],launcher::apps[1],launcher::apps[4],launcher::apps[13],launcher::apps[14]};
        for(int j:{9,10}){auto child=launcher::apps[j];child.parent=L"Utilities/";launcher::pinned.push_back(child);}
        launcher::filter();paintPanel(p);
        if(GetEnvironmentVariableW(L"DRIFT_BENCH",nullptr,0)){
            for(int n=0;n<24;n++)launcher::pinned.push_back(launcher::apps[1+n%12]);
            launcher::filter();
            for(int round=0;round<4;++round){
                auto start=GetTickCount64();
                double frames[80],previous=motion::nowMs();
                for(int frame=0;frame<80;++frame){
                    launcher::over=frame%24;paintPanel(p);check(dc->Flush());
                    double end=motion::nowMs();frames[frame]=end-previous;previous=end;
                }
                sort(begin(frames),end(frames));
                if(auto f=_wfopen(L"pacing.txt",L"a")){
                    fprintf(f,"Median %.3f ms, p95 %.3f ms, max %.3f ms\n",frames[39],frames[75],frames[79]);fclose(f);
                }
                if(auto f=_wfopen(L"render-ms.txt",L"a")){fprintf(f,"%.3f ms/frame\n",double(GetTickCount64()-start)/80);fclose(f);}
            }
        }
        launcher::pinned.clear();screenH=previewH;
        outlook=parseWeather(JObject::Parse(LR"({"current":{"time":"2026-12-28T01:15","apparent_temperature":16,"relative_humidity_2m":62,"wind_speed_10m":14,"wind_direction_10m":225},"hourly":{"time":["2026-12-28T01:00","2026-12-28T02:00","2026-12-28T03:00","2026-12-28T04:00","2026-12-28T05:00","2026-12-28T06:00","2026-12-28T07:00","2026-12-28T08:00"],"uv_index":[3],"weather_code":[2,2,3,61,61,3,0,2],"temperature_2m":[17,17,17,17,16,16,15,15],"is_day":[0,0,0,0,0,0,1,1]},"daily":{"temperature_2m_min":[9,9,8,8,8],"temperature_2m_max":[18,17,17,16,16],"weather_code":[2,61,3,0,0]}})"));
        if(outlook.hours.size()!=8||outlook.days[1].label!=L"Tue"||outlook.direction!=L"SW")throw E_FAIL;
        conditions=L"Partly cloudy";degrees=L"17°C";place=L"Stockholm, SE";
        at(1921,48);weatherSummary(p);at(1943,142);forecastPanel(p);
        at(20,911);crosshair::paint(p);
        page=2;pageScroll=0;at(386,847);prefsW=694;settingsUI(p);prefsW=0;
        at(1118,900);companion::width=806;
        opt.secondWidgets.move(ui::WifiButton,3);opt.secondWidgets.move(ui::BluetoothButton,3);
        opt.secondWidgets.move(ui::ToolReticle,3);
        renderBar(p,true);
        for(auto id:{NETWORKBUTTON,RADIOBUTTON,PLAY,NEXT,PREVIOUS,SONGTEXT,Button(UTILITY0+(tiles::Reticle-tiles::Cpu))})
            if(none_of(companion::hits.begin(),companion::hits.end(),[&](auto b){return b.id==id;}))throw E_FAIL;
        at(1118,955);activeFolder=0;panel=TOOLS;popHeight=143;paintPanel(p);
        at(1500,955);paintDockMusic(p);track.playing=false;at(1660,955);paintDockMusic(p);

    }else{
    at(20,49);panel=MIX;popHeight=mixerH();paintPanel(p);
    at(388,49);panel=INBOX;popHeight=extraHeight();paintPanel(p);
    at(756,49);panel=TOOLS;activeFolder=1;popHeight=143;paintPanel(p);
    at(756,207);panel=CENTER;popHeight=extraHeight();paintPanel(p);
    for(int n=0;n<1;n++){
        magnify(1,true);
        float x=(1120-shelfWidth)*.5f,y=425;at(x,y);shelfBackground(p);p.box(sprites.back().x1/dpi+6-(sprites.back().goal*64-32)/2,39,1,26,0,white,.25f);
        for(size_t i=0;i<items.size();i++){
            auto& s=sprites[i];float k=s.goal;
            dc->SetTransform(D2D1::Matrix3x2F(k,0,0,k,x+s.x1/dpi+32-32*k,y+67-64*k));paintItem(p,items[i]);
        }
    }
    }
    check(dc->EndDraw());dc->SetTarget(nullptr);
    desc.bitmapOptions=D2D1_BITMAP_OPTIONS_CPU_READ|D2D1_BITMAP_OPTIONS_CANNOT_DRAW;
    check(dc->CreateBitmap(D2D1::SizeU(w,h),nullptr,0,&desc,&readback));
    check(readback->CopyFromBitmap(nullptr,surface.Get(),nullptr));
    D2D1_MAPPED_RECT map{};check(readback->Map(D2D1_MAP_OPTIONS_READ,&map));
    Ptr<IWICStream> file;Ptr<IWICBitmapEncoder> encoder;Ptr<IWICBitmapFrameEncode> frame;
    check(wic->CreateStream(&file));check(file->InitializeFromFilename(samplePage==26?L"Drift-scale.png":samplePage==24?L"Drift-symbols.png":samplePage==25?L"Drift-wide.png":samplePage==23?L"Drift-materials.png":samplePage==22?L"Drift-themes.png":samplePage==21?L"Drift-studio.png":samplePage==20?L"Drift-power.png":samplePage==18?L"Drift-islands.png":samplePage==19?L"Drift-keys.png":samplePage==17?L"Drift-pads.png":samplePage==16?L"Drift-tools.png":settingsPreview?(samplePage==15?L"Drift-appearance.png":samplePage==2?L"Drift-dock.png":L"Drift-settings.png"):widgets?L"Drift-widgets.png":L"Drift-preview.png",GENERIC_WRITE));
    check(wic->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder));
    check(encoder->Initialize(file.Get(),WICBitmapEncoderNoCache));check(encoder->CreateNewFrame(&frame,nullptr));
    check(frame->Initialize(nullptr));check(frame->SetSize(w,h));auto fmt=GUID_WICPixelFormat32bppBGRA;
    check(frame->SetPixelFormat(&fmt));check(frame->WritePixels(h,map.pitch,h*map.pitch,map.bits));
    check(frame->Commit());check(encoder->Commit());readback->Unmap();
}
// Allocate a non-persistent, isolated audio session without starting playback.
bool verifyMixer(){
    if(!output)return false;
    Ptr<IAudioClient> client;
    if(FAILED(output->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,(void**)client.GetAddressOf())))return false;
    WAVEFORMATEX* fmt=nullptr;GUID sessionId;
    if(FAILED(CoCreateGuid(&sessionId))||FAILED(client->GetMixFormat(&fmt)))return false;
    HRESULT hr=client->Initialize(AUDCLNT_SHAREMODE_SHARED,0x00080000,1000000,0,fmt,&sessionId);
    CoTaskMemFree(fmt);if(FAILED(hr))return false;
    Ptr<IAudioRenderClient> render;
    if(SUCCEEDED(client->GetService(IID_PPV_ARGS(&render)))){
        UINT frames=0;BYTE* buffer=nullptr;
        if(SUCCEEDED(client->GetBufferSize(&frames))&&SUCCEEDED(render->GetBuffer(frames,&buffer))){
            render->ReleaseBuffer(frames,AUDCLNT_BUFFERFLAGS_SILENT);client->Start();Sleep(100);
        }
    }
    scanAudio();client->Stop();
    if(audio.size()<2){
        Channel own;
        if(SUCCEEDED(client->GetService(IID_PPV_ARGS(&own.ctl)))){
            own.pid=GetCurrentProcessId();own.read();audio.push_back(own);
        }
    }
    for(auto& row:audio)if(row.ctl&&row.pid==GetCurrentProcessId()){
        float old=row.volume;BOOL muted=row.muted;
        auto original=track.source;
        mini::channels={row};track.source=mini::volumeSource=row.name;
        mini::setVolume(.37f);row.toggle();row.read();
        track.source=original;mini::volumeSource.clear();mini::channels.clear();
        bool ok=fabs(row.volume-.37f)<.005f&&muted!=row.muted;
        auto isolated=row;isolated.exe=L"isolated.exe";isolated.appId.clear();
        vector<Channel> sessions{Channel{},isolated};
        ok=ok&&plusui::adjustApp(sessions,L"other.exe",{},.04f)==-1&&
            plusui::adjustApp(sessions,isolated.exe,{},.04f)==41&&
            plusui::adjustApp(sessions,isolated.exe,{},-.04f)==37;
        row.level(old);row.ctl->SetMute(muted,nullptr);return ok;
    }
    return false;
}
void checkFolderSave(){
    wchar_t temp[MAX_PATH],scratch[MAX_PATH];
    if(!GetTempPathW(MAX_PATH,temp)||!GetTempFileNameW(temp,L"drf",0,scratch))throw E_FAIL;
    HANDLE file=CreateFileW(scratch,GENERIC_WRITE,0,nullptr,TRUNCATE_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)throw E_FAIL;
    DWORD bytes=0;WORD bom=0xfeff;WriteFile(file,&bom,2,&bytes,nullptr);CloseHandle(file);
    settings=scratch;
    // Exercise the production INI paths against this check's disposable profile.
    {
        namespace t=treatment;
        if(!appearancePage::enabled||!WritePrivateProfileStringW(L"LiveGlass",L"Quality",L"2",settings.c_str()))throw E_FAIL;
        t::load(settings);
        if(t::selected!=t::Reference||t::readable||t::effective(11)!=t::Reference)throw E_FAIL;
        auto saved=appearance::coverage;
        for(int k=0;k<4;k++){
            if(!t::write(settings,t::Kind(k)))throw E_FAIL;
            for(int i=0;i<9;i++)if(!t::overrideGlass(settings,i,(k+i)%4))throw E_FAIL;
            if(!t::enhance(settings,true))throw E_FAIL;
            fill(begin(t::choices),end(t::choices),-1);t::readable=false;t::selected=t::Reference;
            t::load(settings);
            if(!t::readable||int(t::selected)!=k)throw E_FAIL;
            for(int i=0;i<9;i++)if(int(t::effective(t::surfaces[i]))!=(k+i)%4)throw E_FAIL;
        }
        if(!t::overrideGlass(settings,3,t::Crystal)||!t::overrideGlass(settings,7,-1)||!t::overrideGlass(settings,8,t::Reference))throw E_FAIL;
        t::load(settings);
        if(t::resolve(3,11).kind!=t::Crystal||t::resolve(3,12).kind!=t::Reference)throw E_FAIL;
        for(int n:{0,20,40,60,80,100}){
            appearance::coverage=n;plusui::settingsIO(true);appearance::coverage=53;plusui::settingsIO(false);
            if(appearance::coverage!=n||fabs(t::alpha(11)-(.4f+.006f*n))>.001f)throw E_FAIL;
        }
        appearance::coverage=saved;
        if(!t::reset(settings)||GetPrivateProfileIntW(L"LiveGlass",L"Quality",0,settings.c_str())!=2)throw E_FAIL;
        t::load(settings);
        if(t::selected||t::readable||t::effective(10)!=t::Reference)throw E_FAIL;
        if(auto f=_wfopen(L"material-check.txt",L"w")){fprintf(f,"PASS D3.4 defaults, 4 profiles, 9 overrides, child inheritance, explicit Original, readability, opacity 0-100 reload, reset and separate capture preference.\n");fclose(f);}
    }

    {
        namespace a=appearance;
        auto original=opt;auto originalAuto=autoDock;
        a::switchProfile(3);
        if(!opt.quiet||!autoDock||!opt.widgets.zone[ui::ToolNotes])throw E_FAIL;
        a::switchProfile(2);
        if(!opt.widgets.zone[ui::ToolGpu])throw E_FAIL;
        a::switchProfile(0);
        if(opt.widgets.zone!=original.widgets.zone||opt.widgets.order!=original.widgets.order||autoDock!=originalAuto||opt.quiet!=original.quiet)throw E_FAIL;
        a::preset(a::Sage);a::launcherSize=117;a::padding=32;a::marker=3;
        plusui::settingsIO(true);a::preset(0);a::launcherSize=100;a::padding=22;a::marker=0;
        plusui::settingsIO(false);
        if(a::theme!=a::Sage||!plusui::isLight(false)||a::launcherSize!=117||a::padding!=32||a::marker!=3)throw E_FAIL;
        auto file=settings+L".drifttheme";
        if(!a::themeIO(file,false))throw E_FAIL;
        a::preset(a::Graphite);
        if(!a::solid||!a::themeIO(file,true)||a::solid||a::base!=a::palettes[a::Sage].base)throw E_FAIL;
        DeleteFileW(file.c_str());
        a::preset(0);a::launcherSize=100;a::padding=22;a::marker=0;a::color=0;plusui::adaptive=true;
    }
    plusui::scrollVolume=false;plusui::openLabels=true;plusui::settingsIO(true);
    plusui::scrollVolume=true;plusui::openLabels=false;plusui::settingsIO(false);
    if(plusui::scrollVolume||!plusui::openLabels)throw E_FAIL;
    plusui::scrollVolume=true;plusui::openLabels=false;plusui::settingsIO(true);
    folders.push_back({L"Work",{pins[0],pins[1],folders[0].apps[0],folders[0].apps[2]}});
    opt.trayClickMenu=true;opt.fullTray=true;opt.anchor=3;opt.customX=9800;opt.customY=2300;opt.clockCount=3;opt.widgets.move(ui::Music,2);
    folders[1].aliases[pins[1]]=L"Work shortcut";
    opt.center.pinned[tiles::Cpu]=true;opt.center.move(tiles::Cpu,0);opt.center.resize(tiles::Cpu,1);
    opt.center.resize(tiles::Record,4);erase(opt.center.order,int(tiles::Picker));
    opt.widgets.move(ui::Desktops,1);
    opt.secondWidgets.move(ui::Volume,1,ui::Bell);opt.secondEdge=3;
    shelfOrder.ids={0,100,200,1,101};
    constexpr int pinSamples=min(int(size(widgetPins)),shelfui::maxPins-2);
    for(int i=0;i<pinSamples;i++)pins.push_back(widgetPins[i].path);
    opt.aim={14,5,3,64};opt.aimStyle=2;opt.aimColor=5;
    opt.widgets.move(ui::WifiButton,3);opt.secondWidgets.move(ui::BluetoothButton,1);
    saveLayout();folders[1].name=L"Studio";saveLayout();
    if(GetEnvironmentVariableW(L"DRIFT_SAVE_BENCH",nullptr,0)){
        LARGE_INTEGER frequency;QueryPerformanceFrequency(&frequency);
        auto ms=[&](){LARGE_INTEGER now;QueryPerformanceCounter(&now);return now.QuadPart*1000./frequency.QuadPart;};
        auto start=ms();
        for(int n=0;n<8;n++){opt.center.resize(tiles::Record,n%2?4:2);saveLayout();}
        auto middle=ms();
        for(int n=0;n<8;n++)opt.center.resize(tiles::Record,n%2?4:2);
        opt.profile(true);
        auto end=ms();
        if(auto f=_wfopen(L"edit-ms.txt",L"w")){
            fprintf(f,"8 full saves %.3f ms, batched edits %.3f ms",middle-start,end-middle);fclose(f);
        }
    }
    opt=Options{};
    folders.resize(1);loadLayout(scratch);
    if(pins.size()!=2+pinSamples||opt.aim[0]!=14||opt.aim[3]!=64||opt.aimStyle!=2||opt.aimColor!=5||
        opt.widgets.zone[ui::WifiButton]!=3||opt.secondWidgets.zone[ui::BluetoothButton]!=1)throw E_FAIL;
    for(int id:{1,2,3,4,5,65,79}){
        auto s=sliderFor(id);if(!s.field||s.at(405)!=s.low||s.at(556)!=s.high)throw E_FAIL;
    }
    for(int i=0;i<pinSamples;++i)
        if(widgetIndex(pins[i+2])!=i||dockName(pins[i+2])!=widgetPins[i].name)throw E_FAIL;
    rebuild(true);
    for(int i=0;i<int(items.size());++i)if(shelfui::mediaTile(items[i])){
        for(float dx:{-50.f,-10.f,23.f,54.f})if(dockIndex(slot(i)+dx)!=i)throw E_FAIL;
    }
    for(int i=0;i<int(items.size());++i)if(shelfui::weatherTile(items[i])){
        if(dockIndex(slot(i)-38)!=i||dockIndex(slot(i)+38)!=i)throw E_FAIL;
    }
    pins.resize(2);reconcileDock();
    bool ok=folders.size()==2&&folders[1].name==L"Studio"&&folders[0].name==L"Tools"&&folders[1].apps.size()==4&&folders[1].apps[1]==pins[1];
    // Removing the last dock folder is a valid saved layout. A reload
    // or preset import must not create Tools again or change the pin order.
    {
        auto before=folders;
        auto order=shelfOrder;
        auto keep=pins;
        if(!removeDockFolder(0)||folders.size()!=1||folders.front().name!=L"Studio")throw E_FAIL;
        if(!removeDockFolder(0)||removeDockFolder(0)||!folders.empty()||!folderApps().empty())throw E_FAIL;
        saveLayout();loadLayout(scratch);
        if(savedFolderCount(scratch,-1)!=0||!folders.empty()||pins!=keep||!stacks::paths().empty())throw E_FAIL;
        if(shelfOrder.ids!=vector<int>{0,200,1})throw E_FAIL;
        rebuild(true);
        if(any_of(items.begin(),items.end(),[](auto& it){return it.kind==FOLDER;}))throw E_FAIL;
        wchar_t preset[MAX_PATH]{};
        if(!GetTempFileNameW(temp,L"drf",0,preset))throw E_FAIL;
        bool copied=plusui::copyPreset(scratch,preset,false)&&savedFolderCount(preset,-1)==0;
        DeleteFileW(preset);if(!copied)throw E_FAIL;
        folders.push_back({L"New folder",{}});saveLayout();loadLayout(scratch);
        if(folders.size()!=1||folders.front().name!=L"New folder"||!folderApps().empty())throw E_FAIL;
        folders=before;shelfOrder=order;
    }
    settings.clear();DeleteFileW(scratch);
    if(opt.center.order.front()!=tiles::Cpu||opt.center.span[tiles::Cpu]!=1||opt.center.span[tiles::Record]!=4||
       opt.center.has(tiles::Picker)||opt.widgets.zone[ui::Desktops]!=1)throw E_FAIL;
    if(!ok||folders[1].aliases[pins[1]]!=L"Work shortcut"||opt.secondWidgets.zone[ui::Volume]!=1||opt.secondEdge!=3)throw E_FAIL;
    if(!ok||!opt.trayClickMenu||!opt.fullTray||opt.anchor!=3||opt.customX!=9800||opt.customY!=2300||opt.clockCount!=3||opt.widgets.zone[ui::Music]!=2)throw E_FAIL;
    opt=Options{};
    rebuild(true);
    if(items.size()!=6||items[1].kind!=FOLDER||items[2].kind!=DIVIDER||
        items[3].token!=1||items[4].group!=1||items.back().kind!=BIN)throw E_FAIL;
    for(int i=0;i<int(items.size());++i)if(dockIndex(slot(i))!=i)throw E_FAIL;
    shelfOrder.ids.clear();rebuild(true);
}
// Synthetic bitmap only. This check never reads desktop pixels.
bool checkOcr(){
    bool ok=false;
    thread worker([&]{
        try{
            winrt::init_apartment();
            HDC dc=CreateCompatibleDC(nullptr);BITMAPINFO bi{};
            bi.bmiHeader={sizeof(BITMAPINFOHEADER),440,-92,1,32,BI_RGB};
            void* bits=nullptr;auto bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
            auto prior=SelectObject(dc,bitmap);
            auto font=CreateFontW(-46,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");
            auto old=SelectObject(dc,font);PatBlt(dc,0,0,440,92,WHITENESS);
            TextOutW(dc,32,13,L"Drift 12345",11);GdiFlush();
            vector<uint8_t> bytes;
            if(bits)bytes.assign((uint8_t*)bits,(uint8_t*)bits+440*92*4);
            SelectObject(dc,old);SelectObject(dc,prior);DeleteObject(font);DeleteObject(bitmap);DeleteDC(dc);
            if(!bytes.empty())ok=utility::scan::recognize(bytes,440,92).find(L"12345")!=Str::npos;
            winrt::uninit_apartment();
        }catch(...){}
    });worker.join();return ok;
}
#include "EditorFixture.h"
#include "StabilityCheck.h"
#include "../tests/Calendar.inc"
#include "../tests/LaunchReview.h"
void checkIconAndSoundPreferences(){
    using namespace studioPrefs;
    auto file=(iconLibrary::files::current_path()/(L"media-fixture-"+to_wstring(GetCurrentProcessId())+L".ini")).wstring();
    signature::Fields fresh;
    signature::seedChimes(fresh);
    if(!signature::fresh(file)||!signature::seed(file,fresh))throw E_FAIL;
    signature::Staged cleanup{file,true};
    for(int i=0;i<4;i++)if(eventTone(file,i)!=glassDefaults[i])throw E_FAIL;
    if(GetPrivateProfileIntW(L"Experience",L"ChimeVolume",0,file.c_str())!=30)throw E_FAIL;
    auto set=[&](PCWSTR section,PCWSTR key,PCWSTR value){
        if(!WritePrivateProfileStringW(section,key,value,file.c_str()))throw E_FAIL;
    };
    set(L"Chimes",L"Timer",L"12");set(L"Chimes",L"Apps",L"7");
    set(L"Chimes",L"Reminder",nullptr);set(L"Studio",L"Tone",L"4");
    set(L"Chimes",appKey(L"Fixture").c_str(),L"12");
    set(L"Chimes",appKey(L"Other").c_str(),L"9");
    set(L"Experience",L"ChimeVolume",L"0");
    signature::initialize(file);
    if(eventTone(file,Timer)!=silent||eventTone(file,Apps)!=7||eventTone(file,Reminder)!=4||
       GetPrivateProfileIntW(L"Experience",L"ChimeVolume",100,file.c_str())!=0)throw E_FAIL;
    for(int i=0;i<4;i++)set(L"Chimes",soundKeys[i],to_wstring(glassDefaults[i]).c_str());
    if(appTone(file,L"Fixture",13)!=silent||appTone(file,L"Other",13)!=9||appTone(file,L"New",13)!=13)throw E_FAIL;
    iconManager::Inventory sample;
    sample.add(L"Code",L"app1");sample.add(L"Visual Studio Code",L"app2");
    sample.add(L"C:\\Private\\Test.exe",L"app3");sample.add(L"notes.txt",L"app4");
    if(sample.names.size()!=1||sample.names.front()!=L"Code"||iconManager::approved(file,iconManager::choice))throw E_FAIL;
    set(L"Personalisation",L"MacIconsAutoV1",L"1");
    if(!iconManager::approved(file,iconManager::choice)||iconManager::approved(file,L"local"))throw E_FAIL;
    set(L"Personalisation",L"MacIconsAutoV1",L"0");
    if(iconManager::approved(file,iconManager::choice))throw E_FAIL;
}
void selfCheck(){
    if(GetEnvironmentVariableW(L"DRIFT_ICON_SCREEN",nullptr,0)){
        appearanceSection=3;iconManager::expanded=true;
        iconManager::account=iconAccount::Result::valid;
        iconManager::status=L"Connected";
        // Offline UI fixture. Never query the vault, installed inventory or provider.
        personal::pack=iconManager::choice;iconManager::enabled=true;
        iconManager::ready=true;iconManager::results=L"6 of 8 matched · 2 unmatched";
        wchar_t sys[MAX_PATH]{};GetSystemDirectoryW(sys,MAX_PATH);
        for(auto name:{L"notepad",L"cmd",L"calc",L"control",L"taskmgr",L"mspaint",L"charmap",L"winver"}){
            Str path=Str(sys)+L"\\"+name+L".exe";
            iconManager::list.add(name,path);
            if(iconManager::samples.size()<6)iconManager::samples.push_back({name,fileArt(path)});
        }
        contactSheet(false,true,15);return;
    }
    checkIconAndSoundPreferences();
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_LAUNCH",nullptr,0)){launchReview();return;}
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_ICON_STATE",nullptr,0)){
        // Report only the local restore status. No API request, key logging or write.
        auto result=iconAccount::state();
        ofstream("icon-state.txt")<<(result==iconAccount::Result::valid?"Readable saved credential":result==iconAccount::Result::missing?"No saved credential":"Credential unavailable");
        return;
    }
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_GLASS_CHIMES",nullptr,0)){
        using namespace studioPrefs;
        copy(begin(glassDefaults),end(glassDefaults),voices);
        appearance::auditChimes=true;
        appearance::alertVolume=12;
        opt.quiet=false;opt.banners=true;fullscreen=false;
        plusui::foregroundGame=false;plusui::focusing=false;
        banner({0,0,L"Fixture",L"fixture.notification",L"Notification",L""});
        if(appearance::playedTone!=13)throw E_FAIL;
        banner({0,0,L"Fixture",L"drift.note.1",L"Spam",L""});
        if(appearance::playedTone!=13)throw E_FAIL;
        Sleep(1050);
        opt.quiet=true;appearance::chime(18);opt.quiet=false;
        fullscreen=true;appearance::chime(18);fullscreen=false;
        plusui::autoGame=true;plusui::foregroundGame=true;appearance::chime(18);plusui::foregroundGame=false;
        appearance::alertVolume=0;appearance::chime(18,true);appearance::alertVolume=12;
        if(appearance::playedTone!=13)throw E_FAIL;
        plusui::shutdownDue=false;plusui::due=GetTickCount64();plusui::alarm();
        if(appearance::playedTone!=15||plusui::due)throw E_FAIL;
        Sleep(3500);
        banner({0,0,L"Fixture",L"drift.note.1",L"Reminder",L""});
        if(appearance::playedTone!=14)throw E_FAIL;
        Sleep(1600);
        studio::session.due=GetTickCount64();studio::finishFocus();
        if(appearance::playedTone!=18||studio::session.due)throw E_FAIL;
        Sleep(1750);
        appearance::alertVolume=6;appearance::chime(24,true);
        if(appearance::playedTone!=24)throw E_FAIL;
        Sleep(1300);appearance::chime(4,true);
        if(appearance::playedTone!=4)throw E_FAIL;
        Sleep(600);
        fullscreen=true;plusui::foregroundGame=true;opt.banners=false;
        captureUI::clipTone=13;
        opt.quiet=true;captureUI::savedClip(L"quiet.mp4");opt.quiet=false;
        voices[Apps]=silent;captureUI::savedClip(L"mute.mp4");voices[Apps]=13;
        captureUI::clipTone=silent;captureUI::savedClip(L"silent.mp4");
        captureUI::clipTone=13;appearance::alertVolume=0;captureUI::savedClip(L"zero.mp4");
        if(appearance::playedTone!=4)throw E_FAIL;
        appearance::alertVolume=6;captureUI::savedClip(L"Replay fixture.mp4");
        if(appearance::playedTone!=13)throw E_FAIL;
        Sleep(1200);
        recorder::saveFile(L"chimes-check.txt","PASS fullscreen clip confirmation with banners disabled and quiet, app, event and volume mute controls. PlaySoundW accepted Glint via banner, Daybreak via alarm, Refraction via reminder, Stillwater via focus completion, Pendulum and Classic previews at reduced volume. Mute, quiet, fullscreen, gaming and duplicate guards passed.",true);
        return;
    }
    agenda::fixtures::verify();
    if(GetEnvironmentVariableW(L"DRIFT_CALENDAR_ONLY",nullptr,0))return;
    motion::Value sixty{},fast{};
    sixty.target=fast.target=1;
    for(int phase=0;phase<2;phase++){
        for(int frame=0;frame<5;frame++)sixty.advance(1000.f/60,.04f);
        for(int frame=0;frame<12;frame++)fast.advance(1000.f/144,.04f);
        if(abs(sixty.from-fast.from)>.0001f||abs(sixty.velocity-fast.velocity)>.0001f)throw E_FAIL;
        sixty.target=fast.target=0;
    }
    health::Guard healthProbe;
    for(int cycle=0;cycle<10000;cycle++){
        for(int i=0;i<3;i++)healthProbe.observe(cycle%2?40:0,cycle%2?100:400);
        if(!healthProbe.saving)throw E_FAIL;
        for(int i=0;i<4;i++)healthProbe.observe(10,120);
        if(!healthProbe.saving)throw E_FAIL;
        healthProbe.observe(10,120);if(healthProbe.saving)throw E_FAIL;
    }
    {
        islandEvents::TrackChange songs;
        if(personal::songPopups||songs.notify(L"A",L"",true,true)||songs.notify(L"B",L"",true,false)||
           songs.notify(L"B",L"artist",true,true)||!songs.notify(L"C",L"artist",true,true))throw E_FAIL;
        const BYTE sample[]={247,248,249,248,248,248,24,116,184,24,116,184};
        if(personal::dominant(sample,4)!=0x1874b8||packs::key(L"C:\\Apps\\Steam.exe")!=packs::key(L"STEAM.PNG"))throw E_FAIL;
        int orig=personal::finish(personal::Bar);
        personal::material[personal::Dock]=personal::Solid;
        if(personal::finish(personal::Dock)!=personal::Solid||personal::finish(personal::Bar)!=orig)throw E_FAIL;
        personal::material[personal::Dock]=0;
        personal::wizard=0;personal::key(VK_RIGHT);personal::key(VK_RETURN);
        if(personal::wizard!=1||personal::picks[0]!=1)throw E_FAIL;
        personal::wizard=-1;
    }
    style13::loadFonts();
    for(auto& face:design::faces){
        if(!face)throw E_FAIL;
        for(auto& s:design::symbols){
            UINT32 code=s.code;UINT16 glyph=0;
            if(FAILED(face->GetGlyphIndices(&code,1,&glyph))||!glyph)throw E_FAIL;
        }
    }
    for(auto face:{L"Onest",L"Inter",L"DM Sans 14pt"}){
        UINT32 index{};BOOL found=FALSE;
        if(!style13::collection||FAILED(style13::collection->FindFamilyName(face,&index,&found))||!found)throw E_FAIL;
    }
    {
        namespace h=launcher::hub;
        for(auto q:{L">workspace",L">workspace save",L">workspace restore",L">widgets",L">widgets library",L">library",L">capture",L">record",L">record start",L">record stop",L">record toggle",L">recordings",L">saveclip",L">obs",L">notifications"}){
            launcher::query=q;if(!h::route()||h::rows.size()!=1||!h::rows.front().go)throw E_FAIL;
        }
        launcher::query.clear();h::reset();
        style13::suggested=style13::applications=false;
        launcher::header=0;
        if(!launcher::bare()||launcher::height()!=81||launcher::homeRows())throw E_FAIL;
        launcher::query=L"music";
        if(launcher::miniHome())throw E_FAIL;
        launcher::query.clear();launcher::header=39;
        style13::suggested=style13::applications=true;
        auto old=alerts;
        alerts={{1,55,L"A",L"one"},{2,54,L"B",L"two"},{3,53,L"A",L"one"}};
        inbox::rebuild();if(inbox::visible.size()!=3||inbox::visible[1].id!=3)throw E_FAIL;
        inbox::later.push_back({alerts.front(),GetTickCount64()+15000});
        inbox::filter=L"A";inbox::rebuild();if(inbox::visible.size()!=1||inbox::visible.front().id!=3)throw E_FAIL;
        inbox::tab=1;inbox::rebuild();if(inbox::visible.size()!=1||inbox::visible.front().id!=1)throw E_FAIL;
        inbox::archive({});inbox::tab=2;inbox::rebuild();if(inbox::visible.size()!=2)throw E_FAIL;
        inbox::reset();alerts=old;
        auto prior=folders[0];int k=activeFolder;activeFolder=0;folders[0].apps.resize(12);
        for(int mode=0;mode<3;mode++){
            folders[0].view=mode;
            for(int i=0;i<12;i++){
                auto r=stacks::cell(i);
                if(r.bottom>stacks::height()||toolIndex((r.right+r.left)/2,(r.top+r.bottom)/2)!=i)throw E_FAIL;
            }
        }
        folders[0]=prior;activeFolder=k;
        RECT a{113,53,423,360};floating::alignGrid(a);auto b=a;floating::alignGrid(b);
        if(!EqualRect(&a,&b)||a.right-a.left!=310||a.bottom-a.top!=307)throw E_FAIL;
        workspace::Entry e{L"C:\\Drift test",true,{-1200,33,-200,533},SW_SHOWMAXIMIZED};
        auto saved=workspace::decode(JObject::Parse(workspace::encode(e).Stringify()));
        if(saved.path!=e.path||!saved.folder||saved.state!=e.state||!EqualRect(&e.rect,&saved.rect))throw E_FAIL;
        recorder::saveFile(L"build/desktop-check.txt","Commands, grouped alerts, snooze, filters, history, stack hit tests, grid and workspace serialization passed.",true);
    }
    {
        using namespace studioPrefs;
        if(selectSound(L"Discord")!=silent||selectSound(L"drift.timer")!=silent||
           voices[Focus]!=silent||selectSound(L"drift.note.42")!=6||tones.size()!=lastGlass+1)throw E_FAIL;
        for(int id=firstGlass;id<=lastGlass;id++){
            DWORD bytes=0;if(!appearance::glassWave(id,bytes))throw E_FAIL;
        }
        voices[Timer]=7;
        if(selectSound(L"drift.timer")!=7||selectSound(L"Discord")!=silent)throw E_FAIL;
        voices[Timer]=silent;
        auto savedEffect=effect;effect=1;
        if(abs(ease(0,1,.25f)-.15625f)>.001f)throw E_FAIL;
        effect=savedEffect;
    }
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_SWITCHER",nullptr,0)){
        namespace ws=windowSwitch;
        if(!ws::prepare()||ws::wnd==pop)throw E_FAIL;
        auto before=launcher::query;auto oldPanel=panel;
        ws::entries={{bar,L"Landscape",L"Drift",1.8f},{dock,L"Portrait",L"Sample",.56f}};
        ws::area={0,0,1024,700};ws::factor=1;ws::active=true;ws::layout(1024,700);
        if(ws::visible.size()!=2||ws::entries[0].w<=ws::entries[1].w)throw E_FAIL;
        ws::draw();ws::advance(1);if(ws::selected!=1)throw E_FAIL;
        ws::query=L"portrait";ws::filter();
        if(ws::visible.size()!=1||ws::visible.front()!=1||panel!=oldPanel||launcher::query!=before)throw E_FAIL;
        ws::query.clear();
        for(int i=0;i<28;i++)ws::entries.push_back({dock,L"Another",L"Test",i%2?.6f:2.8f});
        ws::layout(820,460);if(!ws::entries.back().page)throw E_FAIL;
        for(auto& item:ws::entries)if(item.x<0||item.x+item.w>ws::width||item.y+ws::picture+42>ws::height)throw E_FAIL;
        ws::shutdown();
        recorder::saveFile(L"build/switcher-check.txt","Standalone surface, aspect ratios, cycling, search and pagination passed.",true);
    }
    auto sanitized=ai::onlyLimits(JObject::Parse(LR"({"private":true,"rate_limits":{"five_hour":{"used_percentage":80,"id":"secret"},"seven_day":{"used_percentage":105}}})"));
    if(sanitized.Size()!=1||sanitized.GetNamedObject(L"five_hour").Size()!=1||ai::remaining(80,0)!=20||
        ai::color(21)!=white||ai::color(20)!=0xF3CF55||ai::color(10)!=0xFF9946||ai::color(5)!=0xFF626B)throw E_FAIL;
    if(!desk::validateRules(L"Work = theme Sage | bar Pill | hide Weather | dnd on | terminal echo test")||
       desk::validateRules(L"Work = wrong step")||desk::validateRules(L"a = terminal ls | dnd on")||
       !desk::fuzzy(L"steam",L"staem"))throw E_FAIL;
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_CONSOLE",nullptr,0)){
        if(!desk::linuxReady()){
            auto p=make_shared<desk::Console>();p->shell=2;
            sticky::windows[-2]=p;p->start();
            auto start=GetTickCount64();
            while(GetTickCount64()-start<8000&&!p->verified){
                MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
                if(p->ready)p->browser->ExecuteScript(L"if($('status').textContent.includes('WSL')&&$('shell').selectedIndex===2)send('verified')",nullptr);
                Sleep(25);
            }
            sticky::closePage(-2);if(!p->verified||p->process)throw E_FAIL;
            recorder::saveFile(L"build/console-2.txt","Missing WSL status verified",true);
        }
        for(int shell:{1,0}){
            auto p=make_shared<desk::Console>();p->embedded=true;p->shell=shell;p->cwd=fs::temp_directory_path().wstring();
            p->initial=shell?L"set /a 9876+123":L"9876+123";
            sticky::windows[-2]=p;p->start();
            auto start=GetTickCount64(),next=start;bool expanded=false;
            while(GetTickCount64()-start<16000&&(!p->verified||!expanded)){
                if(p->verified&&!expanded){p->expand();expanded=true;p->verified=false;p->write(shell?L"set /a 8765+111\r":L"8765+111\r");}
                MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
                if(p->ready&&GetTickCount64()>=next){
                    next=GetTickCount64()+200;
                    p->browser->ExecuteScript(L"if(term){let value=Array.from({length:term.buffer.active.length},(_,i)=>term.buffer.active.getLine(i).translateToString(true)).join(' ');send('report',{value});if(expanded?value.includes('8876'):value.includes('9999'))send('verified')}",nullptr);
                }
                Sleep(10);
            }
            recorder::saveFile(L"build/console-"+to_wstring(shell)+L".txt",p->verified&&expanded?"Inline and expanded output verified":p->process?"Missing output "+winrt::to_string(p->checkOutput):p->ready?"Launch failed":"Page failed",true);
            sticky::closePage(-2);if(!p->verified||!expanded)throw E_FAIL;
        }
    }
    if(shelfui::mediaToken(L"Amazon Music.exe")!=L"amazonmusic"||shelfui::mediaToken(L"AmazonMobileLLC.AmazonMusic_abc!App")!=L"amazonmusic")throw E_FAIL;
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_FEED",nullptr,0)){
        auto feed=localBytes(L"build/Drift-update.p7m",65536);
        auto tag=Str(L"v")+updater::release;
        array<int,3> v{};
        if(!updater::version(tag,v)||updater::version(tag+L"-beta.1",v)||updater::version(tag+L"/bad",v))throw E_FAIL;
        for(auto kind:{updater::Classic,updater::Bundle}){
            auto bytes=localBytes(kind==updater::Classic?L"Drift-Setup.exe":L"build/Drift.msixbundle",128*1024*1024);
            auto hash=updater::checkFeed(feed,tag,kind);
            if(bytes.empty()||hash!=updater::sha(bytes.data(),bytes.size()))throw E_FAIL;
            bytes[0]^=1;if(hash==updater::sha(bytes.data(),bytes.size()))throw E_FAIL;
        }
        auto reject=[](string f,Str t){try{updater::checkFeed(f,t,updater::Classic);}catch(...){return;}throw E_FAIL;};
        reject(feed,tag+L"-beta.1");reject(feed,tag+L"1");feed.back()^=1;reject(feed,tag);
        recorder::saveFile(L"build/feed-check.txt","Signed installers verified. Wrong tag, altered data and signature rejected.",true);
    }
    if(GetEnvironmentVariableW(L"DRIFT_LOCAL_TRANSLATE",nullptr,0)){
        translation::open(L"");
        auto page=static_pointer_cast<translation::Widget>(sticky::windows.at(-1));
        auto end=GetTickCount64()+15000;
        bool sent=false;
        while(GetTickCount64()<end&&!page->verified){
            MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
            if(page->ready&&!sent){
                sent=true;
                page->browser->ExecuteScript(L"from.value='en';to.value='es';input.value='Sample';output.value='Muestra';buttons();$('swap').click();if(input.value==='Muestra'&&to.value==='en'){$('clear').click();if(!input.value&&!output.value&&!live.checked)send('verified')}",nullptr);
            }
            Sleep(10);
        }
        sticky::closePage(-1);
        if(!page->verified||page->host||page->browser)throw E_FAIL;
    }
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_TRANSLATE",nullptr,0)){
        Str longText(501,L'界');longText+=L" words";
        Str joined;
        for(auto& part:translation::segments(longText)){
            if(winrt::to_string(part).size()>500)throw E_FAIL;
            joined+=part;
        }
        if(joined!=longText)throw E_FAIL;
        translation::open(L"Hello world to Spanish");
        auto page=static_pointer_cast<translation::Widget>(sticky::windows.at(-1));
        auto start=GetTickCount64(),next=start;
        while(GetTickCount64()-start<15000&&!page->verified){
            MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
            if(page->ready&&GetTickCount64()>=next){
                next=GetTickCount64()+250;
                page->browser->ExecuteScript(L"if(to.value==='es'&&input.value==='Hello world'&&output.value.toLowerCase().includes('hola')&&detected==='en'){$('swap').click();if(to.value==='en'&&output.value==='Hello world')send('verified')}",nullptr);
            }
            Sleep(10);
        }
        sticky::shutdown();
        if(!page->verified)throw E_FAIL;
        recorder::saveFile(L"build/translate-check.txt","Online Spanish result, English detection and swap passed in "+to_string(GetTickCount64()-start)+" ms",true);
    }
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_STICKY_APP",nullptr,0)){
        vector<Item> apps;
        EnumWindows(collect,(LPARAM)&apps);
        auto it=find_if(apps.begin(),apps.end(),[](auto& app){return app.key==stickyNotesTarget;});
        if(it==apps.end()||!preferredWindow(*it)||!resolveIcon(it->path,it->hwnd))throw E_FAIL;
        recorder::saveFile(L"build/sticky-app-check.txt","Microsoft Sticky Notes frame, window selection and package artwork passed.",true);
    }
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_EVERYDAY",nullptr,0)){
        namespace h=launcher::hub;
        tm t{};t.tm_year=126;t.tm_mon=11;t.tm_mday=31;t.tm_hour=23;t.tm_min=15;t.tm_isdst=-1;
        auto now=mktime(&t);
        auto req=h::reminder::parse(L"me in 2h to Call Sam",now);
        if(req.stamp!=L"202701010115"||req.label!=L"Call Sam"||
           h::reminder::parse(L"tomorrow at 3:30 pm to eat",now).stamp!=L"202701011530"||
           h::reminder::parse(L"at 8am to eat",now).stamp!=L"202701010800"||
           !h::reminder::parse(L"at 25:88 to test",now).stamp.empty()||
           !h::reminder::parse(L"in 0m to test",now).stamp.empty())throw E_FAIL;
        for(auto q:{L">random 9-9",L">dice 2d6",L">recent downloads",L">remind tomorrow at 3pm to Call Sam"}){
            launcher::query=q;if(!h::route()||h::rows.empty()||!h::rows[0].go)throw E_FAIL;
        }
        if(h::rows.front().title!=L"Call Sam")throw E_FAIL;
        launcher::query.clear();h::reset();
        auto fixtures=fs::temp_directory_path()/(L"Drift-transfer-check-"+to_wstring(GetTickCount64()));
        if(!fs::create_directory(fixtures))throw E_FAIL;
        for(auto name:{L"file.pdf",L"file.part",L"file.crdownload"})if(!recorder::saveFile((fixtures/name).wstring(),"1234",true))throw E_FAIL;
        auto first=h::transfers::scan(fixtures.wstring());
        if(!first.ok||first.files.size()!=3||!first.files[0].partial||!first.files[1].partial||first.files[2].partial||first.files[0].size!=4)throw E_FAIL;
        for(auto name:{L"file.pdf",L"file.part",L"file.crdownload"})fs::remove(fixtures/name);
        fs::remove(fixtures);
        recorder::saveFile(L"build/everyday.txt","Reminders, transfer scan and aliases passed.",true);
        for(int id:{-3,-4}){
            auto p=make_shared<everyday::FileTools>(id);sticky::windows[id]=p;p->start();
            auto until=GetTickCount64()+14000;
            bool ran=false;
            while(GetTickCount64()<until&&p->search.empty()){
                MSG msg{};while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
                if(p->presented&&!ran){
                    ran=true;
                    p->browser->ExecuteScript(LR"check((async()=>{
                        if(pdf){
                            const P=PDFLib.PDFDocument,d=await P.create()
                            d.addPage([200,250]);d.addPage([300,350])
                            const f=new File([await d.save({useObjectStreams:false})],'sample.pdf')
                            const join=await documentCopy([f,f],0,''),part=await documentCopy([f],1,'2'),pack=await documentCopy([f],2,'')
                            if((await P.load(await join.arrayBuffer())).getPageCount()!==4||
                               (await P.load(await part.arrayBuffer())).getPage(0).getWidth()!==300||
                               (await P.load(await pack.arrayBuffer())).getPageCount()!==2)throw Error('Invalid PDF')
                            let rejected=false;try{range('2-5',2)}catch{rejected=true}
                            if(!rejected)throw Error('Invalid range accepted')
                        }else{
                            const c=document.createElement('canvas');c.width=40;c.height=20
                            await choose([new File([await new Promise(r=>c.toBlob(r))],'demo.png',{type:'image/png'})])
                            $('width').value=20;$('width').dispatchEvent(new Event('input',{bubbles:true}))
                            for(const format of ['WebP','JPEG','PNG']){
                                $('format').value=format
                                const b=await imageCopy(),v=await createImageBitmap(b)
                                if(v.width!==20||v.height!==10||b.type!=='image/'+format.toLowerCase())throw Error('Invalid image')
                                v.close()
                            }
                        }
                        chrome.webview.postMessage({op:'passed'})
                    })().catch(e=>chrome.webview.postMessage({op:String(e)})))check",nullptr);
                }
                Sleep(10);
            }
            sticky::closePage(id);
            if(auto f=_wfopen(L"build/everyday.txt",L"a")){fwprintf(f,L" Page %d ready %d result %ls",id,ran,p->search.c_str());fclose(f);}
            if(p->search!=L"passed")throw E_FAIL;
        }
    }
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_THEMES",nullptr,0)){
        auto previous=settings;
        settings=(fs::current_path()/L"build"/L"gallery-test.ini").wstring();
        auto before=themeUI::current;
        auto pump=[](auto predicate){
            auto until=GetTickCount64()+15000;
            while(!predicate()){
                MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
                if(GetTickCount64()>until)throw E_FAIL;
                Sleep(10);
            }
        };
        {
            glass::Rounded clip;
            auto window=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOREDIRECTIONBITMAP,L"STATIC",L"",WS_POPUP,0,0,1200,60,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
            bool attached=true;
            for(float scale:{1.f,1.25f,1.5f,1.75f,2.f})for(bool bottom:{true,false})for(int depth:{4,17,30}){
                islands::Set shapes;
                shapes.part[0]={20,180,depth,0,3,100,bottom};
                shapes.part[1]={315,250,30,0,3,100,bottom};
                auto mask=islands::physical.get(shapes,scale);
                if(mask!=islands::physical.get(shapes,scale))throw E_FAIL;
                BOOL inside=FALSE,gap=TRUE;
                check(mask->FillContainsPoint({110*scale,depth*.5f*scale},nullptr,&inside));
                check(mask->FillContainsPoint({260*scale,15*scale},nullptr,&gap));
                if(!inside||gap)throw E_FAIL;
                if(attached)attached=clip.apply(window,int(600*scale),int(30*scale),0,mask);
            }
            clip.reset();DestroyWindow(window);
            recorder::saveFile(L"build/island-check.txt",attached?"30 D2D silhouettes, gap checks, cache reuse and compositor clips passed.":"D2D passed, system compositor path unavailable",true);
        }
        for(int cycle=0;cycle<2;cycle++){
            themeUI::open();
            auto g=static_pointer_cast<themeUI::Gallery>(sticky::windows.at(-5));
            pump([&]{return g->verified;});
            if(!themeUI::preview||themeUI::current.rgb[themeUI::Base]!=0x171513||themeUI::layer(14).mode!=2)throw E_FAIL;
            if(!cycle){
                int oldBar=barWidth;auto sample=themeUI::current;
                auto oldPage=page,oldScroll=pageScroll;
                for(auto& t:g->fixtures){
                    themeUI::current=t;themeUI::invalidate();
                    if(t.name==L"Amber"&&themeUI::get(themeUI::Base)!=0x171513)throw E_FAIL;
                    contactSheet(false,false,25);
                    if(t.name==L"Amber"||t.name==L"GitHub Light"||t.name==L"Matcha"||t.name==L"Midnight gradient"||t.name==L"Catppuccin Mocha")
                        if(!CopyFileW(L"Drift-wide.png",(L"build/"+t.name+L".png").c_str(),FALSE))throw E_FAIL;
                }
                themeUI::invalidate();themeUI::current=sample;
                page=oldPage;pageScroll=oldScroll;barWidth=oldBar;
                sticky::closePage(-5);
                if(themeUI::preview||themeUI::current.enabled!=before.enabled)throw E_FAIL;
            }else{
                g->browser->ExecuteScript(L"$('apply').click()",nullptr);
                pump([]{return !sticky::windows.contains(-5);});
                auto saved=themeUI::parse(themeUI::readState().GetNamedObject(L"theme"));
                if(saved.rgb[0]!=0x171513||saved.layers[14].mode!=2)throw E_FAIL;
            }
        }
        sticky::shutdown();themeUI::current=before;settings=previous;
        recorder::saveFile(L"build/theme-check.txt","91 gallery entries validated, malformed imports rejected, Amber duplicated, gradient preview, cancellation, apply and JSON reload passed.",true);
    }
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_NOTES",nullptr,0)){
        auto prior=settings;
        auto dir=fs::temp_directory_path()/(L"Drift-notes-check-"+to_wstring(GetCurrentProcessId())+L"-"+to_wstring(GetTickCount64()));
        fs::create_directory(dir);settings=(dir/L"Drift.ini").wstring();
        if(!recorder::saveFile((dir/L"Drift-notes.txt").wstring(),"Legacy note",true))throw E_FAIL;
        sticky::load();sticky::open(1);sticky::open(0);
        auto until=GetTickCount64()+14000;bool passed=false;ULONGLONG script=0;
        while(GetTickCount64()<until){
            MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
            if(sticky::windows.contains(1)&&sticky::windows.at(1)->presented&&sticky::windows.at(0)->presented&&GetTickCount64()>script){
                script=GetTickCount64()+500;
                sticky::windows.at(1)->browser->ExecuteScript(L"if(initialized && ed.innerText.includes('Legacy note')){$('action').click();if($('noteMenu').hidden||!$('more').hidden||$('noteCommand').textContent!=='Delete note')throw Error();$('expand').click();if($('more').hidden||!$('noteMenu').hidden)throw Error();$('title').value='Imported';setColor('#94a68b');note.due='203101010900';save()}",nullptr);
            }
            if(sticky::dates.size()==1&&sticky::title(sticky::all.at(1))==L"Imported"){
                if(!passed){sticky::flush();passed=true;}
                else if(sticky::canUpdate())break;
            }
            Sleep(10);
        }
        if(!passed||!sticky::canUpdate())throw E_FAIL;
        for(auto& [key,page]:sticky::windows){
            Ptr<ICoreWebView2Controller2> surface;COREWEBVIEW2_COLOR bg{};BOOL visible=FALSE;
            if(FAILED(page->host.As(&surface))||FAILED(surface->get_DefaultBackgroundColor(&bg))||
               bg.A!=255||bg.R!=32||bg.G!=33||bg.B!=34||FAILED(page->host->get_IsVisible(&visible))||!visible)throw E_FAIL;
        }
        for(bool remove:{true,false}){
            auto library=sticky::windows.at(0);
            auto js=Str(L"$('filter').value='")+(remove?L"All notes":L"Trash")+
                L"';drawList();if(!document.querySelector('.card.tinted')||!document.querySelector('#colourChoices .swatch'))throw Error('missing swatch');document.querySelector('.card').dispatchEvent(new MouseEvent('contextmenu',{clientX:25,clientY:45}));if(!$('noteMenu').hidden)$('noteCommand').click()";
            library->browser->ExecuteScript(js.c_str(),nullptr);
            auto limit=GetTickCount64()+4000;
            while(sticky::all.at(1).GetNamedBoolean(L"trash",false)!=remove){
                if(GetTickCount64()>limit)throw E_FAIL;
                MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
                Sleep(10);
            }
            if(sticky::windows.contains(1)||sticky::dates.empty()!=remove)throw E_FAIL;
        }
        sticky::shutdown();
        auto saved=JObject::Parse(utf16(localBytes(sticky::path(1),65536)));
        if(!passed||sticky::text(saved,L"color")!=L"#94a68b"||sticky::text(saved,L"plain")!=L"Legacy note")throw E_FAIL;
        everyday::remind(L"Test Reminder",L"203201020900");
        if(sticky::dates.empty()||sticky::dates.back().when!=L"203201020900")throw E_FAIL;
        sticky::all.clear();sticky::dates.clear();sticky::loaded=false;settings=prior;
        recorder::saveFile(L"build/notes-check.txt","Matte startup, legacy import, library, WebView editor, colour, save, deadline, menu separation, right-click delete and restore passed.",true);
    }
    {
        namespace h=launcher::hub;
        if(h::duration(L"15m")!=900||h::duration(L"2h")!=7200||h::duration(L"30s")!=30||
           h::duration(L"-30s")||h::duration(L"999h")||h::duration(L"12sec"))throw E_FAIL;
        if(h::machine::read(L"ram").size()!=3||h::machine::read(L"specs").empty())throw E_FAIL;
        for(auto q:{L">ip",L">specs",L">dns",L">gateway",L">drives",L">ram",L">monitors",L">winver",L">",L"timer 15m",L"> shutdown 30m",L"clip",L"stash",L"recent",L"wifi",L"bluetooth",L"audio",L"uninstall",L"weather Tokyo",L"spotify 30%",L"#ff5733",L"10pm london"}){
            launcher::query=q;
            if(!h::route()||h::rows.empty())throw E_FAIL;
            if(launcher::query==L"#ff5733"&&h::rows.front().title!=L"rgb(255, 87, 51)")throw E_FAIL;
        }
        for(auto q:{L">terminal",L"> ls -la",L":widgets",L":opacity 70",L"# Bluetooth",L"~pictures ",L">prefixes",L"@Drift",L"!display",L":smile",L">profile gaming",L"#123456"}){
            launcher::query=q;if(!h::route()||h::rows.empty())throw E_FAIL;
        }
        for(auto input:{L"%temp%",L"%LOCALAPPDATA%",L"  %appdata%  ",L"%windir%\\System32"}){
            launcher::query=input;launcher::filter();
            if(!h::active||h::rows.size()!=1||!h::rows[0].go||
               !h::runFolders::directory(h::runFolders::resolve(desk::clean(input))))throw E_FAIL;
        }
        for(auto input:{L"%PATH%",L"%Drift_missing%",L"%temp% & exit",L"%temp%\\*.cmd"}){
            launcher::query=input;
            if(!h::route()||h::rows.size()!=1||h::rows[0].go)throw E_FAIL;
        }
        launcher::query=L"%loc";
        if(!h::route()||h::rows.empty()||h::rows[0].title!=L"%localappdata%")throw E_FAIL;
        if(h::runFolders::directory(h::runFolders::resolve(L"%windir%\\explorer.exe")))throw E_FAIL;
        launcher::query=L">help";
        if(!h::route()||!h::grid||h::hitRow(20,88)!=0||h::hitRow(launcher::width()-22,88)!=h::columns()-1)throw E_FAIL;
        launcher::query=L">help gaming";
        if(!h::route()||h::rows.empty()||h::rows.front().title!=L">gaming")throw E_FAIL;
        studio::startFocus(60);if(!plusui::focusing)throw E_FAIL;
        studio::session.due=1;studio::finishFocus();
        if(plusui::focusing||!studio::session.rest||studio::session.completed!=1)throw E_FAIL;
        studio::session={};
        namespace media=launcher::resultsView;
        ULONGLONG first=0,last=0;
        if(media::videoMime(L"Test.MP4")!=L"video/mp4"||!media::videoMime(L"test.mp4.exe").empty()||
           !media::boundsFor(L"bytes=3-6",10,first,last)||first!=3||last!=6||
           !media::boundsFor(L"bytes=100-",5000000,first,last)||last-first!=2097151||
           media::boundsFor(L"bytes=10-",10,first,last))throw E_FAIL;
        launcher::query=L">focus 25m";
        if(!h::route()||h::grid||h::rows.size()!=1||!h::rows[0].go)throw E_FAIL;
        for(auto& entry:h::commands){
            launcher::query=L">"+Str(entry.example);
            if(!h::route()||h::rows.size()!=1)throw E_FAIL;
            if(entry.info){
                if(h::rows.front().title!=L"Checking this PC…")throw E_FAIL;
            }else if(!h::rows.front().go)throw E_FAIL;
        }
        for(auto q:{L">restart",L">shut down",L">shutdown",L">sleep",L">lock",L">sign out",L">reboot"}){
            launcher::query=q;
            if(!h::route()||h::rows.size()!=1||!h::rows.front().symbol)throw E_FAIL;
        }
        launcher::query=L">shutdown 30m";
        if(!h::route()||h::rows.front().symbol||!h::rows.front().go)throw E_FAIL;
        launcher::query=L"restart";if(h::route())throw E_FAIL;
        launcher::query=L">roll 20d1";if(!h::route()||h::rows.front().go)throw E_FAIL;
        launcher::query=L">random 9 9";if(!h::route()||h::rows.front().title!=L"9")throw E_FAIL;
        launcher::query=L">pick A, b";if(!h::route()||(h::rows.front().title!=L"A"&&h::rows.front().title!=L"b"))throw E_FAIL;
        if(powerMenu::buttonAt(80,137)!=0||powerMenu::buttonAt(202,137)!=1||
           powerMenu::buttonAt(151,140)!=-1||powerMenu::buttonAt(80,118)!=-1||powerMenu::confirm(2))throw E_FAIL;
        bool initialGame=plusui::game;
        for(auto q:{L">notes",L">notes 2",L">converter",L">xhair",L">crosshair setting",L">xhair settings",L">power",L">weather",L">calendar",L">player",L">ocr",L">screenshot",L">translate"}){
            launcher::query=q;
            if(!h::route()||h::rows.size()!=1||!h::rows[0].go)throw E_FAIL;
        }
        launcher::query=L">gamemode";
        if(!h::route()||h::rows.size()!=1||!h::rows.front().go)throw E_FAIL;
        auto toggle=h::rows.front().go;
        toggle();
        if(plusui::game==initialGame||h::rows.size()!=1||h::rows.front().title!=(plusui::game?L"Gaming mode is on":L"Gaming mode is off"))throw E_FAIL;
        toggle();
        if(plusui::game!=initialGame)throw E_FAIL;
        launcher::query=L"10 x 20";if(h::route())throw E_FAIL;
        launcher::query.clear();
    }
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_ANSWER",nullptr,0)){
        auto item=launcher::lookup(L"harry potter actors");
        if(item.body.find(L"Daniel Radcliffe")==Str::npos||!item.url.starts_with(L"https://en.wikipedia.org/"))throw E_FAIL;
        if(auto f=_wfopen(L"answer-check.txt",L"w")){fprintf(f,"Cast preview passed");fclose(f);}
    }
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_BROWSER",nullptr,0)){
        namespace web=launcher::resultsView;
        if(GetEnvironmentVariableW(L"DRIFT_CHECK_GOOGLE",nullptr,0))utility::pad::fetchRates();
        wchar_t fixture[1024]{};
        GetEnvironmentVariableW(L"DRIFT_VIDEO_TEST",fixture,1024);
        web::open(fixture);auto until=GetTickCount64()+13000;
        while(((!web::failed&&!web::ready)||utility::pad::loading)&&GetTickCount64()<until){
            MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
            Sleep(10);
        }
        if(auto f=_wfopen(L"browser-check.txt",L"w")){fprintf(f,"Embedded page %s",web::ready?"loaded":web::failed?"failed":"timeout");fprintf(f,", exchange rates %s",utility::pad::rates.contains(L"GBP")&&utility::pad::rates.contains(L"IDR")?"available":"unavailable");fclose(f);}
        if(fixture[0]&&(!web::view||!web::ready))throw E_FAIL;
        if(fixture[0]&&web::view){
            auto warmup=GetTickCount64()+1500;
            while(GetTickCount64()<warmup){
                MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
                Sleep(10);
            }
            auto status=make_shared<Str>();
            auto result=web::handler<ICoreWebView2ExecuteScriptCompletedHandler,HRESULT,LPCWSTR>(
                [status](HRESULT,auto json){*status=json?json:L"error";});
            web::view->ExecuteScript(L"(()=>{let v=document.querySelector('video');return [v.videoWidth,v.readyState,v.currentTime,v.error?.code]})()",result.Get());
            auto deadline=GetTickCount64()+3000;
            while(status->empty()&&GetTickCount64()<deadline){
                MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
                Sleep(10);
            }
            if(auto f=_wfopen(L"browser-check.txt",L"a")){fwprintf(f,L" Video %ls",status->c_str());fclose(f);}
            auto metrics=sticky::json::JsonArray::Parse(*status);
            if(metrics.GetNumberAt(0)<=0||metrics.GetNumberAt(1)<2||metrics.GetNumberAt(2)<=0||
                metrics.GetAt(3).ValueType()!=sticky::json::JsonValueType::Null)throw E_FAIL;
            launcher::query=L"/sample";
            launcher::character(8);
            if(web::active||web::view||!web::movie.empty()||launcher::query!=L"/sample")throw E_FAIL;
            web::open(fixture);
            auto seekLimit=GetTickCount64()+10000,nextSample=GetTickCount64();
            *status=L"";
            while(*status!=L"true"&&GetTickCount64()<seekLimit){
                MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
                if(web::ready&&web::view&&GetTickCount64()>=nextSample){
                    nextSample=GetTickCount64()+150;
                    web::view->ExecuteScript(L"(()=>{const v=document.querySelector('video');if(!v||!v.duration)return false;if(!v.dataset.test){v.pause();v.dataset.test='1';v.currentTime=v.duration/2;return false}return !v.seeking&&v.readyState>=2&&Math.abs(v.currentTime-v.duration/2)<0.1})()",result.Get());
                }
                Sleep(10);
            }
            if(*status!=L"true")throw E_FAIL;
            *status=L"";
            launcher::key('M',false);
            launcher::key(VK_DOWN,false);
            launcher::key(VK_LEFT,false);
            web::view->ExecuteScript(L"(()=>{const v=document.querySelector('video');return !v.muted&&Math.abs(v.volume-.95)<.001&&Math.abs(v.currentTime-Math.max(0,v.duration/2-5))<.15})()",result.Get());
            auto keysUntil=GetTickCount64()+3000;
            while(status->empty()&&GetTickCount64()<keysUntil){
                MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
                Sleep(10);
            }
            if(*status!=L"true")throw E_FAIL;
            launcher::key(VK_ESCAPE,false);
            if(web::active||web::view||launcher::query!=L"/sample")throw E_FAIL;
            launcher::hub::begin();launcher::hub::add(L"One",L"");launcher::hub::add(L"Two",L"");
            launcher::selected=1;launcher::hub::beginPreview();launcher::character(8);
            if(launcher::hub::previewing||launcher::hub::rows.size()!=2||launcher::selected!=1||launcher::query!=L"/sample")throw E_FAIL;
            launcher::hub::reset();launcher::query.clear();launcher::selected=0;
            if(auto f=_wfopen(L"browser-check.txt",L"a")){fprintf(f," Playback, reopen, media keys, seek, Backspace, Escape and selection passed.");fclose(f);}
        }
        web::shutdown();
    }
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_GLASS",nullptr,0)){
        HWND sample=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOREDIRECTIONBITMAP,L"STATIC",L"",WS_POPUP,0,0,500,49,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        bool ok=sample&&glass::rounded.apply(sample,500,49,14)&&glass::rounded.apply(sample,49,500,14);
        glass::rounded.reset();if(sample)DestroyWindow(sample);
        if(auto f=_wfopen(L"glass-check.txt",L"w")){fprintf(f,"Rounded backdrop %s",ok?"ready":"unavailable");fclose(f);}
    }
    {
        namespace h=launcher::hub;
        launcher::query=L">emoji heart";
        if(!h::route()||h::rows.empty()||!h::rows[0].go)throw E_FAIL;
        launcher::query=L">everything Photo";
        if(h::route()||!launcher::filesOnly()||launcher::term()!=L"Photo")throw E_FAIL;
        for(auto q:{L">qr",L">qr Drift",L">lyrics",L">speedtest",L">keepawake 15m",L">timer 10m",L">island"}){
            launcher::query=q;if(!h::route()||h::rows.empty()||!h::rows[0].go)throw E_FAIL;
        }
        h::reset();launcher::query.clear();
        if(!gameApp(L"C:\\Steam\\steamapps\\common\\Demo\\play.exe")||gameApp(L"C:\\Browser\\app.exe"))throw E_FAIL;
        if(transferPercent(L"Copying 5 items · 63% complete")!=63||transferPercent(L"Battery 42%")!=-1||
           transferPercent(L"76% complete",true)!=76||transferPercent(L"Download 100%")!=-1||transferPercent(L"Downloading 45.8%")!=45)throw E_FAIL;
        lyrics::lines=lyrics::parse(L"[00:00.30]One\n[00:04.20][00:08.30]Two\n");
        if(lyrics::lines.size()!=3||lyrics::indexAt(.2)!=-1||lyrics::indexAt(6)!=1||lyrics::indexAt(9)!=2)throw E_FAIL;
        lyrics::lines.clear();
        lyrics::Query q{L"Test (feat. Guest)",L"Lead & Guest",180};
        if(q.score(L"Test",L"Lead",181)<0||q.score(L"Test (Live)",L"Lead",180)>=0||
           q.score(L"Test",L"Other",180)>=0||q.score(L"Test",L"Lead",220)>=0)throw E_FAIL;
        auto sample=lyrics::parse(L"[offset:250]\n[00:01.50]Example");
        if(sample.size()!=1||sample.front().first!=1.25)throw E_FAIL;
        Track seekTest;seekTest.duration=180;seekTest.seek(88);
        Track stale=seekTest;stale.position=15;reconcile(stale,seekTest);
        if(stale.position!=88)throw E_FAIL;
        auto symbol=extras::QR::encodeText("Drift 097",extras::QR::Ecc::MEDIUM);
        int side=(symbol.getSize()+8)*6;
        vector<uint8_t> pixels(side*side*4,255);
        for(int y=0;y<side;y++)for(int x=0;x<side;x++)
            if(symbol.getModule(x/6-4,y/6-4))memset(pixels.data()+(y*side+x)*4,0,3);
        if(utility::scan::decodeQR(pixels,side,side)!=L"Drift 097")throw E_FAIL;
        extras::code=make_unique<extras::QR>(symbol);
        for(auto v:{&floating::shelf,&floating::focus,&floating::games,&floating::visual,&floating::devices,&floating::qr,&floating::words,&floating::speed,&floating::timer}){
            v->show();if(!v->win||!v->surface.visual)throw E_FAIL;
        }
        auto& widget=floating::shelf;
        widget.collapsed=true;widget.resize();if(widget.total()!=36)throw E_FAIL;
        widget.collapsed=false;widget.scale=1.25f;widget.resize();
        RECT area{};GetClientRect(widget.win,&area);
        if(abs(area.right-px(430))>1)throw E_FAIL;
        SetWindowPos(floating::words.win,nullptr,0,0,px(520),px(510),SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOZORDER);
        if(abs(floating::words.width()-520)>1||abs(floating::words.height()-474)>1)throw E_FAIL;
        floating::closeAll();extras::code.reset();
    }
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_SPEED",nullptr,0)){
        extras::speed();
        auto timeout=GetTickCount64()+46000;
        while(extras::testing&&GetTickCount64()<timeout){
            MSG m{};while(PeekMessageW(&m,bar,FINISHED,FINISHED,PM_REMOVE))finishOne();
            Sleep(20);
        }
        if(auto f=_wfopen(L"speed-check.txt",L"w")){fwprintf(f,L"%ls Mbps, %ls",extras::rate.c_str(),extras::speedStatus.c_str());fclose(f);}
    }
    bool ocrOK=checkOcr();
    for(UINT c:{0xffffffu,0x33ccffu,0x123456u,0x000000u,0xff0000u})if(wheel::HSV(c).rgb()!=c)throw E_FAIL;
    if(shelfui::mediaToken(L"F0DC299D809B9700")!=L"zen"||sessionName(L"F0DC299D809B9700")!=L"Zen Browser")throw E_FAIL;
    {
        auto saved=opt;
        for(int style=0;style<6;style++){
            opt.aimStyle=style;auto art=crosshair::raster();
            if(!art||none_of(art->data.begin(),art->data.end(),[](BYTE b){return b!=0;}))throw E_FAIL;
        }
        opt.aimStyle=6;crosshair::image=wheel::disk();
        auto art=crosshair::raster();if(art->data[(art->w*art->h/2)*4+3]!=255)throw E_FAIL;
        crosshair::image.reset();opt=saved;
    }
    utility::pad::open(tiles::Notes,L"First");
    utility::pad::open(tiles::Notes,L"Second",1);
    utility::pad::open(tiles::Convert);
    auto& note=utility::pad::notes[0];auto& other=utility::pad::notes[1];
    if(!note.win||!other.win||note.read()!=L"First"||other.read()!=L"Second")throw E_FAIL;
    {
        auto saved=items;items.clear();
        Item browser{L"zen.exe",L"Zen Browser"};browser.windows.push_back(note.win);items.push_back(browser);
        Track video{L"Video title",L"",L"F0DC299D809B9700"};
        SetWindowTextW(note.win,L"Video title - YouTube — Zen Browser");if(!youtubeCaption(video))throw E_FAIL;
        SetWindowTextW(note.win,L"Other title - YouTube — Zen Browser");if(youtubeCaption(video))throw E_FAIL;
        items=std::move(saved);
    }
    note.pin();if(!note.pinned||other.pinned)throw E_FAIL;
    note.pin();if(note.pinned)throw E_FAIL;
    SendMessageW(note.win,WM_CLOSE,0,0);SendMessageW(other.win,WM_CLOSE,0,0);
    if(!utility::pad::converter.input||utility::pad::converter.result.find(L"0.62137")!=0)throw E_FAIL;
    SetWindowTextW(utility::pad::converter.input,L"1,5");
    if(utility::pad::converter.result.find(L"0.932")!=0)throw E_FAIL;
    utility::pad::converter.command(13);
    if(utility::pad::converter.result!=L"2.414016")throw E_FAIL;
    SendMessageW(utility::pad::converter.win,WM_CLOSE,0,0);
    for(auto v:{&floating::player,&floating::dates,&floating::forecast}){
        v->show();if(!v->win||!v->surface.visual)throw E_FAIL;
        v->pin();if(!v->pinned||!(GetWindowLongPtrW(v->win,GWL_EXSTYLE)&WS_EX_TOPMOST))throw E_FAIL;
        v->pin();if(v->pinned)throw E_FAIL;
    }
    floating::closeAll();
    if(floating::hasPlayer())throw E_FAIL;
    int startCount=0;
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_SUGGESTIONS",nullptr,0)){
        vector<launcher::Suggestion> sample;
        launcher::zenSuggestions(sample);
        launcher::siteIcons(sample);
        int loadedIcons=count_if(sample.begin(),sample.end(),[](auto& s){return bool(s.image);});
        launcher::recentWindows(sample);
        int counts[3]{};
        for(auto& item:sample)++counts[item.kind];
        if(auto f=_wfopen(L"suggestion-check.txt",L"w")){
            fprintf(f,"Frequent %d, last visited %d, recent Windows items %d",counts[0],counts[1],counts[2]);fprintf(f,", cached site icons %d",loadedIcons);fclose(f);
        }
    }
    thread enumerate([&]{
        try{
            winrt::init_apartment();
            auto list=launcher::catalog();startCount=int(list.size());
            if(GetEnvironmentVariableW(L"DRIFT_PREPARE_PAGES",nullptr,0)){
                vector<vector<Str>> names={{},{L"Zen",L"Microsoft Edge"},{L"ChatGPT",L"Claude"},
                    {L"Visual Studio Code",L"DaVinci Resolve"},{L"WhatsApp",L"Discord",L"TeamSpeak 3 Client"},
                    {L"Spotify",L"OBS Studio (64bit)"},{L"Steam",L"Epic Games Launcher",L"VALORANT",L"Riot Client",L"Xbox"},
                    {L"Calculator",L"Settings"},{L"Notion",L"Notepad"}};
                for(int i=1;i<int(names.size());++i)for(auto& name:names[i])for(auto a:list){
                    if(a.folder||a.folded!=lower(name))continue;
                    a.target=launcher::pinTarget(a);a.parent=launcher::rootFor(i);
                    PIDLIST_ABSOLUTE id=nullptr;
                    if(a.target.empty()||FAILED(SHParseDisplayName(a.target.c_str(),nullptr,&id,0,nullptr)))continue;
                    CoTaskMemFree(id);launcher::pinned.push_back(a);break;
                }
                auto path=fs::absolute(L"Start-pages.ini").wstring();
                if(auto f=_wfopen(path.c_str(),L"wb")){WORD bom=0xfeff;fwrite(&bom,2,1,f);fclose(f);}
                launcher::storePins(path);launcher::pinned.clear();
            }
            winrt::uninit_apartment();
        }catch(...){}
    });enumerate.join();
    if(launcher::Calculation{L"10 x 20"}.result()!=L"200"||launcher::convertQuery(L"5 km to miles")!=L"3.106855961 mi"||
       launcher::convertQuery(L"32 F to C")!=L"0 °C"||launcher::convertQuery(L"1kg to g")!=L"1000 g")throw E_FAIL;
    auto savedPages=launcher::categories;
    for(int c=4;c<=10;c++){
        opt.startColumns=c;if(launcher::pitch()*launcher::cols()>launcher::width()-32)throw E_FAIL;
    }
    opt.startColumns=8;
    launcher::pinned={{L"Folder",L"folder",{},{},true,L"@1/",true},{L"App",L"app",{},{},true,L"@1/Folder/"},{L"Other",L"other",{},{},true,L"@2/"}};
    launcher::results={0,2};launcher::reorder(0,1);
    if(!launcher::pinned[2].folder||launcher::shifted(1,0,1)!=0)throw E_FAIL;
    launcher::movePage(2,3);
    if(launcher::pinned[1].parent!=L"@3/Folder/")throw E_FAIL;
    launcher::movePage(2,1);launcher::reorder(1,0);launcher::results.clear();
    launcher::removePage(1);
    if(launcher::categories.size()!=8||launcher::pinned[1].parent!=L"Folder/"||launcher::pinned[2].parent!=L"@1/")throw E_FAIL;
    launcher::categories=savedPages;launcher::pinned.clear();
    {
        using namespace launcher;
        if(!FileQuery(LR"(\downloads invoice *.pdf)").matches(L"C:\\Downloads\\invoice 2025.pdf",L"invoice 2025.pdf",false)||
            FileQuery(L"ext:png;jpg !backup").matches(L"",L"backup.jpg",false)||
            !FileQuery(L"folder:projects|work").matches(L"",L"work",true)||
            FileQuery(L"file:project").matches(L"",L"projects",true)||
            !FileQuery(L"video: \"family trip\"").matches(L"",L"Family Trip.mov",false)||
            !question(L"harry potter actors")||question(L"D:\\Private\\photos")||question(L"invoice.pdf"))throw E_FAIL;
        vector<Suggestion> demo={{L"",L"https://www.youtube.com/",0},{L"",L"https://github.com/",0},
            {L"",L"https://youtube.com/watch",1},{L"",L"https://www.youtube.com/latest",1}};
        blendSites(demo);
        if(demo.size()!=2||demo[0].name!=L"YouTube"||demo[1].name!=L"GitHub")throw E_FAIL;
        mixLocal(demo,{{L"Report",L"C:\\Report.txt",2}});
        if(demo.size()!=3||demo[0].kind!=2||demo[1].name!=L"YouTube"||demo[2].name!=L"GitHub")throw E_FAIL;
        readPercentages(L"Wireless mouse 8k dongle-L\n80%, charging\r\nKeyboard: 72%",false);
        if(accessories.size()!=2||accessories[0].value!=L"80% · Charging"||accessories[1].value!=L"72%"||
           deviceSymbol(accessories[0].name)==deviceSymbol(accessories[1].name))throw E_FAIL;
        accessories.clear();
    }
    launcher::FileQuery video(L"D:\\holiday ext:mp4");
    if(video.drive!=L"d:"||!video.matches(L"",L"Holiday.MP4",false)||video.matches(L"",L"holiday.jpg",false)||
       launcher::siteName(L"https://www.youtube.com/")!=L"YouTube")throw E_FAIL;
    auto savedRates=utility::pad::rates;
    utility::pad::rates={{L"GBP",.8},{L"IDR",16000},{L"SEK",10}};
    if(launcher::convertQuery(L"10 Swedish crowns to GBP")!=L"0.80 GBP"||
       launcher::convertQuery(L"8 gbp to sek")!=L"100.00 SEK")throw E_FAIL;
    if(launcher::convertQuery(L"50gbp to idr")!=L"1,000,000.00 IDR"||
       launcher::convertQuery(L"1.234,50 gbp to idr")!=L"24,690,000.00 IDR"||
       launcher::convertQuery(L"1,234.50 gbp to idr")!=L"24,690,000.00 IDR"||
       launcher::Calculation{L"20% of 500"}.result()!=L"100")throw E_FAIL;
    utility::pad::rates=savedRates;
    launcher::pinned={{L"First",L"first"},{L"Second",L"second"},{L"Third",L"third"}};
    if(!launcher::combine(0,1)||!launcher::pinned[1].folder||!launcher::combine(3,1))throw E_FAIL;
    launcher::filter();if(launcher::total()!=1)throw E_FAIL;
    launcher::pinFolder=L"Folder/";launcher::filter();if(launcher::total()!=3)throw E_FAIL;
    launcher::pinFolder.clear();launcher::ungroup(1);launcher::filter();if(launcher::total()!=3)throw E_FAIL;
    launcher::pinned.clear();
    launcher::apps={{L"Example editor",L"example editor"},{L"Editor",L"editor"},{L"Calendar",L"calendar"}};
    if(launcher::Calculation{L"10*20"}.result()!=L"200"||launcher::Calculation{L"=2*(3+4)"}.result()!=L"14"||
        !launcher::Calculation{L"5/0"}.result().empty()||launcher::Calculation{L"2+3*4"}.result()!=L"14"||
        !launcher::webAddress(L"?a & b").ends_with(L"a%20%26%20b"))throw E_FAIL;
    if(launcher::site(L"youtube.com")!=L"https://youtube.com"||!launcher::site(L"draft.pdf").empty()||
        !launcher::site(L"file://test.com").empty()||!launcher::site(L"search terms").empty())throw E_FAIL;
    {
        auto area=desktopArea;int h=screenH;auto edgeBefore=opt.dockEdge;
        opt.dockEdge=ABE_BOTTOM;
        for(int logical:{720,900,1080,1440}){
            screenH=px(logical);desktopArea={0,px(30),screenW,screenH};
            int height=launcher::height(),y=launcher::originY(height);
            for(int i=1;i<=5;i++){
                opt.startPosition=i;
                int x=launcher::originX(launcher::width()),top=launcher::originY(height);
                if(x<0||top<0||x+px(launcher::width())>screenW||top+px(height)>launcher::bottomLimit())throw E_FAIL;
            }
            opt.startPosition=0;
            int original=px(clamp(int((launcher::bottomLimit()-desktopArea.top)/dpi)-86,356,628));
            if(y!=min((screenH-original)/2+px(52),launcher::bottomLimit()-original)||
               y+px(height)>launcher::bottomLimit()||px(height)+1<original)throw E_FAIL;
        }
        desktopArea=area;screenH=h;opt.dockEdge=edgeBefore;
    }
    launcher::query=L"youtube.com";launcher::filter();
    if(launcher::destination!=L"https://youtube.com"||launcher::total())throw E_FAIL;
    launcher::query=L"/report";launcher::filter();
    launcher::files={{L"report.pdf",L"report.pdf",false}};
    if(launcher::total()!=1||launcher::appIndex(0)!=-1||launcher::hit(50,100)!=0)throw E_FAIL;
    launcher::query=L"EDit";launcher::filter();
    if(launcher::results!=vector<int>{1,0}||dockName(startTarget)!=L"Start")throw E_FAIL;
    launcher::query.clear();
    launcher::apps.push_back({L"Work",L"work",{},{},true,L"",true});
    launcher::apps[2].parent=L"Work/";
    launcher::location=L"Work/";launcher::filter();
    if(launcher::results!=vector<int>{2}||launcher::hit(55,launcher::gridY()+15)!=0)throw E_FAIL;
    launcher::back();if(!launcher::home()||launcher::total()!=0)throw E_FAIL;
    launcher::browseFolders=true;launcher::filter();
    if(launcher::results!=vector<int>{0,1,3})throw E_FAIL;
    launcher::back();if(launcher::total()!=0)throw E_FAIL;
    launcher::query=L"Editor";launcher::filter();launcher::key(0x41,true);
    launcher::character(1); // WM_CHAR generated by Ctrl+A
    if(!launcher::querySelected)throw E_FAIL;
    launcher::character(L'Z');if(launcher::query!=L"Z"||launcher::querySelected)throw E_FAIL;
    launcher::key(0x41,true);launcher::key(VK_DELETE,false);
    if(!launcher::home()||launcher::total()!=0)throw E_FAIL;
    launcher::allApps=true;launcher::filter();if(launcher::results!=vector<int>{0,1,2})throw E_FAIL;
    launcher::allApps=false;launcher::filter();
    checkFolderSave();
    for(int i=0;i<4;++i)for(int j=0;j<4;++j){
        opt.dockEdge=i;opt.barEdge=j;position();
        recorder::active=true;drawBar();
        if(hitBar(55)!=STOPRECORD||hitBar(16)!=OPTIONS)throw E_FAIL;
        for(auto box:widgetBoxes)if(box.x<72)throw E_FAIL;
        recorder::active=false;drawBar();if(hitBar(55)==STOPRECORD)throw E_FAIL;
        RECT d=dockBounds(shelfWidth),b{},overlap{};
        GetWindowRect(bar,&b);
        if(IntersectRect(&overlap,&d,&b)||d.left<0||d.top<0||d.right>screenW||d.bottom>screenH)throw E_FAIL;
        for(int n=0;n<int(items.size());++n){
            auto pt=dockMatrix(float(dxp(78))).TransformPoint({float(dxp(slot(n))),float(dxp(50))});
            auto back=logicalDock({LONG(pt.x),LONG(pt.y)});
            if(dockIndex(back.x/(dpi*dockFactor()))!=n||abs(back.y-dxp(50))>1)throw E_FAIL;
        }
        auto anchor=byBar(40,px(344),px(286));
        if(anchor.x<0||anchor.y<0||anchor.x+px(344)>screenW||anchor.y+px(286)>screenH)throw E_FAIL;
    }
    opt.dockEdge=ABE_BOTTOM;opt.barEdge=ABE_TOP;position();
    auto dates=parseHolidays(R"({"2026-12-25":{"summary":"Hari Raya Natal"},"2026-02-31":{"summary":"Bad date"}})");
    if(dates.size()!=1||dates[L"20261225"]!=L"Hari Raya Natal")throw E_FAIL;
    auto previousLink=linkState;
    for(auto state:{LinkState::Local,LinkState::Offline,LinkState::Online}){
        linkState=state;panel=CENTER;drawPanel();
    }
    linkState=previousLink;panel=NONE;
    mini::Dynamics meter;
    meter.sample(.5f);
    auto quiet=meter.sample(.42f),loud=meter.sample(.58f);
    if(loud-quiet<.35f||meter.sample(0)!=0)throw E_FAIL;
    mini::levels[15]=.625f;mini::stop();
    if(mini::levels[15]!=.625f)throw E_FAIL;
    if(ui::trayCandidate(L"explorer.exe")||!ui::trayCandidate(L"warp.exe"))throw E_FAIL;
    if(!matchesTray({L"",L"RTSS"},L"RivaTunerStatisticsServer v7.3")||
       !matchesTray({L"",L"Microsoft.CmdPal.UI"},L"Windows Command Palette")||
       !matchesTray({L"",L"PowerToys"},L"Administrator: PowerToys v0.91.1"))throw E_FAIL;
    auto anchor=trayMenuOrigin({3435,35},{0,30,3440,1440},157,90,4);
    if(anchor.x!=3279||anchor.y!=35)throw E_FAIL;
    anchor=trayMenuOrigin({-1919,-20},{-1920,40,0,1080},186,112,4);
    if(anchor.x!=-1916||anchor.y!=44)throw E_FAIL;
    if(!matchesTray({L"",L"Cloudflare WARP"},L" Cloudflare One Client\nConnected"))throw E_FAIL;
    auto g=shelfui::Grid::layout(65,1920,8,true);
    if(g.first()!=64||g.count!=1||g.hit(g.x(0)+20,54)!=1||g.hit(g.x(0)+g.card-14,20)!=-1)throw E_FAIL;
    if(g.hit(g.mediaX()+49,g.mediaY()+12)!=112)throw E_FAIL;
    Item group;group.windows={bar,pop,dock};
    if(secondaryBars::isExplorerBar(pop))throw E_FAIL;
    int originalEffect=studioPrefs::effect;
    for(int mode:{0,1,3})for(int speed:{50,100,200}){
        studioPrefs::effect=mode;
        plusui::speed=speed;
        if(abs(motion::scaledDuration(dockTweenMs)*speed-12800*(mode==1?1.6f:mode==3?1.4f:1.22f))>1)throw E_FAIL;
    }
    studioPrefs::effect=originalEffect;plusui::speed=100;
    vector<HWND> recent;
    for(HWND w:{pop,bar,pop})shelfui::remember(recent,w);
    if(shelfui::primary(group,recent,[](HWND w){return !!IsWindow(w);})!=pop)throw E_FAIL;
    if(shelfui::primary(group,recent,[](HWND w){return w!=pop;})!=bar)throw E_FAIL;
    if(!matchesTray({L"",L"WhatsApp.Root"},L"WhatsApp")||
       !matchesTray({L"",L"GoogleDriveFS"},L"Google Drive")||
       !matchesTray({L"",L"playitd-tray"},L"playit playit: Agent running")||
       matchesTray({L"",L"PowerToys"},L"PowerToys Awake [Passive]"))throw E_FAIL;
    if(!matchesTray({L"",L"Cloudflare WARP"},L"Cloudflare WARP: Connected")||
       !matchesTray({L"",L"ChatGPT"},L"ChatGPT")||matchesTray({L"",L"ChatGPT"},L"Calculator"))throw E_FAIL;
    if(picker::hex(RGB(2,175,253))!=L"#02AFFD")throw E_FAIL;
    opt.widgets=ui::Layout{};barWidth=1500;track={};drawBar();
    auto widgetVisible=[](int id){return any_of(widgetBoxes.begin(),widgetBoxes.end(),[=](auto b){return b.id==id;});};
    if(widgetVisible(ui::Music)||widgetVisible(ui::Picker)||hitBar(barWidth-20)!=SESSIONMENU)throw E_FAIL;
    track.title=L"Example";opt.widgets.move(ui::Picker,1);drawBar();
    if(!widgetVisible(ui::Music)||!widgetVisible(ui::Picker))throw E_FAIL;
    draggingWidget=ui::Clock;dropSide=1;dropAt=38;drawBar();
    if(glide::before<0||opt.widgets.zone[ui::Clock]!=3)throw E_FAIL;
    dropSide=0;draggingWidget=-1;track={};opt.widgets=ui::Layout{};
    panel=WIFI_LIST;position();if(panel!=WIFI_LIST)throw E_FAIL;
    panel=NONE;
    enumeratePorts();int ins=(int)ports[1].size(),outs=(int)ports[0].size();
    mixerClick(95,65);if(expanded!=0)throw E_FAIL;
    mixerClick(95,65);mixerClick(95,106);if(expanded!=1)throw E_FAIL;
    mixerClick(95,106);if(expanded!=-1)throw E_FAIL;
    int powerMode=battery.mode;
    int mediaCount=-1,wifiCount=-1,trayCount=-1,pairedCount=-1,btAudio=0;
    std::thread probe([&]{
        winrt::init_apartment();
        try{mediaCount=Sessions::RequestAsync().get().GetSessions().Size();}catch(...){}
        try{wifiCount=radio::Radio::GetRadiosAsync().get().Size();}catch(...){}
        try{
            auto icons=liveTray();trayCount=int(icons.size());
            if(GetEnvironmentVariableW(L"DRIFT_TRAY_AUDIT",nullptr,0)){
                icons.push_back({L"missing-test.exe",L"Drift missing test icon"});
                TrayItem eject;mergeLiveTray(icons,eject);
                if(auto f=_wfopen(L"tray-audit.txt",L"w")){
                    fprintf(f,"%d registrations, %zu live icons\n",trayCount,icons.size());
                    for(auto label:{L"Google Drive",L"Windows Command Palette",L"playit",L"PowerToys",L"RivaTuner",L"Radeon",L"Sunshine",L"WhatsApp",L"Drift missing test icon"}){
                        auto key=lower(label);
                        auto count=count_if(icons.begin(),icons.end(),[&](auto& icon){return lower(icon.liveName+L" "+icon.name).find(key)!=Str::npos;});
                        fprintf(f,"%ls %d\n",label,int(count));
                    }
                    fclose(f);
                }
            }
        }catch(...){}
        try{auto rows=blue::paired();pairedCount=int(rows.size());for(auto& r:rows)if(!r.filters.empty())btAudio++;}catch(...){}
        winrt::uninit_apartment();
    });probe.join();
    if(remaining(3600)!=L"1h 0m left"||remaining(0xffffffff)!=L"Estimate unavailable")throw E_FAIL;
    tray={{pins[0],L"Explorer",L""}};pinTray(pins[0]);if(!pinnedTray(pins[0]))throw E_FAIL;pinTray(pins[0]);
    alerts={{1,5,L"Sample",L"",L"Title",L"Body"}};
    if(unread()!=1||badgeCount(L"Sample.exe",L"Sample")!=1||badgeCount(L"Other.exe",L"Other"))throw E_FAIL;markSeen();if(unread()||badgeCount(L"Sample.exe",L"Sample"))throw E_FAIL;seenThrough=0;alerts.clear();
    alerts={{4,40,L"Notification",L"OpenAI.Codex_2p2nqsd0c76g0!App"},
            {3,30,L"WhatsApp",L"5319275A.WhatsAppDesktop_cv1g1gvanyjgm!App"},
            {2,20,L"Notepad",L"Notepad"}};
    syncDockBadges();
    if(sprites.size()<2||sprites[1].badge!=1||badgeCount(L"ChatGPT.exe",L"ChatGPT")!=1||
       badgeCount(L"WhatsApp.Root.exe",L"WhatsApp.Root")!=1)throw E_FAIL;
    // A new message can replace a prior toast without increasing the badge count.
    {
        bool priorMotion=motion::enabled,priorAuto=autoDock,priorQuiet=opt.quiet;
        motion::enabled=true;autoDock=true;opt.quiet=false;
        if(syncDockBadges()!=0||syncDockBadges(40)!=0)throw E_FAIL;
        alerts[2].stamp=50;
        if(syncDockBadges(40)!=1||attention::holdUntil<=GetTickCount64())throw E_FAIL;
        attention::holdUntil=0;
        if(syncDockBadges(50)!=0||attention::holdUntil)throw E_FAIL;
        opt.quiet=true;
        if(syncDockBadges(40)!=0||attention::holdUntil)throw E_FAIL;
        opt.quiet=false;motion::enabled=false;
        if(syncDockBadges(40)!=0||attention::holdUntil)throw E_FAIL;
        motion::enabled=priorMotion;autoDock=priorAuto;opt.quiet=priorQuiet;
        alerts[2].stamp=20;
    }
    removeDismissed({2,3});
    if(sprites[1].badge||alerts.size()!=1||alerts.front().id!=4)throw E_FAIL;
    panel=INBOX;popHeight=0;drawPanel();
    extraClick(272,popHeight-15);
    if(!alerts.empty())throw E_FAIL;
    panel=NONE;
    foregroundTitle=L"ChatGPT";if(titleWidth()>90||titleWidth()<48)throw E_FAIL;
    foregroundTitle=Str(100,L'W');if(titleWidth()!=168)throw E_FAIL;foregroundTitle.clear();
    if(toolIndex(51,73)!=0||toolIndex(80,2)!=-1)throw E_FAIL;
    magnify(1);magnify(-1);scanAudio();
    int sessions=(int)audio.size();
    int zenSessions=0;bool zenPeak=false;
    {
        auto saved=track;track.source=L"F0DC299D809B9700";track.sourceName.clear();
        for(auto& a:audio)if(mini::matches(a)&&a.meter){
            float peak=0;
            if(SUCCEEDED(a.meter->GetPeakValue(&peak))){zenSessions++;zenPeak|=peak>0;}
        }
        track=saved;
    }
    float level=0;
    bool meterOk=!audio.empty()&&audio.front().meter&&SUCCEEDED(audio.front().meter->GetPeakValue(&level));
    Ptr<AudioPolicy> policy;HRESULT policyReady=CoCreateInstance(policyClass,nullptr,CLSCTX_INPROC_SERVER,policyId,(void**)policy.GetAddressOf());
    bool audioChecked=verifyMixer();
    auto routePolicy=appaudio::factory();Str savedRoute;
    auto routeResult=routePolicy?appaudio::read(routePolicy.Get(),GetCurrentProcessId(),eMultimedia,savedRoute):E_NOINTERFACE;
    bool roundTrip=false;
    if(GetEnvironmentVariableW(L"DRIFT_CHECK_ROUTE",nullptr,0)&&routePolicy&&SUCCEEDED(routeResult)&&savedRoute.empty()){
        DWORD pid=GetCurrentProcessId();Str other;
        if(SUCCEEDED(appaudio::read(routePolicy.Get(),pid,eConsole,other))&&other.empty()){
            auto initial=defaultId(0);
            for(auto d:ports[0])if(d.id!=initial){
                if(!appaudio::set(routePolicy.Get(),pid,d.id))break;
                Str got,reset;
                auto hr=appaudio::read(routePolicy.Get(),pid,eMultimedia,got);
                bool restored=appaudio::set(routePolicy.Get(),pid,{});
                if(!restored||FAILED(appaudio::read(routePolicy.Get(),pid,eMultimedia,reset))||!reset.empty()||defaultId(0)!=initial)throw E_FAIL;
                roundTrip=SUCCEEDED(hr)&&!_wcsicmp(got.c_str(),appaudio::packed(d.id).c_str());break;
            }
        }
    }
    if(!fileArt(pins[0]))throw E_FAIL;
    hot=POWER;drawBar();auto slotsBefore=buttons.size();hot=EMPTY;drawBar();if(slotsBefore!=buttons.size())throw E_FAIL;
    barWidth=max(barWidth,900);trayExpanded=true;drawBar();if(slots.size()!=1)throw E_FAIL;
    auto oldWidth=barWidth;barWidth=2400;tray.resize(15,tray.front());opt.fullTray=false;drawBar();
    if(slots.size()!=7)throw E_FAIL;
    opt.fullTray=true;drawBar();if(slots.size()!=15)throw E_FAIL;
    opt.fullTray=false;barWidth=oldWidth;tray.resize(1);
    trayExpanded=false;drawBar();if(!slots.empty())throw E_FAIL;
    for(int i=0;i<5;i++)if(mini::hit(mini::centers[i],214)!=mini::jobs[i])throw E_FAIL;
    if(mini::hit(172,158)!=7||mini::seekFraction(0)!=0||mini::seekFraction(172)!=.5||
       mini::seekFraction(340)!=1||mini::timeLabel(183)!=L"3:03"||mini::timeLabel(3601)!=L"1:00:01")throw E_FAIL;
    Track sample;sample.duration=183;sample.position=78;
    if(sample.elapsed()!=78)throw E_FAIL;
    sample.position=999;if(sample.elapsed()!=183)throw E_FAIL;
    panel=CENTER;
    {
        namespace c=center;
        c::reset();c::ensure();c::enter();
        auto before=c::serialize(c::book);
        auto b=c::bounds(c::book.current().items.front());
        c::editClick(b.x+31,b.y+30);c::move(128,b.y+130);c::finish(false);
        if(c::serialize(c::book)==before)throw E_FAIL;
        c::history(false);if(c::serialize(c::book)!=before)throw E_FAIL;
        c::history(true);c::leave(true);
        if(c::serialize(c::book)!=before)throw E_FAIL;
        c::Book copy;
        if(!c::deserialize(before,copy)||c::serialize(copy)!=before||c::deserialize(L"1 0 3 99",copy))throw E_FAIL;
        for(int w:{2,3,4}){c::Module m{1,c::VolumeControl,w,1};auto box=c::bounds(m);
            if(c::fraction(box,box.x,0)!=0||c::fraction(box,box.x+box.w,0)!=1)throw E_FAIL;}
        c::reset();
    }
    for(auto term:{L"matcha",L"fps",L"transparency",L"hotkey",L"background"}){
        prefQuery=term;findSettings();if(matches.empty())throw E_FAIL;
    }
    for(auto term:{L"reduce motion",L"roll back drift",L"disable widget click-through"}){
        prefQuery=term;findSettings();if(matches.size()!=1)throw E_FAIL;
    }
    for(int target:navOrder){
        prefQuery=pages[target];findSettings();
        if(none_of(matches.begin(),matches.end(),[&](auto& m){return m.target==target;}))throw E_FAIL;
    }
    prefQuery=L"bluetooth";findSettings();
    if(matches.empty()||matches.front().target!=1)throw E_FAIL;
    prefQuery=L"snapping";findSettings();
    if(matches.empty()||matches.front().target!=13)throw E_FAIL;
    prefQuery=L"bounce";findSettings();
    for(int target:{2,15})if(none_of(matches.begin(),matches.end(),[&](auto& m){return m.target==target;}))throw E_FAIL;
    prefQuery=L"adaptive";findSettings();
    if(matches.empty()||matches.front().target!=15)throw E_FAIL;
    prefQuery.clear();findSettings();
    {
        int savedScroll=pageScroll;pageScroll=16;
        prefEdit::reset();prefEdit::apply(L"x");
        prefEdit::shortcut('A');prefEdit::insert(L"tray",4);
        if(prefQuery!=L"tray"||matches.empty())throw E_FAIL;
        prefEdit::shortcut('Z');if(prefQuery!=L"x")throw E_FAIL;
        prefEdit::shortcut('Y');if(prefQuery!=L"tray")throw E_FAIL;
        prefEdit::apply(L"a");settingsRows();
        prefEdit::scroll(false,-60);if(pageScroll!=0)throw E_FAIL;
        prefEdit::scroll(false,-60);if(pageScroll!=2)throw E_FAIL;
        prefEdit::scroll(false,-480);settingsRows();
        if(pageScroll!=10||prefSelection!=10)throw E_FAIL;
        prefEdit::apply(L"");if(pageScroll!=16)throw E_FAIL;
        prefEdit::reset();pageScroll=savedScroll;
    }
    auto savedHeight=screenH;
    for(int height:{380,480,570,620,800,1050}){
        screenH=px(height);
        int savedPage=page;
        for(int target:navOrder){
            page=target;
            settingsRail::Layout layout(page,prefsHeight());
            navScroll=9999;revealNav();
            auto item=layout.items[layout.selected];
            if(navAt(item.top+item.height/2-navScroll)!=page||navScroll>navLimit())throw E_FAIL;
        }
        page=savedPage;navScroll=0;
    }
    screenH=savedHeight;
    {
        int w=prefsW,h=prefsH;
        prefsW=1200;prefsH=740;page=15;
        int x=201+sideExtra()+columnStep();
        if(columns()!=2||settingsRowAt(x,contentTop())!=1||settingsRowAt(x-1,contentTop())!=-1||
           settingsRowAt(x,contentTop()+rowPitch)!=3||settingsRowAt(x,rowTop)!=-1)throw E_FAIL;
        prefsW=w;prefsH=h;
    }
    page=0;
    if(settingsRowAt(201,rowTop)!=0 || settingsRowAt(635,rowTop+rowHeight-1)!=0 ||
       settingsRowAt(636+prefsExtra(),rowTop)!=-1 || settingsRowAt(201,rowTop+rowHeight)!=-1 ||
       settingsRowAt(201,rowTop+rowPitch)!=1 || settingsRowAt(201,rowTop+pageRows()*rowPitch)!=-1)throw E_FAIL;
    if(doubleClick::names.size()!=14||doubleClick::valid(99)!=doubleClick::Desktop||
       doubleClick::parse(L"Win + Shift + S")!=vector<WORD>{VK_LWIN,VK_SHIFT,'S'}||
       doubleClick::parse(L"Ctrl+Alt+Right")!=vector<WORD>{VK_CONTROL,VK_MENU,VK_RIGHT}||
       doubleClick::parse(L"0xB3")!=vector<WORD>{VK_MEDIA_PLAY_PAUSE}||
       !doubleClick::parse(L"Win+").empty()||!doubleClick::parse(L"Ctrl+A+B").empty()||
       !doubleClick::allowedTarget(L"https://example.com")||doubleClick::allowedTarget(L"javascript:void(0)"))throw E_FAIL;
    panel=PREFS;prefsFrame::init();popHeight=0;drawPanel();
    SendMessageW(pop,WM_ENTERSIZEMOVE,0,0);
    SetWindowPos(pop,nullptr,0,0,px(735),px(610),SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOZORDER);
    SendMessageW(pop,WM_EXITSIZEMOVE,0,0);
    if(abs(prefsWidth()-735)>1||abs(prefsHeight()-610)>1)throw E_FAIL;
    for(int step=0;step<3;++step){personal::wizard=step;drawPanel();}
    hidePanel();
    if(personal::wizard!=-1)throw E_FAIL;
    for(page=0;page<pageCount;page++){panel=PREFS;popHeight=0;drawPanel();if(rows.empty())throw E_FAIL;}
    page=0;
    blue::rows={{L"id",L"Audio",true,{L"filter"}},{L"id2",L"Keyboard",false,{}}};
    for(auto type:{PLAYER,CALENDAR,TOOLS,MIX,ENERGY,CENTER,TRAY,INBOX,WIFI_LIST,BT_LIST,POWER_LIST,RECORDING,START_APPS}){panel=type;popHeight=0;drawPanel();}
    check(comp->WaitForCommitCompletion());
    for(int k:{100,130,150,170}){
        zoom=k;
        for(int i=0;i<(int)items.size();i++){
            magnify(i,true);
            if(dockIndex(slot(i))!=i)throw E_FAIL;
        }
    }
    if(!items.empty()){
        auto& entry=items.front();auto saved=entry;
        entry.hwnd=bar;entry.kind=APP;entry.labelWidth=136;
        magnify(-1,true);
        if(dockIndex(slot(0)+61)!=0||dockIndex(slot(0)-60)!=0)throw E_FAIL;
        entry=saved;magnify(-1,true);
    }
    PROCESS_MEMORY_COUNTERS_EX mem{sizeof(mem)};
    GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&mem,sizeof(mem));
    zoom=150;auto discovery=sessionResult;sessionResult=S_OK;contactSheet();contactSheet(true);contactSheet(false,true);contactSheet(false,true,15);contactSheet(false,true,2);contactSheet(false,true,16);contactSheet(false,true,17);contactSheet(false,true,18);contactSheet(false,true,19);contactSheet(false,true,20);contactSheet(false,true,21);contactSheet(false,true,22);contactSheet(false,false,23);contactSheet(false,false,24);contactSheet(false,false,25);contactSheet(false,false,26);sessionResult=discovery;editorFixture();stabilityCheck();
    if(auto f=_wfopen(L"check.txt",L"w")){fprintf(f,"Layout backend %s. ",layoutCore::backend);fprintf(f,"Route round trip %s. Health guard passed. ",roundTrip?"passed":GetEnvironmentVariableW(L"DRIFT_CHECK_ROUTE",nullptr,0)?"unverified":"skipped (opt-in)");fprintf(f,"App routing read 0x%08x. Resize, metadata, seek, power placement and SEK passed. ",unsigned(routeResult));fprintf(f,"Zen meters %d, nonzero peak %s. ",zenSessions,zenPeak?"yes":"no");fprintf(f,"Notes, floating widgets, independent pins, converter, commands, color wheel, crosshair raster, Zen ID, launcher positions and weather dock checks passed. Start apps %d. ",startCount);fprintf(f,"Synthetic OCR %s. Gallery, removal and pinned scrolling passed. ",ocrOK?"passed":"unavailable");fprintf(f,"Control Center drag, saved sizes and order, desktops, recorder, media hiding and power button passed. Paired Bluetooth rows %d, audio %d.\n",pairedCount,btAudio);fprintf(f,"Drift 1.0 Preview. Theme and profile round trips, prefix routes, widget sizing, power confirmation targets and launcher commands passed. Double-click actions and shortcuts passed. QR round trip, game detection, title progress, LRC timing, emoji search and new windows passed. 16 edge combinations, holiday parsing, meter retention, window selection, preview layout, red dot matching, synthetic dismiss all, mixed dock order, active title size and tray filter passed. Outputs %d, inputs %d, meter %s, default policy 0x%08x. Preferences, banner placement, mini player controls, timeline, settings pages, compact navigation, gaming mode toggle, notification-only dock bounce, settings search, bar placement pills and Control Center geometry, folder roundtrip, tray matching, Run folder shortcuts, Settings edit history and wheel deltas, Wi-Fi relayout and dropdown checks passed.\n",outs,ins,meterOk?"OK":"unavailable",(unsigned)policyReady);fprintf(f,"Mode %d, media %d, radios %d, tray %d. OK graphics, dock, calendar, tools, mixer. %d channels including output. Isolated mixer test: %s. Session discovery HRESULT 0x%08x. Working set %.1f MiB, private commit %.1f MiB.\n",powerMode,mediaCount,wifiCount,trayCount,sessions,audioChecked?"PASS":"unverified",(unsigned)sessionResult,mem.WorkingSetSize/1048576.,mem.PrivateUsage/1048576.);fclose(f);}
}
