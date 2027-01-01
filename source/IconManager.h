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
void interval(UINT ms){if(!test&&!closing)SetTimer(bar,timer,ms,nullptr);}
void cancel(){
    ++epoch;pendingApproval=false;scanning=false;
    if(job)job->auth.cancelled=true;
}
void shutdown(){cancel();KillTimer(bar,timer);}
bool permission(bool on){
    if(!WritePrivateProfileStringW(L"Personalisation",L"MacIconsAutoV1",on?L"1":L"0",settings.c_str())){
        utility::tell(L"Drift could not save the matching preference.");return false;
    }
    enabled=on;if(!job)interval(enabled?15000:3600000);return true;
}
void select(const Str& path){
    if(!permission(false))return;
    cancel();status=L"Off";results.clear();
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
    return out;
}
void submit(bool update){
    if(job||closing||!enabled||!active()||blocked()||list.names.empty())return;
    auto task=make_shared<lib::Task>();
    task->names=list.names;task->priority=list.priority;task->automatic=true;task->update=update;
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
    if(catalog)nextScan=GetTickCount64()+10*60000;
    background([to=bar,version=epoch,snapshot,prior,cache=installed,catalog,update,ask]()mutable{
        Inventory next;Result saved=Result::locked;
        try{
            saved=iconAccount::state();
            // Use the Windows AppsFolder display name, never a customized Start label,
            // window title, shortcut argument, local document or nested path.
            if(catalog){
                vector<App> data;
                for(auto& a:launcher::catalog(true)){
                    Str target=launcher::pinTarget(a);
                    if(a.folder||target.empty()||!iconAccount::safeName(a.name))continue;
                    data.push_back({a.name,lib::fold(dockKey(target))});
                }
                if(!data.empty())cache=std::move(data);
            }
            map<Str,Str> registered;
            for(auto& a:cache)registered[a.id]=a.name;
            for(auto& path:snapshot){
                if(path.empty()||path.starts_with(L"drift:")||PathIsUNCW(path.c_str()))continue;
                Str id=lib::fold(dockKey(path));
                if(id.ends_with(L".lnk")&&!PathIsNetworkPathW(path.c_str()))id=lib::fold(readShortcutKey(path));
                if(registered.contains(id))next.add(registered.at(id),id);
                else if((id.ends_with(L".exe")&&id.size()>3&&id[1]==L':'&&!PathIsNetworkPathW(id.c_str()))||
                    packageTarget(dockKey(id))||id==L"windows:notepad"){
                    auto name=id==L"windows:notepad"?Str(L"Notepad"):dockName(id);
                    next.add(name,id);
                }
            }
            next.priority=next.names.size();
            for(auto& a:cache)next.add(a.name,a.id);
        }catch(...){}
        post(to,[version,prior,cache=std::move(cache),next=std::move(next),saved,update,ask]()mutable{
            if(closing||version!=epoch)return;
            scanning=false;account=saved;installed=std::move(cache);
            list=std::move(next);packs::labels=list.labels;
            if(ask){
                status=L"Review app names";expanded=true;
            }else if(enabled&&active()){
                if(blocked())status=L"Offline";
                else if(saved!=Result::valid)status=iconAccount::message(saved);
                else if(list.names.empty())status=L"No eligible apps";
                else if(update||prior!=list.names||GetTickCount64()>=nextRetry)submit(update);
                else status=account==Result::denied?iconAccount::message(account):L"Connected";
            }else status=iconAccount::message(account);
            repaint();
        });
    });
    repaint();
}
void tick(){
    if(closing||test||health::safe)return;
    if(job){
        auto r=job->auth.result.load();
        if(r==Result::pending){
            status=job->auth.cancelled?L"Stopping…":to_wstring(job->done)+L" / "+to_wstring(job->names.size())+L" apps";
            repaint();return;
        }
        if(!job->auth.cancelled&&enabled&&active()){
            status=iconAccount::message(r);
            results=to_wstring(job->matched)+L" matched · "+to_wstring(job->missing)+L" missing";
            if(r==Result::missing||r==Result::locked||r==Result::denied)account=r;
            if(r==Result::quota)status=L"Limited · "+to_wstring(job->matched)+L" matched";
            if(r==Result::failed&&job->matched)status=L"Partial · "+to_wstring(job->matched)+L" matched";
            if(r==Result::denied){permission(false);results.clear();}
            nextRetry=GetTickCount64()+(r==Result::valid?6*3600000ULL:r==Result::quota||r==Result::denied?86400000ULL:900000ULL);
            if(job->changed||job->downloads||r==Result::valid)packs::load(personal::pack);
        }
        job.reset();interval(enabled?15000:3600000);repaint();return;
    }
    if(scanning||inMenu)return;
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
    interval(enabled?15000:3600000);
    if(enabled)scan();
    else background([to=bar,version=epoch]{
        Result saved=iconAccount::state();
        post(to,[saved,version]{if(!closing&&epoch==version&&!enabled&&!scanning){account=saved;status=iconAccount::message(saved);repaint();}});
    });
}
void connect(){
    inMenu=true;iconAccount::open(preferencesWindow::window,health::blockLookups);inMenu=false;
    account=iconAccount::state();status=iconAccount::message(account);
    if(account==Result::missing){permission(false);cancel();}
}
void chooseProvider(){
    expanded=true;
    if(job||scanning)return;
    account=iconAccount::state();
    if(account==Result::missing&&!blocked())connect();
    if(account!=Result::valid||blocked()){
        status=blocked()?L"Offline":iconAccount::message(account);
        if(!active()&&blocked())packs::load(choice,true);
        repaint();return;
    }
    if(enabled&&active())scan(false,false);
    else scan(false,true);
}
void approve(){
    if(!pendingApproval||scanning||list.names.empty()||blocked())return;
    // Names and the rolling search cap are visible in the native Settings group.
    const vector<Str> options{L"Cancel matching",L"Review app names",L"Allow current and future apps"};
    int result=choose(options,options[0]);
    if(result==1){choose(list.names,L"");return;}
    if(result==0){pendingApproval=false;status=L"Automatic off";return;}
    if(result!=2||closing||!pendingApproval||blocked()||!permission(true))return;
    pendingApproval=false;nextRetry=0;
    personal::pack=choice;personal::io(true);packs::load(choice);submit(false);repaint();
}
void localFolder(){
    BROWSEINFOW b{};b.hwndOwner=preferencesWindow::window;b.lpszTitle=L"Local PNG or ICO files named after apps, e.g. explorer.png";b.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE|BIF_EDITBOX;
    inMenu=true;auto pid=SHBrowseForFolderW(&b);inMenu=false;
    if(pid){wchar_t dir[MAX_PATH]{};bool ok=SHGetPathFromIDListW(pid,dir);CoTaskMemFree(pid);
        if(ok&&!PathIsUNCW(dir)&&!PathIsNetworkPathW(dir))select(dir);
        else utility::tell(L"Choose a local folder.");}
}
void customize(){
    if(list.apps.empty()){scan(false,pendingApproval);return;}
    vector<Str> labels;auto apps=list.apps;
    for(auto& a:apps)labels.push_back(a.name);
    int i=choose(labels,L"");if(i<0)return;
    int act=choose({L"Choose PNG or ICO…",L"Reset to pack icon"},L"");if(act<0)return;
    Str path;
    if(!act){
        path=chooseFile(L"Choose a local icon",L"Icon\0*.png;*.ico\0\0");
        if(path.empty())return;
        if(!packs::localFile(path)||!readStartArt(path,256)){utility::tell(L"Choose a valid local PNG or ICO up to 4 MB.");return;}
    }
    auto a=apps[i];auto base=lib::root();auto prefs=packs::preferences(base);
    vector<Str> keys{a.id};
    if(count_if(apps.begin(),apps.end(),[&](auto& b){return lib::alias(b.name)==lib::alias(a.name);})==1)
        keys.push_back(L"name:"+lib::alias(a.name));
    for(auto& k:keys)if(act)prefs.overrides.erase(k);else prefs.overrides[k]=path;
    if(prefs.overrides.size()>256){utility::tell(L"Reset an override before adding another.");return;}
    packs::remember(base,prefs);
    auto pack=personal::pack.empty()?packs::custom:personal::pack;
    if(pack==packs::custom&&prefs.overrides.empty())pack.clear();
    packs::load(pack,true);
}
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
            vector<Str> choices{L"macOSicons",L"Import local pack…",L"Use system icons"};
            if(!personal::pack.empty())choices.push_back(L"Reload local cache");
            int i=choose(choices,active()?choices[0]:personal::pack.empty()?choices[2]:L"");
            if(i==0)chooseProvider();
            if(i==1)localFolder();
            if(i==2)select({});
            if(i==3)packs::load(personal::pack,true);
        }else if(id==Provider){
            if(job){cancel();permission(false);status=L"Stopped";}
            else if(!expanded&&!active())chooseProvider();
            else {expanded=!expanded;if(expanded&&!scanning&&list.apps.empty())scan(false,pendingApproval);}
        }else if(id==Account&&!job){
            connect();if(account==Result::valid){if(!enabled)chooseProvider();else scan();}
        }else if(id==Auto){
            if(enabled||pendingApproval){cancel();permission(false);status=L"Automatic off";}
            else chooseProvider();
        }else if(id==Names){
            if(list.names.empty()){scan(false,pendingApproval);return;}
            auto names=list.names;choose(names,L"");
        }else if(id==Approve)approve();
        else if(id==Refresh&&!job){if(enabled)scan(true,false);else chooseProvider();}
        else if(id==Manual)customize();
        else if(id==System)select({});
        else if(id==Credits)credits();
    }catch(...){utility::tell(L"Could not read or save the icon library.");}
    repaint();
}
}
