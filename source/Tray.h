struct TrayItem{Str path,name,tip;Str key;Art snapshot;Str liveName;bool eject=false;FILETIME stamp{};Art registryArt;};
vector<TrayItem> tray;
TrayItem ejectItem;
bool trayBusy=false;
bool sameTrayState(const TrayItem& a,const TrayItem& b){
    if(a.path!=b.path||a.name!=b.name||a.liveName!=b.liveName||a.tip!=b.tip||a.key!=b.key)return false;
    return a.snapshot==b.snapshot||(a.snapshot&&b.snapshot&&a.snapshot->w==b.snapshot->w&&
        a.snapshot->h==b.snapshot->h&&a.snapshot->data==b.snapshot->data);
}
int trayScroll=0;
Str trayHint;
bool pinnedTray(const Str& path){return find(trayPins.begin(),trayPins.end(),path)!=trayPins.end();}
void pinTray(Str path){
    trayHint.clear();
    if(pinnedTray(path))erase(trayPins,path);
    else if(trayPins.size()<12)trayPins.push_back(path);
    else trayHint=L"Up to twelve pins";
    persist();drawPanel();drawBar();
}
void redrawTrayPanel();
#include "TrayUpdates.h"
vector<TrayItem> liveTray(const vector<TrayItem>& prior={}){
    // Registry records are hints for hidden icons. Discard stale owners and shell processes.
    vector<TrayItem> found;
    HKEY key=nullptr;
    if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Control Panel\\NotifyIconSettings",0,KEY_READ,&key)!=ERROR_SUCCESS)return found;
    map<Str,pair<FILETIME,size_t>> registrations;
    wchar_t entry[128];
    for(DWORD n=0;n<8192;n++){
        DWORD length=size(entry);FILETIME changed{};
        if(RegEnumKeyExW(key,n,entry,&length,nullptr,nullptr,nullptr,&changed)!=ERROR_SUCCESS)break;
        wchar_t raw[2048]={},tip[512]={};DWORD bytes=sizeof(raw);
        if(RegGetValueW(key,entry,L"ExecutablePath",RRF_RT_REG_SZ,nullptr,raw,&bytes)!=0)continue;
        Str path=raw;
        if(path.size()>38&&path[0]==L'{'&&path[37]==L'}'){
            GUID folder{};PWSTR resolved=nullptr;
            if(SUCCEEDED(CLSIDFromString(path.substr(0,38).c_str(),&folder))&&
                SUCCEEDED(SHGetKnownFolderPath(folder,KF_FLAG_DONT_VERIFY,nullptr,&resolved))){
                path=Str(resolved)+path.substr(38);CoTaskMemFree(resolved);
            }
        }
        if(path.find(L'%')!=Str::npos){
            wchar_t expanded[4096]{};auto len=ExpandEnvironmentStringsW(path.c_str(),expanded,4096);
            if(len&&len<=4096)path=expanded;
        }
        if(!ui::trayCandidate(path))continue;
        // Windows can retain many old icon records after updates. Registry
        // enumeration order does not identify the most recent artwork.
        auto [it,fresh]=registrations.try_emplace(dockKey(path),changed,found.size());
        auto& [stamp,index]=it->second;
        if(!fresh&&CompareFileTime(&changed,&stamp)<=0)continue;
        stamp=changed;
        bytes=sizeof(tip);RegGetValueW(key,entry,L"InitialTooltip",RRF_RT_REG_SZ,nullptr,tip,&bytes);
        if(fresh)found.emplace_back();
        found[index]={path,label(path),tip,entry};found[index].stamp=changed;
    }
    set<Str> live;
    HANDLE processes=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    if(processes!=INVALID_HANDLE_VALUE){
        PROCESSENTRY32W e{sizeof(e)};
        if(Process32FirstW(processes,&e))do{
            for(auto& i:found)if(!_wcsicmp(e.szExeFile,PathFindFileNameW(i.path.c_str()))){
                live.insert(dockKey(processPath(e.th32ProcessID)));break;
            }
        }while(Process32NextW(processes,&e));
        CloseHandle(processes);
    }
    erase_if(found,[&](auto& i){return !live.contains(dockKey(i.path));});
    Ptr<IWICImagingFactory> factory;
    if(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)))){
        for(auto& app:found){
            auto cached=find_if(prior.begin(),prior.end(),[&](auto& old){return old.path==app.path&&old.key==app.key&&CompareFileTime(&old.stamp,&app.stamp)==0;});
            if(cached!=prior.end())app.snapshot=cached->registryArt;
            if(!app.snapshot)app.snapshot=snapshotArt(factory.Get(),key,app.key.c_str());
            if(!app.snapshot)app.snapshot=fileArt(app.path);
            app.registryArt=app.snapshot;
        }
    }
    RegCloseKey(key);
    sort(found.begin(),found.end(),[](auto& a,auto& b){return a.name<b.name;});return found;
}
void mergeLiveTray(vector<TrayItem>& list,TrayItem& eject);
int trayRows();
void scanTray(bool periodic=false){
    if(test||trayBusy)return;
    trayBusy=true;if(!periodic)trayHint.clear();
    background([to=bar,periodic,prior=periodic?tray:vector<TrayItem>{}]{
        auto list=liveTray(prior);
        TrayItem eject;
        try{mergeLiveTray(list,eject);}catch(...){}
        post(to,[list=std::move(list),eject,periodic]()mutable{
            trayBusy=false;trayUpdates::overlay(list);
            if(periodic&&sameTrayState(ejectItem,eject)&&equal(list.begin(),list.end(),tray.begin(),tray.end(),sameTrayState))return;
            tray=std::move(list);mergeBatteries();ejectItem=eject;
            trayScroll=clamp(trayScroll,0,(int)tray.size()-trayRows());
            drawBar();redrawTrayPanel();
        });
    });
}

// Explorer's top-level window has no UIA children when hidden. The XAML
// bridge retains the actual icon buttons in both the taskbar and overflow.
bool trayActionBusy=false;
atomic<unsigned> trayRequest{0};
int trayCenter=0;
HWND overflowWindow(bool includeHidden=false){
    for(auto name:{L"TopLevelWindowForOverflowXamlIsland",L"NotifyIconOverflowWindow"}){
        HWND w=FindWindowW(name,nullptr);
        if(w&&(includeHidden||IsWindowVisible(w)))return w;
    }
    return nullptr;
}
bool matchesTray(const TrayItem& app,const Str& title){
    if(!app.liveName.empty()&&lower(app.liveName)==lower(title))return true;
    return !app.path.starts_with(L"uia:")&&ui::sameTray(app.name,app.tip,title);
}
Str uiaText(IUIAutomationElement* e,int prop,bool fold=true){
    BSTR b=nullptr;
    if(prop==0)e->get_CurrentName(&b);
    else if(prop==1)e->get_CurrentClassName(&b);
    else if(prop==2)e->get_CurrentAutomationId(&b);
    else e->get_CurrentHelpText(&b);
    Str text=b?b:L"";SysFreeString(b);
    text.erase(0,text.find_first_not_of(L" \r\n\t"));
    return fold?lower(text):text;
}
struct TrayButton{
    Ptr<IUIAutomationElement> element;
    Str name,help;
    bool matches(const TrayItem& item)const{
        return matchesTray(item,name)||(!help.empty()&&matchesTray(item,help));
    }
};
struct TrayControls{
    Ptr<IUIAutomation> uia;
    Ptr<IUIAutomationCondition> icons;
    TrayControls(){
        if(FAILED(CoCreateInstance(__uuidof(CUIAutomation),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&uia))))return;
        auto by=[&](PROPERTYID prop,const wchar_t* value){
            Ptr<IUIAutomationCondition> condition;
            VARIANT v{};v.vt=VT_BSTR;v.bstrVal=SysAllocString(value);
            uia->CreatePropertyCondition(prop,v,&condition);VariantClear(&v);return condition;
        };
        auto id=by(UIA_AutomationIdPropertyId,L"NotifyItemIcon");
        auto cls=by(UIA_ClassNamePropertyId,L"SystemTray.NotifyIconView");
        if(id&&cls)uia->CreateOrCondition(id.Get(),cls.Get(),&icons);
    }
    vector<TrayButton> read(HWND host,bool chevronOnly=false){
        vector<TrayButton> result;
        if(!host||!icons)return result;
        auto bridge=FindWindowExW(host,nullptr,L"Windows.UI.Composition.DesktopWindowContentBridge",nullptr);
        auto legacy=FindWindowExW(host,nullptr,L"TrayNotifyWnd",nullptr);
        for(HWND target:{bridge,host,legacy}){
            if(!target)continue;
            Ptr<IUIAutomationElement> root;
            if(FAILED(uia->ElementFromHandle(target,&root))||!root)continue;
            Ptr<IUIAutomationCondition> filter=icons;
            if(chevronOnly||target==legacy||(!bridge&&host==overflowWindow(true))){
                VARIANT v{};v.vt=VT_I4;v.lVal=UIA_ButtonControlTypeId;
                Ptr<IUIAutomationCondition> buttons;
                if(FAILED(uia->CreatePropertyCondition(UIA_ControlTypePropertyId,v,&buttons)))continue;
                filter=buttons;
            }
            Ptr<IUIAutomationElementArray> children;
            if(FAILED(root->FindAll(TreeScope_Descendants,filter.Get(),&children))||!children)continue;
            int n=0;children->get_Length(&n);
            for(int i=0;i<min(n,128);++i){
                Ptr<IUIAutomationElement> el;
                if(FAILED(children->GetElement(i,&el))||!el)continue;
                Str name=uiaText(el.Get(),0,false);
                if(name.empty()||name.size()>512)continue;
                auto key=lower(name);
                bool arrow=key.starts_with(L"show hidden icons")||key==L"hidden icons";
                if(arrow!=chevronOnly||key==L"explorer"||key==L"windows explorer")continue;
                result.push_back({el,name,uiaText(el.Get(),3)});
            }
            if(!result.empty())break;
        }
        return result;
    }
};
HWND batteryWidget(HWND task,const TrayItem& item){
    if(!task||_wcsicmp(PathFindFileNameW(item.path.c_str()),L"WirelessBattery.exe"))return nullptr;
    HWND widget=FindWindowExW(task,nullptr,L"WirelessBatteryWidget",nullptr);
    DWORD pid=0;
    if(!widget||!GetWindowThreadProcessId(widget,&pid)||!pid||
       dockKey(processPath(pid))!=dockKey(item.path))return nullptr;
    return widget;
}
// WARP's registry icon is a launch snapshot. Select the installed client's
// actual status artwork using the current text from its tray button.
Art warpArtwork(const TrayItem& app,const Str& status){
    if(_wcsicmp(PathFindFileNameW(app.path.c_str()),L"Cloudflare WARP.exe"))return {};
    auto state=ui::warpIcon(status);if(state.empty())return {};
    auto path=app.path.substr(0,app.path.find_last_of(L"\\/"))+
        L"\\data\\flutter_assets\\assets\\tray_icons\\icons\\"+state+L".ico";
    HICON icon=(HICON)LoadImageW(nullptr,path.c_str(),IMAGE_ICON,32,32,LR_LOADFROMFILE);
    if(!icon)return {};
    Ptr<IWICImagingFactory> factory;Ptr<IWICBitmap> bitmap;Art art;
    if(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)))&&
       SUCCEEDED(factory->CreateBitmapFromHICON(icon,&bitmap)))art=fromWic(bitmap.Get());
    DestroyIcon(icon);return art;
}
void mergeLiveTray(vector<TrayItem>& list,TrayItem& eject){
    TrayControls controls;
    HWND task=explorerTaskbar();
    auto main=controls.read(task),more=controls.read(overflowWindow(true));
    for(const auto* group:{&main,&more})for(const auto& button:*group){
        if(ui::ejectButton(button.name)){
            DWORD pid=0;GetWindowThreadProcessId(task,&pid);
            eject={processPath(pid),L"Eject devices",button.help,L"",{},button.name,true};
            if(eject.path.empty())eject={};
            continue;
        }
        auto it=find_if(list.begin(),list.end(),[&](auto& entry){return button.matches(entry);});
        if(it!=list.end()){
            it->liveName=button.name;
            if(auto live=warpArtwork(*it,button.name+L" "+button.help))it->snapshot=live;
        }
        else list.push_back({L"uia:"+lower(button.name),compact(button.name,38),button.help,L"",{},button.name});
    }
    // A running process can have old registrations without an active tray icon.
    // Filter those only when both sets of buttons are available.
    if(!main.empty()&&!more.empty()){
        erase_if(list,[task](const auto& item){return item.liveName.empty()&&!batteryWidget(task,item);});
    }
}
bool invokeTrayButton(IUIAutomationElement* e,bool right,bool primaryDefault=false){
    if(primaryDefault&&!right){
        Ptr<IUIAutomationLegacyIAccessiblePattern> action;
        if(SUCCEEDED(e->GetCurrentPatternAs(UIA_LegacyIAccessiblePatternId,IID_PPV_ARGS(&action)))&&action)
            return action->DoDefaultAction()==S_OK;
    }
    if(right){
        Ptr<IUIAutomationElement3> context;
        return SUCCEEDED(e->QueryInterface(IID_PPV_ARGS(&context)))&&context->ShowContextMenu()==S_OK;
    }
    Ptr<IUIAutomationInvokePattern> click;
    if(SUCCEEDED(e->GetCurrentPatternAs(UIA_InvokePatternId,IID_PPV_ARGS(&click)))&&click)
        return click->Invoke()==S_OK;
    Ptr<IUIAutomationLegacyIAccessiblePattern> legacy;
    return SUCCEEDED(e->GetCurrentPatternAs(UIA_LegacyIAccessiblePatternId,IID_PPV_ARGS(&legacy)))&&legacy&&legacy->DoDefaultAction()==S_OK;
}
// An app gesture must never focus Explorer, expand the chevron or send keys.
// Reacquire the element on the worker's COM apartment for each gesture.
bool invokeIcon(const TrayItem& app,bool right,unsigned request,bool primaryDefault){
    TrayControls controls;
    // Prefer the current exact label to a fuzzy match on the wrong icon.
    for(int attempt=0;attempt<2&&request==trayRequest;++attempt){
        Ptr<IUIAutomationElement> best;int score=0;bool ambiguous=false;
        for(HWND host:{explorerTaskbar(),overflowWindow(true)}){
            for(auto& button:controls.read(host)){
                if(request!=trayRequest)return false;
                bool eject=ui::ejectButton(button.name);
                if(app.eject!=eject)continue;
                int rank=eject?4:!app.liveName.empty()&&lower(app.liveName)==lower(button.name)?3:
                    !app.tip.empty()&&lower(app.tip)==lower(button.name)?2:button.matches(app)?1:0;
                if(rank>score){best=button.element;score=rank;ambiguous=false;}
                else if(rank&&rank==score)ambiguous=true;
            }
        }
        if(best&&!ambiguous&&request==trayRequest){
            BOOL available=FALSE;
            if(SUCCEEDED(best->get_CurrentIsEnabled(&available))&&available)
                return invokeTrayButton(best.Get(),right,primaryDefault);
        }
        if(!attempt)Sleep(35);
    }
    return false;
}
// Only the explicit Windows tray shortcut is allowed to expand Explorer's list.
bool openWindowsTray(unsigned request){
    if(overflowWindow())return true;
    TrayControls controls;
    auto arrows=controls.read(explorerTaskbar(),true);
    if(arrows.empty()||request!=trayRequest||!invokeTrayButton(arrows.front().element.Get(),false))return false;
    for(int i=0;i<15&&request==trayRequest;++i){
        if(overflowWindow())return true;
        Sleep(25);
    }
    return false;
}
void trayUnavailable(const TrayItem& item,bool right);

HWND adjustedTray=nullptr;
RECT nativeBounds{};
void restoreOverflow(){
    if(adjustedTray&&IsWindow(adjustedTray))SetWindowPos(adjustedTray,nullptr,nativeBounds.left,nativeBounds.top,0,0,
        SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER|SWP_ASYNCWINDOWPOS);
    adjustedTray=nullptr;KillTimer(bar,46);
}
void showOverflowHere(){
    HWND host=overflowWindow();
    if(!host||adjustedTray||!GetWindowRect(host,&nativeBounds))return;
    adjustedTray=host;
    int width=nativeBounds.right-nativeBounds.left;
    RECT r{};GetWindowRect(bar,&r);
    auto at=byBar(bx(trayCenter),width,nativeBounds.bottom-nativeBounds.top);
    SetWindowPos(host,nullptr,at.x,at.y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_ASYNCWINDOWPOS);
    SetTimer(bar,46,180,nullptr);
}
// Track one newly opened menu for the selected app. The WinEvent callback
// and this state run on Drift's UI thread. Never touch unrelated windows,
// subsequent submenus or existing app windows.
POINT trayMenuOrigin(POINT anchor,RECT work,LONG width,LONG height,LONG pad){
    auto fit=[](LONG wanted,LONG first,LONG last,LONG size,LONG margin){
        LONG gap=min(margin,max(0L,(last-first-size)/2));
        return clamp(wanted,first+gap,max(first+gap,last-size-gap));
    };
    return {fit(anchor.x,work.left,work.right,width,pad),fit(anchor.y,work.top,work.bottom,height,pad)};
}
struct TrayPopup{
    Str key;
    POINT anchor{};
    RECT work{};
    ULONGLONG until=0;
    bool context=false;
} trayPopup;
int trayIconCenter(const TrayItem& item);
void expectTrayPopup(const TrayItem& item,bool right){
    trayPopup={};
    if(item.path.empty()||item.path.starts_with(L"uia:"))return;
    RECT strip{};
    MONITORINFO mi{sizeof(mi)};
    if(!GetWindowRect(bar,&strip)||!GetMonitorInfoW(MonitorFromWindow(bar,MONITOR_DEFAULTTONEAREST),&mi))return;
    auto work=mi.rcWork;
    POINT at=byBar(bx(trayIconCenter(item)),0,0);
    if(item.eject){
        GetCursorPos(&at);at.y+=px(9);
        if(GetMonitorInfoW(MonitorFromPoint(at,MONITOR_DEFAULTTONEAREST),&mi))work=mi.rcWork;
    }
    trayPopup={dockKey(item.path),at,work,GetTickCount64()+1200,right};
}
void positionTrayPopup(HWND w){
    if(trayPopup.key.empty()||GetTickCount64()>trayPopup.until||GetAncestor(w,GA_ROOT)!=w)return;
    wchar_t name[128]{};GetClassNameW(w,name,size(name));
    bool menu=!wcscmp(name,L"#32768");
    bool custom=trayPopup.context&&(!wcscmp(name,L"SDL_app")||
        (GetWindowLongPtrW(w,GWL_STYLE)&WS_POPUP))&&wcscmp(name,L"tooltips_class32");
    if(!menu&&!custom)return;
    DWORD pid=0;GetWindowThreadProcessId(w,&pid);
    if(!pid||dockKey(processPath(pid))!=trayPopup.key)return;
    RECT bounds{};
    if(!GetWindowRect(w,&bounds)||IsRectEmpty(&bounds)||IsZoomed(w)||IsIconic(w))return;
    LONG width=bounds.right-bounds.left,height=bounds.bottom-bounds.top;
    if(!menu&&(width>px(600)||height>px(900)||width<px(30)||height<px(10)))return;
    if(opt.barEdge==ABE_BOTTOM)trayPopup.anchor.y-=height;
    if(opt.barEdge==ABE_RIGHT)trayPopup.anchor.x-=width;
    auto at=trayMenuOrigin(trayPopup.anchor,trayPopup.work,width,height,px(4));
    trayPopup={};
    if(bounds.left!=at.x||bounds.top!=at.y)
        SetWindowPos(w,nullptr,at.x,at.y,0,0,SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER|SWP_ASYNCWINDOWPOS);
}
struct TrayGesture{TrayItem item;bool right=false,primaryDefault=false;};
TrayGesture queuedTray;
void activateTray(TrayItem item,bool right=false,bool primaryDefault=false){
    if(!test&&trayActionBusy&&!item.path.empty()){queuedTray={item,right,primaryDefault};return;}
    if(test||trayActionBusy)return;
    bool nativeList=item.path.empty();
    if(!nativeList&&!item.eject&&!primaryDefault&&opt.trayClickMenu)right=true;
    expectTrayPopup(item,right);
    if(HWND widget=batteryWidget(explorerTaskbar(),item)){
        RECT r{};GetClientRect(widget,&r);
        LPARAM pt=MAKELPARAM(r.right/2,r.bottom/2);
        if(PostMessageW(widget,right?WM_RBUTTONDOWN:WM_LBUTTONDOWN,right?MK_RBUTTON:MK_LBUTTON,pt)&&
           PostMessageW(widget,right?WM_RBUTTONUP:WM_LBUTTONUP,0,pt))return;
    }
    trayActionBusy=true;
    auto request=++trayRequest;
    SetTimer(bar,37,3500,nullptr);
    background([to=bar,item,right,request,nativeList,primaryDefault]{
        bool ok=false;
        try{ok=nativeList?openWindowsTray(request):invokeIcon(item,right,request,primaryDefault);}catch(...){}
        post(to,[item,ok,right,request,nativeList]{
            if(request!=trayRequest)return;
            KillTimer(bar,37);trayActionBusy=false;
            if(!queuedTray.item.path.empty()){
                auto next=exchange(queuedTray,TrayGesture{});
                activateTray(next.item,next.right,next.primaryDefault);return;
            }
            if(!ok){trayPopup={};trayUnavailable(item,right);}
            else if(nativeList)showOverflowHere();
        });
    });
}

TrayItem pendingTray;
constexpr UINT trayClickDelay=217;
void dispatchSingleTray(){
    KillTimer(bar,trayClickDelay);
    if(!pendingTray.path.empty())activateTray(exchange(pendingTray,TrayItem{}));
}
void queueTrayClick(TrayItem item){
    dispatchSingleTray();pendingTray=std::move(item);
    if(!SetTimer(bar,trayClickDelay,GetDoubleClickTime(),nullptr))dispatchSingleTray();
}
void doubleTray(TrayItem item){
    if(!pendingTray.path.empty()&&pendingTray.path!=item.path)dispatchSingleTray();
    KillTimer(bar,trayClickDelay);pendingTray={};activateTray(item,false,true);
}
