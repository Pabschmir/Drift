#pragma once
// Inside dockReview. Exercise production layout, context swaps, preference IO
// and the close path on four simulated displays. No live shell or input hooks.
void startMonitors(){
    namespace sd=startDisplay;
    auto screens=displays::connected;
    DOCK_CHECK(screens.size()==4&&settings.empty()&&!bound&&!navigation::startMonitor);
    auto first=screens[0].handle;
    auto second=screens[1].handle;
    auto original=opt;
    int sizeBefore=appearance::launcherSize;
    int positions=0;
    for(auto& d:screens){
        RECT work=d.rect;
        work.left+=13;work.right-=21;work.top+=49;work.bottom-=27;
        for(int edge=0;edge<4;++edge)for(int size:{75,100,125,150})for(int i=0;i<6;++i){
            appearance::launcherSize=size;opt.startPosition=i;
            sd::current=sd::fit(d.rect,work,d.percent*.01f,edge,lround(56*d.percent*.01f));
            navigation::startMonitor=d.handle;
            DOCK_CHECK(abs(glass::popupScale()-d.percent*.01f)<.001f);
            int width=launcher::width(),height=launcher::height();
            int left=launcher::originX(width),top=launcher::originY(height);
            int right=left+sd::pixels(width),bottom=top+sd::pixels(height);
            auto& a=sd::current.area;
            DOCK_CHECK(left>=a.left&&top>=a.top&&right<=a.right&&bottom<=a.bottom);
            DOCK_CHECK(left>=work.left&&top>=work.top&&right<=work.right&&bottom<=work.bottom);
            DOCK_CHECK(width>=347&&height>0&&launcher::cols()>=4);
            DOCK_CHECK(i!=2||top==sd::current.top());
            DOCK_CHECK(i!=3||bottom==sd::current.bottom());
            DOCK_CHECK(i!=4||left==sd::current.left());
            DOCK_CHECK(i!=5||right==sd::current.right());
            ++positions;
        }
        sd::clear();
    }
    // Effective scale must shrink if even the minimum layout cannot fit.
    RECT small{-720,-480,0,0};
    sd::current=sd::fit(small,small,2.f,ABE_LEFT,112);
    DOCK_CHECK(sd::scale()<1.f&&sd::current.nativeScale==2.f);
    DOCK_CHECK(launcher::originX(launcher::width())+sd::pixels(launcher::width())<=0);
    DOCK_CHECK(launcher::originY(launcher::height())+sd::pixels(launcher::height())<=0);
    sd::clear();
    appearance::launcherSize=sizeBefore;opt=original;
    for(auto& [key,s]:surfaces){
        {
            Scope scoped(s->host);
            DOCK_CHECK(monitor()==s->monitor);
            auto target=sd::dockTarget(s->monitor,monitor(),first);
            Scope primaryContext(static_cast<Surface*>(nullptr));
            DOCK_CHECK(target==s->monitor&&monitor()==first);
            navigation::startMonitor=target;navigation::wasTucked=true;
            sd::current=sd::fit(s->screen,s->screen,1.25f,-1,0);
            DOCK_CHECK(sd::same(target)&&!sd::same(first));
            navigation::finish();
            DOCK_CHECK(!navigation::startMonitor&&!navigation::wasTucked&&!sd::current.scale);
        }
        DOCK_CHECK(!bound&&monitor()==first);
        DOCK_CHECK(sd::keyboard(sd::Primary,first,[&]{return second;},
           [&]{return sd::Window{second,true};},[&]{return second;})==first);
    }
    DOCK_CHECK(sd::dockTarget(second,first,first)==second); // main dock moved
    DOCK_CHECK(sd::dockTarget(first,second,first)==first);  // old cached handle
    DOCK_CHECK(sd::specific(screens,L"Screen2")==second);
    screens.erase(screens.begin()+1);
    DOCK_CHECK(!sd::specific(screens,L"Screen2"));
    auto reattached=displays::connected[1];reattached.handle=(HMONITOR)9;
    reattached.rect={-1080,-500,0,1420};reattached.percent=175;
    screens.push_back(reattached);
    DOCK_CHECK(sd::specific(screens,L"Screen2")==reattached.handle);
    sd::current=sd::fit(reattached.rect,reattached.rect,reattached.percent*.01f,ABE_TOP,95);
    DOCK_CHECK(sd::scale()==1.75f&&launcher::originX(launcher::width())<0);
    DOCK_CHECK(launcher::originY(launcher::height())>=-405);
    sd::clear();
    screens[1].key=reattached.key;
    DOCK_CHECK(!sd::specific(screens,L"Screen2")&&!sd::specific(screens,L""));

    settings=(filesystem::current_path()/L"start-monitor.ini").wstring();
    DOCK_CHECK(!PathFileExistsW(settings.c_str()));
    Options restored;restored.startKeyboard=sd::Active;restored.profile(false);
    DOCK_CHECK(restored.startKeyboard==sd::Primary&&restored.startScreen.empty());
    opt.startKeyboard=sd::Specific;opt.startScreen=L"Screen3";
    opt.profile(true);restored.profile(false);
    DOCK_CHECK(restored.startKeyboard==sd::Specific&&restored.startScreen==L"Screen3");
    DOCK_CHECK(DeleteFileW(settings.c_str()));settings.clear();
    int oldPage=page;page=11;buildRows();
    DOCK_CHECK(any_of(rows.begin(),rows.end(),[](auto& r){return r.id==StartSpecific&&r.value.find(L"Portrait")!=Str::npos;}));
    opt=original;opt.startKeyboard=sd::Primary;buildRows();
    DOCK_CHECK(any_of(rows.begin(),rows.end(),[](auto& r){return r.id==StartKeyboard&&r.value==L"Primary monitor";}));
    DOCK_CHECK(none_of(rows.begin(),rows.end(),[](auto& r){return r.id==StartSpecific;}));
    opt=original;page=oldPage;
    ofstream("start-monitor.txt")<<"PASS "<<positions<<" placements, four monitors, mixed DPI, negative X/Y, portrait, short work area, "
        <<"nested dock scopes, close and keyboard reset, reattachment, stored identity, Settings rows and legacy defaults\n";
}
