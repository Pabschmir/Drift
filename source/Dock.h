#include <filesystem>
#include "DockGroups.h"
extern bool tucked;
#include "DockUX.h"
#include "Signature.h"
vector<HWND> recentWindows;
struct FrameQuery{DWORD frame,child;};
BOOL CALLBACK frameChild(HWND child,LPARAM data){
    auto& q=*reinterpret_cast<FrameQuery*>(data);
    DWORD pid=0;GetWindowThreadProcessId(child,&pid);
    if(!pid||pid==q.frame)return TRUE;
    wchar_t clsName[128]{};GetClassNameW(child,clsName,128);
    if(!_wcsicmp(clsName,L"Windows.UI.Core.CoreWindow")||!_wcsicmp(clsName,L"Windows.UI.Core.AppWindow")){q.child=pid;return FALSE;}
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
namespace outputs {bool allowed(HWND);}
bool matchesDockWindow(const Item& app,HWND window){
    if(!outputs::allowed(window))return false;
    if(!IsWindow(window)||!app.owns(window))return false;
    DWORD pid=0;GetWindowThreadProcessId(window,&pid);
    if(app.path==L"drift:settings"){
        wchar_t name[64]{};GetClassNameW(window,name,64);
        return pid==GetCurrentProcessId()&&!wcscmp(name,L"DriftPreferences")&&IsWindowVisible(window);
    }
    if(app.path==L"drift:notes"||app.path==L"drift:translate"){
        wchar_t cls[64]{};GetClassNameW(window,cls,64);
        return pid==GetCurrentProcessId()&&!wcscmp(cls,app.path==L"drift:notes"?L"Drift.Sticky":L"Drift.Translate");
    }
    return pid&&dockKey(windowExe(window))==app.key;
}
HWND preferredWindow(const Item& item){
    return shelfui::primary(item,recentWindows,[&](HWND w){return matchesDockWindow(item,w);});
}
void focusDockWindow(HWND window){
    if(IsIconic(window)){
        if(GetWindowThreadProcessId(window,nullptr)==GetCurrentThreadId())ShowWindow(window,SW_RESTORE);
        else ShowWindowAsync(window,SW_RESTORE);
    }
    SetForegroundWindow(window);
}
vector<Str> pins,trayPins;
struct Group {Str name;vector<Str> apps;map<Str,Str> aliases;int view=0;Str linked;};
vector<Group> folders{{L"Tools",{}}};
int activeFolder=0;
bool validGroup(int i){return i>=0&&i<(int)folders.size();}
const vector<Str>& folderApps(){
    static const vector<Str> empty;
    return validGroup(activeFolder)?folders[activeFolder].apps:empty;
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
bool removeDockFolder(int index){
    if(!validGroup(index))return false;
    shelfOrder.remove(shelfui::Order::folder+index);
    folders.erase(folders.begin()+index);
    activeFolder=0;
    return true;
}
// Missing counts belong to fresh or legacy layouts. An explicit zero
// means the user removed the last folder and must survive a reload.
int savedFolderCount(const Str& path,int fallback){
    wchar_t text[16]{};
    auto n=GetPrivateProfileStringW(L"Layout",L"Groups",L"",text,16,path.c_str());
    return n==1&&text[0]>=L'0'&&text[0]<=L'8'?int(text[0]-L'0'):fallback;
}
int tileSpan(const Item& item){return shelfui::span(item,appearance::gap);}
float slot(int i){
    float x=float(appearance::padding);
    for(int j=0;j<i;++j)x+=tileSpan(items[j]);
    return x+(items[i].kind==BIN?32:tileSpan(items[i])*.5f);
}
#include "DockOutputs.h"
bool layoutWriteFailed=false;
void storeDockValue(PCWSTR key,const Str& value){
    if(!WritePrivateProfileStringW(L"Layout",key,value.c_str(),settings.c_str())){
        layoutWriteFailed=true;shellStage("config.layout.write.failed",GetLastError());
    }
}
void saveDockOrder(){
    if(outputs::extra()){outputs::persistActive();return;}
    outputs::changed();
    storeDockValue(L"DockOrder",ui::encode(shelfOrder.ids));
}
void saveLayout(){
    if(outputs::extra()){outputs::persistActive();return;}
    outputs::changed();
    layoutWriteFailed=false;
    // Start new portable INIs as UTF-16 so non-ASCII shortcut names round-trip.
    HANDLE file=CreateFileW(settings.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file!=INVALID_HANDLE_VALUE){WORD bom=0xFEFF;DWORD n;WriteFile(file,&bom,2,&n,nullptr);CloseHandle(file);}
    auto put=[](PCWSTR key,Str value){
        wchar_t old[4096]{};
        GetPrivateProfileStringW(L"Layout",key,L"",old,4096,settings.c_str());
        if(value!=old)storeDockValue(key,value);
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
        if(k>=0){entry(L"Title",folders[k].name);entry(L"View",to_wstring(folders[k].view));entry(L"Directory",folders[k].linked);}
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
    activeFolder=0;folders={{L"Tools",{}}};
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
    if(fileOverride.empty()){
        if(!health::safe){
            HANDLE probe=CreateFileW(settings.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr);
            if(probe!=INVALID_HANDLE_VALUE){CloseHandle(probe);shellStage("config.open");}
            else{
                DWORD error=GetLastError();
                if(error!=ERROR_FILE_NOT_FOUND){shellStage("config.unreadable",error);throw HRESULT_FROM_WIN32(error);}
                shellStage("config.new");
            }
        }
        health::startup();
    }
    personal::fresh=!health::safe&&!test&&fileOverride.empty()&&signature::fresh(settings);
    if(personal::fresh)signature::initialize(settings);
    auto opt=[](const wchar_t* key,int val){return GetPrivateProfileInt(L"Layout",key,val,settings.c_str());};
    zoom=clamp((int)opt(L"Zoom",150),100,170);centerClock=opt(L"CenteredClock",0);lowDock=opt(L"LowDock",0);autoDock=opt(L"Hide",1);notifyEnabled=opt(L"Notify",0);
    sideGesture=opt(L"DockSides",1);notifyPaused=opt(L"NotifyPaused",0);askedBefore=opt(L"Asked",0);
    ::opt.profile(false);
    wchar_t sequence[1024]{};
    GetPrivateProfileStringW(L"Layout",L"DockOrder",L"",sequence,1024,settings.c_str());
    shelfOrder.ids=ui::decode(sequence,shelfui::Order::limit);
    folders.resize(savedFolderCount(settings,1));
    for(int k=-2;k<(int)folders.size();k++){
        Str key=k==-2?L"Pins":k==-1?L"Tray":groupKey(k);
        auto section=key.c_str();
        auto v=k==-2?&pins:k==-1?&trayPins:&folders[k].apps;
        if(k>=0){
            folders[k].aliases.clear();wchar_t title[64]{},root[2048]{};
            folders[k].view=clamp(int(GetPrivateProfileInt(section,L"View",0,settings.c_str())),0,2);
            GetPrivateProfileStringW(section,L"Directory",L"",root,2048,settings.c_str());folders[k].linked=root;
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
    if(pid==GetCurrentProcessId()){
        wchar_t cls[64]{};GetClassNameW(w,cls,64);
        if(!wcscmp(cls,L"DriftPreferences"))addDockApp(*reinterpret_cast<vector<Item>*>(data),L"drift:settings",L"drift:settings",w);
        if(!wcscmp(cls,L"Drift.Translate"))addDockApp(*reinterpret_cast<vector<Item>*>(data),L"drift:translate",L"drift:translate",w);
        if(!wcscmp(cls,L"Drift.Sticky"))addDockApp(*reinterpret_cast<vector<Item>*>(data),L"drift:notes",L"drift:notes",w);
        return TRUE;
    }
    auto& list=*reinterpret_cast<vector<Item>*>(data);
    Str path=processPath(dockProcess(w,pid));if(path.empty())return TRUE;
    auto key=dockKey(path);
    if(key.ends_with(L"\\steam.exe")&&StrStrIW(path.c_str(),L"\\bin\\cef\\")&&PathFileExistsW(key.c_str()))path=key;
    addDockApp(list,path,key,w);
    return TRUE;
}
#include "DockInventory.h"
#include "DockStorage.h"
// The shell owns window lifetimes. Reconcile visible desktop windows on relevant events.
vector<Item> windowList(){
    vector<Item> list;
    reconcileDock();
    if(!outputs::local())for(int token:shelfOrder.ids){
        size_t before=list.size();
        if(token>=shelfui::Order::divider)list.push_back({L"",L"Separator",nullptr,DIVIDER});
        else if(token>=shelfui::Order::folder){
            int k=token-shelfui::Order::folder;
            list.push_back({L"",folders[k].name,nullptr,FOLDER,false,k});
        }else addDockApp(list,pins[token],pinKey(pins[token]),nullptr);
        if(list.size()>before)list.back().token=token;
    }
    auto fixed=list.size();
    if(!test&&!outputs::extra())outputs::scan();
    outputs::append(list);
    stable_sort(list.begin()+fixed,list.end(),[](const Item& a,const Item& b){
        return outputs::rank(items,a)<outputs::rank(items,b);
    });
    if(!outputs::extra()&&outputs::hasExtras()){
        outputs::sharedOrder.clear();
        for(size_t i=fixed;i<list.size();++i)outputs::sharedOrder.push_back(list[i].key);
    }
    shelfui::divideRunning(list,fixed);

    if(!outputs::local())list.push_back({L"",L"Recycle Bin",nullptr,BIN});
    return list;
}
struct Sprite:Layer{
    int badge=0,progress=-1,shown=-1,status=0;
    ULONGLONG changedAt=0;
    int previous=-1;
    Layer marker;
    float markStart=0,markEnd=0;
    Ptr<IDCompositionScaleTransform> scale;
    float start=1,goal=1,x0=0,x1=0;
    double tick=0;
};
vector<Sprite> sprites;
float ease(float a,float b,float k){
    k=clamp(k,0.f,1.f);
    return a+(b-a)*(studioPrefs::effect==1?k*k*(3-2*k):1-(1-k)*(1-k)*(1-k));
}
constexpr float dockTweenMs=128.f;
Ptr<IDCompositionAnimation> tween(float a,float b,float duration=dockTweenMs/1000.f){
    Ptr<IDCompositionAnimation> anim;check(comp->CreateAnimation(&anim));
    if(!motion::enabled){a=b;duration=.001f;}else duration=motion::scaledDuration(duration);
    float v=(b-a)/duration;
    if(studioPrefs::effect==1)check(anim->AddCubic(0,a,0,3*v/duration,-2*v/(duration*duration)));
    else check(anim->AddCubic(0,a,3*v,-3*v/duration,v/(duration*duration)));
    check(anim->End(duration,b));return anim;
}
// Two segments meet at zero velocity for a small, single overshoot.
Ptr<IDCompositionAnimation> settle(float start){
    if(!motion::enabled)return tween(1,1);
    if(!personal::spring)return tween(start,1,.24f);
    Ptr<IDCompositionAnimation> animation;check(comp->CreateAnimation(&animation));
    float bounce=personal::spring*.01f;
    float crest=1+min(.087f,(1-start)*bounce*(studioPrefs::effect==1?.18f:.45f));
    float up=motion::scaledDuration(.145f),down=motion::scaledDuration(.06f+.09f*bounce);
    float speed=(crest-start)/up;
    check(animation->AddCubic(0,start,3*speed,-3*speed/up,speed/(up*up)));
    float k=(1-crest)/(down*down);
    check(animation->AddCubic(up,crest,0,3*k,-2*k/down));
    check(animation->End(up+down,1.f));return animation;
}
#include "Placement.h"
void magnify(int idx,bool instant=false){
    if(idx<0||idx>=int(items.size()))idx=-1;
    if(!instant&&hover==idx)return;
    hover=idx;
    instant=instant||!motion::enabled;
    // UI-thread workspace. Build centres once even for mixed-width dock tiles.
    struct Metric{float centre,extra;};
    static vector<Metric> metrics;
    metrics.resize(items.size());
    float edgeX=float(appearance::padding),all=0;
    for(size_t i=0;i<items.size();++i){
        int span=tileSpan(items[i]);
        metrics[i].centre=edgeX+(items[i].kind==BIN?32:span*.5f);
        edgeX+=span;
    }
    for(size_t i=0;i<items.size();++i){
        float fall=idx<0||items[idx].kind==DIVIDER||items[i].kind==DIVIDER?0.f:max(0.f,1-abs(metrics[i].centre-metrics[idx].centre)/112.f);
        metrics[i].extra=shelfui::wideTile(items[i])?0:32*(opt.iconSize*.01f)*(zoom*.01f-1)*fall*fall*(3-2*fall);
        all+=metrics[i].extra;
    }
    float shift=-all*.5f;
    auto now=motion::nowMs();
    for(int i=0;i<(int)sprites.size();i++){
        auto& s=sprites[i];float k=(now-s.tick)/motion::scaledDuration(dockTweenMs);
        auto [centre,extra]=metrics[i];
        float goal=shelfui::wideTile(items[i])?1.f:items[i].kind==DIVIDER?.5f:(32*opt.iconSize*.01f+extra)/64;
        float x=(centre+shift+extra*.5f-shelfui::pivot(items[i]))*dpi*dockFactor();
        float mark=x+(items[i].kind==BIN?6-extra*.5f:shelfui::pivot(items[i])-5)*dpi*dockFactor();
        shift+=extra;
        // A constant channel already at target needs no composition animation.
        // Rebase moving channels on interruption, including direction reversals.
        bool scaleChanged=instant||s.goal!=goal||s.start!=s.goal;
        bool xChanged=instant||s.x1!=x||s.x0!=s.x1;
        bool markChanged=instant||s.markEnd!=mark||s.markStart!=s.markEnd;
        s.start=instant?goal:ease(s.start,s.goal,k);s.goal=goal;
        s.x0=instant?x:ease(s.x0,s.x1,k);s.x1=x;
        s.markStart=instant?mark:ease(s.markStart,s.markEnd,k);s.markEnd=mark;
        s.tick=now;
        if(s.marker.visual&&markChanged){
            if(instant)s.marker.visual->SetOffsetX(mark);
            else s.marker.visual->SetOffsetX(tween(s.markStart,mark).Get());
        }
        if(instant){
            s.scale->SetScaleX(goal);s.scale->SetScaleY(goal);s.visual->SetOffsetX(x);
        }else{
            if(scaleChanged){
                auto a=tween(s.start,goal);
                s.scale->SetScaleX(a.Get());s.scale->SetScaleY(a.Get());
            }
            if(xChanged)s.visual->SetOffsetX(tween(s.x0,x).Get());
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
    p.area=personal::Dock;
    p.light=plusui::isLight(false);
    float scale=dpi*dockFactor();
    p.glass(dxp(1)/scale,dxp(28)/scale,(dxp(shelfWidth)-2*dxp(1))/scale,
            (dxp(78)-dxp(1)-dxp(28))/scale,14,tint());
    outputs::tintDock(p);
    if(items.empty()&&outputs::local())p.text(L"No windows here",10,28,140,49,13,white,true);


}
#include "DockAttention.h"
void drawMarkers(){
    for(int i=0;i<(int)items.size();i++){
        auto& m=sprites[i].marker;
        if(!m.visual)continue;
        bool on=items[i].owns(active),many=items[i].windows.size()>1;
        if(items[i].kind==BIN)m.draw(2,26,[](Paint& p){p.box(0,0,1,26,0,white,.25f);},dockFactor());
        else m.draw(10,4,[on,many](Paint& p){
            auto c=on?accent:dim;
            if(appearance::marker==1)p.box(3,0,4,4,2,c);
            else if(appearance::marker==2)p.box(0,1,10,2,0,c);
            else if(appearance::marker==3)p.box(0,0,10,4,2,c);
            else if(appearance::marker==4){p.box(0,0,10,4,2,c,.34f);p.box(2,1,6,2,1,c);}
            else if(many){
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
int tileWidth(const Item& it){return it.labelWidth?it.labelWidth:shelfui::mediaTile(it)?144:shelfui::weatherTile(it)?96:64;}
Str lower(Str);
int transferPercent(Str title,bool explorer=false){
    title=lower(title);auto at=title.find(L'%');
    if(at==Str::npos||!at)return -1;
    if(!explorer&&title.find(L"download")==Str::npos&&title.find(L"copying")==Str::npos&&
        title.find(L"transferring")==Str::npos&&title.find(L"upload")==Str::npos&&
        title.find(L"moving")==Str::npos&&title.find(L"extracting")==Str::npos)return -1;
    while(at&&title[at-1]==' ')--at;
    auto start=at;while(start&&iswdigit(title[start-1]))--start;
    if(start>=2&&(title[start-1]==L'.'||title[start-1]==L',')&&iswdigit(title[start-2])){
        at=start-1;start=at;while(start&&iswdigit(title[start-1]))--start;
    }
    if(start==at||at-start>3)return -1;
    int progress=_wtoi(title.c_str()+start);
    return progress<100?progress:-1;
}
int transferFor(const Item& it,int* status=nullptr){
    if(it.kind!=APP)return -1;
    int result=-1;
    for(auto w:it.windows){
        wchar_t title[512]{},kind[96]{};
        if(!GetWindowTextW(w,title,512))continue;
        GetClassNameW(w,kind,96);
        auto percent=transferPercent(title,!wcscmp(kind,L"OperationStatusWindow"));
        if(percent<0||percent<result)continue;
        result=percent;
        if(status)*status=(StrStrIW(title,L"failed")||StrStrIW(title,L"error"))?2:StrStrIW(title,L"paused")?1:0;
    }
    return result;
}
void paintAppIcon(Paint& p,const Item& it,int percent){
    p.monochrome=appearance::mono;
    if(!outputs::customIcon(p,it.path))icon(p,it.path,2,2,60,it.hwnd);
    p.monochrome=false;
    if(!appearance::progress)percent=-1;
    if(percent==-2){
        p.box(6,51,52,10,5,0x101318,.92f);
        for(int j=0;j<3;j++)p.box(20+10*j,54,5,4,2,0x5EDAC7,!motion::enabled||j==int(GetTickCount64()/220%3)?1.f:.44f);
    }
    if(percent>=0){
        p.box(6,51,52,10,5,0x101318,.92f);
        p.box(10,54,44,4,2,white,.23f);
        UINT color=0x5EDAC7;
        for(auto w:it.windows){
            wchar_t label[512]{};GetWindowTextW(w,label,512);
            if(!wcschr(label,L'%'))continue;
            if(StrStrIW(label,L"paused"))color=0xF7BF68;
            if(StrStrIW(label,L"failed")||StrStrIW(label,L"error")){color=0xF47986;break;}
        }
        p.box(10,54,max(3.f,percent*.44f),4,2,color);
    }
    if(dockBadge(it))paintBadge(p,52,12,17);
}
void paintItem(Paint& p,const Item& it,int percent=-1){
    if(shelfui::mediaTile(it)){paintDockMusic(p);return;}
    if(shelfui::weatherTile(it)){paintDockWeather(p);return;}
    if(it.labelWidth){
        using Matrix=D2D1::Matrix3x2F;
        Matrix original;p.dc->GetTransform(&original);
        p.light=plusui::isLight(false);
        p.box(0,29,it.labelWidth,39,10,white,it.owns(active)?.18f:.083f);
        if(opt.dockEdge==ABE_TOP||opt.dockEdge==ABE_RIGHT)
            p.dc->SetTransform(Matrix::Scale(1,-1,{0,48.5f})*original);
        Str text=it.name;
        int cap=max(3,(it.labelWidth-47)/7);
        if(int(text.size())>cap){
            if(IS_LOW_SURROGATE(text[cap-1]))--cap;
            text=text.substr(0,cap-1)+L"…";
        }
        p.text(text,40,29,it.labelWidth-46,39,12,white,false,true);
        auto inv=dockMatrix(0);inv.Invert();
        float k=.44f*opt.iconSize*.01f;
        p.dc->SetTransform(Matrix::Translation(-32,-32)*Matrix::Scale(k,k)*inv*Matrix::Translation(21,48.5f)*original);
        paintAppIcon(p,it,percent);
        p.dc->SetTransform(original);return;
    }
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
                paintAppIcon(p,it,percent);
            }
}
bool gameApp(const Str& path){
    auto s=lower(path);
    if(!plusui::gamePath.empty()&&s==lower(plusui::gamePath))return true;
    if(!s.ends_with(L".exe")||s.ends_with(L"launcher.exe")||s.ends_with(L"crashreportclient.exe"))return false;
    return s.find(L"\\steamapps\\common\\")!=Str::npos||s.find(L"\\xboxgames\\")!=Str::npos||
        s.find(L"\\epic games\\")!=Str::npos||s.find(L"\\gog galaxy\\games\\")!=Str::npos||
        s.ends_with(L"-win64-shipping.exe")||s.ends_with(L"\\robloxplayerbeta.exe");
}
// Only the foreground app affects scheduling. The profile rule still uses the
// existing list of running games so switching windows need not reload profiles.
void updateEfficiency(){
    HWND fg=GetForegroundWindow();DWORD pid=0;
    GetWindowThreadProcessId(fg,&pid);
    static DWORD prior=0;static Str path;
    if(pid!=prior){prior=pid;path=pid&&pid!=GetCurrentProcessId()?processPath(pid):Str{};}
    plusui::exempt=any_of(plusui::efficiencyExceptions.begin(),plusui::efficiencyExceptions.end(),
        [&](auto& item){return !_wcsicmp(item.c_str(),path.c_str());});
    bool fills=false;
    if(!path.empty()&&fg!=GetShellWindow()&&fg!=GetDesktopWindow()){
        wchar_t kind[64]{};GetClassNameW(fg,kind,64);
        RECT r{};MONITORINFO mi{sizeof(mi)};
        if(wcscmp(kind,L"WorkerW")&&wcscmp(kind,L"Progman")&&GetClientRect(fg,&r)&&
           GetMonitorInfoW(MonitorFromWindow(fg,MONITOR_DEFAULTTONEAREST),&mi)){
            POINT origin{};ClientToScreen(fg,&origin);auto m=mi.rcMonitor;
            fills=abs(origin.x-m.left)<=2&&abs(origin.y-m.top)<=2&&r.right>=m.right-m.left-2&&r.bottom>=m.bottom-m.top-2;
        }
    }
    plusui::foregroundGame=fills||gameApp(path);
    plusui::deferIndex=plusui::conserve();
}
namespace downloads {
// Browsers don't expose a common byte total. Show activity only while
// a partial file is growing and just one matching browser is open.
struct Sample{uint64_t bytes=0;int count=0;};
array<Sample,2> prior{};
array<ULONGLONG,2> until{};
bool pending=false;
int family(const Item& it){
    if(it.windows.empty())return -1;
    auto app=shelfui::mediaToken(it.path);
    if(app==L"firefox"||app==L"zen")return 0;
    if(app==L"msedge"||app==L"chrome"||app==L"brave"||app==L"vivaldi")return 1;
    return -1;
}
void poll();
}
void progressFrame(){
    bool more=false,dirty=false;
    auto now=GetTickCount64();
    if(!dockFullscreen&&IsWindowVisible(dock)&&items.size()==sprites.size())for(size_t i=0;i<items.size();++i){
        auto& s=sprites[i];auto& it=items[i];
        if(!s.changedAt)continue;
        float t=(now-s.changedAt)/motion::scaledDuration(190);
        if(s.progress==-2)t=0;
        int value=s.progress<0?s.progress:int(lround(ease(float(s.previous),float(s.progress),t)));
        if(t>=1||!motion::enabled)s.changedAt=0;else more=true;
        if(value==s.shown&&value!=-2)continue;
        s.shown=value;dirty=true;
        s.draw(tileWidth(it),70,[&](Paint& p){paintItem(p,it,value);},dockFactor());
    }
    if(dirty)check(comp->Commit());
    if(!more)KillTimer(dock,118);
}
void updateActivity(){

    outputs::eachVisible(updateActivity);
    if(!outputs::extra())plusui::playingGame=(plusui::autoGame||appearance::autoProfile)&&any_of(items.begin(),items.end(),[](auto& it){
        return it.kind==APP&&!it.windows.empty()&&gameApp(it.path);
    });

    if(dockFullscreen||tucked||test||plusui::conserve()||sprites.size()!=items.size())return;
    bool changed=false;
    array<int,2> browsers{};
    for(auto& it:items){int f=downloads::family(it);if(f>=0)browsers[f]++;}
    if(!outputs::extra()&&appearance::progress&&(browsers[0]==1||browsers[1]==1)&&!plusui::conserve())downloads::poll();
    for(size_t i=0;i<items.size();i++){
        auto& s=sprites[i];auto& it=items[i];
        int status=0;
        int next=appearance::progress?transferFor(it,&status):-1;
        int f=downloads::family(it);
        if(appearance::progress&&next<0&&f>=0&&browsers[f]==1&&GetTickCount64()<downloads::until[f])next=-2;
        if(!s.visual)continue;
        if(next==s.progress&&status==s.status){
            if(next==-2&&motion::enabled&&IsWindowVisible(dock))SetTimer(dock,118,200,nullptr);
            continue;
        }
        s.status=status;
        if(motion::enabled&&next>=0&&s.progress>=0&&next!=s.progress&&IsWindowVisible(dock)){
            s.previous=s.shown>=0?s.shown:s.progress;s.progress=next;s.changedAt=GetTickCount64();
            SetTimer(dock,118,20,nullptr);continue;
        }
        s.shown=s.progress=next;changed=true;
        s.changedAt=next==-2&&motion::enabled?GetTickCount64():0;
        if(s.changedAt)SetTimer(dock,118,200,nullptr);
        s.draw(tileWidth(it),70,[&](Paint& p){paintItem(p,it,next);},dockFactor());
    }
    if(changed)check(comp->Commit());
}
void rebuild(bool force=false){
    if(movingDock)return;
    if(force&&!outputs::extra()&&!placing)outputs::changed();
    auto list=windowList();
    if(plusui::openLabels)shelfui::layoutLabels(list,int(dockSpace()/(dpi*dockDpiRatio*opt.dockSize*.01f))-2*appearance::padding-int(list.size())*appearance::gap);
    HWND fg=GetForegroundWindow();
    if(!force&&list==items){
        if(active!=fg){
            auto old=active;active=fg;
            for(size_t i=0;i<items.size();i++){
                auto& it=items[i];auto& s=sprites[i];
                if(it.labelWidth&&(it.owns(old)||it.owns(fg)))
                    s.draw(tileWidth(it),70,[&](Paint& p){paintItem(p,it,s.progress);},dockFactor());
            }
            drawMarkers();comp->Commit();
        }
        return;
    }
    set<HWND> known;
    for(auto& item:items)for(auto hwnd:item.windows)known.insert(hwnd);
    bool animate=motion::enabled&&!items.empty()&&!test&&!dockFullscreen&&!tucked;
    if(outputs::extra())++outputs::revision;
    if(outputs::previewOwner==dock)hidePreview();
    active=fg;items=std::move(list);shelfWidth=2*appearance::padding;for(auto& item:items)shelfWidth+=tileSpan(item);
    if(items.empty()&&outputs::local())shelfWidth=160;
    dockFit=shelfui::fitDock(4.f,shelfWidth,dockSpace(),dpi);
    shelf.visual->RemoveAllVisuals();sprites.clear();sprites.resize(items.size());
    shelf.draw(shelfWidth,78,shelfBackground,dockFactor());
    for(int i=0;i<(int)items.size();i++){
        auto& s=sprites[i];auto& it=items[i];s.init();s.badge=dockBadge(it);
        s.shown=s.progress=appearance::progress?transferFor(it,&s.status):-1;
        s.draw(tileWidth(it),70,[&](Paint& p){paintItem(p,it,s.progress);},dockFactor());
        check(comp->CreateScaleTransform(&s.scale));s.scale->SetCenterX(shelfui::pivot(it)*dpi*dockFactor());s.scale->SetCenterY(64*dpi*dockFactor());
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
    if(!test&&!outputs::extra())refreshIcons();
}
void openWidget(int index);
void showStart();
void run(const Str& path){
    if(test)return;
    if(path==L"drift:translate"){translation::open();return;}
    if(path==L"drift:notes"){sticky::open();return;}
    if(int i=widgetIndex(path);i>=0){openWidget(i);return;}
    if(path==startTarget){showStart();return;}
    if(auto target=dockKey(path);target==spotifyTarget||target==stickyNotesTarget){
        Ptr<IApplicationActivationManager> manager;DWORD pid=0;
        if(SUCCEEDED(CoCreateInstance(CLSID_ApplicationActivationManager,nullptr,CLSCTX_LOCAL_SERVER,IID_PPV_ARGS(&manager)))&&
            SUCCEEDED(manager->ActivateApplication(wcsrchr(target.c_str(),L'\\')+1,nullptr,AO_NONE,&pid)))return;
        if((INT_PTR)ShellExecuteW(nullptr,L"open",L"explorer.exe",target.c_str(),nullptr,SW_SHOWNORMAL)>32)return;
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
