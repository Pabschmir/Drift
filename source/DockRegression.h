#pragma once
// Included inside dockReview. Only hidden synthetic Drift windows exist here.
void regression(const vector<HWND>& windows){
    auto& s=*surfaces.at(L"Screen2");
    auto& p=*s.profile;
    auto original=pins;
    auto mainItems=items;
    auto first=windows.front();
    auto screen=s.monitor;
    auto other=(HMONITOR)1;
    auto originalInventory=inventory;
    auto switchTo=[&](int mode){
        p.mode=mode;
        s.configure(displays::connected[1],displays::connected[1].rect);
    };
    switchTo(Mirror);
    {
        Scope scoped(s.host);
        DOCK_CHECK(bound==&s&&windowList()==mainItems);
        DOCK_CHECK(placeDockPin(L"drift:power",0));
    }
    DOCK_CHECK(pins.size()==original.size()+1&&shelfOrder.ids.front()==int(original.size()));
    switchTo(Local);
    {
        Scope scoped(s.host);
        auto here=windowList();
        DOCK_CHECK(here.size()==3&&here[0].windows.size()==2&&!here[0].owns(first));
        DOCK_CHECK(!placeDockPin(L"drift:weather",0));
        locations[first].output=screen;
        DOCK_CHECK(windowList().front().windows.size()==3);
        for(auto& [w,loc]:locations)loc.output=other;
        DOCK_CHECK(windowList().empty());rebuild(true);
        DOCK_CHECK(items.empty()&&shelfWidth>0);
        locations[first].output=screen;
        inventory.clear();DOCK_CHECK(windowList().empty());
        inventory=originalInventory;DOCK_CHECK(windowList().size()==1);
    }
    switchTo(Independent);
    p.match=false;p.look.mag=137;p.look.size=95;p.look.icon=91;p.look.gradient=2;
    p.look.glass=1;p.look.material=personal::Frost;p.look.tint=0x314261;
    auto shared=pins;auto order=shelfOrder.ids;
    {
        Scope scoped(s.host);
        DOCK_CHECK(placeDockPin(L"drift:weather",1));
        DOCK_CHECK(shelfOrder.separate(1));
        folders[0].name=L"Workspace Ω";folders[0].aliases[folders[0].apps.front()]=L"Preview";
        overrides()[pins.front()]=L"example.png";
        DOCK_CHECK(windowList().size()==pins.size()+3);
        p.running=Here;auto here=windowList();
        DOCK_CHECK(count_if(here.begin(),here.end(),[](auto& a){return a.hwnd!=nullptr;})==1);
        p.running=Everywhere;auto all=windowList();
        DOCK_CHECK(count_if(all.begin(),all.end(),[](auto& a){return a.hwnd!=nullptr;})==4);
        Scope nested(bar);DOCK_CHECK(!bound&&pins==shared);
    }
    DOCK_CHECK(pins==shared&&order==shelfOrder.ids&&mainProfile.icons.empty());
    for(int j=0;j<90;++j){
        switchTo(j%3);Scope scoped(s.host);
        DOCK_CHECK(zoom==137&&opt.dockSize==95);
        if(separate())DOCK_CHECK(folders[0].name==L"Workspace Ω"&&pins.size()==4);
        else DOCK_CHECK(pins==shared);
    }
    for(auto& d:displays::connected){
        for(int edge=0;edge<4;++edge)for(int align=0;align<3;++align){
            p.edge=edge;p.alignment=align;s.configure(d,d.rect);
            Scope scoped(s.host);
            auto r=dockBounds(380);
            DOCK_CHECK(r.left>=d.rect.left&&r.top>=d.rect.top&&r.right<=d.rect.right&&r.bottom<=d.rect.bottom);
            auto pt=byDock(dxp(130),px(344),px(220));
            DOCK_CHECK(pt.x>=d.rect.left&&pt.y>=d.rect.top&&pt.x+px(344)<=d.rect.right&&pt.y+px(220)<=d.rect.bottom);
            DOCK_CHECK(dxp(100)==lroundf(d.percent*.95f));
        }
    }
    auto before=settings;
    settings=(filesystem::current_path()/L"dock-regression.ini").wstring();
    DOCK_CHECK(!PathFileExistsW(settings.c_str()));
    {
        ofstream file("dock-regression.ini",ios::binary);
        wstring initial=L"\ufeff[Layout]\r\nZoom=146\r\n[Future]\r\nSentinel=42\r\n";
        file.write((const char*)initial.data(),initial.size()*sizeof(wchar_t));
    }
    Profile fresh;
    load(primaryKey,fresh);DOCK_CHECK(fresh.enabled&&fresh.reveal&&fresh.hide);
    load(L"Screen404",fresh);DOCK_CHECK(!fresh.enabled&&fresh.match&&fresh.mode==Mirror);
    p.mode=Independent;p.running=Here;save(p);DOCK_CHECK(!writeError);
    Profile restored;load(s.key,restored);
    DOCK_CHECK(restored.mode==Independent&&restored.running==Here&&restored.layout.shortcuts==p.layout.shortcuts);
    DOCK_CHECK(restored.look.tint==p.look.tint&&restored.look.gradient==2&&restored.icons==p.icons);
    DOCK_CHECK(restored.layout.groups[0].name==p.layout.groups[0].name&&restored.layout.groups[0].aliases==p.layout.groups[0].aliases);
    DOCK_CHECK(restored.layout.order.ids==p.layout.order.ids);
    DOCK_CHECK(GetPrivateProfileIntW(L"Future",L"Sentinel",0,settings.c_str())==42);
    DOCK_CHECK(GetPrivateProfileIntW(L"Layout",L"Zoom",0,settings.c_str())==146);
    // Delete the sole independent folder, then reload its profile. The
    // shared layout must still have its own Tools folder and pins.
    s.configure(displays::connected[1],displays::connected[1].rect);
    {
        Scope scoped(s.host);
        DOCK_CHECK(removeDockFolder(0)&&folders.empty()&&!validGroup(0));
        rebuild(true);
        DOCK_CHECK(none_of(items.begin(),items.end(),[](auto& item){return item.kind==FOLDER;}));
    }
    save(p);DOCK_CHECK(!writeError);
    Profile empty;load(s.key,empty);
    DOCK_CHECK(empty.layout.groups.empty()&&empty.layout.shortcuts==restored.layout.shortcuts);
    DOCK_CHECK(empty.layout.order.ids==p.layout.order.ids&&empty.icons==p.icons);
    DOCK_CHECK(folders.size()==1&&folders.front().name==L"Tools"&&pins==shared);
    wchar_t title[32]{};
    DOCK_CHECK(!GetPrivateProfileStringW(section(s.key).c_str(),L"Group0.Title",L"",title,32,settings.c_str()));
    DOCK_CHECK(DeleteFileW(settings.c_str()));settings=before;
    auto display=displays::connected[1];
    s.configure(display,display.rect);
    navigation::games[screen]={};
    DOCK_CHECK(covered(s)&&!navigation::hidden(other));
    navigation::startMonitor=screen;DOCK_CHECK(!covered(s));
    navigation::startMonitor=nullptr;DOCK_CHECK(covered(s));
    navigation::games.clear();
    auto retired=s.host;closeAll();
    DOCK_CHECK(surfaces.empty()&&!IsWindow(retired)&&profiles.at(display.key).layout.shortcuts==restored.layout.shortcuts);
    ofstream("dock-regression.txt")<<"PASS independent last-folder removal and reload, mirror pin, independent edits, folder alias and icon round trip, local window membership and close/reopen, 90 mode switches, 48 geometry combinations, fullscreen override, profile retention and resource release\n";
}
