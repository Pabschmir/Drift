#pragma once
// Hidden four-display fixture. Never invoke the microphone or a real display source.
void reviewWidgets(){
    namespace lib=widgetLibrary;
    namespace cap=captureUI;
    DOCK_CHECK(test&&settings.empty()&&!bound&&!cap::active()&&displays::connected.size()==4);
    barWidth=screenW;
    ofstream log("widget-check.txt");
    auto key=widgets::indexBar(ui::CaptureWidget);auto& w=widgetPins[key];
    auto& main=outputs::mainProfile;auto& mirror=profiles.at(L"Screen2");
    auto& local=profiles.at(L"Screen3");auto& personalDock=profiles.at(L"Screen4");
    DOCK_CHECK(mirror.mode==Mirror&&local.mode==Local&&local.localWidgets.empty());
    auto original=pins;
    page=19;lib::selected=-1;buildRows();
    DOCK_CHECK(rows.size()==widgets::count&&!cap::active()&&!cap::state.pending);
    prefQuery=L"replay";findSettings();
    DOCK_CHECK(any_of(matches.begin(),matches.end(),[&](auto& m){return m.target==19&&m.key==lib::Browse+key;}));
    prefQuery.clear();matches.clear();
    for(int i=0;i<widgets::count;++i){
        auto& a=widgetPins[i];DOCK_CHECK(widgetIndex(a.path)==i&&widgets::indexKind(a.kind)==i&&widgets::indexBar(a.barId)==i);
        DOCK_CHECK(a.page>=0&&a.page<pageCount);
        displays::Profile before,after;before.items.move(a.barId,2);
        DOCK_CHECK(displays::decode(displays::encode(before),after)&&after==before);
        center::Book b,c;center::add(b,a.kind);
        DOCK_CHECK(center::deserialize(center::serialize(b),c)&&c.current().items[0].kind==a.kind);
        lib::Pins view(local);
        DOCK_CHECK(view.change(a)&&view.slot(a)==0&&view.change(a)&&view.slot(a)<0);
        lib::selected=i;buildRows();DOCK_CHECK(rows.size()>=8);
    }
    DOCK_CHECK(pins==original&&local.localWidgets.empty()&&!cap::active());
    log<<"PASS "<<widgets::count<<" identities, search, bar, board and local dock round trips"<<endl;
    // Encode a 0.11.4 display rather than using the current writer.
    wostringstream raw;raw<<L"1 1 100 1 1 -1 0 1 39 ";
    for(int i=0;i<39;i++)raw<<(i==38?2:i==9?3:0)<<L" 1 ";
    for(int i=38;i>=0;i--)if(i!=28)raw<<i<<L' ';
    displays::Profile old;old.items.zone.fill(3);
    DOCK_CHECK(displays::decode(raw.str(),old)&&old.items.order[0]==38&&old.items.zone[38]==2&&old.items.zone[9]==3);
    for(int i=39;i<ui::WidgetCount;i++)DOCK_CHECK(!old.items.zone[i]);
    auto prior=center::migrate();auto serial=center::serialize(prior);
    DOCK_CHECK(center::deserialize(serial,center::book)&&center::serialize(center::book)==serial);
    center::loaded=true;lib::boardIndex=0;
    settings=(filesystem::current_path()/L"widget-upgrade.ini").wstring();
    DOCK_CHECK(!PathFileExistsW(settings.c_str()));
    WritePrivateProfileStringW(L"Personal",L"Place38",L"2",settings.c_str());
    WritePrivateProfileStringW(L"Personal",L"SecondPlace38",L"1",settings.c_str());
    WritePrivateProfileStringW(L"Capture",L"Enabled",L"1",settings.c_str());
    opt.profile(false);cap::profile(settings,false);
    DOCK_CHECK(opt.widgets.zone[38]==2&&opt.secondWidgets.zone[38]==1&&!cap::atLogin&&!cap::active());
    opt.secondWidgets.move(ui::TimerWidget,1,ui::CaptureWidget);
    DOCK_CHECK(lib::moveBar(opt.secondWidgets,ui::CaptureWidget,-1));
    opt.profile(true);Options restored;restored.profile(false);
    DOCK_CHECK(restored.widgets.order==opt.widgets.order&&restored.secondWidgets.order==opt.secondWidgets.order);
    DOCK_CHECK(restored.secondWidgets.zone[ui::TimerWidget]==1&&!restored.widgets.zone[ui::TimerWidget]);
    log<<"PASS 0.11.4 profile, existing board, two bar layouts, new slots off and no legacy auto-start"<<endl;
    lib::Pins mainPins(main),mirrorPins(mirror),localPins(local);
    personalDock.mode=Independent;lib::Pins separatePins(personalDock);
    auto standalone=personalDock.layout.shortcuts;
    DOCK_CHECK(separatePins.change(w)&&separatePins.change(w,-1)&&pins==original);
    outputs::save(personalDock);outputs::Profile reloaded;outputs::load(L"Screen4",reloaded);
    DOCK_CHECK(reloaded.mode==Independent&&reloaded.layout.shortcuts==personalDock.layout.shortcuts&&reloaded.layout.order.ids==personalDock.layout.order.ids);
    DOCK_CHECK(separatePins.change(w)&&personalDock.layout.shortcuts==standalone);
    DOCK_CHECK(localPins.change(w)&&pins==original);outputs::save(local);
    outputs::Profile stored;outputs::load(L"Screen3",stored);DOCK_CHECK(stored.localWidgets==local.localWidgets);
    for(auto& [name,s]:surfaces){
        Scope use(s.get());auto area=dockArea();
        if(outputs::local()){
            auto list=windowList();DOCK_CHECK(!list.empty()&&list.front().path==w.path);
        }
        for(int edge=0;edge<4;edge++){
            int saved=exchange(opt.dockEdge,edge);
            int width=px(344),height=px(405);
            auto pt=byDock(0,width,height);
            DOCK_CHECK(pt.x>=area.left&&pt.y>=area.top&&pt.x+width<=area.right&&pt.y+height<=area.bottom);
            opt.dockEdge=saved;
        }
    }
    personalDock.mode=Mirror;
    DOCK_CHECK(localPins.change(w)&&local.localWidgets.empty());
    log<<"PASS independent and local pin storage, 12 popup bounds, negative coordinates, 100/125/150 percent"<<endl;
    drawBar();
    cap::state.job=make_shared<capturePipe::Session>();auto session=cap::state.job;
    cap::state.ring=true;
    DOCK_CHECK(widgets::state(key)==L"Starting");
    cap::update("READY");DOCK_CHECK(widgets::state(key)==L"Buffering"&&!cap::canSave());
    cap::update("SPAN 15123");cap::update("STAT 16000 100 0 400");
    DOCK_CHECK(widgets::state(key)==L"Ready"&&cap::available()==L"15 s");
    DOCK_CHECK(lib::changeBoard(w)&&lib::changeBoard(w,-1)&&mirrorPins.change(w)&&mainPins.slot(w)>=0);
    auto savedBoard=center::serialize(center::book);
    center::Book reload;DOCK_CHECK(center::deserialize(savedBoard,reload)&&center::serialize(reload)==savedBoard);
    cap::click(100,197);DOCK_CHECK(session->take()=="SAVE"&&widgets::state(key)==L"Saving clip");
    cap::update("SAVING");cap::update("WRITTEN");cap::update("RECORDING");
    DOCK_CHECK(widgets::state(key)==L"Recording"&&cap::extra());
    DOCK_CHECK(mainPins.change(w)&&mirrorPins.slot(w)<0&&lib::changeBoard(w));
    DOCK_CHECK(opt.widgets.zone[38]&&pins==original&&cap::state.job==session&&session->take().empty());
    cap::stop();DOCK_CHECK(widgets::state(key)==L"Stopping");
    cap::state={};cap::state.error=cap::failure("ERROR ENCODER");DOCK_CHECK(widgets::state(key)==L"Error");
    cap::state={};DOCK_CHECK(widgets::state(key)==L"Off"&&!cap::active());
    log<<"PASS shared session, eight states, save action, removal isolation, mirror propagation and re-add"<<endl;
    click(CAPTUREBUTTON);
    DOCK_CHECK(panel==CAPTURE_VIEW&&popHeight==405&&!IsWindowVisible(pop)&&!cap::active());
    cap::click(100,150);DOCK_CHECK(cap::state.pending);
    hidePanel();DOCK_CHECK(!cap::state.pending);
    log<<"PASS hidden bar invocation and cancel on close"<<endl;
    center::book={};center::loaded=true;lib::boardIndex=0;
    DOCK_CHECK(lib::changeBoard(w));
    panel=CENTER;dockWidget=-1;
    centerClick(48,center::topY+25);
    DOCK_CHECK(panel==CAPTURE_VIEW&&dockWidget<0&&!cap::active());
    hidePanel();
    log<<"PASS board invocation"<<endl;
    {
        Scope use(surfaces.at(L"Screen3").get());
        DOCK_CHECK(items.empty());
        openWidget(key);DOCK_CHECK(panel==CAPTURE_VIEW&&!IsWindowVisible(pop));hidePanel();
        log<<"PASS popup fallback after last local item disappears"<<endl;
        DOCK_CHECK(localPins.change(w));rebuild(true);
        DOCK_CHECK(!items.empty()&&items.front().path==w.path);
        openWidget(key);
        DOCK_CHECK(panel==CAPTURE_VIEW&&panelOwner==dock&&dockWidget==key&&!IsWindowVisible(pop));
        RECT r{};DOCK_CHECK(GetWindowRect(pop,&r));
        auto bounds=dockArea();
        DOCK_CHECK(r.left>=bounds.left&&r.right<=bounds.right&&r.top>=bounds.top&&r.bottom<=bounds.bottom);
        hidePanel();
        DOCK_CHECK(localPins.change(w));rebuild(true);
    }
    DOCK_CHECK(!panelOwner&&!cap::active()&&!cap::state.pending);
    log<<"PASS hidden bar, board and 150 percent dock invocation, popup ownership and cancel on close"<<endl;
    // Repeat identical hidden-host work with only the three placements changing.
    ofstream result("placements.csv");result<<"placement,elapsed_ms,cpu_ms,private_bytes,working_bytes,handles"<<endl;
    center::book={};center::loaded=true;lib::boardIndex=0;barWidth=screenW;
    auto sample=[&](const char* label){
        drawBar();rebuild(true);
        for(auto& [name,s]:surfaces){Scope use(s.get());rebuild(true);}
        comp->WaitForCommitCompletion();pump(500);
        double start=motion::nowMs();auto before=cpu();pump(3000);
        double elapsed=motion::nowMs()-start,used=(cpu()-before)*.0001;
        PROCESS_MEMORY_COUNTERS_EX m{};DWORD handles=0;
        DOCK_CHECK(GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&m,sizeof m));
        DOCK_CHECK(GetProcessHandleCount(GetCurrentProcess(),&handles)&&!cap::active());
        result<<label<<','<<fixed<<elapsed<<','<<used<<','<<m.PrivateUsage<<','<<m.WorkingSetSize<<','<<handles<<endl;
    };
    opt.secondWidgets.zone[38]=0;
    sample("bar");
    DOCK_CHECK(lib::changeBoard(w)&&mainPins.change(w));sample("bar-board-dock");
    DOCK_CHECK(lib::changeBoard(w)&&mainPins.change(w));sample("bar-return");
    DOCK_CHECK(!cap::state.pending&&!cap::active());
    log<<"PASS idle samples, no helper"<<endl;
    settings.clear();
}
