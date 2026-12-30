// Exercise production HWND, bitmap, upload and disable paths without displaying an overlay.
void stabilityCheck(){
    if(!test||!GetEnvironmentVariableW(L"DRIFT_STABILITY",nullptr,0))return;
    TrayItem app{L"sample.exe",L"Sample",L"Sample icon"};auto changed=app;
    if(!sameTrayState(app,changed))throw E_FAIL;
    changed.liveName=L"Sample active";if(sameTrayState(app,changed))throw E_FAIL;
    bool fg=plusui::foregroundGame,oldAuto=plusui::autoGame;
    plusui::autoGame=true;plusui::foregroundGame=true;plusui::exempt=true;
    if(plusui::conserve())throw E_FAIL;
    plusui::exempt=false;if(!plusui::conserve())throw E_FAIL;
    plusui::foregroundGame=fg;plusui::autoGame=oldAuto;
    auto f=_wfopen(L"stability.txt",L"w");if(!f)throw E_FAIL;
    auto sample=[&](int cycle){
        PROCESS_MEMORY_COUNTERS_EX mem{sizeof(mem)};DWORD handles=0;
        auto p=GetCurrentProcess();
        GetProcessMemoryInfo(p,(PROCESS_MEMORY_COUNTERS*)&mem,sizeof(mem));GetProcessHandleCount(p,&handles);
        fprintf(f,"%d %.2f MiB, %lu handles, %lu GDI, %lu USER\n",cycle,mem.PrivateUsage/1048576.,handles,GetGuiResources(p,0),GetGuiResources(p,1));
    };
    auto prev=studioPrefs::gpuReticle;auto style=opt.aimStyle;opt.aimStyle=0;
    for(int mode:{0,1}){
        crosshair::destroy();studioPrefs::gpuReticle=mode;
        crosshair::display=MonitorFromWindow(bar,MONITOR_DEFAULTTOPRIMARY);
        crosshair::created=crosshair::uploads=crosshair::positions=0;
        sample(0);double start=motion::nowMs();
        for(int i=1;i<=100;i++){
            crosshair::active=true;crosshair::sync();
            if(!crosshair::overlay||IsWindowVisible(crosshair::overlay)||crosshair::composed!=bool(mode))throw E_FAIL;
            crosshair::sync();crosshair::active=false;crosshair::sync();
            if(crosshair::overlay&&IsWindowVisible(crosshair::overlay))throw E_FAIL;
            if(i%25==0)sample(i);
        }
        if(crosshair::created!=1||crosshair::uploads!=1||crosshair::positions!=100)throw E_FAIL;
        fprintf(f,"mode %d, %d creates, %d uploads, %d placements, %.3f ms\n",mode,crosshair::created,crosshair::uploads,crosshair::positions,motion::nowMs()-start);
        crosshair::destroy();sample(-1);
    }
    studioPrefs::gpuReticle=prev;opt.aimStyle=style;
    for(int i=0;i<51;i++){
        preferencesWindow::open();preferencesWindow::close();
        if(i%25==0)sample(i);
    }
    if(GetEnvironmentVariableW(L"DRIFT_VIEW_CYCLES",nullptr,0)){
        fprintf(f,"Floating views\n");
        for(int i=1;i<=10;i++){
            for(auto v:floating::views){
                v->show();
                if(!v->win||IsWindowVisible(v->win))throw E_FAIL;
                DestroyWindow(v->win);
                if(v->win||v->surface.visual)throw E_FAIL;
            }
            check(comp->Commit());DwmFlush();sample(i);
        }
    }
    fclose(f);
}
