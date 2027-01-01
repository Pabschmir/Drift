void lab_measure(int mode){
    ofstream log("profile-"+to_string(mode)+".csv");
    log<<"mode,stage,tick,cpu_ms,private,working,handles,surface\n";
    auto row=[&](const char* stage){
        comp->WaitForCommitCompletion();
        PROCESS_MEMORY_COUNTERS_EX m{};DWORD handles=0;
        DOCK_CHECK(GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&m,sizeof m));
        GetProcessHandleCount(GetCurrentProcess(),&handles);
        log<<mode<<','<<stage<<','<<fixed<<motion::nowMs()<<','<<cpu()*.0001<<','<<m.PrivateUsage<<','<<m.WorkingSetSize<<','<<handles<<','<<(preferencesWindow::surface.surface?1:0)<<endl;
    };
    row("ready");
    pump(1000);row("settled");
    for(int i=0;i<120;++i){
        magnify(i%int(items.size()));
        for(auto& [key,s]:surfaces){Scope scope(s.get());if(!items.empty())magnify(i%int(items.size()));}
        pump(16);
    }
    row("motion120");
    page=2;personal::wizard=-1;
    for(int n=0;n<3;n++){
        preferencesWindow::open();
        DOCK_CHECK(preferencesWindow::window&&!IsWindowVisible(preferencesWindow::window));
        for(int i=0;i<30;i++)preferencesWindow::paint();
        row("paint31");preferencesWindow::close();pump(250);row("hidden");
        SendMessageW(preferencesWindow::window,WM_TIMER,1,0);pump(250);row("released");
    }
    opt.aimStyle=0;opt.aim[0]=20;
    row("startRaster");
    for(int i=0;i<2000;i++){opt.aim[0]=20+(i&1);crosshair::raster();}
    row("dirty2000");
    size_t count=0;
    for(int i=0;i<100000;i++)count+=crosshair::raster()->data.size();
    DOCK_CHECK(count);row("cached100000");
}
