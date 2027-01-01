#include "TraySession.h"
#include "TrayLabels.h"
using traySession::Ticket;
struct TrayItem{
    Str path,name,tip,key;Art snapshot;Str liveName;bool eject=false;FILETIME stamp{};Art registryArt;
    traySession::Scope scope{};
    traySession::Process process{};
    traySession::Owner callback{};
    HWND host{};
    vector<int> runtime;
    shared_ptr<atomic<bool>> retired;
    POINT click{};bool anchored=false;
    // Only the action verifier needs the original malformed provider name.
    Str rejectedName;
    Art fallbackLogo;
    vector<Str> alternateKeys; // Only retained until discovery finishes.
    const Str& actionName()const{return rejectedName.empty()?liveName:rejectedName;}
    bool unidentified()const{return !rejectedName.empty()&&path.starts_with(L"uia:");}
};
vector<TrayItem> tray;
TrayItem ejectItem;
traySession::Lane trayBusy,trayActionBusy;
bool sameTrayState(const TrayItem& a,const TrayItem& b){
    if(a.scope!=b.scope||a.process!=b.process||a.callback!=b.callback||a.retired!=b.retired||a.host!=b.host||a.runtime!=b.runtime||
       a.path!=b.path||a.name!=b.name||a.liveName!=b.liveName||a.rejectedName!=b.rejectedName||
       a.tip!=b.tip||a.key!=b.key)return false;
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
Str trayExecutable(HKEY key,const wchar_t* entry){
    wchar_t raw[2048]{};DWORD bytes=sizeof(raw);
    if(RegGetValueW(key,entry,L"ExecutablePath",RRF_RT_REG_SZ,nullptr,raw,&bytes)!=ERROR_SUCCESS)return {};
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
    return path;
}
vector<TrayItem> liveTray(const vector<TrayItem>& prior={}){
    // Registry records are hints for hidden icons. Discard stale owners and shell processes.
    vector<TrayItem> found;
    HKEY key=nullptr;
    if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Control Panel\\NotifyIconSettings",0,KEY_READ,&key)!=ERROR_SUCCESS)return found;
    struct KeyCloser{HKEY key;~KeyCloser(){RegCloseKey(key);}} closer{key};
    map<Str,pair<FILETIME,size_t>> registrations;
    wchar_t entry[128];
    for(DWORD n=0;n<8192;n++){
        DWORD length=size(entry);FILETIME changed{};
        if(RegEnumKeyExW(key,n,entry,&length,nullptr,nullptr,nullptr,&changed)!=ERROR_SUCCESS)break;
        auto path=trayExecutable(key,entry);
        if(!ui::trayCandidate(path))continue;
        // Windows can retain many old icon records after updates. Registry
        // enumeration order does not identify the most recent artwork.
        auto [it,fresh]=registrations.try_emplace(dockKey(path),changed,found.size());
        auto& [stamp,index]=it->second;
        if(fresh)found.emplace_back();
        auto& app=found[index];
        if(!fresh&&CompareFileTime(&changed,&stamp)<=0){app.alternateKeys.emplace_back(entry);continue;}
        if(!fresh)app.alternateKeys.push_back(app.key);
        stamp=changed;
        wchar_t tip[512]{};DWORD bytes=sizeof(tip);
        RegGetValueW(key,entry,L"InitialTooltip",RRF_RT_REG_SZ,nullptr,tip,&bytes);
        app.path=path;app.name=label(path);app.key=entry;app.stamp=changed;
        app.tip=trayLabel::malformed(tip)?L"":tip;
    }
    map<Str,traySession::Process> live;
    HANDLE processes=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    if(processes!=INVALID_HANDLE_VALUE){
        struct SnapshotCloser{HANDLE h;~SnapshotCloser(){CloseHandle(h);}} snapshot{processes};
        PROCESSENTRY32W e{sizeof(e)};
        if(Process32FirstW(processes,&e))do{
            for(auto& i:found)if(!_wcsicmp(e.szExeFile,PathFindFileNameW(i.path.c_str()))){
                auto path=dockKey(processPath(e.th32ProcessID));
                auto [it,first]=live.try_emplace(path);
                if(first)it->second=traySession::process(e.th32ProcessID);
                else it->second={}; // Multiple instances. Bind actions only to the live UIA element.
                break;
            }
        }while(Process32NextW(processes,&e));
    }
    erase_if(found,[&](auto& i){
        auto it=live.find(dockKey(i.path));if(it==live.end())return true;
        i.process=it->second;return false;
    });
    Ptr<IWICImagingFactory> factory;
    if(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)))){
        for(auto& app:found){
            auto cached=find_if(prior.begin(),prior.end(),[&](auto& old){return old.process==app.process&&old.path==app.path&&old.key==app.key&&CompareFileTime(&old.stamp,&app.stamp)==0;});
            if(cached!=prior.end()){
                app.snapshot=cached->registryArt;
                if(!cached->rejectedName.empty())app.fallbackLogo=cached->snapshot;
            }
            if(!app.snapshot)app.snapshot=snapshotArt(factory.Get(),key,app.key.c_str());
            if(!app.snapshot)app.snapshot=fileArt(app.path);
            app.registryArt=app.snapshot;
        }
    }
    sort(found.begin(),found.end(),[](auto& a,auto& b){return a.name<b.name;});return found;
}
void mergeLiveTray(vector<TrayItem>& list,TrayItem& eject,bool discover=false,Ticket request={});
int trayRows();
bool pendingDiscovery=false,pendingRefresh=false;
void scanTray(bool periodic=false,bool discover=false){
    if(test||closing)return;
    if(discover)cancelTrayWork();
    if(trayBusy.busy()){pendingDiscovery|=discover;pendingRefresh|=!periodic;return;}
    auto scope=traySession::capture();
    if(!scope.shell.task){shellTrace(L"Drift: discovery missing shell\n");return;}
    auto request=make_shared<traySession::Request>(scope);
    if(!trayBusy.begin(request))return;
    pendingRefresh=pendingDiscovery=false;
    if(!periodic)trayHint.clear();
    try{
        background([to=bar,periodic,discover,request,prior=tray]{
            vector<TrayItem> list;TrayItem eject;
            bool ok=false;
            try{
                if(request->valid()){
                    list=liveTray(prior);
                    mergeLiveTray(list,eject,discover,request);
                    ok=request->valid();
                }
            }catch(...){}
            post(to,[list=std::move(list),eject,periodic,request,ok]()mutable{
                if(trayBusy.job!=request)return;
                bool publish=trayBusy.finish(request);
                bool again=exchange(pendingRefresh,false),expand=exchange(pendingDiscovery,false);
                if(again||expand){scanTray(false,expand);return;}
                if(!publish||!ok){shellTrace(L"Drift: discovery expired, cancelled or stale\n");return;}
                trayUpdates::overlay(list);
                if(periodic&&sameTrayState(ejectItem,eject)&&equal(list.begin(),list.end(),tray.begin(),tray.end(),sameTrayState))return;
                tray=std::move(list);mergeBatteries();ejectItem=eject;
                trayScroll=clamp(trayScroll,0,(int)tray.size()-trayRows());
                drawBar();redrawTrayPanel();
            });
        });
    }catch(...){trayBusy.cancel();}
}
int trayCenter=0;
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
    Str text(b?b:L"",b?SysStringLen(b):0);SysFreeString(b);
    text.erase(0,text.find_first_not_of(L" \r\n\t"));
    return fold?lower(text):text;
}
vector<int> trayRuntime(IUIAutomationElement* element){
    SAFEARRAY* raw=nullptr;
    auto resultCode=element->GetRuntimeId(&raw);
    if(!raw)return {};
    struct Free{SAFEARRAY* p;~Free(){SafeArrayDestroy(p);}} cleanup{raw};
    if(FAILED(resultCode)||SafeArrayGetDim(raw)!=1||SafeArrayGetElemsize(raw)!=sizeof(int)||raw->rgsabound[0].cElements>64)return {};
    vector<int> result(raw->rgsabound[0].cElements);
    for(size_t i=0;i<result.size();++i){
        LONG index=raw->rgsabound[0].lLbound+LONG(i);
        if(FAILED(SafeArrayGetElement(raw,&index,&result[i])))return {};
    }
    return result;
}
struct TrayButton{
    Ptr<IUIAutomationElement> element;
    Str name,help;
    HWND host{};
    vector<int> runtime;
};
// Resolve artwork independently from the exact UI Automation target.
TrayItem* trayArtwork(vector<TrayItem>& list,const TrayButton& button){
    int best=0;TrayItem* choice=nullptr;
    for(auto& entry:list){
        if(entry.path.starts_with(L"uia:")||!entry.liveName.empty())continue;
        int rank=(!_wcsicmp(entry.name.c_str(),button.name.c_str())||
                  (!entry.tip.empty()&&!_wcsicmp(entry.tip.c_str(),button.name.c_str())))?3:
                 matchesTray(entry,button.name)?2:
                 !button.help.empty()&&matchesTray(entry,button.help)?1:0;
        if(rank>best){best=rank;choice=&entry;}
        else if(rank==best)choice=nullptr;
    }
    return choice;
}
struct TrayControls{
    Ticket request;
    Ptr<IUIAutomation> uia;
    Ptr<IUIAutomationCondition> icons;
    explicit TrayControls(Ticket t):request(std::move(t)){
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
        auto& shell=request->scope.shell;
        if(!host||!icons||!request->valid()||appbars::owner(host)!=shell.pid)return result;
        auto bridge=FindWindowExW(host,nullptr,L"Windows.UI.Composition.DesktopWindowContentBridge",nullptr);
        auto legacy=FindWindowExW(host,nullptr,L"TrayNotifyWnd",nullptr);
        for(HWND target:{bridge,host,legacy}){
            if(!target||appbars::owner(target)!=shell.pid||!request->active())continue;
            Ptr<IUIAutomationElement> root;
            if(FAILED(uia->ElementFromHandle(target,&root))||!root)continue;
            Ptr<IUIAutomationCondition> filter=icons;
            if(chevronOnly||target==legacy||(!bridge&&host==traySession::overflow(shell,true))){
                VARIANT v{};v.vt=VT_I4;v.lVal=UIA_ButtonControlTypeId;
                Ptr<IUIAutomationCondition> buttons;
                if(FAILED(uia->CreatePropertyCondition(UIA_ControlTypePropertyId,v,&buttons)))continue;
                filter=buttons;
            }
            Ptr<IUIAutomationElementArray> children;
            if(FAILED(root->FindAll(TreeScope_Descendants,filter.Get(),&children))||!children)continue;
            int n=0;children->get_Length(&n);
            for(int i=0;i<min(n,128)&&request->active();++i){
                Ptr<IUIAutomationElement> el;
                if(FAILED(children->GetElement(i,&el))||!el)continue;
                Str name=uiaText(el.Get(),0,false);
                if(name.empty()||name.size()>512)continue;
                auto key=lower(name);
                bool arrow=key.starts_with(L"show hidden icons")||key==L"hidden icons";
                BOOL enabled=FALSE;
                if(FAILED(el->get_CurrentIsEnabled(&enabled))||!enabled)continue;
                if(arrow!=chevronOnly||key==L"explorer"||key==L"windows explorer")continue;
                int pid=0;
                if(FAILED(el->get_CurrentProcessId(&pid))||DWORD(pid)!=shell.pid)continue;
                auto help=uiaText(el.Get(),3);
                if(help.size()>512||trayLabel::malformed(help))help.clear();
                result.push_back({el,name,std::move(help),host,trayRuntime(el.Get())});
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
    struct IconCloser{HICON icon;~IconCloser(){DestroyIcon(icon);}} closer{icon};
    Ptr<IWICImagingFactory> factory;Ptr<IWICBitmap> bitmap;Art art;
    if(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)))&&
       SUCCEEDED(factory->CreateBitmapFromHICON(icon,&bitmap)))art=fromWic(bitmap.Get());
    return art;
}
// Explorer builds the overflow accessibility tree lazily. Only an explicit
// expansion may initialize it. Never toggle an existing panel or poll on idle.
bool sameButton(const TrayButton& button,const Ticket& request){
    if(!request->active()||button.runtime.empty())return false;
    auto& id=request->scope.shell;
    BOOL enabled=FALSE;
    int pid=0;
    auto e=button.element.Get();
    return SUCCEEDED(e->get_CurrentIsEnabled(&enabled))&&enabled&&
        SUCCEEDED(e->get_CurrentProcessId(&pid))&&DWORD(pid)==id.pid&&
        trayRuntime(e)==button.runtime&&uiaText(e,0,false)==button.name&&
        (button.host==id.task||button.host==traySession::overflow(id,true))&&request->valid();
}
void discoverOverflow(TrayControls& controls){
    auto& request=controls.request;
    auto& id=request->scope.shell;
    if(traySession::overflow(id,true))return;
    auto arrows=controls.read(id.task,true);
    if(arrows.size()!=1)return;
    Ptr<IUIAutomationInvokePattern> toggle;
    auto& arrow=arrows.front();
    if(FAILED(arrow.element->GetCurrentPatternAs(UIA_InvokePatternId,IID_PPV_ARGS(&toggle)))||
       !toggle||!sameButton(arrow,request)||traySession::overflow(id,true)||toggle->Invoke()!=S_OK)return;
    for(int i=0;i<30&&request->active();++i){
        Sleep(15);
        if(auto host=traySession::overflow(id)){
            if(sameButton(arrow,request)&&traySession::overflow(id)==host)toggle->Invoke();
            break;
        }
    }
}
#include "TrayRegistration.h"
void mergeLiveTray(vector<TrayItem>& list,TrayItem& eject,bool discover,Ticket request){
    if(!request)request=make_shared<traySession::Request>(traySession::Scope{appbars::probe(),0});
    TrayControls controls(request);
    auto& scope=request->scope;
    auto task=scope.shell.task;
    if(!controls.icons){
        shellTrace(L"Drift: tray automation unavailable\n");request->cancelled=true;return;
    }
    if(discover)discoverOverflow(controls);
    auto main=controls.read(task),more=controls.read(traySession::overflow(scope.shell,true));
    trayRegistration::Catalog registrations;
    for(const auto* group:{&main,&more})for(const auto& button:*group){
        if(!request->active())break;
        TrayItem* item=nullptr;
        bool rejected=trayLabel::malformed(button.name);
        if(rejected){
            item=registrations.resolve(list,button,*group,request);
            if(!item){
                list.push_back({trayLabel::temporaryKey(button.host,button.runtime),L"Tray app"});
                item=&list.back();
            }else{
                // The cached icon may belong to a different UID or show
                // stale connection status. Prefer the executable's logo.
                item->snapshot=item->fallbackLogo?item->fallbackLogo:fileArt(item->path);
            }
            item->rejectedName=button.name;
        }else if(ui::ejectButton(button.name)){
            eject={processPath(scope.shell.pid),L"Eject devices",button.help,L"",{},button.name,true};
            if(eject.path.empty()){eject={};continue;}
            item=&eject;
        }else{
            item=trayArtwork(list,button);
            if(!item){
                list.push_back({L"uia:"+lower(button.name),trayLabel::clip(button.name,38),button.help});
                item=&list.back();
            }
            if(auto live=warpArtwork(*item,button.name+L" "+button.help))item->snapshot=live;
        }
        item->liveName=rejected?item->name:button.name;
        item->host=button.host;item->runtime=button.runtime;item->scope=scope;
    }
    erase_if(list,[&](auto& item){
        item.fallbackLogo.reset();
        item.alternateKeys.clear();
        if(!item.liveName.empty())return false;
        auto w=batteryWidget(task,item);
        if(!w)return true;
        item.scope=scope;item.callback=traySession::ownerOf(w);return false;
    });
}
bool targetLive(const TrayItem& item){
    if(item.retired&&*item.retired)return false;
    if(item.callback.window&&!item.callback.valid())return false;
    return !item.process.pid||traySession::process(item.process.pid)==item.process;
}
bool invokeTrayButton(const TrayButton& button,const Ticket& request,const TrayItem* item,bool right,bool primaryDefault){
    auto e=button.element.Get();
    auto valid=[&]{
        if(!sameButton(button,request)||(item&&!targetLive(*item))||!request->active())return false;
        request->invoked->store(GetTickCount());
        return true;
    };
    if(right){
        Ptr<IUIAutomationElement3> context;
        return SUCCEEDED(e->QueryInterface(IID_PPV_ARGS(&context)))&&context&&valid()&&context->ShowContextMenu()==S_OK;
    }
    Ptr<IUIAutomationLegacyIAccessiblePattern> legacy;
    if(primaryDefault&&SUCCEEDED(e->GetCurrentPatternAs(UIA_LegacyIAccessiblePatternId,IID_PPV_ARGS(&legacy)))&&legacy)
        return valid()&&legacy->DoDefaultAction()==S_OK;
    Ptr<IUIAutomationInvokePattern> click;
    if(SUCCEEDED(e->GetCurrentPatternAs(UIA_InvokePatternId,IID_PPV_ARGS(&click)))&&click)
        return valid()&&click->Invoke()==S_OK;
    return !primaryDefault&&SUCCEEDED(e->GetCurrentPatternAs(UIA_LegacyIAccessiblePatternId,IID_PPV_ARGS(&legacy)))&&
        legacy&&valid()&&legacy->DoDefaultAction()==S_OK;
}
// Registry and fuzzy labels may decorate a button. Only an exact live element
// in the original host can receive its action, including after a retry.
bool invokeIcon(const TrayItem& app,bool right,const Ticket& request,bool primaryDefault){
    if(!targetLive(app)||!request->valid()||app.scope!=request->scope){
        shellTrace(L"Drift: retired icon, owner or shell changed\n");return false;
    }
    auto& shell=app.scope.shell;
    if(app.runtime.empty()&&app.callback.window&&app.callback.window==batteryWidget(shell.task,app)){
        HWND widget=app.callback.window;
        RECT r{};
        if(!GetClientRect(widget,&r)||!app.callback.valid()||!request->valid())return false;
        LPARAM pt=MAKELPARAM(r.right/2,r.bottom/2);
        request->invoked->store(GetTickCount());
        return PostMessageW(widget,right?WM_RBUTTONDOWN:WM_LBUTTONDOWN,right?MK_RBUTTON:MK_LBUTTON,pt)&&
            app.callback.valid()&&PostMessageW(widget,right?WM_RBUTTONUP:WM_LBUTTONUP,0,pt);
    }
    if(app.runtime.empty()||app.liveName.empty()){
        shellTrace(L"Drift: no live tray automation identity\n");return false;
    }
    TrayControls controls(request);
    for(int attempt=0;attempt<2&&request->active();++attempt){
        if(app.host!=shell.task&&app.host!=traySession::overflow(shell,true))return false;
        auto buttons=controls.read(app.host);
        const TrayButton* match=nullptr;
        for(auto& button:buttons){
            if(button.name!=app.actionName()||button.runtime!=app.runtime||app.eject!=ui::ejectButton(button.name))continue;
            if(match)return false;
            match=&button;
        }
        if(match)return invokeTrayButton(*match,request,&app,right,primaryDefault);
        if(!attempt)Sleep(35);
    }
    return false;
}
HWND openWindowsTray(const Ticket& request){
    auto& id=request->scope.shell;
    if(!request->valid())return nullptr;
    if(traySession::overflow(id))return nullptr; // Leave an already-open native window alone.
    TrayControls controls(request);
    auto arrows=controls.read(id.task,true);
    if(arrows.size()!=1||traySession::overflow(id)||!invokeTrayButton(arrows.front(),request,nullptr,false,false))return nullptr;
    for(int i=0;i<15&&request->active();++i){
        if(auto host=traySession::overflow(id))return host;
        Sleep(25);
    }
    return nullptr;
}
// Capture the originating message before deferral or UIA delivery. GetMessagePos
// is already in desktop pixels in this per-monitor-aware thread.
void captureTrayPoint(TrayItem& item){
    if(item.anchored)return;
    auto value=GetMessagePos();
    item.click={GET_X_LPARAM(value),GET_Y_LPARAM(value)};
    item.anchored=true;
}
POINT trayMenuOrigin(POINT,RECT,LONG,LONG,LONG);
traySession::Placement adjustedTray;
void restoreOverflow(){
    auto old=exchange(adjustedTray,{});
    KillTimer(bar,46);
    if(old.matches())SetWindowPos(old.window,nullptr,old.original.left,old.original.top,0,0,
        SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER|SWP_ASYNCWINDOWPOS);
}
void showOverflowHere(HWND host,traySession::Scope scope,POINT point){
    if(!host||adjustedTray.window||!scope.current()||traySession::overflow(scope.shell)!=host)return;
    traySession::Placement entry{scope,host};
    DWORD pid=0;
    entry.thread=GetWindowThreadProcessId(host,&pid);
    entry.dpi=GetDpiForWindow(host);entry.monitor=MonitorFromWindow(host,MONITOR_DEFAULTTONEAREST);
    MONITORINFO info{sizeof(info)};
    if(!entry.thread||pid!=scope.shell.pid||!entry.dpi||!GetMonitorInfoW(entry.monitor,&info)||
       !GetWindowRect(host,&entry.original)||IsRectEmpty(&entry.original))return;
    entry.work=info.rcWork;entry.originalRole=traySession::role(host);
    entry.until=GetTickCount64()+30000;
    auto& r=entry.original;
    MONITORINFO target{sizeof(target)};
    if(!GetMonitorInfoW(MonitorFromPoint(point,MONITOR_DEFAULTTONULL),&target))return;
    auto at=trayMenuOrigin(point,target.rcWork,r.right-r.left,r.bottom-r.top,4);
    entry.expected=r;
    if(!entry.matches()||!SetTimer(bar,46,180,nullptr))return;
    OffsetRect(&entry.expected,at.x-r.left,at.y-r.top);
    if(SetWindowPos(host,nullptr,at.x,at.y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_ASYNCWINDOWPOS))
        adjustedTray=entry;
    else KillTimer(bar,46);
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
    traySession::Owner owner;
    traySession::Scope scope;
    shared_ptr<atomic<DWORD>> invoked;
    POINT anchor{};
    RECT work{};
    ULONGLONG until=0;
    shared_ptr<atomic<bool>> retired;
} trayPopup;
int trayIconCenter(const TrayItem& item);
void expectTrayPopup(const TrayItem& item,const Ticket& request){
    trayPopup={};
    if(!item.callback.window||!item.callback.valid()||(item.retired&&*item.retired)){
        shellTrace(L"Drift: no verified menu owner, leaving native placement\n");return;
    }
    MONITORINFO mi{sizeof(mi)};
    auto at=item.anchored?item.click:byBar(bx(trayIconCenter(item)),0,0);
    if(!GetMonitorInfoW(MonitorFromPoint(at,MONITOR_DEFAULTTONULL),&mi))return;
    trayPopup={item.callback,item.scope,request->invoked,at,mi.rcWork,GetTickCount64()+1200,item.retired};
}
void positionTrayPopup(HWND w,DWORD eventTime){
    if(!trayPopup.invoked||GetTickCount64()>trayPopup.until)return;
    auto start=trayPopup.invoked->load();
    auto& owner=trayPopup.owner;
    if(trayPopup.retired&&*trayPopup.retired)return;
    if(!start||DWORD(eventTime-start)>1200||GetWindow(w,GW_OWNER)!=owner.window||GetAncestor(w,GA_ROOT)!=w)return;
    wchar_t name[64]{};
    if(!GetClassNameW(w,name,size(name))||wcscmp(name,L"#32768")||
       !trayPopup.scope.current()||!owner.valid()||traySession::ownerOf(w).app!=owner.app)return;
    RECT bounds{};
    if(!GetWindowRect(w,&bounds)||IsRectEmpty(&bounds)||!IsWindowVisible(w))return;
    LONG width=bounds.right-bounds.left,height=bounds.bottom-bounds.top;
    MONITORINFO target{sizeof(target)};
    if(!GetMonitorInfoW(MonitorFromPoint(trayPopup.anchor,MONITOR_DEFAULTTONULL),&target)||
       !EqualRect(&trayPopup.work,&target.rcWork))return;
    auto at=trayMenuOrigin(trayPopup.anchor,trayPopup.work,width,height,4);
    trayPopup={};
    if(bounds.left!=at.x||bounds.top!=at.y)
        SetWindowPos(w,nullptr,at.x,at.y,0,0,SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER|SWP_ASYNCWINDOWPOS);
}
struct TrayGesture{
    TrayItem item;
    bool right=false,primaryDefault=false;
    Ticket request;
};
TrayGesture queuedTray;
TrayItem pendingTray;
uint64_t clickDue=0;
constexpr UINT trayClickDelay=217;
void clearTrayClick(){
    KillTimer(bar,trayClickDelay);pendingTray={};clickDue=0;
}
void cancelTrayDiscovery(){
    trayBusy.cancel();pendingDiscovery=pendingRefresh=false;
}
void cancelTrayWork(){
    clearTrayClick();cancelTrayDiscovery();
    trayActionBusy.cancel();trayPopup={};queuedTray={};
    KillTimer(bar,37);restoreOverflow();
}
void trayShellChanged(){
    auto scope=traySession::capture();
    if(trayBusy.job&&trayBusy.job->scope!=scope)cancelTrayDiscovery();
    if(trayActionBusy.job&&trayActionBusy.job->scope!=scope){
        trayActionBusy.cancel();KillTimer(bar,37);
    }
    if(queuedTray.request&&queuedTray.request->scope!=scope)queuedTray={};
    if(adjustedTray.window&&adjustedTray.scope!=scope)restoreOverflow();
    if(trayPopup.invoked&&trayPopup.scope!=scope)trayPopup={};
    if(!pendingTray.path.empty()&&pendingTray.scope!=scope)clearTrayClick();
    if(trayUpdates::receiver&&trayUpdates::bound!=scope)trayUpdates::stop();
    if(!tray.empty()&&tray.front().scope!=scope){tray.clear();trayScroll=0;}
    if(ejectItem.scope!=scope)ejectItem={};
    trayUpdates::start();
}
void runTrayGesture(TrayGesture action){
    auto request=action.request;
    if(!request||!request->scope.current()||!trayActionBusy.begin(request))return;
    auto remaining=request->deadline-GetTickCount64();
    if(remaining>3500||!SetTimer(bar,37,UINT(remaining),nullptr)){trayActionBusy.cancel();return;}
    expectTrayPopup(action.item,request);
    try{
        background([to=bar,action=std::move(action),request]{
            bool nativeList=action.item.path.empty(),ok=false;
            HWND host=nullptr;
            try{
                if(nativeList){host=openWindowsTray(request);ok=host!=nullptr;}
                else ok=invokeIcon(action.item,action.right,request,action.primaryDefault);
            }catch(...){}
            post(to,[ok,request,nativeList,host,point=action.item.click]{
                if(trayActionBusy.job!=request)return;
                bool apply=trayActionBusy.finish(request);
                KillTimer(bar,37);
                if(queuedTray.request){
                    runTrayGesture(exchange(queuedTray,{}));return;
                }
                if(!apply||!ok){
                    trayPopup={};
                    shellTrace(apply?L"Drift: tray target changed or action unsupported\n":L"Drift: stale tray action\n");
                    if(apply&&!nativeList)scanTray(true);
                }else if(nativeList)showOverflowHere(host,request->scope,point);
            });
        });
    }catch(...){KillTimer(bar,37);trayActionBusy.cancel();trayPopup={};}
}
void expireTrayGesture(){
    auto request=trayActionBusy.job;
    if(!request||GetTickCount64()<request->deadline)return; // queued tick from an earlier action
    KillTimer(bar,37);trayActionBusy.cancel();trayPopup={};
    if(queuedTray.request&&!queuedTray.request->active())queuedTray={};
}
void activateTray(TrayItem item,bool right=false,bool primaryDefault=false){
    if(test||closing)return;
    auto scope=traySession::capture();
    bool nativeList=item.path.empty();
    if(!scope.shell.task||(!nativeList&&scope!=item.scope)){
        shellTrace(L"Drift: stale tray request\n");return;
    }
    captureTrayPoint(item);
    clearTrayClick();cancelTrayDiscovery();
    if(!nativeList&&!item.eject&&!primaryDefault&&opt.trayClickMenu)right=true;
    trayPopup={};trayActionBusy.cancel();
    TrayGesture action{std::move(item),right,primaryDefault,make_shared<traySession::Request>(scope)};
    if(trayActionBusy.busy()){queuedTray=std::move(action);return;}
    queuedTray={};runTrayGesture(std::move(action));
}
void dispatchSingleTray(){
    auto now=GetTickCount64();
    if(now<clickDue)return;
    if(now-clickDue>3500){clearTrayClick();return;}
    auto item=std::move(pendingTray);clearTrayClick();
    if(!item.path.empty()&&item.scope.current())activateTray(std::move(item));
}
void queueTrayClick(TrayItem item){
    clearTrayClick();
    if(!item.scope.current())return;
    cancelTrayDiscovery();trayActionBusy.cancel();queuedTray={};trayPopup={};
    captureTrayPoint(item);pendingTray=std::move(item);
    auto delay=GetDoubleClickTime();clickDue=GetTickCount64()+delay;
    if(!SetTimer(bar,trayClickDelay,delay,nullptr)){clickDue=GetTickCount64();dispatchSingleTray();}
}
void doubleTray(TrayItem item){
    bool same=!pendingTray.path.empty()&&pendingTray.scope==item.scope&&pendingTray.path==item.path&&
        pendingTray.host==item.host&&pendingTray.runtime==item.runtime&&pendingTray.callback==item.callback&&
        pendingTray.process==item.process&&pendingTray.retired==item.retired;
    bool changed=!pendingTray.path.empty()&&!same;
    clearTrayClick();
    if(!changed)activateTray(std::move(item),false,true);
}
