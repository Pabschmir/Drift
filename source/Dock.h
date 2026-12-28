#include <filesystem>
#include "DockGroups.h"
#include "DockUX.h"
vector<HWND> recentWindows;
struct FrameQuery{DWORD frame,child;};
BOOL CALLBACK frameChild(HWND child,LPARAM data){
    auto& q=*reinterpret_cast<FrameQuery*>(data);
    DWORD pid=0;GetWindowThreadProcessId(child,&pid);
    if(!pid||pid==q.frame)return TRUE;
    wchar_t clsName[128]{};GetClassNameW(child,clsName,128);
    if(!_wcsicmp(clsName,L"Windows.UI.Core.CoreWindow")){q.child=pid;return FALSE;}
    return TRUE;
}
DWORD dockProcess(HWND w,DWORD pid){
    wchar_t name[96]{};GetClassNameW(w,name,96);
    if(_wcsicmp(name,L"ApplicationFrameWindow"))return pid;
    FrameQuery q{pid,0};EnumChildWindows(w,frameChild,(LPARAM)&q);
    return q.child?q.child:pid;
}
Str windowExe(HWND w){
    DWORD pid=0;if(!w||!GetWindowThreadProcessId(w,&pid))return {};
    return processPath(dockProcess(w,pid));
}
Str packageId(HWND w){
    DWORD pid=0;if(!w||!GetWindowThreadProcessId(w,&pid))return {};
    HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,dockProcess(w,pid));
    if(!h)return {};
    using ReadId=LONG(WINAPI*)(HANDLE,UINT32*,PWSTR);
    auto fn=(ReadId)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"GetApplicationUserModelId");
    wchar_t id[512]{};UINT32 n=512;
    bool ok=fn&&fn(h,&n,id)==ERROR_SUCCESS;CloseHandle(h);return ok?Str(id):Str();
}
bool matchesDockWindow(const Item& app,HWND window){
    if(!IsWindow(window)||!app.owns(window))return false;
    DWORD pid=0;GetWindowThreadProcessId(window,&pid);
    return pid&&dockKey(windowExe(window))==app.key;
}
HWND preferredWindow(const Item& item){
    return shelfui::primary(item,recentWindows,[&](HWND w){return matchesDockWindow(item,w);});
}
void focusDockWindow(HWND window){
    if(IsIconic(window))ShowWindowAsync(window,SW_RESTORE);
    SetForegroundWindow(window);
}
vector<Str> pins,trayPins;
struct Group {Str name;vector<Str> apps;map<Str,Str> aliases;};
vector<Group> folders{{L"Tools",{}}};
int activeFolder=0;
bool validGroup(int i){return i>=0&&i<(int)folders.size();}
vector<Str>& folderApps(){
    if(!validGroup(activeFolder))activeFolder=0;
    return folders.at(activeFolder).apps;
}
bool notifyPaused=false,askedBefore=false,sideGesture=true;
Str groupKey(int k){return k==0?L"Tools":L"Folder"+to_wstring(k);}

bool autoDock=true,replaceBar=false,notifyEnabled=false;
vector<Item> items;
int shelfWidth=0,hover=-1;
HWND active=nullptr;
shelfui::Order shelfOrder;
bool movingDock=false;
void reconcileDock(){shelfOrder.reconcile(int(pins.size()),int(folders.size()));}
float slot(int i){
    float x=22;
    for(int j=0;j<i;++j)x+=shelfui::span(items[j]);
    return x+(items[i].kind==BIN?32:shelfui::span(items[i])*.5f);
}
void saveDockOrder(){
    WritePrivateProfileStringW(L"Layout",L"DockOrder",ui::encode(shelfOrder.ids).c_str(),settings.c_str());
}
void saveLayout(){
    // Start new portable INIs as UTF-16 so non-ASCII shortcut names round-trip.
    HANDLE file=CreateFileW(settings.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file!=INVALID_HANDLE_VALUE){WORD bom=0xFEFF;DWORD n;WriteFile(file,&bom,2,&n,nullptr);CloseHandle(file);}
    auto put=[](PCWSTR key,Str value){
        wchar_t old[4096]{};
        GetPrivateProfileStringW(L"Layout",key,L"",old,4096,settings.c_str());
        if(value!=old)WritePrivateProfileStringW(L"Layout",key,value.c_str(),settings.c_str());
    };
    auto save=[&](PCWSTR key,int val){put(key,to_wstring(val));};
    save(L"Zoom",zoom);save(L"CenteredClock",centerClock);save(L"LowDock",lowDock);save(L"Hide",autoDock);save(L"Notify",notifyEnabled);
    save(L"DockSides",sideGesture);save(L"NotifyPaused",notifyPaused);save(L"Asked",askedBefore);
    opt.profile(true);
    save(L"Groups",(int)folders.size());
    reconcileDock();put(L"DockOrder",ui::encode(shelfOrder.ids));
    vector<wchar_t> previous(32768);
    for(int k=-2;k<8;k++){
        Str key=k==-2?L"Pins":k==-1?L"Tray":groupKey(k);
        auto section=key.c_str();
        auto n=GetPrivateProfileSectionW(section,previous.data(),DWORD(previous.size()),settings.c_str());
        if(k>=(int)folders.size()){
            if(n)WritePrivateProfileString(section,nullptr,nullptr,settings.c_str());
            continue;
        }
        auto& v=k==-2?pins:k==-1?trayPins:folders[k].apps;
        Str block;
        auto entry=[&](Str name,Str value){block+=name+L"="+value;block.push_back(0);};
        if(k>=0)entry(L"Title",folders[k].name);
        entry(L"Count",to_wstring(v.size()));
        for(int i=0;i<int(v.size());i++){
            entry(to_wstring(i),v[i]);
            if(k>=0&&folders[k].aliases.contains(v[i]))entry(L"Name"+to_wstring(i),folders[k].aliases.at(v[i]));
        }
        if(block.size()==n&&equal(block.begin(),block.end(),previous.begin()))continue;
        if(block.size()<32766&&WritePrivateProfileSectionW(section,block.c_str(),settings.c_str()))continue;
        for(auto p=block.c_str();*p;p+=wcslen(p)+1){
            Str row=p;auto eq=row.find(L"=");
            WritePrivateProfileStringW(section,row.substr(0,eq).c_str(),p+eq+1,settings.c_str());
        }
    }
}
void persist(){if(!test)saveLayout();}
void loadLayout(Str fileOverride={}){
    wchar_t win[MAX_PATH],sys[MAX_PATH];GetWindowsDirectory(win,MAX_PATH);GetSystemDirectory(sys,MAX_PATH);
    pins={Str(win)+L"\\explorer.exe",Str(sys)+L"\\notepad.exe"};
    if(!test)pins.insert(pins.begin(),startTarget);
    folders[0].apps={Str(sys)+L"\\calc.exe",Str(sys)+L"\\control.exe",Str(sys)+L"\\Taskmgr.exe",Str(sys)+L"\\cmd.exe"};
    shelfOrder.ids.clear();
    if(test&&fileOverride.empty())return;
    wchar_t file[4096];GetModuleFileNameW(nullptr,file,size(file));PathRemoveFileSpec(file);settings=Str(file)+L"\\Drift.ini";
    if(!fileOverride.empty())settings=fileOverride;
    else if(PathFileExistsW((std::filesystem::path(file)/L"Drift.msix.txt").c_str())){
        // MSIX installs are read-only. Keep notes, cache and preferences across updates.
        PWSTR local=nullptr;check(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&local));
        auto data=std::filesystem::path(local)/L"Drift";CoTaskMemFree(local);
        std::filesystem::create_directories(data);settings=(data/L"Drift.ini").wstring();
    }
    auto opt=[](const wchar_t* key,int val){return GetPrivateProfileInt(L"Layout",key,val,settings.c_str());};
    zoom=clamp((int)opt(L"Zoom",150),100,170);centerClock=opt(L"CenteredClock",0);lowDock=opt(L"LowDock",0);autoDock=opt(L"Hide",1);notifyEnabled=opt(L"Notify",0);
    sideGesture=opt(L"DockSides",1);notifyPaused=opt(L"NotifyPaused",0);askedBefore=opt(L"Asked",0);
    ::opt.profile(false);
    wchar_t sequence[1024]{};
    GetPrivateProfileStringW(L"Layout",L"DockOrder",L"",sequence,1024,settings.c_str());
    shelfOrder.ids=ui::decode(sequence,shelfui::Order::limit);
    folders.resize(clamp((int)opt(L"Groups",1),1,8));
    for(int k=-2;k<(int)folders.size();k++){
        Str key=k==-2?L"Pins":k==-1?L"Tray":groupKey(k);
        auto section=key.c_str();
        auto v=k==-2?&pins:k==-1?&trayPins:&folders[k].apps;
        if(k>=0){
            folders[k].aliases.clear();wchar_t title[64]{};
            GetPrivateProfileString(section,L"Title",section,title,64,settings.c_str());folders[k].name=title;
        }
        int n=GetPrivateProfileInt(section,L"Count",-1,settings.c_str());
        if(n<0)continue;
        v->clear();
        for(int i=0;i<min(n,k==-2?shelfui::maxPins:12);i++){
            wchar_t s[2048];
            if(GetPrivateProfileString(section,to_wstring(i).c_str(),L"",s,size(s),settings.c_str())){
                v->push_back(k==-1?Str(s):dockTarget(s));
                wchar_t name[128]{};
                if(k>=0&&GetPrivateProfileString(section,(L"Name"+to_wstring(i)).c_str(),L"",name,size(name),settings.c_str()))
                    folders[k].aliases[v->back()]=name;
            }
        }
    }
}
#include "AppIcons.h"
BOOL CALLBACK collect(HWND w,LPARAM data){
    if(!IsWindowVisible(w)||!GetWindowTextLength(w)||GetWindow(w,GW_OWNER)||(GetWindowLongPtr(w,GWL_EXSTYLE)&WS_EX_TOOLWINDOW)||w==GetShellWindow())return TRUE;
    DWORD cloaked=0,pid=0;DwmGetWindowAttribute(w,DWMWA_CLOAKED,&cloaked,sizeof cloaked);
    if(cloaked)return TRUE;
    GetWindowThreadProcessId(w,&pid);
    if(pid==GetCurrentProcessId())return TRUE;
    auto& list=*reinterpret_cast<vector<Item>*>(data);
    Str path=processPath(dockProcess(w,pid));if(path.empty())return TRUE;
    auto key=dockKey(path);
    if(key.ends_with(L"\\steam.exe")&&StrStrIW(path.c_str(),L"\\bin\\cef\\")&&PathFileExistsW(key.c_str()))path=key;
    addDockApp(list,path,key,w);
    return TRUE;
}
// The shell owns window lifetimes. Reconcile visible desktop windows on relevant events.
vector<Item> windowList(){
    vector<Item> list;
    reconcileDock();
    for(int token:shelfOrder.ids){
        size_t before=list.size();
        if(token>=shelfui::Order::divider)list.push_back({L"",L"Separator",nullptr,DIVIDER});
        else if(token>=shelfui::Order::folder){
            int k=token-shelfui::Order::folder;
            list.push_back({L"",folders[k].name,nullptr,FOLDER,false,k});
        }else addDockApp(list,pins[token],pinKey(pins[token]),nullptr);
        if(list.size()>before)list.back().token=token;
    }
    auto fixed=list.size();
    if(!test)EnumWindows(collect,(LPARAM)&list);
    stable_sort(list.begin()+fixed,list.end(),[](const Item& a,const Item& b){
        return dockOrder(items,a)<dockOrder(items,b);
    });
    shelfui::divideRunning(list,fixed);

    list.push_back({L"",L"Recycle Bin",nullptr,BIN});return list;
}
struct Sprite:Layer{
    int badge=0;
    Layer marker;
    float markStart=0,markEnd=0;
    Ptr<IDCompositionScaleTransform> scale;
    float start=1,goal=1,x0=0,x1=0;
    ULONGLONG tick=0;
};
vector<Sprite> sprites;
float ease(float a,float b,float k){return a+(b-a)*(1-powf(1-clamp(k,0.f,1.f),3));}
constexpr float dockTweenMs=98.f;
Ptr<IDCompositionAnimation> tween(float a,float b,float duration=dockTweenMs/1000.f){
    Ptr<IDCompositionAnimation> anim;check(comp->CreateAnimation(&anim));
    if(!motion::enabled){a=b;duration=.001f;}else duration=motion::scaledDuration(duration);
    float v=(b-a)/duration;
    check(anim->AddCubic(0,a,3*v,-3*v/duration,v/(duration*duration)));
    check(anim->End(duration,b));return anim;
}
#include "Placement.h"
void magnify(int idx,bool instant=false){
    if(!instant&&hover==idx)return;
    hover=idx;
    instant=instant||!motion::enabled;
    vector<float> extra(items.size());float all=0;
    for(int i=0;i<(int)items.size();i++){
        float fall=idx<0||items[idx].kind==DIVIDER||items[i].kind==DIVIDER?0.f:max(0.f,1-abs(slot(i)-slot(idx))/112.f);
        extra[i]=shelfui::wideTile(items[i])?0:32*(opt.iconSize*.01f)*(zoom*.01f-1)*fall*fall*(3-2*fall);
        all+=extra[i];
    }
    float shift=-all*.5f;
    auto now=GetTickCount64();
    for(int i=0;i<(int)sprites.size();i++){
        auto& s=sprites[i];float k=(now-s.tick)/motion::scaledDuration(dockTweenMs);
        s.start=ease(s.start,s.goal,k);s.x0=ease(s.x0,s.x1,k);
        s.goal=shelfui::wideTile(items[i])?1.f:items[i].kind==DIVIDER?.5f:(32*opt.iconSize*.01f+extra[i])/64;s.x1=(slot(i)+shift+extra[i]*.5f-shelfui::pivot(items[i]))*dpi*dockFactor();
        s.markStart=ease(s.markStart,s.markEnd,k);
        s.markEnd=s.x1+(items[i].kind==BIN?6-extra[i]*.5f:27)*dpi*dockFactor();
        if(s.marker.visual){
            if(instant){s.marker.visual->SetOffsetX(s.markEnd);s.markStart=s.markEnd;}
            else s.marker.visual->SetOffsetX(tween(s.markStart,s.markEnd).Get());
        }
        s.tick=now;shift+=extra[i];
        if(instant){
            s.scale->SetScaleX(s.goal);s.scale->SetScaleY(s.goal);s.visual->SetOffsetX(s.x1);
            s.start=s.goal;s.x0=s.x1;
        }else{
            auto a=tween(s.start,s.goal);
            s.scale->SetScaleX(a.Get());s.scale->SetScaleY(a.Get());
            s.visual->SetOffsetX(tween(s.x0,s.x1).Get());
        }
    }
    check(comp->Commit());
}
int dockIndex(float x){
    int idx=-1;float best=hover<0?22.f:29.f;
    for(int i=0;i<(int)sprites.size();++i){
        auto& s=sprites[i];float d=abs(x-shelfui::pivot(items[i])-s.x1/(dpi*dockFactor()));
        if(shelfui::wideTile(items[i])){if(d<shelfui::pivot(items[i]))return i;continue;}
        if(d<best){idx=i;best=d;}
    }
    return idx;
}
void shelfBackground(Paint& p){
    p.light=plusui::isLight(false);
    p.glass(1,28,shelfWidth-2,49,14,tint());


}
#include "DockAttention.h"
void drawMarkers(){
    for(int i=0;i<(int)items.size();i++){
        auto& m=sprites[i].marker;
        if(!m.visual)continue;
        bool on=items[i].owns(active),many=items[i].windows.size()>1;
        if(items[i].kind==BIN)m.draw(2,26,[](Paint& p){p.box(0,0,1,26,0,white,.25f);},dockFactor());
        else m.draw(10,4,[on,many](Paint& p){
            if(many){
                for(int x:{0,6})p.box(x,0,4,3,1.5,on?accent:dim);
            }else p.box(on?0:3,0,on?10:4,3,1.5,on?accent:dim);
        },dockFactor());
    }
}
int dockBadge(const Item&,long long* newest=nullptr);
void paintBadge(Paint&,float,float,float);
void paintDockMusic(Paint&);
void paintDockWeather(Paint&);
void refreshDockWeather();
int tileWidth(const Item& it){return shelfui::mediaTile(it)?144:shelfui::weatherTile(it)?96:64;}
void paintItem(Paint& p,const Item& it){
    if(shelfui::mediaTile(it)){paintDockMusic(p);return;}
    if(shelfui::weatherTile(it)){paintDockWeather(p);return;}
    if(it.kind!=DIVIDER&&opt.dockEdge!=ABE_BOTTOM){
        auto inv=dockMatrix(64);inv.Invert();
        D2D1::Matrix3x2F original;p.dc->GetTransform(&original);
        p.dc->SetTransform(inv*original);
    }
    if(it.kind==DIVIDER){
        p.box(30.5f,8,3,50,1.5f,white,it.token<0?.48f:.32f);
    }else if(it.kind==FOLDER){
                if(!validGroup(it.group))return;
                auto& tools=folders[it.group].apps;
                p.box(2,2,60,60,15,0x49494B);
                p.box(2,2,60,60,15,white,.27,true);
                for(int n=0;n<4;n++)if(n<(int)tools.size())paintFolderIcon(p,tools[n],8+25*(n%2),8+25*(n/2),23);
                if(tools.empty())p.text(it.name.substr(0,1),2,0,60,60,34,white,true,true);
            }else if(it.kind==BIN){
                binIcon(p,binFull);
            }else{
                icon(p,it.path,2,2,60,it.hwnd);
                if(dockBadge(it))paintBadge(p,52,12,17);
            }
}
void rebuild(bool force=false){
    if(movingDock)return;
    auto list=windowList();HWND fg=GetForegroundWindow();
    if(!force&&list==items){
        if(active!=fg){active=fg;drawMarkers();comp->Commit();}
        return;
    }
    set<HWND> known;
    for(auto& item:items)for(auto hwnd:item.windows)known.insert(hwnd);
    bool animate=motion::enabled&&!items.empty()&&!test&&!fullscreen;
    hidePreview();active=fg;items=std::move(list);shelfWidth=44;for(auto& item:items)shelfWidth+=shelfui::span(item);
    dockFit=shelfui::fitDock(4.f,shelfWidth,dockSpace(),dpi);
    shelf.visual->RemoveAllVisuals();sprites.clear();sprites.resize(items.size());
    shelf.draw(shelfWidth,78,shelfBackground,dockFactor());
    for(int i=0;i<(int)items.size();i++){
        auto& s=sprites[i];auto& it=items[i];s.init();s.badge=dockBadge(it);
        s.draw(tileWidth(it),70,[&](Paint& p){paintItem(p,it);},dockFactor());
        check(comp->CreateScaleTransform(&s.scale));s.scale->SetCenterX(32*dpi*dockFactor());s.scale->SetCenterY(64*dpi*dockFactor());
        s.visual->SetTransform(s.scale.Get());s.visual->SetOffsetY(3*dpi*dockFactor());
        check(shelf.visual->AddVisual(s.visual.Get(),TRUE,nullptr));
        if(it.hwnd||it.kind==BIN){
            s.marker.init();s.marker.visual->SetOffsetY((it.kind==BIN?39:70)*dpi*dockFactor());
            check(shelf.visual->AddVisual(s.marker.visual.Get(),TRUE,nullptr));
        }
    }
    drawMarkers();
    check(shelf.visual->SetTransform(dockMatrix(float(dxp(78)))));
    RECT r=dockBounds(shelfWidth);
    SetWindowPos(dock,HWND_TOPMOST,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOACTIVATE);
    magnify(-1,true);
    if(animate){
        for(int i=0;i<int(items.size());i++){
            if(items[i].kind!=APP)continue;
            const auto& windows=items[i].windows;
            auto added=find_if(windows.begin(),windows.end(),[&](HWND w){return !known.contains(w);});
            if(added==windows.end())continue;
            auto& s=sprites[i];
            auto grow=tween(s.goal*.65f,s.goal,.24f);
            s.scale->SetScaleX(grow.Get());s.scale->SetScaleY(grow.Get());
        }
        comp->Commit();
    }
    if(!test)refreshIcons();
}
void openWidget(int index);
void showStart();
void run(const Str& path){
    if(test)return;
    if(int i=widgetIndex(path);i>=0){openWidget(i);return;}
    if(path==startTarget){showStart();return;}
    if(dockKey(path)==spotifyTarget){
        Ptr<IApplicationActivationManager> manager;DWORD pid=0;
        if(SUCCEEDED(CoCreateInstance(CLSID_ApplicationActivationManager,nullptr,CLSCTX_LOCAL_SERVER,IID_PPV_ARGS(&manager)))&&
            SUCCEEDED(manager->ActivateApplication(wcsrchr(spotifyTarget,L'\\')+1,nullptr,AO_NONE,&pid)))return;
        if((INT_PTR)ShellExecuteW(nullptr,L"open",L"explorer.exe",spotifyTarget,nullptr,SW_SHOWNORMAL)>32)return;
    }
    if((INT_PTR)ShellExecuteW(nullptr,L"open",path.c_str(),nullptr,nullptr,SW_SHOWNORMAL)<=32)
        MessageBoxW(nullptr,L"Windows could not open this item.",L"Drift",MB_OK|MB_ICONINFORMATION);
}
void launch(Item item){
    if(item.kind==BIN){run(L"shell:RecycleBinFolder");return;}
    if(!IsWindow(item.hwnd)){run(item.path);return;}
    if(GetForegroundWindow()==item.hwnd&&!IsIconic(item.hwnd))ShowWindowAsync(item.hwnd,SW_MINIMIZE);
    else {if(IsIconic(item.hwnd))ShowWindowAsync(item.hwnd,SW_RESTORE);SetForegroundWindow(item.hwnd);}
}
