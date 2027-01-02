#pragma once
namespace launcher::unified {
void driftLinks(){
    add(Drift,L"Dock",L"taskbar position reveal magnification hover pins",0xe7f4,L"",2);
    add(Drift,L"Desktop bar",L"widgets monitor layouts monitors secondary displays bar",0xe737,L"",1);
    add(Drift,L"Themes & gradients",L"themes gradients colours colors editor presets appearance",0xe790,L"",15,3950);
    add(Drift,L"Liquid Glass",L"glass transparency crystal rendering blur material",0xe81e,L"",15,liquid::modeId);
    add(Drift,L"Crosshair",L"reticle xhair overlay",0xe75c,L"",12,201);
    add(Drift,L"Shelf",L"stash file shelf drag drop",0xe8b7,L"",12,94);
    add(Drift,L"Media exclusions",L"exclude browser music player blocked apps",0xe8d6,L"",4,MediaExclusions);
    add(Drift,L"Startup",L"startup launch at sign in login",0xe7e8,L"",0,7);
    add(Drift,L"Calendar",L"clock meetings accounts events sync",0xe787,L"",3);
    add(Drift,L"Notifications",L"alerts banners sounds unread",0xea8f,L"",5);
    add(Drift,L"Search preferences",L"launcher category order web suggestions",0xe721,L"",11,searchPrefs::first);
    add(Drift,L"Drift settings",L"preferences general",0xe713,L"",0);
    add(Drift,L"Animation intensity",L"motion animation speed",0xe768,L"",15,2805);
    add(Drift,L"Reduce motion",L"animations accessibility",0xe768,L"",17,86);
    for(int i:navOrder){
        if(i==0||i==1||i==2||i==3||i==5)continue;
        Str aliases=settingsPath(i);
        if(i==16)aliases+=L" keyboard shortcuts hotkeys";
        add(Drift,pages[i],aliases,pageIcon[i],L"",i);
    }
}
void revealSetting(int target,int control){
    if(target==15)appearanceSection=0;
    if(target>=0&&target<pageCount&&control)
        sectionsUI::selected[target]=sectionsUI::index(target,control);
    navigatePrefs(target);
    if(!control||page!=target)return;
    buildRows();
    for(int i=0;i<int(::rows.size());i++)if(::rows[i].id==control){
        highlightRow=i;
        if(appearancePage::active())appearancePage::reveal=i;
        else{pageScroll=max(0,i-pageRows()/2);settingControl::focus=i;}
        if(preferencesWindow::window)SetTimer(preferencesWindow::window,2,1800,nullptr);
        if(!appearancePage::fixture)drawPanel();
        break;
    }
}
}
