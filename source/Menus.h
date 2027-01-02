#include "Jump.h"
jumps::List jumpTasks;
void option(int id,Str name,bool selected=false,wchar_t glyph=0,Art image={}){
    int height=id?29:(name.empty()?9:23);
    commands.push_back({id,std::move(name),selected,commandHeight,glyph,std::move(image)});
    commandHeight+=height;
}
void separator(){option(0,L"");}
void newInstance(const Item& item){
    if(item.path==L"drift:settings"){if(!test)preferencesWindow::open();return;}
    if(!test&&item.path==L"drift:translate"){translation::open();return;}
    if(!test&&item.path==L"drift:notes"){sticky::create({});return;}
    if(test||item.kind!=APP||item.path.empty())return;
    auto actual=item.hwnd?windowExe(item.hwnd):item.path;
    auto exe=dockKey(actual);
    if(exe.ends_with(L"\\systemsettings.exe")){run(L"ms-settings:");return;}
    if(exe.ends_with(L"\\explorer.exe")||item.key.ends_with(L"\\explorer.exe")){
        wchar_t root[MAX_PATH]{};GetWindowsDirectoryW(root,MAX_PATH);
        ShellExecuteW(nullptr,L"open",(Str(root)+L"\\explorer.exe").c_str(),L"/n,::{20D04FE0-3AEA-1069-A2D8-08002B30309D}",nullptr,SW_SHOWNORMAL);return;
    }
    // Honor shortcut arguments and let each app apply its own single-instance policy.
    if(dockKey(item.path).ends_with(L".lnk")){run(item.path);return;}
    Str args;
    if(exe.ends_with(L"\\zen.exe")||exe.ends_with(L"\\firefox.exe"))args=L"-new-window about:blank";
    if(exe.ends_with(L"\\chrome.exe")||exe.ends_with(L"\\msedge.exe")||exe.ends_with(L"\\brave.exe"))args=L"--new-window";
    if(exe.ends_with(L"\\code.exe"))args=L"--new-window";
    if(!args.empty()){
        ShellExecuteW(nullptr,L"open",actual.c_str(),args.c_str(),nullptr,SW_SHOWNORMAL);return;
    }
    if(auto id=packageId(item.hwnd);!id.empty()){run(L"shell:AppsFolder\\"+id);return;}
    run(item.path);
}
void offerStart(){
    if(pins.size()<shelfui::maxPins&&find(pins.begin(),pins.end(),startTarget)==pins.end())
        option(35,L"Add Start menu",false,0xE710);
}
void dockActions(const Item& item){
    if(item.kind==APP&&!item.path.empty()&&!item.path.starts_with(L"drift:"))option(48,L"Edit icon…");
    if(outputs::local())return;
    if(item.pinned){option(38,L"Choose for this dock…");if(outputs::overrides().contains(item.path))option(39,L"Restore icon");}
    offerStart();if(pins.size()<shelfui::maxPins)option(37,L"Pin a widget…");
    if(item.pinned||pins.size()<shelfui::maxPins)option(11,item.pinned?L"Unpin from Drift":L"Pin to Drift");
    if(!folders.empty())option(12,L"Add to folder…");
    if(item.pinned)option(32,L"Add separator after");
    if(folders.size()<8)option(15,L"New app folder");
}
void appCommands(bool loading,MenuOrigin origin){
    const bool fromBar=origin==MenuOrigin::DesktopBar;
    resetCommands();
    const auto& item=menuItem;
    bool tasks=false,docs=false;
    if(loading)option(0,L"Checking app tasks…");
    for(int i=0;i<int(jumpTasks.size());i++){
        auto& t=jumpTasks[i];
        if(t.document&&!docs){if(tasks)separator();option(0,L"Recent");docs=true;}
        if(!t.document&&!tasks){option(0,L"Tasks");tasks=true;}
        option(500+i,t.title,false,t.glyph,t.image);
    }
    if(tasks||docs||loading)separator();
    auto icon=iconCache.find(appIconKey(item));
    Str name=item.name;
    if(item.windows.size()>1)name+=L" ("+to_wstring(item.windows.size())+L")";
    option(item.hwnd?20:23,name,false,0xE8A7,icon!=iconCache.end()?icon->second:Art{});
    if(item.hwnd){
        if(item.windows.size()>1)option(25,L"Show window previews");
        auto style=GetWindowLongPtrW(item.hwnd,GWL_STYLE);
        bool iconic=IsIconic(item.hwnd);
        if(!iconic&&(!fromBar||(style&WS_MINIMIZEBOX)))option(21,L"Minimize");
        if(fromBar){
            if(iconic||IsZoomed(item.hwnd))option(26,L"Restore");
            else if(style&WS_MAXIMIZEBOX)option(27,L"Maximize");
        }
        if((!fromBar||!item.path.empty())&&none_of(jumpTasks.begin(),jumpTasks.end(),[](auto& t){return lower(t.title)==L"open new window";}))
            option(23,L"Open new window");
    }
    if(item.hwnd&&!outputs::filtered())option(30,L"Windows Jump List");
    if(!item.path.empty())option(24,L"Show in Explorer");
    separator();
    if(!fromBar)dockActions(item);
    if(item.hwnd){
        if(!outputs::filtered()&&!item.key.ends_with(L"\\explorer.exe")&&!item.key.ends_with(L"\\systemsettings.exe")&&
           !item.key.ends_with(L"\\applicationframehost.exe"))option(29,L"End task…");
        option(22,item.windows.size()>1?L"Close front window":L"Close window");
        if(item.windows.size()>1)option(28,L"Close all windows");
    }
    finishCommands();
}
void menu(int index,int tool,MenuOrigin origin){
    hidePanel();resetCommands();menuTool=tool;menuItem={};jumpTasks.clear();
    unsigned generation=++menuSerial;
    GetCursorPos(&menuPoint);
    if(index>=int(items.size()))return;
    if(index>=0)menuItem=items[index];
    if(origin==MenuOrigin::DesktopBar){
        if(index<0||menuItem.kind!=APP||!matchesDockWindow(menuItem,titleWindow))return;
        menuItem.hwnd=titleWindow;
    }
    if(index>=0&&menuItem.path==L"drift:settings"){
        option(13,L"Show Settings");option(98,L"Close Settings");
        finishCommands();showPanel(COMMANDS);return;
    }
    if(index>=0&&menuItem.path==L"drift:translate"){
        option(13,L"Open Translate");
        if(!outputs::local()&&(menuItem.pinned||pins.size()<shelfui::maxPins))option(11,menuItem.pinned?L"Unpin from Drift":L"Pin to Drift");
        finishCommands();showPanel(COMMANDS);return;
    }
    if(index>=0&&menuItem.path==L"drift:notes"){
        option(13,L"Quick Notes library");option(98,L"New note");
        if(!outputs::local()&&(menuItem.pinned||pins.size()<shelfui::maxPins))option(11,menuItem.pinned?L"Unpin from Drift":L"Pin to Drift");
        finishCommands();showPanel(COMMANDS);return;
    }
    if(!outputs::local()&&origin==MenuOrigin::Dock&&index!=-2&&tool<0)offerStart();
    if(index<0&&tool<0){
        if(!plusui::undo.empty())option(71,L"Undo removal");
        option(72,L"File stash");option(73,L"Pin a screenshot");
    }
    if(index>=0&&widgetIndex(menuItem.path)>=0){
        option(13,L"Open "+menuItem.name);option(490,L"Manage widget…");
        if(!outputs::local())option(32,L"Add separator after");
        separator();option(outputs::local()?491:11,L"Unpin widget");
        finishCommands();showPanel(COMMANDS);return;
    }
    if(outputs::local()&&index<0){option(37,L"Pin a widget…");option(18,L"Dock settings");finishCommands();showPanel(COMMANDS);return;}
    if(!outputs::local()&&origin==MenuOrigin::Dock&&pins.size()<shelfui::maxPins&&index!=-2&&tool<0)option(37,L"Pin a widget…");
    if(index>=0&&menuItem.path==startTarget){
        option(36,L"Open Start");option(32,L"Add separator after");separator();option(11,L"Unpin Start");
        finishCommands();showPanel(COMMANDS);return;
    }
    if(index>=0&&menuItem.kind==APP){
        if(origin==MenuOrigin::Dock)if(auto w=preferredWindow(menuItem))menuItem.hwnd=w;
        menuPoint.y-=px(8);menuPoint.x-=px(146);
        appCommands(true,origin);showPanel(COMMANDS);
        // The shell may load handlers. Do that work outside drawing/input callbacks.
        background([to=bar,generation,origin,item=menuItem]{
            jumps::List list;
            try{list=jumps::collect(item);}catch(...){}
            post(to,[generation,origin,list=std::move(list)]{
                if(generation!=menuSerial||panel!=COMMANDS||closing)return;
                outputs::Scope context(outputs::panelOwner);
                jumpTasks=list;appCommands(false,origin);popHeight=0;drawPanel();
            });
        });
        return;
    }
    if(index>=0&&menuItem.kind==DIVIDER){
        if(menuItem.token>=0)option(33,L"Remove separator");
        else option(0,L"Running apps");
        option(32,L"Add separator");
        if(folders.size()<8)option(15,L"New app folder");
    }else if(index>=0&&menuItem.kind==BIN){
        option(13,L"Open Recycle Bin");option(14,L"Empty Recycle Bin…");
    }else if(index==-2){
        option(18,L"Settings");option(19,L"Task Manager");
        separator();option(5,L"Exit Drift      Ctrl+Alt+Shift+D");
    }else if(tool>=0){
        if(!validGroup(activeFolder))return;
        option(34,L"Rename shortcut…");
        option(10,L"Remove from "+folders[activeFolder].name);
    }else{
        if(index>=0&&menuItem.kind==FOLDER){
            if(!validGroup(menuItem.group))return;
            activeFolder=menuItem.group;
            option(32,L"Add separator after");
            option(16,L"Rename folder");option(17,L"Remove folder");
            if(folderApps().size()<12)option(2,L"Add app to "+folders[activeFolder].name);
            separator();
        }
        if(folders.size()<8)option(15,L"New app folder");
        if(index<0)option(32,L"Add separator");

        if(pins.size()<shelfui::maxPins)option(1,L"Pin an app…");
        if(index<0&&validGroup(activeFolder)&&folderApps().size()<12)option(2,L"Add app to "+folders[activeFolder].name);
        if(commands.empty())return;
    }
    finishCommands();showPanel(COMMANDS);
}
