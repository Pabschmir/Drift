#pragma once
// UI-owned controller. Native Settings and launcher choice surfaces draw all controls.
namespace iconManager {
namespace lib=iconLibrary;
using iconAccount::Result;
struct App {Str name,id;};
struct Inventory {
    vector<App> apps;
    vector<Str> names;
    size_t priority=0;
    set<Str> ids,seen;
    map<Str,Str> labels;
    void add(Str name,Str id){
        if(!iconAccount::safeName(name)||id.empty()||!ids.insert(id).second)return;
        labels[id]=name;
        apps.push_back({name,id});
        if(seen.insert(lib::alias(name)).second)names.push_back(name);
    }
};
Inventory list;
Str countLabel(){return scanning?L"Checking…":to_wstring(list.names.size())+L" apps…";}
vector<App> installed;
vector<Str> previousPins;
shared_ptr<lib::Task> job;
bool scanning=false,enabled=false,expanded=false,pendingApproval=false;
unsigned epoch=0;
ULONGLONG nextScan=0,nextRetry=0;
Result account=Result::missing;
Str status=L"Off",results;
constexpr UINT_PTR timer=7141;
const Str choice=packs::online+L"1";
bool active(){return personal::pack.starts_with(packs::online);}
bool approved(const Str& file,const Str& pack){
    return pack.starts_with(packs::online)&&GetPrivateProfileIntW(L"Personalisation",L"MacIconsAutoV1",0,file.c_str())==1;
}
bool blocked(){return health::safe||health::blockLookups.load();}
void repaint(){if(!closing&&preferencesWindow::visible())drawPanel();}
bool manual=false;
bool consent(){return approved(settings,choice);}
}
#include "IconDiscovery.h"
#include "IconPreview.h"
namespace iconManager {
bool remote(){return staging?candidate==choice:active();}
void interval(UINT ms){
    if(test||closing)return;
    if(ms)SetTimer(bar,timer,ms,nullptr);else KillTimer(bar,timer);
}
void cancel(){
    ++epoch;pendingApproval=false;scanning=false;
    if(job){job->auth.cancelled=true;job.reset();}
    manual=false;stopPreview();
    interval(enabled?15000:0);
}
void shutdown(){cancel();KillTimer(bar,timer);}
bool permission(bool on){
    if(WritePrivateProfileStringW(L"Personalisation",L"MacIconsAutoV1",on?L"1":L"0",settings.c_str()))return true;
    utility::tell(L"Drift could not save the matching preference.");return false;
}
void select(const Str& path){
    enabled=false;cancel();status=L"Off";results.clear();
    packs::load(path,true);
}
vector<Str> pinsNow(){
    outputs::Scope primary(static_cast<outputs::Surface*>(nullptr));
    vector<Str> out;
    auto collect=[&](auto& shortcuts,auto& groups){
        out.insert(out.end(),shortcuts.begin(),shortcuts.end());
        for(auto& g:groups)out.insert(out.end(),g.apps.begin(),g.apps.end());
    };
    collect(pins,folders);
    for(auto& [key,p]:outputs::profiles)
        if(p.enabled&&p.mode==outputs::Independent)collect(p.layout.shortcuts,p.layout.groups);
    for(auto& a:launcher::pinned)if(!a.folder)out.push_back(a.target);
    for(auto& item:items)if(item.kind==APP&&item.hwnd)out.push_back(item.path);
    return out;
}
void submit(bool update){
    if(job||closing||!remote()||!consent()||blocked()||list.names.empty())return;
    auto task=make_shared<lib::Task>();
    task->names=list.names;task->priority=list.priority;task->automatic=true;task->update=update;
    if(staging&&task->names.size()>6)task->names.resize(6);
    task->blocked=[](){return health::blockLookups.load();};
    job=task;status=L"Connecting…";results.clear();interval(300);
    background([task]{
        Result result=Result::failed;
        try{
            task->check();
            result=iconAccount::restore(task->auth);
            if(result==Result::valid)task->run(lib::root(),time(nullptr));
        }catch(Result r){result=r;}catch(...){result=Result::failed;}
        SecureZeroMemory(task->auth.key,sizeof(task->auth.key));
        task->auth.result=result;
    });
}
void scan(bool update=false,bool ask=false,bool catalog=true){
    if(closing||scanning||job||test||health::safe)return;
    auto snapshot=pinsNow();previousPins=snapshot;
    auto prior=list.names;
    scanning=true;pendingApproval=ask;status=L"Checking apps…";
    if(catalog)nextScan=GetTickCount64()+30*60000;
    auto provider=remote();
    background([to=bar,version=epoch,snapshot,prior,cache=installed,catalog,update,ask,provider]()mutable{
        Inventory next;Result saved=Result::missing;
        try{
            if(provider)saved=iconAccount::state();
            discover(next,cache,snapshot,catalog);
        }catch(...){}
        post(to,[version,prior,cache=std::move(cache),next=std::move(next),saved,update,ask]()mutable{
            if(closing||version!=epoch)return;
            scanning=false;account=saved;installed=std::move(cache);
            list=std::move(next);packs::labels=list.labels;
            if(list.names.empty()){status=L"No eligible applications";pendingApproval=false;}
            else if(!remote()){preview(staging?candidate:personal::pack);}
            else if(ask){status=L"Review app names";expanded=true;}
            else if(blocked()||saved!=Result::valid){
                status=blocked()?L"Offline":iconAccount::message(saved);
                preview(staging?candidate:personal::pack);
            }else if(staging||enabled){
                if(update||staging||prior!=list.names||GetTickCount64()>=nextRetry)submit(update);
                else if(expanded)preview(personal::pack);
            }else preview(personal::pack);
            repaint();
        });
    });
    repaint();
}
void tick(){
    if(closing||test||health::safe)return;
    if(job){
        if(manual)return;
        auto r=job->auth.result.load();
        if(r==Result::pending){
            status=job->auth.cancelled?L"Stopping…":to_wstring(job->done)+L" / "+to_wstring(job->names.size())+L" apps";
            repaint();return;
        }
        if(!job->auth.cancelled&&remote()){
            status=iconAccount::message(r);
            results=to_wstring(job->matched)+L" matched · "+to_wstring(job->missing)+L" missing";
            if(r==Result::missing||r==Result::locked||r==Result::denied)account=r;
            if(r==Result::quota)status=L"Limited · "+to_wstring(job->matched)+L" matched";
            if(r==Result::failed&&job->matched)status=L"Partial · "+to_wstring(job->matched)+L" matched";
            if(r==Result::denied){enabled=false;permission(false);results.clear();}
            nextRetry=GetTickCount64()+(r==Result::valid?6*3600000ULL:r==Result::quota||r==Result::denied?86400000ULL:900000ULL);
            if(!staging&&(job->changed||job->downloads||r==Result::valid))packs::load(personal::pack);
            if(staging||expanded)preview(staging?candidate:personal::pack);
        }
        job.reset();interval(enabled?15000:0);repaint();return;
    }
    if(scanning||inMenu||!enabled||!active()||staging)return;
    static ULONGLONG cleanup=0;auto now=GetTickCount64();
    if(now>=cleanup){
        cleanup=now+3600000;
        if(erase_if(packs::images,[](auto& e){return e.second.expires&&e.second.expires<=time(nullptr);}))packs::invalidate();
        background([]{
            auto base=lib::root();if(!lib::files::exists(base))return;
            lib::Writer writer(base);auto now=time(nullptr);
            auto live=lib::load(base/L"pack.json",now),stage=lib::load(base/L"pending.json",now,false);
            if(live.expired)lib::writePack(base/L"pack.json",live,true);
            if(stage.expired)lib::writePack(base/L"pending.json",stage,false);
            lib::sweep(base,live,stage);
        });
    }
    if(!enabled||!active()||pendingApproval)return;
    if(blocked()){if(status!=L"Offline"){status=L"Offline";repaint();}return;}
    if(now>=nextScan||previousPins!=pinsNow())scan(false,false,now>=nextScan);
    else if(now>=nextRetry&&account==Result::valid)submit(false);
}
void start(){
    if(test||health::safe)return;
    enabled=approved(settings,personal::pack);
    if(enabled){interval(15000);scan();}
}
void connect(){
    inMenu=true;iconAccount::open(preferencesWindow::window,health::blockLookups);inMenu=false;
    account=iconAccount::state();status=iconAccount::message(account);
    if(account==Result::missing){enabled=false;permission(false);cancel();}
}
void stage(const Str& path){
    cancel();expanded=true;staging=true;candidate=path;results.clear();
    if(path==choice){
        account=iconAccount::state();
        if(account==Result::missing&&!blocked())connect();
        if(!staging){status=L"Connect to match icons";repaint();return;}
    }
    scan(false,path==choice&&!consent()&&!blocked()&&account==Result::valid);
}
void approve(){
    if(!pendingApproval||scanning||list.names.empty()||blocked())return;
    auto result=choose({L"Allow current and future apps",L"Review app names",L"Cancel"},L"Cancel");
    if(result==1){choose(list.names,L"");return;}
    if(result!=0||closing||!pendingApproval||blocked()||!permission(true))return;
    pendingApproval=false;nextRetry=0;
    submit(false);repaint();
}
void apply(){
    if(!staging||!ready||job||preparing||pendingApproval)return;
    Str path=candidate;
    if(packs::kind(path)==packs::Kind::Local){
        auto base=lib::root();auto pref=packs::preferences(base);
        erase(pref.folders,path);pref.folders.insert(pref.folders.begin(),path);
        if(pref.folders.size()>32)pref.folders.resize(32);
        packs::remember(base,pref);
    }
    enabled=false;cancel();packs::load(path,true);
    if(path==choice){
        personal::pack=path;personal::io(true);
        enabled=consent();interval(enabled?15000:0);
        if(enabled&&account==Result::valid&&!blocked())submit(false);
        else preview(path);
    }else preview(path);
}
void localFolder(){
    BROWSEINFOW b{};b.hwndOwner=preferencesWindow::window;b.lpszTitle=L"Choose a Drift pack or a folder of PNG or ICO icons";b.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE|BIF_EDITBOX;
    inMenu=true;auto pid=SHBrowseForFolderW(&b);inMenu=false;
    if(pid){wchar_t dir[MAX_PATH]{};bool ok=SHGetPathFromIDListW(pid,dir);CoTaskMemFree(pid);
        if(ok&&!PathIsUNCW(dir)&&!PathIsNetworkPathW(dir))stage(dir);
        else utility::tell(L"Choose a local folder.");}
}
}
#include "IconEditor.h"
namespace iconManager {
void credits(){
    auto base=lib::root();
    auto pack=lib::load(base/L"pack.json",time(nullptr));
    vector<Str> rows;
    for(auto& [name,v]:pack.apps)for(auto& entry:v)rows.push_back(name+L" · "+entry.credit+L" "+entry.uploadedBy);
    if(rows.empty()){utility::tell(L"No cached macOSicons artwork yet.");return;}
    int i=choose(rows,L"");
    if(i>=0)utility::tell(L"macOSicons.com\n"+rows[i]+L"\n\nIcons belong to their creators. Keep attribution and do not resell.");
}
void action(int id){
    if(test||health::safe){if(!test)utility::tell(L"Icon libraries are disabled in safe mode.");return;}
    try{
        if(id==561){
            auto prefs=packs::preferences(lib::root());
            vector<Str> choices{L"System icons",L"macOS Icons",L"Import local pack…"};
            auto paths=prefs.folders;
            if(packs::kind(personal::pack)==packs::Kind::Local&&find(paths.begin(),paths.end(),personal::pack)==paths.end())paths.push_back(personal::pack);
            for(auto& path:paths)choices.push_back(packs::title(path));
            int i=choose(choices,packs::title(personal::pack));
            if(i==0)stage({});else if(i==1)stage(choice);else if(i==2)localFolder();else if(i>=3)stage(paths.at(i-3));
        }else if(id==Provider){
            if(job&&staging){cancel();status=L"Preview cancelled";}
            else if(job){cancel();enabled=false;interval(0);if(active())permission(false);status=L"Stopped";}
            else if(staging){cancel();if(enabled)scan();}
            else if(!expanded){
                expanded=true;
                scan();
            }else expanded=false;
        }else if(id==Account&&!job){
            connect();if(account==Result::valid){if(!enabled)stage(choice);else scan();}
        }else if(id==Auto){
            if(enabled||pendingApproval){enabled=false;cancel();permission(false);status=L"Automatic off";}
            else stage(choice);
        }else if(id==Names){auto names=list.names;choose(names,L"");}
        else if(id==Approve)approve();
        else if(id==Refresh&&!job){
            if(enabled)scan(true,false);
            else if(active())stage(choice);
            else {packs::load(personal::pack);scan();}
        }else if(id==Manual)customize();
        else if(id==System)select({});
        else if(id==Credits)credits();
        else if(id==Apply)apply();
        else if(id==Preview)showSamples();
    }catch(...){utility::tell(L"Could not read or save the icon library.");}
    repaint();
}
}
