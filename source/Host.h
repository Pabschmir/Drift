#include "Drag.h"
UINT taskbarCreated=0;
HANDLE once;
void pickTarget(int target){
    if(test||inMenu||target< -1||(target>=0&&!validGroup(target)))return;
    Str file=chooseFile(L"Choose an app",L"Apps and shortcuts\0*.exe;*.lnk\0\0");
    if(file.empty())return;
    // Reacquire by index after the dialog's nested message loop. Do not retain
    // vector references or destroy sprites in the initiating mouse callback.
    auto owner=dock;
    post(bar,[target,file,owner]{
        outputs::Scope scope(owner);
        if(owner!=dock||outputs::local())return;
        if(target>=0&&!validGroup(target))return;
        if(ui::putShortcut(target<0?pins:folders[target].apps,dockTarget(file),target<0?shelfui::maxPins:12)){
            persist();rebuild(true);dockSides();
        }
        if(target>=0&&panel==TOOLS)drawPanel();
        if(target>=0&&panel==NONE){activeFolder=target;reveal();showPanel(TOOLS);}
    });
}
void position();
#include "Menus.h"
#include "IslandEvents.h"
#include "DockDrop.h"
#include "DesktopTools.h"
#include "IconManager.h"
#include "Updater.h"
#include "ExperienceSettings.h"
#include "DesktopProfiles.h"
#include "Console.h"
#include "Desk.h"
#include "Workspace.h"
void dispatch(int id){
    Item item=menuItem;int tool=menuTool;++menuSerial;hidePanel();
    if(item.path==L"drift:settings"){
        if(id==13)preferencesWindow::open();else if(id==98)preferencesWindow::close();
        return;
    }
    if(item.path==L"drift:translate"&&id==13){translation::open();return;}
    if(item.path==L"drift:notes"&&id!=11){
        if(id==98)sticky::create({});else if(id==13)sticky::open();
        return;
    }
    if(id==71){plusui::undoLast();return;}
    if(id==72){floating::open(SHELFVIEW);return;}
    if(id==73){utility::scan::begin(true);return;}
    if(id>=500){
        if(id-500<int(jumpTasks.size()))jumps::invoke(jumpTasks[id-500],item);
        return;
    }
    if(id==48){iconManager::edit(item.path,item.name);return;}
    if((id==38||id==39)&&item.pinned&&!outputs::local()){
        if(id==38){
            auto file=chooseFile(L"Choose a dock icon",L"Images\0*.png;*.jpg;*.jpeg;*.bmp;*.ico\0\0");
            if(file.empty()||PathIsUNCW(file.c_str()))return;
            auto image=readStartArt(file);
            if(!image){utility::tell(L"Choose a readable local image.");return;}
            outputs::art[file]=image;outputs::overrides()[item.path]=file;
        }else outputs::overrides().erase(item.path);
        outputs::save(outputs::separate()?*outputs::current:outputs::mainProfile);
        completeDockEdit();return;
    }
    if(id==37||id==490){widgets::manage(id==37?-1:widgetIndex(item.path),true);return;}
    if(id==491&&outputs::local()){
        int i=widgetIndex(item.path);if(i<0)return;
        erase(outputs::current->localWidgets,widgetPins[i].barId);
        outputs::save(*outputs::current);rebuild(true);return;
    }
    if(id==35){if(placeDockPin(startTarget,0))completeDockEdit();return;}
    if(id==36){showDockStart();return;}
    if(id==32||id==33){
        if(id==32){
            int at=item.token<0?int(shelfOrder.ids.size()):shelfOrder.index(item.token)+1;
            if(!shelfOrder.separate(at))return;
        }else if(item.kind==DIVIDER&&item.token>=shelfui::Order::divider)shelfOrder.remove(item.token);
        completeDockEdit();return;
    }
    if(id==30){
        background([item,to=bar]{
            bool shown=false;try{shown=jumps::shellMenu(item);}catch(...){}
            if(!shown)post(to,[]{
                if(!closing)MessageBoxW(bar,L"Explorer did not expose this app's taskbar menu. Available app tasks are shown directly in Drift.",L"Windows Jump List",MB_OK|MB_ICONINFORMATION);
            });
        });
        return;
    }
    if(id==28){
        for(HWND w:item.windows)if(matchesDockWindow(item,w))PostMessageW(w,WM_CLOSE,0,0);
        return;
    }
    if(id==29){
        if(test||!matchesDockWindow(item,item.hwnd))return;
        Str msg=L"End the active task for "+item.name+L"? Unsaved work in this app could be lost.";
        if(MessageBoxW(bar,msg.c_str(),L"End task",MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)==IDYES&&matchesDockWindow(item,item.hwnd))
        {
            using EndFn=BOOL(WINAPI*)(HWND,BOOL,BOOL);
            auto fn=(EndFn)GetProcAddress(GetModuleHandleW(L"user32.dll"),"EndTask");
            if(!fn||!fn(item.hwnd,FALSE,TRUE))MessageBoxW(bar,L"Windows could not end this task.",L"Drift",MB_OK);
        }
        return;
    }
    if(id==25){if(preview){outputs::previewOwner=dock;peek.app=item;mediaForPreview();previewAnchor=dockSpace()/2;showCards(0);SetTimer(bar,49,1800,nullptr);}return;}
    if(id==18){
        if(outputs::extra())for(auto& d:displays::connected)if(d.handle==outputs::monitor())dockUI::selection=d.key;
        openPrefs(outputs::extra()?2:0);return;
    }
    if(id==19){run(sysFile(L"Taskmgr.exe"));return;}
    if((id>=20&&id<=24)||id==26||id==27){
        if(id==23){newInstance(item);return;}
        if(id==24){
            auto args=packageTarget(item.path)?Str(L"shell:AppsFolder"):L"/select,\""+item.path+L"\"";
            ShellExecuteW(nullptr,L"open",L"explorer.exe",args.c_str(),nullptr,SW_SHOWNORMAL);
        }
        if(!matchesDockWindow(item,item.hwnd))return;
        if(id==20)focusDockWindow(item.hwnd);
        if(id==21)ShowWindowAsync(item.hwnd,SW_MINIMIZE);
        if(id==26)ShowWindowAsync(item.hwnd,SW_RESTORE);
        if(id==27)ShowWindowAsync(item.hwnd,SW_MAXIMIZE);
        if(id==22)PostMessageW(item.hwnd,WM_CLOSE,0,0);
        return;
    }
    if(id==13){launch(item);return;}
    if(id==14){
        if(test||item.kind!=BIN)return;
        inMenu=true;
        HRESULT status=SHEmptyRecycleBinW(bar,nullptr,0);
        inMenu=false;
        if(FAILED(status)&&status!=HRESULT_FROM_WIN32(ERROR_CANCELLED)&&status!=E_ABORT)
            MessageBoxW(bar,L"The bin may be empty or Windows could not complete the operation.",L"Drift",MB_OK|MB_ICONINFORMATION);
        refreshBin();return;
    }
    if(id==15||id==16){nameFolder(id==16);return;}
    if(id==17){
        if(item.kind!=FOLDER||!validGroup(item.group)||folders[item.group].name!=item.name)return;
        Str prompt=L"Remove “"+item.name+L"” from the dock? Apps and files will stay on your PC.";
        inMenu=true;
        int answer=MessageBoxW(dock,prompt.c_str(),L"Remove folder",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION);
        inMenu=false;
        if(answer==IDYES&&validGroup(item.group)&&folders[item.group].name==item.name&&removeDockFolder(item.group))
            completeDockEdit();
        return;
    }
    if(id==5){PostMessage(bar,WM_CLOSE,0,0);return;}
    if(id==1||id==2){pickTarget(id==1?-1:activeFolder);return;}
    if(id==3)centerClock=!centerClock;
    if((id==10||id==34)&&validGroup(activeFolder)&&tool>=0&&tool<int(folderApps().size())){
        auto& tools=folders[activeFolder].apps;
        auto path=tools[tool];
        if(id==34){
            NameDialog data{shortcutName(tool),true,L"Rename shortcut"};
            if(inputName(data)){
                auto& names=folders[activeFolder].aliases;
                if(data.text==dockName(path))names.erase(path);else names[path]=data.text;
                persist();
            }
            reveal();showPanel(TOOLS);return;
        }
        folders[activeFolder].aliases.erase(path);tools.erase(tools.begin()+tool);
    }
    if(id==11){
        if(item.pinned){
            for(int i=int(pins.size())-1;i>=0;--i)if(pinKey(pins[i])==item.key){
                auto path=pins[i];int at=shelfOrder.index(i);
                // Undo always targets the layout that lost the pin, even
                // after the user changes modes or disconnects its display.
                auto layout=outputs::separate()?outputs::current:nullptr;
                plusui::push([path,at,layout]{
                    outputs::Scope primary(static_cast<outputs::Surface*>(nullptr));
                    if(!layout){if(placeDockPin(path,at))completeDockEdit();return;}
                    auto& saved=layout->layout;
                    if(saved.shortcuts.size()>=shelfui::maxPins||find(saved.shortcuts.begin(),saved.shortcuts.end(),path)!=saved.shortcuts.end())return;
                    saved.order.place(int(saved.shortcuts.size()),at);saved.shortcuts.push_back(path);
                    outputs::save(*layout);outputs::changed();
                });
                shelfOrder.remove(i);pins.erase(pins.begin()+i);
            }
        }else if(pins.size()<shelfui::maxPins)pins.push_back(item.path);
    }
    if(id==12){
        resetCommands();
        for(int i=0;i<(int)folders.size();i++){
            auto& apps=folders[i].apps;
            if(apps.size()<12&&find(apps.begin(),apps.end(),item.path)==apps.end()){
                commands.push_back({40+i,folders[i].name,false,commandHeight});commandHeight+=29;
            }
        }
        if(commands.empty()){MessageBoxW(bar,L"All folders are full or already contain this app.",L"Drift",MB_OK);return;}
        finishCommands();showPanel(COMMANDS);return;
    }
    if(id>=40&&id<40+(int)folders.size()){activeFolder=id-40;ui::putShortcut(folders[activeFolder].apps,item.path);}
    if(id>=100)zoom=id;
    if(id){persist();position();}
    PostMessage(bar,REFRESH,0,0);
}
void removeBar(){
    if(test)return;
    appbars::refresh();
    appbars::mainBar.release(bar);
    if(appbars::mainBar.removing)appbars::schedule();
}
HRGN islandRegion(int height){
    auto result=CreateRectRgn(0,0,0,0);
    auto row=CreateRectRgn(0,0,0,0);
    for(auto s:islands::current().part)if(s.height){
        int top=bx(s.top),h=min(height-top,bx(s.height));
        for(int y=0;y<h;y++){
            float t=(y+.5f)/h,m=s.inset(s.bottom?1-t:t);
            SetRectRgn(row,bx(s.left+m),top+y,bx(s.left+s.width-m),top+y+1);
            CombineRgn(result,result,row,RGN_OR);
        }
    }
    DeleteObject(row);return result;
}
void barMask(int height){
    if(minimalBar()&&!style13::expanded){
        auto mask=CreateRectRgn(bx(barWidth/2-62),0,bx(barWidth/2+62),max(4,bx(7)));
        if(!SetWindowRgn(bar,mask,TRUE))DeleteObject(mask);
        return;
    }
    if(islandActive()){
        auto mask=islandRegion(height);
        if(!SetWindowRgn(bar,mask,FALSE))DeleteObject(mask);
    }else SetWindowRgn(bar,nullptr,FALSE);
}
void updateNotches(){
    static islands::Set previous{};static float previousScale=0;
    notch::update();
    auto signature=islands::current();
    if(previous!=signature||previousScale!=dpi*barFactor()){previousScale=dpi*barFactor();previous=signature;barMask(barHeightPx());syncGlass();}
}
void hoverNotch(int x){
    if(!islandActive()||!notch::split()||minimalBar())return;
    int i=0;
    for(auto [left,width]:islandParts()){
        if(design::visibility[i]==1){
            if(x>=left&&x<left+width){
                KillTimer(bar,161+i);
                if(!notch::expanded[i]){notch::expanded[i]=true;drawBar();}
            }else if(notch::expanded[i])SetTimer(bar,161+i,design::hideDelay,nullptr);
        }
        i++;
    }
}
void revealIsland(bool open){
    if(!minimalBar()||style13::expanded==open)return;
    style13::expanded=open;
    barMask(barHeightPx());syncGlass();
    if(open&&motion::enabled){
        Ptr<IDCompositionScaleTransform> zoom;check(comp->CreateScaleTransform(&zoom));
        zoom->SetCenterX(screenW*.5f);zoom->SetCenterY(0.f);
        zoom->SetScaleX(tween(.2f,1,.32f).Get());zoom->SetScaleY(tween(.14f,1,.28f).Get());
        strip.visual->SetTransform(zoom.Get());
    }else strip.visual->SetTransform(D2D1::Matrix3x2F::Identity());
    drawBar();
}
HMONITOR dockMonitor(){
    return dockScreen::secondary?MonitorFromRect(&dockScreen::physical,MONITOR_DEFAULTTONEAREST):navigation::primary();
}
void applyCoverage(){
    navigation::sample();
    bool full=navigation::hidden(navigation::primary());
    if(full!=fullscreen){
        fullscreen=full;if(full)closeToast();drawBar();
    }
    if(full==bool(IsWindowVisible(bar)))ShowWindow(bar,full?SW_HIDE:SW_SHOWNOACTIVATE);
    companion::visibility();
    auto& profile=outputs::mainProfile;
    bool covered=!profile.enabled||navigation::hidden(dockMonitor(),profile.hide,profile.reveal);
    if(covered!=dockFullscreen){
        if(covered&&outputs::previewOwner==dock)hidePreview();
        dockFullscreen=covered;resetEdge();
    }
}
bool beginStart(HMONITOR target){
    // Resolve geometry after closing the old panel. Its focus, DPI and dock
    // binding must not influence this request, even during a topology change.
    MONITORINFO mi{sizeof mi};
    if(!target||!GetMonitorInfoW(target,&mi)||IsRectEmpty(&mi.rcMonitor)){
        target=navigation::primary();
        if(!target||!GetMonitorInfoW(target,&mi)||IsRectEmpty(&mi.rcMonitor))return false;
    }
    bool primary=(mi.dwFlags&MONITORINFOF_PRIMARY)!=0;
    bool second=!primary&&target==companion::display&&EqualRect(&mi.rcMonitor,&companion::monitor);
    RECT work=mi.rcWork,overlap{};
    if(primary&&mi.rcMonitor.right==screenW&&mi.rcMonitor.bottom==screenH&&
       IntersectRect(&overlap,&work,&desktopArea))work=overlap;
    if(second&&!IsRectEmpty(&companion::bounds)){
        auto b=companion::bounds;
        if(companion::edge==ABE_LEFT)work.left=max(work.left,b.right);
        if(companion::edge==ABE_RIGHT)work.right=min(work.right,b.left);
        if(companion::edge==ABE_TOP)work.top=max(work.top,b.bottom);
        if(companion::edge==ABE_BOTTOM)work.bottom=min(work.bottom,b.top);
    }
    auto units=displays::scaleOf(target,dpi);
    int edge=-1,inset=0;
    if(target==dockMonitor()&&outputs::mainProfile.enabled){
        edge=opt.dockEdge;inset=dxp(56);
    }else for(auto& d:displays::connected)if(d.handle==target&&!d.key.empty()){
        auto it=outputs::profiles.find(d.key);
        if(it!=outputs::profiles.end()&&it->second.enabled){
            auto& p=it->second;
            edge=p.edge;inset=lround(56*units*(p.match?opt.dockSize:p.look.size)*.01f);
        }
        break;
    }
    startDisplay::current=startDisplay::fit(mi.rcMonitor,work,units,edge,inset);
    navigation::startMonitor=target;
    navigation::wasTucked=tucked;
    applyCoverage();
    outputs::start(true);
    if(second||primary)navigation::raise(second?companion::window:bar);
    if(navigation::startMonitor==dockMonitor()&&outputs::mainProfile.enabled&&outputs::mainProfile.reveal){
        if(tucked)reveal();
        navigation::raise(dock);
    }
    return true;
}
void navigation::finish(){
    bool restore=wasTucked&&startMonitor==dockMonitor()&&autoDock;
    outputs::Scope primaryContext(static_cast<outputs::Surface*>(nullptr));
    startDisplay::clear();
    if(test||closing)return;
    applyCoverage();
    outputs::start(false);
    if(restore&&!dockFullscreen){
        KillTimer(dock,10);tucked=true;ShowWindow(dock,SW_HIDE);dockSides();syncGlass();
    }
    PostMessage(bar,REFRESH,0,0);
}
void showStartOn(HMONITOR target){
    outputs::Scope primary(static_cast<outputs::Surface*>(nullptr));
    showPanel(START_APPS,-1,false,target);
}
void showStart(){
    if(panel==START_APPS&&opt.startKeyboard==startDisplay::Active&&GetForegroundWindow()==pop){
        hidePanel();return;
    }
    showStartOn(startDisplay::keyboard());
}
void showDockStart(){
    // Read the actual clicked HWND before restoring the main output scope.
    // The main dock can itself be assigned to a non-primary display.
    auto window=dock?MonitorFromWindow(dock,MONITOR_DEFAULTTONULL):nullptr;
    showStartOn(startDisplay::dockTarget(window,outputs::monitor(),navigation::primary()));
}
void position(){
    if(outputs::leases){if(!closing)SetTimer(bar,4,180,nullptr);return;}
    if(placing||closing||inMenu)return;
    placing=true;bool keep=panel==TOOLS||panel==BT_LIST||panel==WIFI_LIST||panel==CENTER||panel==MIX||panel==PREFS;
    if(!keep)hidePanel();
    if(displays::refresh()){
        if(dockPress.down)dockDrag(true,true);
        if(outputs::panelOwner)hidePanel();
        hidePreview();outputs::previewOwner=nullptr;
        if(activeSlider>=dockUI::Size&&activeSlider<dockUI::End){
            activeSlider=0;
            if(GetCapture()==preferencesWindow::window)ReleaseCapture();
        }
        if(press.owner)endDrop(true);
        displayUI::changed();
        if(companion::opened)hidePanel();
    }
    if(!test){outputs::discover();outputs::alignDock=outputs::mainProfile.alignment;}
    screenW=GetSystemMetrics(SM_CXSCREEN);screenH=GetSystemMetrics(SM_CYSCREEN);
    dpi=GetDpiForSystem()/96.f;
    if(!test&&!displays::connected.empty())dpi=displays::connected.front().percent*.01f;

    const bool line=!test&&style13::minimal&&opt.barEdge==ABE_TOP&&screenW>=bx(550);
    const int thickness=line?max(4,bx(6)):barHeightPx();
    RECT screen{0,0,screenW,screenH};
    const auto previous=appbars::generation;
    if(!test)appbars::refresh();
    RECT bounds=test?appbars::stripRect(screen,opt.barEdge,thickness):
        appbars::mainBar.place(bar,screen,opt.barEdge,thickness);
    desktopArea={0,0,screenW,screenH};
    if(opt.barEdge==ABE_TOP)desktopArea.top=bounds.bottom;
    if(opt.barEdge==ABE_BOTTOM)desktopArea.bottom=bounds.top;
    if(opt.barEdge==ABE_LEFT)desktopArea.left=bounds.right;
    if(opt.barEdge==ABE_RIGHT)desktopArea.right=bounds.left;
    top=line?bounds.top:desktopArea.top-barHeightPx();bottom=desktopArea.bottom;
    int width=bounds.right-bounds.left,height=line?barHeightPx():bounds.bottom-bounds.top;
    barWidth=ceil((barSide()?height:width)/(dpi*barFactor()));
    if(!SetWindowPos(bar,HWND_TOPMOST,bounds.left,bounds.top,width,height,SWP_NOACTIVATE))
        appbars::mainBar.placed=false;
    barMask(height);
    companion::place();dockScreen::refresh(companion::display,companion::bounds);
    dockDpiRatio=1;
    if(dockScreen::secondary)for(auto& d:displays::connected)if(d.handle==dockMonitor())dockDpiRatio=d.percent*.01f/dpi;
    if(!test){
        navigation::sample();
        fullscreen=navigation::hidden(navigation::primary());
        auto& p=outputs::mainProfile;
        dockFullscreen=!p.enabled||navigation::hidden(dockMonitor(),p.hide,p.reveal);
        ShowWindow(bar,fullscreen?SW_HIDE:SW_SHOWNOACTIVATE);
        companion::visibility();
    }
    syncGlass();
    if(!test){
        bool recovering=appbars::attempts||previous!=appbars::generation;
        if(!appbars::finish()){
            if(replaceBar)restoreShell();
        }else if(recovering&&wantTaskbar&&!replaceBar){
            retryTaskbar();
        }
        if(recovering&&appbars::settled()){trayShellChanged();if(previous)scanTray();}
    }
    if(!replaceBar&&opt.barEdge!=ABE_BOTTOM){
        // Registration and restoration can both change rcWork during position().
        RECT work=screen;
        SystemParametersInfo(SPI_GETWORKAREA,0,&work,0);
        bottom=desktopArea.bottom=nativeDockBottom(screenH,work.bottom,wantTaskbar,lowDock,px(54));
    }
    drawBar();rebuild(true);resetEdge();outputs::reconcile();if(keep){popHeight=0;drawPanel();}placing=false;
}
void refresh(){
    if(test||closing||inMenu)return;
    applyCoverage();
    bool full=fullscreen;
    if(!dockFullscreen){
        if(!tucked&&!IsWindowVisible(dock))ShowWindow(dock,SW_SHOWNOACTIVATE);
        rebuild();
    }else if(outputs::hasExtras())outputs::scan();
    outputs::refreshAll();
    if(!full)refreshTitle();
    dockSides();
    if(dockFullscreen)ShowWindow(edge,SW_HIDE);else if(IsWindowVisible(dock)&&tucked)ShowWindow(dock,SW_HIDE);
    if(!dockFullscreen&&autoDock&&!IsWindowVisible(edge))resetEdge();
    if(!dockFullscreen&&autoDock&&tucked&&wantTaskbar&&!replaceBar){
        POINT pt{};RECT r{};
        if(GetCursorPos(&pt)&&GetWindowRect(edge,&r)&&PtInRect(&r,pt)&&WindowFromPoint(pt)!=edge){
            // Respect the native taskbar gap, including when Explorer is topmost.
            const int d=max(1,MulDiv(appearance::sensitivity,int(GetDpiForWindow(dock)),96));
            if(opt.dockEdge!=ABE_BOTTOM||pt.y<r.top+d||pt.y>=r.bottom-d)reveal();
        }
    }
}
void CALLBACK windowEvent(HWINEVENTHOOK,DWORD event,HWND w,LONG object,LONG,DWORD,DWORD time){
    if(event==EVENT_OBJECT_DESTROY&&object==OBJID_WINDOW&&w&&!closing){
        if(adjustedTray.window==w){adjustedTray={};KillTimer(bar,46);}
        if(w==trayPopup.owner.window)trayPopup={};
        if(w==appbars::current.task||w==appbars::current.desktop)cancelTrayWork();
    }
    if(event==EVENT_OBJECT_DESTROY&&object==OBJID_WINDOW&&w&&!closing&&
       (w==appbars::current.task||w==appbars::current.desktop))SetTimer(bar,4,150,nullptr);
    if(event==EVENT_OBJECT_HIDE&&object==OBJID_WINDOW&&w&&w==adjustedTray.window&&!IsWindowVisible(w))restoreOverflow();
    if(w&&object==OBJID_WINDOW&&event==EVENT_OBJECT_SHOW){
        hideDuplicate(w);positionTrayPopup(w,time);
        // A late shell can miss both the broadcast and the bounded placement retries.
        if(!appbars::available&&!closing&&w!=bar){
            wchar_t name[48]{};
            if(GetClassNameW(w,name,48)&&!wcscmp(name,L"Shell_TrayWnd")&&appbars::owner(w)==appbars::owner(GetShellWindow()))
                SetTimer(bar,4,150,nullptr);
        }
    }
    if(event==EVENT_OBJECT_LOCATIONCHANGE){
        if(!w||object!=OBJID_WINDOW||closing)return;
        auto i=outputs::locations.find(w);
        if(i==outputs::locations.end())return;
        auto screen=MonitorFromWindow(w,MONITOR_DEFAULTTONULL);
        if(screen!=i->second.output||w==GetForegroundWindow())SetTimer(bar,3,90,nullptr);
        return;
    }
    if(w&&event==EVENT_SYSTEM_FOREGROUND)shelfui::remember(recentWindows,w);
    if(event==EVENT_OBJECT_DESTROY&&object==OBJID_WINDOW){
        erase(recentWindows,w);
        if(erase_if(navigation::games,[&](const auto& g){return g.second.window==w;}))PostMessage(bar,REFRESH,0,0);
    }
    if(event==EVENT_OBJECT_NAMECHANGE&&w&&w==titleWindow&&object==OBJID_WINDOW&&opt.visible(ui::Foreground))SetTimer(bar,52,115,nullptr);
    if(event==EVENT_OBJECT_NAMECHANGE&&w&&w==spotifyWindow&&object==OBJID_WINDOW){PostMessage(bar,SONG,0,0);return;}
    if(w&&object==OBJID_WINDOW&&(event==EVENT_SYSTEM_FOREGROUND||event==EVENT_OBJECT_SHOW||event==EVENT_OBJECT_HIDE||event==EVENT_OBJECT_DESTROY)){
        if(event!=EVENT_SYSTEM_FOREGROUND&&GetAncestor(w,GA_ROOT)!=w&&event!=EVENT_OBJECT_DESTROY)return;
        if(event==EVENT_OBJECT_DESTROY&&!outputs::locations.contains(w)&&none_of(items.begin(),items.end(),[&](auto& it){return it.owns(w);}))return;
        PostMessage(bar,REFRESH,0,0);
    }
}
void clockTimer(){
    SYSTEMTIME now;GetLocalTime(&now);SetTimer(bar,1,60100-(now.wSecond*1000+now.wMilliseconds),nullptr);
}
// Separate blur surfaces keep the transparent magnification area clear.
#include "RoundGlass.h"
glass::Rounded popupClip,barClip,settingsClip;
namespace glass {
RECT dockRect(RECT bounds){
    int inset=dxp(1),gap=dxp(28)-inset;
    InflateRect(&bounds,-inset,-inset);
    switch(opt.dockEdge){
    case ABE_LEFT:bounds.right-=gap;break;
    case ABE_TOP:bounds.bottom-=gap;break;
    case ABE_RIGHT:bounds.left+=gap;break;
    default:bounds.top+=gap;break;
    }
    return bounds;
}
float popupScale(){return aimPanel::scale(companion::opened?companion::popupScale:startDisplay::scale());}
}
struct Frost {
    HWND window=nullptr;
    void sync(HWND front,bool isDock){
        if(test||!front)return;
        RECT r{};GetWindowRect(front,&r);
        int width=r.right-r.left,height=r.bottom-r.top;
        bool popup=front==pop,prefs=front==preferencesWindow::window;
        int area=prefs?personal::Settings:isDock?personal::Dock:!popup?personal::Bar:panel==PREFS?personal::Settings:panel==START_APPS?personal::Launcher:personal::Panels;
        int target=popup?panelTarget(area):area;
        auto surface=treatment::resolve(area,target);
        int finish=surface.finish,blur=themeUI::blurFor(target);
        if(surface.kind)blur=lround(blur*treatment::profile(surface.kind).mix);
        if(IsIconic(front)||(!prefs&&(isDock?shelf.liveLens:popup?fly.liveLens:strip.liveLens))||(isDock&&(tucked||dockFullscreen))||finish==personal::Solid||finish==personal::Satin||finish==personal::Matte||finish==personal::Clear||!blur||(front==bar&&minimalBar()&&!style13::expanded)||(!opt.opacity&&!popup&&!prefs)||(popup&&(panel==NONE||picker::active))||!IsWindowVisible(front)||width<3||height<3){
            if(window)ShowWindow(window,SW_HIDE);
            return;
        }
        float scale=prefs?GetDpiForWindow(front)/96.f:popup?glass::popupScale():dpi;
        if(isDock)r=glass::dockRect(r);
        else if(prefs||popup)r=glass::panelRect(r,scale);
        width=r.right-r.left;height=r.bottom-r.top;
        if(width<1||height<1){if(window)ShowWindow(window,SW_HIDE);return;}
        if(!window){
            // All backdrop windows use compositor clips, including the bar.
            WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"Drift.Frost";wc.lpfnWndProc=DefWindowProcW;
            RegisterClassW(&wc);
            window=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_NOREDIRECTIONBITMAP|WS_EX_TRANSPARENT,wc.lpszClassName,L"",WS_POPUP,0,0,1,1,nullptr,nullptr,wc.hInstance,nullptr);
            if(!window)return;
        }
        if(prefs&&!settingsClip.apply(window,width,height,appearance::curve(20)*scale,nullptr,blur)){ShowWindow(window,SW_HIDE);return;}
        if(front==bar){
            auto mask=islandActive()?islands::physical.get(islands::current(),dpi*barFactor()):nullptr;
            if(!barClip.apply(window,width,height,0,mask,blur)){ShowWindow(window,SW_HIDE);return;}
        }
        if(isDock){
            if(!glass::rounded.apply(window,width,height,appearance::curve(14)*dpi*dockFactor(),nullptr,blur)){
                ShowWindow(window,SW_HIDE);return;
            }
        }
        if(popup){
            float radius=appearance::curve(panelRadius())*scale;
            if(!popupClip.apply(window,width,height,radius,nullptr,blur)){ShowWindow(window,SW_HIDE);return;}
        }
        SetWindowPos(window,front,r.left,r.top,width,height,SWP_SHOWWINDOW|SWP_NOACTIVATE);
    }
    void destroy(){if(window)DestroyWindow(window);window=nullptr;}
} dockFrost,barFrost,popupFrost,settingsFrost;
namespace liquid {void reconcile();}
void syncGlass(){
    if(outputs::extra()){dockFrost.sync(dock,true);return;}
    liquid::reconcile();
    settingsFrost.sync(preferencesWindow::window,false);dockFrost.sync(dock,true);barFrost.sync(bar,false);if(pop)popupFrost.sync(pop,false);
}
#include "materials/Desktop.h"
#include "CaptureIndicator.h"
#include "DockSurfaces.h"
#include "WidgetActions.h"
#include "PreferencesWindow.h"
#include "ThemeStudio.h"
// Pass chords through. Mask only the shell menu for a lone Win release.
#include "WindowSwitch.h"
constexpr UINT openLauncher=WM_APP+143;
DWORD winTap=0;
LRESULT CALLBACK onStartKey(int code,WPARAM msg,LPARAM param){
    if(code==HC_ACTION&&!closing){
        auto& key=*reinterpret_cast<KBDLLHOOKSTRUCT*>(param);
        if(!(key.flags&LLKHF_INJECTED)){
            bool down=msg==WM_KEYDOWN||msg==WM_SYSKEYDOWN;
            static bool switching=false;
            if(switching&&!down&&(key.vkCode==VK_LMENU||key.vkCode==VK_RMENU||key.vkCode==VK_MENU)){
                switching=false;PostMessageW(bar,WM_APP+194,0,0);
            }
            if(studioPrefs::altTab&&down&&key.vkCode==VK_TAB&&(key.flags&LLKHF_ALTDOWN)&&!inMenu&&!fullscreen){
                bool persistent=(GetAsyncKeyState(VK_CONTROL)&0x8000)!=0;
                if(PostMessageW(bar,WM_APP+193,(GetAsyncKeyState(VK_SHIFT)&0x8000)!=0,persistent)){switching=!persistent;return 1;}
            }
            if(!opt.winStart)return CallNextHookEx(nullptr,code,msg,param);
            bool win=key.vkCode==VK_LWIN||key.vkCode==VK_RWIN;
            if(!win)winTap=0;
            else if(down){
                if(!(GetAsyncKeyState(key.vkCode)&0x8000))
                    winTap=(inMenu||((GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_MENU)|GetAsyncKeyState(VK_SHIFT))&0x8000))?0:key.vkCode;
            }else if(winTap==key.vkCode){
                winTap=0;
                if(inMenu||!IsWindow(bar))return CallNextHookEx(nullptr,code,msg,param);
                INPUT keys[3]{};
                for(auto& input:keys){input.type=INPUT_KEYBOARD;input.ki.wVk=0xE8;}
                keys[1].ki.dwFlags=KEYEVENTF_KEYUP;
                keys[2].ki.wVk=WORD(key.vkCode);keys[2].ki.dwFlags=KEYEVENTF_KEYUP|KEYEVENTF_EXTENDEDKEY;
                if(SendInput(3,keys,sizeof(INPUT))==3){
                    if(PostMessageW(bar,openLauncher,0,0))return 1;
                    shellTrace(L"Drift: launcher dispatch failed\n");
                }
            }
        }
    }
    return CallNextHookEx(nullptr,code,msg,param);
}
bool bindStartKey(bool on){
    on=on||studioPrefs::altTab;
    winTap=0;
    if(!on&&startHook){UnhookWindowsHookEx(startHook);startHook=nullptr;}
    if(on&&!startHook)startHook=SetWindowsHookExW(WH_KEYBOARD_LL,onStartKey,GetModuleHandleW(nullptr),0);
    shellTrace(!on?L"Drift: keyboard hook off\n":startHook?
        L"Drift: keyboard hook installed\n":L"Drift: keyboard hook unavailable\n");
    return !on||startHook;
}
void stop(){
    if(shellGuard::waiting){PostMessageW(bar,WM_CLOSE,0,0);return;}
    preferencesWindow::close();if(preferencesWindow::window)DestroyWindow(preferencesWindow::window);
    liquid::close();
    motion::frames.stop();windowSwitch::shutdown();center::saveNow();
    islandEvents::stop();plusui::wheelSessions.clear();floating::closeAll();
    crosshair::destroy();
    studioPrefs::altTab=0;bindStartKey(false);launcher::resultsView::shutdown();
    outputs::closeAll();
    settingsFrost.destroy();settingsClip.reset();barClip.reset();popupClip.reset();popupFrost.destroy();glass::rounded.reset();dockFrost.destroy();barFrost.destroy();
    if(closing)return;closing=true;captureUI::stop();captureUI::syncBadge();++agenda::epoch;
    iconManager::shutdown();
    cancelTrayWork();unhookDrops();hidePreview();closeToast();if(preview)DestroyWindow(preview);if(toast)DestroyWindow(toast);
    if(!test){utility::pad::save();sticky::shutdown();}
    hidePanel();if(binWatch)SHChangeNotifyDeregister(binWatch);if(tip)DestroyWindow(tip);stopServices();
    if(!test){appbars::cancel();KillTimer(bar,taskbarRetry);KillTimer(bar,releaseTimer);appbars::refresh();}
    companion::detach();
    if(companion::window){
        appbars::finalRelease(appbars::secondBar,companion::window);
        DestroyWindow(companion::window);
    }
    restoreShell();removeBar();appbars::finalRelease(appbars::mainBar,bar);
    if(sideA)DestroyWindow(sideA);if(sideB)DestroyWindow(sideB);if(edge)DestroyWindow(edge);bindOutput(true);UnregisterHotKey(bar,1);
    DestroyWindow(pop);DestroyWindow(dock);DestroyWindow(bar);PostQuitMessage(0);
}
HRESULT failure=S_OK;
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp)try{
    outputs::Scope context(w==bar&&msg==WM_TIMER&&(wp==43||wp==49||wp==55)?outputs::previewOwner:w);
    int x=int(GET_X_LPARAM(lp)/dpi),y=int(GET_Y_LPARAM(lp)/dpi);
    if(closing)return DefWindowProc(w,msg,wp,lp);
    if(outputs::extra()&&msg==WM_DPICHANGED&&!placing){
        displays::dirty=true;SetTimer(bar,4,180,nullptr);return 0;
    }
    if(w==pop&&panel==PREFS){
        float s=prefsFrame::scale();
        if(msg==WM_NCCALCSIZE)return 0;
        if(msg==WM_GETMINMAXINFO){
            auto bounds=reinterpret_cast<MINMAXINFO*>(lp);
            bounds->ptMinTrackSize={LONG(ceil(658*s)),LONG(ceil(380*s))};
            bounds->ptMaxTrackSize={LONG(3840*s),LONG(maxPrefsHeight*s)};
            return 0;
        }
        if(msg==WM_NCHITTEST){
            RECT r{};GetWindowRect(w,&r);
            int a=GET_X_LPARAM(lp),b=GET_Y_LPARAM(lp),edge=int(6*s);
            bool l=a<r.left+edge,right=a>=r.right-edge;
            if(a>=r.right-24*s&&b>=r.bottom-24*s)return HTBOTTOMRIGHT;
            if(b<r.top+edge)return l?HTTOPLEFT:right?HTTOPRIGHT:HTTOP;
            if(b>=r.bottom-edge)return l?HTBOTTOMLEFT:right?HTBOTTOMRIGHT:HTBOTTOM;
            if(l||right)return l?HTLEFT:HTRIGHT;
            if(b<r.top+46*s&&a<r.right-(personal::wizard>=0?110:63)*s)return HTCAPTION;
            return HTCLIENT;
        }
        if(msg==WM_ENTERSIZEMOVE)adjustingPrefs=true;
        if(msg==WM_SIZE&&adjustingPrefs&&wp!=SIZE_MINIMIZED){
            prefsW=clamp(int(lround(LOWORD(lp)/s)),658,3840);
            prefsH=clamp(int(lround(HIWORD(lp)/s)),380,maxPrefsHeight);
            popHeight=prefsH;drawPanel();return 0;
        }
        if(msg==WM_EXITSIZEMOVE){adjustingPrefs=false;prefsFrame::save();}
    }
    if(w==pop&&panel==PREFS&&bindings::editing>=0){
        if(msg==WM_KEYDOWN||msg==WM_SYSKEYDOWN){bindings::capture(UINT(wp));return 0;}
        if(msg==WM_LBUTTONDOWN)bindings::editing=-1;
    }
    if(msg==WM_WINDOWPOSCHANGED){
        if(w==dock)dockFrost.sync(w,true);
        if(w==bar)barFrost.sync(w,false);
        if(w==pop)popupFrost.sync(w,false);
    }
    if(w==pop&&folderClosing&&msg==WM_NCHITTEST)return HTTRANSPARENT;
    if(picker::active&&w==pop){
        if(msg==WM_TIMER&&wp==61){picker::update();return 0;}
        if(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK){picker::stop(true);return 0;}
        if(msg==WM_KILLFOCUS||msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE||msg==WM_RBUTTONDOWN||(msg==WM_KEYDOWN&&wp==VK_ESCAPE)){
            picker::stop();return 0;
        }
        if(msg==WM_SETCURSOR){SetCursor(LoadCursor(nullptr,IDC_CROSS));return TRUE;}
    }
    if(w==pop&&(companion::opened||panel==START_APPS||panel==RETICLE)){
        x=int(GET_X_LPARAM(lp)/glass::popupScale());y=int(GET_Y_LPARAM(lp)/glass::popupScale());
        if(panel==RETICLE&&aimPanel::handle(msg,wp,x,y))return 0;
    }
    if(w==companion::window){
        int along=int((companion::side()?GET_Y_LPARAM(lp):GET_X_LPARAM(lp))/companion::scale);
        if(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK||msg==WM_RBUTTONUP){
            Button id=companion::hit(along);int widget=-1,i=int(id)-PIN0;
            companion::anchor=along;
            for(auto b:companion::boxes)if(along>=b.x&&along<b.x+b.w){widget=b.id;companion::anchor=b.x+b.w/2;}
            if(i>=0&&i<int(companion::icons.size())&&msg==WM_RBUTTONUP){auto item=companion::icons[i];hidePanel();activateTray(item,true);return 0;}
            if(msg==WM_RBUTTONUP&&widgets::indexBar(widget)>=0){
                companion::invoking=true;widgets::manage(widgets::indexBar(widget));companion::invoking=false;return 0;
            }
            if(msg==WM_RBUTTONUP||id==OPTIONS){
                editingSecond=true;companion::invoking=true;openPrefs(1);companion::invoking=false;return 0;
            }
            if(id==EMPTY){if(msg==WM_LBUTTONDBLCLK)doubleClick::execute();else hidePanel();}
            else startDrag(w,id,widget,i>=0&&i<int(companion::icons.size())?companion::icons[i]:TrayItem{});
            return 0;
        }
        if(msg==WM_MBUTTONUP&&companion::hit(along)==SOUND){plusui::cycleAudio();return 0;}
        if(msg==WM_MOUSEWHEEL){
            POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(w,&pt);
            if(companion::hit(int((companion::side()?pt.y:pt.x)/companion::scale))==SOUND){
                Channel a{};a.read();a.level(a.volume+(GET_WHEEL_DELTA_WPARAM(wp)>0?.02f:-.02f));return 0;
            }
        }
        if(msg==WM_MOUSEWHEEL&&trayExpanded){
            auto& first=companion::first;
            first=clamp(first-GET_WHEEL_DELTA_WPARAM(wp)/120,0,max(0,companion::total-companion::capacity));drawBar();return 0;
        }
        if(msg==WM_MOUSEMOVE&&press.owner==w){updateDrop();return 0;}
        if(msg==WM_MOUSEMOVE||msg==WM_MOUSELEAVE){
            TRACKMOUSEEVENT ev{sizeof(ev),TME_LEAVE,w,0};
            if(msg==WM_MOUSEMOVE)TrackMouseEvent(&ev);
            Button id=msg==WM_MOUSELEAVE?EMPTY:companion::hit(along);
            if(id!=companion::hover){companion::hover=id;companion::draw();check(comp->Commit());}
            return 0;
        }
        if(msg==WM_DPICHANGED&&!placing){displays::dirty=true;SetTimer(bar,4,180,nullptr);}
    }
    if(w==bar)x=int((barSide()?GET_Y_LPARAM(lp):GET_X_LPARAM(lp))/(dpi*barFactor()));
    if(w==dock)x=int((dockSide()?GET_Y_LPARAM(lp):GET_X_LPARAM(lp))/(dpi*dockFactor()));

    if(w==pop&&panel==START_APPS){

        int bodyY=y-launcher::header;
        if(launcher::dragPin.index>=0){
            bool escape=msg==WM_KEYDOWN&&wp==VK_ESCAPE;
            if(msg==WM_MOUSEMOVE||msg==WM_LBUTTONUP||msg==WM_CANCELMODE||msg==WM_CAPTURECHANGED||escape){
                launcher::drag(x,bodyY,msg!=WM_MOUSEMOVE,msg!=WM_LBUTTONUP);return 0;
            }
            if(msg==WM_KEYDOWN||msg==WM_CHAR||msg==WM_MOUSEWHEEL||msg==WM_RBUTTONUP)return 0;
        }
        if(msg==WM_RBUTTONUP){launcher::context(x,bodyY);return 0;}
        if(msg==WM_KEYDOWN){
            bool toggle=wp==VK_RETURN||(!launcher::resultsView::movie.empty()&&(wp=='M'||wp==VK_SPACE));
            if(!toggle||!(lp&(1LL<<30)))launcher::key(WORD(wp));
            return 0;
        }
        if(msg==WM_CHAR){launcher::character(wchar_t(wp));return 0;}
        if(msg==WM_MOUSEWHEEL){launcher::wheel(GET_WHEEL_DELTA_WPARAM(wp)>0?1:-1);return 0;}
        if(msg==WM_MOUSEMOVE||msg==WM_MOUSELEAVE){
            TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,w,0};
            if(msg==WM_MOUSEMOVE)TrackMouseEvent(&track);
            int next=msg==WM_MOUSEMOVE?launcher::hit(x,bodyY):-1;
            int cat=msg==WM_MOUSEMOVE&&!launcher::hub::active?launcher::unified::tabAt(x,bodyY):-1;
            bool tabChanged=cat!=exchange(launcher::unified::hot,cat);
            bool hadFocus=launcher::keyboardFocus;launcher::keyboardFocus=false;
            if(tabChanged||hadFocus||next!=launcher::over||msg==WM_MOUSELEAVE){launcher::over=next;drawPanel();}
            return 0;
        }
    }
    if(w==pop&&crosshair::held>=0){
        if(msg==WM_MOUSEMOVE){crosshair::slide(x);return 0;}
        if(msg==WM_LBUTTONUP||msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE){
            crosshair::held=-1;if(GetCapture()==pop)ReleaseCapture();opt.profile(true);drawPanel();return 0;
        }
    }
    if(w==pop&&panel==PREFS&&personal::wizard<0&&prefQuery.empty()&&(msg==WM_RBUTTONUP||msg==WM_LBUTTONDBLCLK)){
        int n=settingsRowAt(x,y);
        if(n>=0&&n+pageScroll<int(rows.size())){
            int id=rows[n+pageScroll].id;
            if(auto slider=sliderFor(id);slider.field){
                sliderStart=*slider.field;activeSlider=id;*slider.field=defaultSlider(id);finishPreference();return 0;
            }
        }
    }
    if(w==pop&&panel==PREFS&&activeSlider){
        if(msg==WM_MOUSEMOVE){slidePreference(x-sliderOffset);return 0;}
        if(msg==WM_LBUTTONUP||msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE){
            if(msg==WM_LBUTTONUP)slidePreference(x-sliderOffset);
            finishPreference();return 0;
        }
    }
    if(w==pop&&panel==PLAYER&&mini::held){
        if(msg==WM_MOUSEMOVE){mini::slide(x);return 0;}
        if(msg==WM_LBUTTONUP||msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE){
            mini::release(msg!=WM_LBUTTONUP);return 0;
        }
    }
    if(w==dock&&dockPress.down){
        if(msg==WM_MOUSEMOVE){dockDrag(false,false);return 0;}
        if(msg==WM_LBUTTONUP||msg==WM_CANCELMODE||msg==WM_CAPTURECHANGED){dockDrag(true,msg!=WM_LBUTTONUP);return 0;}
    }
    if(w==preview&&previewMessage(msg,wp,x,y))return 0;
    if(w==toast&&toastInput(msg,x,y))return 0;
    if(press.owner&&w==press.owner){
        if(msg==WM_MOUSEMOVE){updateDrop();return 0;}
        if(msg==WM_LBUTTONUP||msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE){endDrop(msg!=WM_LBUTTONUP);return 0;}
    }
    if(w==bar&&taskbarCreated&&msg==taskbarCreated&&!closing){
        releaseHint();trayShellChanged();
        SetTimer(bar,4,300,nullptr);SetTimer(bar,53,400,nullptr);
        return 0;
    }
    if(w==pop&&panel==CENTER&&center::held>=0){
        if(msg==WM_MOUSEMOVE){center::move(x,y);return 0;}
        if(msg==WM_LBUTTONUP||msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE||(msg==WM_KEYDOWN&&wp==VK_ESCAPE)){
            if(msg==WM_LBUTTONUP)center::pos={x,y};
            center::finish(msg!=WM_LBUTTONUP);return 0;
        }
    }
    if(w==edge&&msg==WM_MOUSEMOVE){reveal();return 0;}
    switch(msg){
    case WM_APP+193:if(!inMenu)windowSwitch::show(wp!=0,!lp);return 0;
    case WM_APP+194:if(windowSwitch::active&&windowSwitch::held)windowSwitch::dismiss(true);return 0;
    case openLauncher:if(!inMenu){shellTrace(L"Drift: Start dispatched\n");showStart();}return 0;
    case WM_APP+56:showPanel(INBOX);return 0;
    case BIN_CHANGED:{
        PIDLIST_ABSOLUTE* paths=nullptr;LONG event=0;
        HANDLE h=SHChangeNotification_Lock((HANDLE)wp,(DWORD)lp,&paths,&event);
        if(h)SHChangeNotification_Unlock(h);
        SetTimer(bar,25,240,nullptr);return 0;}
    case FINISHED:finishOne();return 0;
    case SONG:SetTimer(bar,14,75,nullptr);return 0;
    case NEWS:if(wp)connectNotices(false);else if(notifyEnabled)readAlerts();return 0;
    case WM_HOTKEY:
        if(wp==1)stop();else bindings::runAction(int(wp)-bindings::first);return 0;
    case WM_CLOSE:
        if(w!=bar){PostMessage(bar,WM_CLOSE,0,0);return 0;}
        if(outputs::leases||captureUI::finishBeforeExit()){SetTimer(bar,288,100,nullptr);return 0;}
        stop();return 0;
    case WM_ENDSESSION:if(wp)stop();return 0;
    case WM_ERASEBKGND:return 1;
    case WM_MOUSEACTIVATE:if(w!=pop)return MA_NOACTIVATE;break;
    case WM_NCHITTEST:
        if(w==tip)return HTTRANSPARENT;
        if(w==dock){POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(w,&pt);
            if(logicalDock(pt).y<dxp(hover<0?28:9))return HTTRANSPARENT;}
        break;
    case WM_ACTIVATE:
        if(w==pop&&LOWORD(wp)==WA_INACTIVE&&!inMenu&&(launcher::resultsView::active||(sticky::windows.contains(-2)&&sticky::windows.at(-2)->embedded)))hidePanel();
        break;
    case WM_KILLFOCUS:
        if(w==pop&&panel==START_APPS&&IsChild(pop,(HWND)wp))return 0;
        if(w==pop&&!inMenu){
            if(panel==CENTER&&center::editing)return 0;
            if(panel==WIFI_LIST){
                POINT cursor;RECT box;GetCursorPos(&cursor);GetWindowRect(pop,&box);
                if(!PtInRect(&box,cursor)&&((GetAsyncKeyState(VK_LBUTTON)|GetAsyncKeyState(VK_RBUTTON))&0x8000))hidePanel();
            }else hidePanel();
        }
        return 0;
    case WM_CHAR:
        if(w==pop&&panel==CENTER&&center::gallery){
            auto& q=center::query;
            if(wp==8&&!q.empty())q.pop_back();else if(wp>=32&&q.size()<36)q+=wchar_t(wp);
            center::scroll=0;drawPanel();return 0;
        }
        if(w==pop&&panel==PREFS){prefCharacter(wchar_t(wp));return 0;}
        break;
    case WM_KEYDOWN:
        if(w==pop&&panel==CAPTURE_VIEW&&captureUI::key(wp,lp))return 0;
        if(w==pop&&panel==PREFS&&prefKey(wp))return 0;
        if(wp==VK_ESCAPE&&press.owner){endDrop(true);return 0;}
        if(w==pop&&panel==CENTER&&center::key(wp))return 0;
        if(w==pop&&wp==VK_ESCAPE&&folderMenu>=0){folderMenu=-1;drawPanel();}
        else if(w==pop&&wp==VK_ESCAPE){if(centerChild&&panel!=NONE)navigatePanel(CENTER);else hidePanel();}
        else if(w==pop&&panel==COMMANDS&&!commands.empty()){
            if(wp==VK_RETURN&&commandHot>=0)dispatch(commands[commandHot].id);
            else if(wp==VK_UP||wp==VK_DOWN){
                int n=(int)commands.size();
                if(commandHot<0)commandHot=wp==VK_UP?0:n-1;
                do{commandHot=(commandHot+(wp==VK_UP?n-1:1))%n;}while(!commands[commandHot].id);
                auto pos=commands[commandHot].y;
                if(pos<commandScroll+6)commandScroll=max(0,pos-9);
                if(pos+36>commandHeight+commandScroll)commandScroll=min(commandFull-commandHeight,pos+38-commandHeight);
                drawPanel();
            }
        }
        return 0;
    case WM_RBUTTONUP:
        if(w==pop&&panel==CENTER&&!center::editing){
            int tool=center::hit(x,y);
            if(tool<0){center::enter();return 0;}
            if(int i=widgets::indexKind(tool);i>=0){
                center::hover(-1);
                widgets::manage(i,dockWidget>=0);return 0;
            }
        }
        if(w==bar&&slotIndex(hitBar(x))>=0){
            auto item=slots[slotIndex(hitBar(x))];hidePanel();
            activateTray(item,true);
        }
        else if(w==bar&&hitBar(x)==EJECTDEV)click(EJECTDEV);
        else if(w==bar&&hitBar(x)==ARROW)showPanel(TRAY);
        else if(w==bar&&hitBar(x)==FRONTAPP)titleActions();
        else if(w==pop&&panel==TRAY){
            if(y>=51&&(y-51)/44<trayRows()){
                auto item=tray[trayScroll+(y-51)/44];hidePanel();activateTray(item,true);
            }
        }
        else if(w==pop&&panel==TOOLS){hideTip();int i=toolIndex(x,y);
            if(i<0)stacks::options();
            else if(stacks::linked()){auto path=stacks::paths()[i];plusui::openHub(L">stash");desk::fileMenu(path);}
            else{folderMenu=i;drawPanel();}}
        else if(w==bar){
            int i=widgets::indexBar(widgetAt(x));
            if(i>=0)widgets::manage(i);else menu(-2);
        }
        else if(w==dock||w==sideA||w==sideB)menu(w==dock?dockIndex(x):-1);
        return 0;
    case WM_LBUTTONDBLCLK:
        if(w==bar){int i=slotIndex(hitBar(x));if(i>=0){doubleTray(slots[i]);return 0;}}
        if((w==bar&&hitBar(x)==EMPTY)||(w==dock&&dockIndex(x)<0)||w==sideA||w==sideB)doubleClick::execute();
        return 0;
    case WM_LBUTTONDOWN:
        if(w==sideA||w==sideB){hidePanel();return 0;}
        if(w==pop&&panel==WIFI_LIST){
            pressedWifi=y>=78&&y<78+53*wifiRows()?(y-78)/53:-2;
            if(pressedWifi>=0)pressedProfile=networks.rows[networkScroll+pressedWifi].name;
            SetCapture(pop);
        }
        else if(w==pop&&panel==TRAY&&y>=51&&(y-51)/44<trayRows()){
            startDrag(pop,PIN0,-1,tray[trayScroll+(y-51)/44]);
        }
        else if(w==pop)panelClick(x,y);
        else if(w==bar){
            auto id=hitBar(x);int i=slotIndex(id);
            if(id!=EMPTY)startDrag(bar,id,widgetAt(x),i>=0?slots[i]:TrayItem{});
        }
        else if(w==dock)dockDown(dockIndex(x));
        return 0;
    case WM_LBUTTONUP:case WM_CAPTURECHANGED:
        if(w==pop)KillTimer(pop,197);
        if(w==pop&&pressedWifi!=-1){
            int old=pressedWifi;pressedWifi=-1;
            if(GetCapture()==pop)ReleaseCapture();
            if(msg==WM_LBUTTONUP&&panel==WIFI_LIST&&x>=0&&x<popWidth&&y>=0&&y<popHeight){
                int now=y>=78&&y<78+53*wifiRows()?(y-78)/53:-2;
                if(old==now&&(now<0||networks.rows[networkScroll+now].name==pressedProfile)){motion::touch(x,y);wifiClick(x,y);}
            }
            return 0;
        }
        if(w==pop&&center::draggingVolume){center::draggingVolume=false;if(GetCapture()==pop)ReleaseCapture();drawPanel();return 0;}
        if(w==pop&&lightDraft>=0){int value=lightDraft;lightDraft=-1;if(GetCapture()==pop)ReleaseCapture();if(msg==WM_LBUTTONUP)brightness(value);drawPanel();return 0;}
        if(w==pop&&drag>=0){drag=-1;if(GetCapture()==pop)ReleaseCapture();}return 0;
    case WM_MBUTTONUP:if(w==dock){int n=dockIndex(x);if(n>=0&&items[n].kind==APP){auto item=items[n];hidePanel();newInstance(item);}return 0;}if(w==bar&&hitBar(x)==ARROW){hidePanel();activateTray({});return 0;}if(w==bar&&hitBar(x)==SOUND){if(GetKeyState(VK_SHIFT)&0x8000){Channel a{};a.read();a.toggle();}else plusui::cycleAudio();}return 0;
    case WM_MOUSEWHEEL:{
        POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(w,&pt);
        if(w==bar&&barSide())swap(pt.x,pt.y);
        int step=GET_WHEEL_DELTA_WPARAM(wp)>0?1:-1;
        if(w==pop&&panel==PLAYER&&lyrics::expanded){lyrics::scroll(-step);drawPanel();return 0;}
        if(w==dock){plusui::wheelApp(dockIndex(int(logicalDock(pt).x/(dpi*dockFactor()))),GET_WHEEL_DELTA_WPARAM(wp),wp&MK_CONTROL,wp&MK_SHIFT);return 0;}
        if(w==bar&&trayExpanded&&(hitBar(pt.x/(dpi*barFactor()))==ARROW||hitBar(pt.x/(dpi*barFactor()))>=PIN0)){hideTip();trayFirst=clamp(trayFirst-step,0,max(0,trayTotal-trayCapacity));drawBar();}
        if(w==pop&&panel==CENTER){center::hover(-1);center::wheel(step);return 0;}
        if(w==pop&&panel==COMMANDS){scrollMenu(-step*87);return 0;}
        if(w==pop&&panel==BT_LIST){blue::scroll=clamp(blue::scroll-step,0,max(0,int(blue::listed().size())-blue::count()));drawPanel();}
        if(w==pop&&panel==WIFI_LIST){networkScroll=clamp(networkScroll-step,0,(int)networks.rows.size()-wifiRows());drawPanel();}
        if(w==bar&&hitBar(pt.x/(dpi*barFactor()))==SOUND){Channel a{};a.read();a.level(a.volume+step*.02f);}
        if(w==pop&&panel==MIX&&drag<0){mixerScroll(step);drawPanel();}
        if(w==pop&&panel==INBOX){scrollNotices=clamp(scrollNotices-step,0,(int)inbox::visible.size()-noticeRows());drawPanel();}
        if(w==pop&&panel==TRAY){trayScroll=clamp(trayScroll-step,0,(int)tray.size()-trayRows());drawPanel();}
        if(w==pop&&panel==PREFS){if(personal::wizard>=0)return 0;prefEdit::scroll(pt.x<181*prefsFrame::scale(),GET_WHEEL_DELTA_WPARAM(wp));drawPanel();}
        if(w==pop&&panel==CALENDAR){
            if(pt.y>=350*(companion::opened?companion::popupScale:dpi)&&(!opt.calendar.empty()||!agenda::calendars.empty()||opt.holidays||sticky::hasDates()))agendaScroll-=step;
            else{monthDelta=clamp(monthDelta-step,-1200,1200);chosenDay=agendaScroll=0;}
            drawPanel();
        }
        return 0;}
    case WM_MOUSEMOVE:{
        if(w==bar){if(minimalBar())revealIsland(true);else hoverNotch(x);}
        TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,w,0};TrackMouseEvent(&t);
        if(w==dock){if(tucked)return 0;int i=dockIndex(x);if(i!=hover){if(i>=0&&items[i].kind==BIN)refreshBin();queuePreview(i);}magnify(i);}
        if(w==pop&&panel==CENTER){if(abs(x-center::start.x)+abs(y-center::start.y)>6)KillTimer(pop,197);center::hover(center::hit(x,y));}
        if(w==pop&&((panel==TOOLS&&folderMenu>=0)||panel==CENTER||panel==BT_LIST||panel==MIX||panel==CAPTURE_VIEW||panel==POWER_LIST)){
            motion::pointer={x,y};motion::request();
        }
        if(w==pop&&panel==PLAYER){int id=mini::hit(x,y);if(mini::hovered!=id){mini::hovered=id;drawPanel();}}
        if(w==pop&&panel==PREFS){
            if(personal::wizard>=0)return 0;
            auto old=motion::pointer;
            motion::pointer={x,y};
            int i=settingsRowAt(x,y);
            auto area=[](int x,int y){
                if(x<181)return x>=10&&x<171?navAt(y):-1;
                x-=prefsExtra();
                if(x>=570)return 20;
                if(x>=pillLeft&&x<pillLeft+3*pillStep&&abs((y-rowTop)%rowPitch-rowHeight/2)<15)
                    return 21+(x-pillLeft)/pillStep;
                return -1;
            };
            if(settingsHover!=i||area(x,y)!=area(old.x,old.y)){
                settingsHover=i;motion::request();
            }
        }
        if(w==pop&&panel==COMMANDS&&commandHot!=commandAt(y)){commandHot=commandAt(y);drawPanel();}
        if(w==pop&&(center::draggingVolume||lightDraft>=0))center::slide(x,y);
        if(w==bar&&hitBar(x)!=hot){hideTip();hot=hitBar(x);drawBar();if((hot>=UTILITY0&&hot<BADGE0)||hot==CAPTUREBUTTON||hot==SHELFBUTTON||hot==NETWORKBUTTON||hot==RADIOBUTTON||hot==CLIMATE||(hot==SONGTEXT&&style13::musicHover)||hot==USAGE_BUTTON||hot==POWER||hot==STOPRECORD||hot==TASKVIEW||hot==EJECTDEV||hot==ARROW||hot>=PIN0)SetTimer(bar,16,320,nullptr);}
        if(w==pop&&drag>=0&&drag<(int)audio.size()){audio[drag].level((x-57)/252.f);drawPanel();}
        if(w==pop&&panel==TOOLS&&folderMenu<0&&toolHover!=toolIndex(x,y)){hideTip();toolHover=toolIndex(x,y);if(toolHover>=0)SetTimer(pop,58,360,nullptr);drawPanel();}
        return 0;}
    case WM_MOUSELEAVE:
        if(w==bar){if(minimalBar())SetTimer(bar,123,design::hideDelay,nullptr);else hoverNotch(-1);}
        if(w==pop){
            center::hover(-1);settingsHover=-1;commandHot=-1;
        }
        if(w==pop){motion::pointer={-1,-1};motion::request();}
        if(w==pop&&panel==PLAYER){mini::hovered=-1;drawPanel();}
        if(w==dock){previewLeave();magnify(-1);}
        if(w==bar&&hot!=EMPTY){hot=EMPTY;hideTip();drawBar();}
        if(w==pop&&toolHover!=-1){hideTip();toolHover=-1;drawPanel();}
        return 0;
    case AUDIO:
        if(!wp)islandEvents::audio();
        if(wp==1){if(drag>=0&&GetCapture()==pop)ReleaseCapture();bindOutput();}
        if(wp)mini::nextScan=0;
        if(wp&&(panel==MIX||panel==CENTER))enumeratePorts();
        if(panel==CENTER){center::readVolume();motion::request();}
        if(panel==PLAYER)drawPanel();
        if(panel==MIX&&drag<0){if(wp==1)scanAudio();else if(!audio.empty())audio[0].read();drawPanel();}
        motion::request(true);return 0;
    case WM_APP+287:
        if(!closing){rebuild(true);outputs::refreshAll(true);}
        outputs::dirtyLayout=false;return 0;
    case REFRESH:SetTimer(bar,3,75,nullptr);return 0;
    case APPBAR:if(wp==ABN_POSCHANGED&&!placing)SetTimer(bar,4,150,nullptr);return 0;
    case WM_DEVICECHANGE:
        if(w==bar&&!test&&(wp==0x8000||wp==0x8004||wp==7)){displays::dirty=true;SetTimer(bar,4,350,nullptr);}
        if(w==bar&&(wp==0x8000||wp==0x8004))islandEvents::show(0xE772,wp==0x8000?L"Device connected":L"Device disconnected",L"Open >devices to review");
        if(w==bar&&!test){SetTimer(bar,53,800,nullptr);if(wp==0x8000||wp==0x8004)launcher::refreshVersion=GetTickCount64()+1;}
        break;
    case WM_SETTINGCHANGE:case WM_DISPLAYCHANGE:case WM_DPICHANGED:
        // A third display may have no bar or dock to receive its DPI change.
        // Ignore the expected notification from moving the popup onto it.
        if(w==pop&&panel==START_APPS&&msg==WM_DPICHANGED&&!test&&!placing&&
           LOWORD(wp)!=lround(startDisplay::current.nativeScale*96)){
            displays::dirty=true;SetTimer(bar,4,180,nullptr);
        }
        if(w==bar&&!test&&msg!=WM_SETTINGCHANGE){displays::dirty=true;cancelTrayWork();SetTimer(bar,4,180,nullptr);}
        if(w==bar&&msg==WM_DISPLAYCHANGE)crosshair::sync();
        if(w==bar&&msg==WM_SETTINGCHANGE){motion::preferences();
            if(!test){
                bool before=treatment::opaqueOnly;treatment::accessibility();
                if(before!=treatment::opaqueOnly)themeUI::refresh();
            }
            if(wp==SPI_SETWORKAREA&&!test&&!placing)SetTimer(bar,4,180,nullptr);
            if(wp==SPI_SETDESKWALLPAPER)SetTimer(bar,102,1000,nullptr);}
        if(w==bar&&!inMenu&&!placing&&!test&&msg!=WM_SETTINGCHANGE)SetTimer(bar,4,180,nullptr);break;
    case WM_TIMECHANGE:case WM_POWERBROADCAST:
        if(w==bar&&msg==WM_POWERBROADCAST&&wp==PBT_APMRESUMEAUTOMATIC&&!test){
            releaseHint();cancelTrayWork();displays::dirty=true;SetTimer(bar,4,350,nullptr);SetTimer(bar,53,450,nullptr);
        }
        if(w==bar&&!test){if(msg==WM_TIMECHANGE||wp==PBT_APMRESUMEAUTOMATIC)agenda::refreshIfDue();clockTimer();powerInfo();drawBar();drawPanel();}break;
    case liquid::frameMessage:liquid::framePending=false;if(liquid::quality&&!liquid::feeds.empty())liquid::tick();return 0;
    case WM_APP+195:wp=60;[[fallthrough]];
    case WM_TIMER:
        if(w==bar&&wp==iconManager::timer){iconManager::tick();return 0;}
        if(w==bar&&wp==288){KillTimer(bar,288);PostMessage(bar,WM_CLOSE,0,0);return 0;}
        if(w==bar&&wp==trayClickDelay){dispatchSingleTray();return 0;}
        if(w==bar&&wp==178){liquid::tick();return 0;}
        if(w==bar&&wp==101){plusui::previewZone(!IsWindow(plusui::moving)||!(GetAsyncKeyState(VK_LBUTTON)&0x8000));return 0;}
        if(w==bar&&wp==102){if(plusui::conserve()){SetTimer(bar,102,5000,nullptr);return 0;}KillTimer(bar,102);plusui::sampleGlass();return 0;}
        if(w==bar&&wp==103){if(plusui::conserve()){SetTimer(bar,103,30000,nullptr);return 0;}KillTimer(bar,103);if(plusui::updates)plusui::checkUpdate(false);return 0;}
        if(w==bar&&wp==54)sticky::tick();
        if(w==bar&&wp==59&&health::sample())background([]{launcher::expireVolumes(false,30000);});
        if(w==bar&&health::guard.saving&&panel==NONE){
            static ULONGLONG nextScan=0,nextSwitch=0;
            if(wp==54||wp==57){
                auto& next=wp==54?nextScan:nextSwitch;
                auto now=GetTickCount64();if(now<next)return 0;
                next=now+(wp==54?15000:6000);
            }
        }
        if(w==bar&&plusui::conserve()&&panel==NONE&&!preferencesWindow::visible()){
            if(wp==53){KillTimer(bar,53);return 0;}
            if(wp==44){suspendPC();return 0;}
            if(wp==54||wp==57||wp==45||wp==48||wp==105)return 0;
            if(wp==118){KillTimer(dock,118);return 0;}
        }
        if(w==bar&&wp==54&&(opt.visible(ui::Wireless)||floating::devices.win)){
            static POINT lastPoint{};POINT pt{};
            GetCursorPos(&pt);
            if((pt.x!=lastPoint.x||pt.y!=lastPoint.y)&&any_of(hardware.begin(),hardware.end(),[](auto& item){
                return item.direct&&item.name==L"Wireless mouse 8K"&&(item.value.ends_with(L"Last")||item.value==L"Move to wake");
            }))localData(true);
            lastPoint=pt;
        }
        if(w==dock&&wp==118){progressFrame();return 0;}
        if(w==bar&&wp==117){studio::finishFocus();return 0;}
        if(w==bar&&wp==104){plusui::alarm();return 0;}
        if(w==bar&&wp==105){bool peek=(GetAsyncKeyState(VK_RMENU)&0x8000)&&!fullscreen;
            if(peek!=plusui::peek){plusui::peek=peek;drawBar();}return 0;}
        if(w==pop&&wp==96){
            KillTimer(pop,96);if(panel==CENTER&&center::gallery)drawPanel();return 0;
        }
        if(w==pop&&wp==95){
            KillTimer(pop,95);
            if(folderClosing&&panel==NONE)ShowWindow(pop,SW_HIDE);
            folderClosing=false;return 0;
        }
        if(w==bar&&wp==94){center::saveNow();return 0;}
        if(w==pop&&wp==97){launcher::fetchPreview();return 0;}
        if(w==pop&&wp==98){KillTimer(pop,98);if(!launcher::resultsView::active)launcher::resultsView::shutdown();return 0;}
        if(w==pop&&wp==92){
            KillTimer(pop,92);launcher::batchQueued=false;
            if(panel==START_APPS&&!inMenu){launcher::loadIcons();drawPanel();}return 0;
        }
        if(w==pop&&wp==91){launcher::dragScroll();return 0;}
        if(w==pop&&wp==89){
            if(!launcher::historyOpen||GetTickCount64()-launcher::historyStart>=170)KillTimer(pop,89);
            if(panel==START_APPS)drawPanel();return 0;
        }
        if(w==pop&&wp==88&&panel==START_APPS){launcher::findFiles();return 0;}
        if(w==pop&&wp==87&&panel==START_APPS){launcher::refreshCatalog();launcher::blink();return 0;}
        if(w==pop&&wp==62){center::tipText();return 0;}
        if(w==pop&&wp==197){KillTimer(pop,197);if(panel==CENTER&&!center::editing&&(GetKeyState(VK_LBUTTON)&0x8000))center::enter();return 0;}
        if(w==pop&&wp==63){center::tick();return 0;}
        if(wp==60&&w==bar){
            bool strip=exchange(motion::barFrame,false),popup=exchange(motion::panelFrame,false);
            if(popup&&preferencesWindow::visible()&&(activeSlider==4||(activeSlider>=appearance::Tint&&activeSlider<=appearance::Blur))){
                syncGlass();shelf.draw(shelfWidth,78,shelfBackground,dockFactor());strip=true;
            }
            if(strip)drawBar();
            if(popup){
                bool prefs=exchange(motion::prefsFramePending,false);
                if(panel!=NONE)renderPanel(true);
                if(preferencesWindow::visible()&&(activeSlider||prefs))preferencesWindow::paint();
            }
            return 0;
        }
        if(wp==58&&w==pop){KillTimer(pop,58);folderHint();}
        if(wp==64&&w==bar){
            static unsigned period=350;
            auto next=runtimePolicy::recorderPeriod(plusui::conserve(),recorder::active,panel==RECORDING,recorder::refresh);
            if(next!=period&&SetTimer(bar,64,next,nullptr))period=next;
            return 0;
        }

        if(wp==125&&w==bar){
            if(inMenu||fullscreen||panel!=NONE||permission==NoticeAccess::Pending)return 0;
            KillTimer(bar,125);openPrefs(0);personal::begin();return 0;
        }
        if(w==bar&&wp>=161&&wp<=163){
            KillTimer(bar,wp);notch::expanded[wp-161]=false;drawBar();return 0;
        }
        if(wp==123&&w==bar){
            POINT pt{};GetCursorPos(&pt);
            if(minimalBar()&&(panel!=NONE||inMenu||GetCapture()))return 0;
            KillTimer(bar,123);if(WindowFromPoint(pt)!=bar)revealIsland(false);return 0;
        }
        if(wp==124&&w==bar){workspace::animate();return 0;}
        if(wp==122&&w==bar){workspace::tick();return 0;}
        if(wp==121&&w==bar){islandEvents::hide();return 0;}
        if(wp==59){
            islandEvents::tick();inbox::tick();
            if(panel==START_APPS)launcher::hub::transfers::tick();
            plusui::reticlePriority=crosshair::foregroundGame();updateEfficiency();
            updateActivity();appearance::watchGames();utility::pulse();captureUI::autoTick();
            static bool paused=false;
            if(paused!=plusui::conserve()){
                paused=plusui::conserve();mini::updateMeter();
                if(paused){background([]{launcher::expireVolumes(false,30000);});KillTimer(bar,105);KillTimer(dock,118);plusui::peek=false;}
                else{SetTimer(bar,105,180,nullptr);refresh();drawBar();updateActivity();}
            }
            mini::scheduleMeter(panel==PLAYER);
            if(!paused&&!mini::amazonTrack.empty()&&track.playing&&mini::held!=11&&GetTickCount64()>=mini::nextScan)mini::refreshChannels();
            if(paused)return 0;
            bool primaryTick=opt.seconds&&(islandActive()||opt.widgets.zone[ui::Clock]);
            bool companionTick=companion::display&&displays::seconds(true)&&displays::layout(true).zone[ui::Clock];
            if(desktops::refresh()||plusui::barLyrics||(primaryTick&&companionTick))drawBar();
            else if(primaryTick)drawSelectedBar(false);
            else if(companionTick)drawSelectedBar(true);
        }
        if(wp==56&&w==bar){mini::scheduleMeter(panel==PLAYER);if(mini::meterInterval)mini::tick();}
        if(w==bar&&wp==42){expireToast();return 0;}
        if(wp==116){KillTimer(bar,116);plusui::wheelSessions.clear();}
        if(wp==43)previewHover();
        if(wp==55&&previewOpen())sizeCards(false);
        if(wp==49)checkPreviewLeave();
        if(wp==51)hoverRaise();
        if(wp==52){KillTimer(bar,52);if(!fullscreen)refreshTitle();}
        if(wp==44){
            auto& games=floating::games;
            bool dashboard=games.win&&!games.collapsed&&!IsIconic(games.win)&&IsWindowVisible(games.win)&&!plusui::conserve();
            if(fullscreen&&!preferencesWindow::visible()&&!dashboard)suspendPC();
            else samplePC(dashboard||panel==CENTER||(preferencesWindow::visible()&&page==7),
                          panel==START_APPS&&style13::headerMode==4);
        }
        if(w==bar&&wp==54&&replaceBar&&!trayUpdates::receiver&&trayUpdates::receiverAttempts<4)
            trayUpdates::start();
        if(wp==53){KillTimer(bar,53);scanTray(true);}
        if(wp==54&&(opt.visible(ui::WifiButton)||opt.visible(ui::BluetoothButton)))radios();
        if(wp==54&&panel==CENTER){readBluetoothNames();powerInfo();}
        if(wp==57){
            if(panel==CENTER)readNetworkName();
            if(panel==BT_LIST||!blue::pendingId.empty()){blue::refresh();if(panel==BT_LIST)radios();}
            if(switches::refresh()){drawBar();if(panel==CENTER||panel==PREFS)drawPanel();}
        }
        if(wp==54&&!movingDock&&!inMenu&&(panel==TOOLS||(!tucked&&IsWindowVisible(dock))))scanAppIcons(true,panel==TOOLS);
        if(wp==54&&!trayExpanded&&!trayActionBusy&&(!trayPins.empty()||panel==TRAY||panel==CENTER))scanTray(true);
        if(wp==45){agenda::refreshIfDue();background([]{launcher::expireVolumes(false,120000);});syncHolidays();localData(preferencesWindow::visible()&&page==8,preferencesWindow::visible()&&page==9);if(!opt.calendar.empty())reloadSchedule();}
        if(w==bar&&wp==46){
            if(!adjustedTray.window||!IsWindowVisible(adjustedTray.window))restoreOverflow();
            else if(GetTickCount64()>=adjustedTray.until)KillTimer(bar,46);
        }
        if(wp==47){KillTimer(bar,47);readAlerts();}
        if(wp==48&&!opt.location.empty())getWeather();
        if(wp==1){clockTimer();if(plusui::conserve()&&panel==NONE)return 0;if(!plusui::conserve())refreshBin();powerInfo();syncTrack();drawBar();if(panel==CALENDAR)drawPanel();}
        if(w==bar&&wp==37)expireTrayGesture();
        if(wp==35&&trayExpanded&&!trayActionBusy)scanTray(true);
        if(wp==30&&panel==MIX&&samplePeaks())drawPanel();
        if(wp==2&&panel==MIX&&drag<0&&expanded<0){scanAudio();audioStart=min(audioStart,(int)audio.size()-rowCount());drawPanel();}
        if(wp==3){KillTimer(bar,3);updateEfficiency();refresh();}
        if(w==bar&&wp==appbars::retry){
            if(!appbars::armed)return 0;
            appbars::cancel();
            if(placing||inMenu)appbars::schedule();else position();
            return 0;
        }
        if(wp==4){KillTimer(bar,4);if(placing||inMenu)appbars::schedule();else position();}
        if(wp==10)checkEdge();
        if(wp==11){KillTimer(dock,11);if(tucked){ShowWindow(dock,SW_HIDE);dockFrost.sync(dock,true);}}
        if(wp==14){KillTimer(bar,14);syncTrack();}
        if(w==bar&&wp==100){KillTimer(bar,100);if(!notifyPaused)connectNotices(false);return 0;}
        if(wp==15)readAlerts();
        if(wp==16){KillTimer(bar,16);hint(hot);}
        if(wp==25){KillTimer(bar,25);refreshBin();}
        if(wp==26){KillTimer(bar,26);if(!connecting.empty())queryNetworks();}
        if(wp==27){KillTimer(bar,27);if(panel==WIFI_LIST){radios();queryNetworks();}}
        if(wp==29&&panel==WIFI_LIST)queryNetworks();
        if(w==bar&&wp==releaseTimer){
            KillTimer(bar,releaseTimer);
            if(closing||!releasePending)return 0;
            if(placing||inMenu||!checkRelease()){scheduleRelease();return 0;}
            const auto generation=appbars::generation;
            const bool pending=appbars::attempts!=0;
            position();
            if(!pending&&generation==appbars::generation&&appbars::settled())retryTaskbar();
            return 0;
        }
        if(w==bar&&wp==taskbarRetry){
            KillTimer(bar,taskbarRetry);
            if(placing||inMenu){retryTaskbar();return 0;}
            if(!appbars::settled()){position();if(!appbars::settled())return 0;}
            startReplacement();
            position();
            if(!startHook&&(opt.winStart||studioPrefs::altTab))bindStartKey(opt.winStart);
            return 0;
        }
        if(wp==17&&guardProcess&&!releasingShell){
            if(WaitForSingleObject(guardProcess,0)!=WAIT_TIMEOUT){
                restoreShell();
                if(++guardExits>=8){recoveryBlocked=true;shellStage("ui.watchdog.blocked");}
                auto generation=appbars::generation;
                position();
                if(generation==appbars::generation&&appbars::settled())retryTaskbar();
            }
            else{
                taskbarAttempts=0;
                LONG pending=shellGuard::read(guardLink.state->secondaryPending);
                if(pending!=secondaryStatus){
                    secondaryStatus=pending;
                    if(preferencesWindow::visible())drawPanel();
                }
            }
        }
        return 0;
    }
    return DefWindowProc(w,msg,wp,lp);
}catch(HRESULT e){
    if(auto s=outputs::owner(w)){
        shellStage("dock.window.failed",DWORD(e));s->profile->enabled=false;
        SetTimer(bar,4,180,nullptr);return 0;
    }
    failure=e;PostQuitMessage(1);return 0;
}
// Optional Claude Code status line. Do not persist session IDs, paths or transcript metadata.
int statusLine()try{
    auto input=GetStdHandle(STD_INPUT_HANDLE);if(GetFileType(input)!=FILE_TYPE_PIPE)return 2;
    string raw;char block[4096];DWORD count=0;
    while(ReadFile(input,block,sizeof(block),&count,nullptr)&&count){
        raw.append(block,count);if(raw.size()>262144)return 2;
    }
    auto limits=ai::onlyLimits(JObject::Parse(utf16(raw)));
    auto path=ai::claudeFile();fs::create_directories(fs::path(path).parent_path());
    if(!recorder::saveFile(path,winrt::to_string(limits.Stringify()),true))return 3;
    string label="Claude";
    for(auto key:{L"five_hour",L"seven_day"})if(limits.HasKey(key)){
        auto pct=limits.GetNamedObject(key).GetNamedNumber(L"used_percentage");
        label+=string(key[0]==L'f'?" | Session ":" | Week ")+to_string(lround(100-pct))+"% left";
    }
    label+="\n";WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),label.data(),DWORD(label.size()),&count,nullptr);
    return 0;
}catch(...){return 1;}
#ifndef DRIFT_DISTRIBUTION
#include "Check.h"
#include "DockReview.h"
#endif
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int){
    if(!wcsncmp(args,L"--guard ",8)){shellDiagnostics::startup.begin();return guardMain(wcstoul(args+8,nullptr,10));}
    health::safe=!wcscmp(args,L"--safe");
    test=!wcscmp(args,L"--test");
    int reviewMode=-1;
    if(!wcsncmp(args,L"--dock-review ",14)){
#ifdef DRIFT_DISTRIBUTION
        return ERROR_INVALID_PARAMETER;
#else
        reviewMode=_wtoi(args+14);
        if(reviewMode<0||reviewMode>5)return ERROR_INVALID_PARAMETER;
        test=true;
#endif
    }
    bool fromLogin=!wcscmp(args,L"--startup");
    if(!test&&(!*args||health::safe||fromLogin)){
        shellDiagnostics::startup.begin();shellStage("build.1.0-preview",0);
        shellStage(fromLogin?"entry.startup":health::safe?"entry.safe":"entry.ordinary");
        shellStage(hasIdentity()?"ui.registered":"ui.loose");
    }
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    try{winrt::init_apartment(winrt::apartment_type::single_threaded);}
    catch(const winrt::hresult_error& e){shellStage("entry.apartment.failed",DWORD(e.code().value));return 1;}
    if(!wcscmp(args,L"--claude-usage"))return statusLine();
    if(!wcscmp(args,L"--prepare-obs")){
        if(recorder::running()||recorder::executable().empty())return 2;
        for(int i=0;i<4;i++)if(!recorder::prepare(i))return 3;
        return 0;
    }
    if(!test&&!health::safe&&!hasIdentity()&&lower(appPath()).find(L"\\registereddrift\\")==Str::npos){
        bool installed=PathFileExistsW((fs::path(appPath()).parent_path()/L"AppxManifest.xml").c_str());
        const wchar_t* target=installed?L"shell:AppsFolder\\Drift.Desktop_sdwnykv89he3t!Drift":L"shell:AppsFolder\\Drift.DesktopPreview_sdwnykv89he3t!Drift";
        UINT32 count=0,length=0;
        auto registered=reinterpret_cast<LONG(WINAPI*)(PCWSTR,UINT32*,PWSTR*,UINT32*,PWSTR)>(
            GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"GetPackagesByPackageFamily"));
        if(installed&&registered)registered(L"Drift.Desktop_sdwnykv89he3t",&count,nullptr,&length,nullptr);
        PIDLIST_ABSOLUTE pid=nullptr;
        if((installed?count!=0:!fromLogin)&&SUCCEEDED(SHParseDisplayName(target,nullptr,&pid,0,nullptr))&&pid){
            SHELLEXECUTEINFOW launch{sizeof(launch)};launch.fMask=SEE_MASK_IDLIST|SEE_MASK_FLAG_NO_UI;
            launch.lpIDList=pid;launch.nShow=SW_SHOWNORMAL;
            BOOL ok=ShellExecuteExW(&launch);CoTaskMemFree(pid);if(ok){shellStage("entry.redirected");return 0;}shellStage("entry.redirect.failed");
        }
    }
    if(!test){once=CreateMutexW(nullptr,FALSE,L"Local\\Drift-Desktop-01");DWORD result=GetLastError();
        if(!once){shellStage("entry.mutex.failed",result);return 1;}
        if(result==ERROR_ALREADY_EXISTS){shellStage("entry.duplicate");CloseHandle(once);return 0;}
        shellStage("entry.owner");}
    try{
        if(!test)shellStage("entry.graphics");
        initGraphics();desk::setup();loadLayout();
        if(!test){
            shellStage(health::safe?"config.safe":"config.loaded",autoDock);
            if(!health::safe)loadTaskbarPreference();
        }
        design::init();design::io(false);style13::io(false);personal::io(false);studioPrefs::io(false);
        if(!test){treatment::load(settings);treatment::accessibility();}
        if(!test){plusui::settingsIO(false);themeUI::load();}if(!test){startArt=readStartArt(opt.startImage);crosshair::load();utility::loadCapture();}motion::preferences();desktops::refresh();
        WNDCLASS wc{};wc.lpfnWndProc=proc;wc.hInstance=instance;wc.lpszClassName=cls;
        wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.style=CS_DBLCLKS;
        if(!RegisterClass(&wc))throw HRESULT_FROM_WIN32(GetLastError());
        auto make=[&](bool activate){
            HWND w=CreateWindowEx(WS_EX_TOOLWINDOW|WS_EX_NOREDIRECTIONBITMAP|WS_EX_TOPMOST|(activate?0:WS_EX_NOACTIVATE),cls,L"Drift",WS_POPUP,0,0,1,1,nullptr,nullptr,instance,nullptr);
            if(!w)throw HRESULT_FROM_WIN32(GetLastError());return w;
        };
        bar=make(false);dock=make(false);pop=make(true);SetWindowTextW(bar,L"Drift bar");
        if(!test){
            companion::window=make(false);SetWindowTextW(companion::window,L"Drift second bar");
            companion::surface.attach(companion::window);
            toast=make(false);toastSurface.attach(toast);
            preview=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TOPMOST,cls,L"Drift preview",WS_POPUP,0,0,1,1,nullptr,nullptr,instance,nullptr);
            edge=CreateWindowEx(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TOPMOST|WS_EX_LAYERED,cls,L"Drift edge",WS_POPUP,0,0,1,1,nullptr,nullptr,instance,nullptr);
            if(!edge)throw HRESULT_FROM_WIN32(GetLastError());
            SetLayeredWindowAttributes(edge,0,1,LWA_ALPHA);
            auto side=[&]{
                HWND w=CreateWindowEx(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TOPMOST|WS_EX_LAYERED,cls,L"Drift dock edge",WS_POPUP,0,0,1,1,nullptr,nullptr,instance,nullptr);
                if(!w)throw HRESULT_FROM_WIN32(GetLastError());
                SetLayeredWindowAttributes(w,0,1,LWA_ALPHA);return w;
            };
            sideA=side();sideB=side();
        }
        strip.attach(bar);shelf.attach(dock);fly.attach(pop);
        tip=make(false);tooltip.attach(tip);
        if(!test)sticky::load();
        if(!test)taskbarCreated=RegisterWindowMessage(L"TaskbarCreated");
        if(reviewMode<0){powerInfo();bindOutput();position();}
        if(test){
#ifndef DRIFT_DISTRIBUTION
            if(reviewMode<0)selfCheck();else dockReview::run(reviewMode);
#endif
            stop();
        }
        else{
            islandEvents::enabled=GetPrivateProfileIntW(L"Experience",L"IslandEvents",1,settings.c_str())!=0;
            registerDrops();
            shellStage(appbars::settled()?"entry.placed":"entry.placement.pending",appbars::generation);
            if(health::safe){opt.winStart=false;notifyEnabled=false;notifyPaused=true;}
            bindStartKey(opt.winStart); // A transient hook failure must not erase the preference.
            if(!health::safe){captureUI::prefs(false);bindings::init();doubleClick::load();}
            RegisterHotKey(bar,1,MOD_CONTROL|MOD_ALT|MOD_SHIFT|MOD_NOREPEAT,'D');
            applyCoverage();
            shellStage("dock.shown",IsWindowVisible(dock)!=FALSE);
            if(!health::safe&&wantTaskbar&&!taskbarAttempts)retryTaskbar();
            clockTimer();watchBin();refreshBin();syncTrack();scanTray();connectNotices(hasIdentity()&&!askedBefore&&!notifyPaused);
            if(!health::safe){
                if(!personal::pack.empty())packs::load(personal::pack);
                iconManager::start();
                sticky::reopen();floating::restoreDesktop();
            }
            SetTimer(bar,102,2500,nullptr);SetTimer(bar,103,18000,nullptr);SetTimer(bar,105,180,nullptr);
            plusui::snapHook=SetWinEventHook(EVENT_SYSTEM_MOVESIZESTART,EVENT_SYSTEM_MOVESIZEEND,nullptr,plusui::dragWindow,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
            agenda::load();reloadSchedule();syncHolidays();getWeather();if(opt.visible(ui::WifiButton)||opt.visible(ui::BluetoothButton))radios();localData();samplePC();
            SetTimer(bar,64,350,nullptr);
            SetTimer(bar,59,1000,nullptr);SetTimer(bar,57,2000,nullptr);SetTimer(bar,54,5000,nullptr);SetTimer(bar,44,3000,nullptr);SetTimer(bar,45,60000,nullptr);SetTimer(bar,48,1800000,nullptr);
            auto a=SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,nullptr,windowEvent,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
            auto b=SetWinEventHook(EVENT_OBJECT_DESTROY,EVENT_OBJECT_HIDE,nullptr,windowEvent,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
            auto location=SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE,EVENT_OBJECT_LOCATIONCHANGE,nullptr,windowEvent,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
            auto c=SetWinEventHook(EVENT_OBJECT_NAMECHANGE,EVENT_OBJECT_NAMECHANGE,nullptr,windowEvent,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
            refresh();liquid::io(false);
            // A daily build never starts acquisition automatically. Preserve saved quality
            // and the OS capability. Only a session-local Settings action can opt in.
            liquid::quality=0;liquid::schedule();if(personal::fresh)SetTimer(bar,125,1200,nullptr);MSG m;
            if(fromLogin&&!health::safe)post(bar,[]{captureUI::atSignIn();});
            shellStage("entry.pump");
            int result;
            while((result=GetMessage(&m,nullptr,0,0))>0){if(utility::padKey(m))continue;TranslateMessage(&m);DispatchMessage(&m);}
            if(result<0){DWORD rc=GetLastError();shellStage("pump.failed",rc);failure=rc?HRESULT_FROM_WIN32(rc):E_FAIL;}
            if(plusui::snapHook)UnhookWinEvent(plusui::snapHook);
            if(location)UnhookWinEvent(location);
            if(a)UnhookWinEvent(a);if(b)UnhookWinEvent(b);if(c)UnhookWinEvent(c);
        }
    }catch(HRESULT e){failure=e;}catch(const winrt::hresult_error& e){failure=e.code().value;}catch(...){failure=E_FAIL;}
    if(!test)shellStage(FAILED(failure)?"entry.failed":"entry.stop",DWORD(failure));
    if(!closing&&bar)stop();
    if(FAILED(failure)){
        wchar_t msg[128];swprintf_s(msg,L"Drift stopped. Windows error 0x%08X",(unsigned)failure);
        if(test){if(auto f=_wfopen(L"check.txt",L"w")){fwprintf(f,L"%ls",msg);fclose(f);}}
        else MessageBox(nullptr,msg,L"Drift",MB_OK|MB_ICONERROR);
    }
    companion::surface={};sprites.clear();songStrip={};secondSong={};playerSong={};toastSurface={};tooltip={};fly={};shelf={};strip={};wic.Reset();dw.Reset();comp.Reset();d2.Reset();gpu.Reset();
    winrt::uninit_apartment();return FAILED(failure)?1:0;
}
