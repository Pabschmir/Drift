#pragma once
namespace iconManager {
void saveOverride(const App& a,const Str& file){
    auto base=lib::root();auto prefs=packs::preferences(base);
    vector<Str> keys{a.id};
    if(!a.name.empty()&&count_if(list.apps.begin(),list.apps.end(),[&](auto& b){
        return lib::alias(b.name)==lib::alias(a.name);})<=1)
        keys.push_back(L"name:"+lib::alias(a.name));
    for(auto& k:keys)if(file.empty())prefs.overrides.erase(k);else prefs.overrides[k]=file;
    if(prefs.overrides.size()>256){utility::tell(L"Reset an override before adding another.");return;}
    packs::remember(base,prefs);
    auto pack=personal::pack.empty()?packs::custom:personal::pack;
    if(pack==packs::custom&&prefs.overrides.empty())pack.clear();
    packs::load(pack,true);
    if(!staging)preview(pack);
}
void alternatives(App a,Str query){
    if(job||blocked()||inMenu){utility::tell(L"Wait for matching to finish or enable online lookups.");return;}
    if(!iconAccount::safeName(query)){utility::tell(L"Enter an application name without a path.");return;}
    if(iconAccount::state()!=Result::valid){connect();if(iconAccount::state()!=Result::valid)return;}
    if(choose({L"Search macOSicons for "+query,L"Cancel"},L"")!=0)return;
    auto task=make_shared<lib::Task>();task->names={query};task->count=3;task->automatic=true;
    task->blocked=[](){return health::blockLookups.load();};
    manual=true;job=task;status=L"Finding alternatives…";repaint();
    background([to=bar,a,task,query]{
        vector<Art> icons;vector<Str> names,files;
        auto r=Result::failed;
        try{
            auto base=lib::root();auto now=time(nullptr);
            task->check();r=iconAccount::restore(task->auth);
            if(r==Result::valid)try{task->run(base,now);}catch(Result reason){r=reason;}
            auto pack=lib::load(base/L"pack.json",now);
            for(auto& entry:pack.apps[lib::alias(query)]){
                if(auto art=packs::decode({entry.path(base).wstring(),entry.content,entry.synced+lib::life})){
                    names.push_back(to_wstring(names.size()+1)+L" · "+entry.credit+L" "+entry.uploadedBy);
                    files.push_back(packs::variant+entry.version);icons.push_back(art);
                }
            }
        }catch(...){r=Result::failed;}
        SecureZeroMemory(task->auth.key,sizeof(task->auth.key));
        post(to,[task,a,r,icons,names,files]{
            if(job!=task||closing)return;
            manual=false;job.reset();if(task->auth.cancelled||blocked())return;
            status=iconAccount::message(r);repaint();
            if(names.empty()){utility::tell(r==Result::valid?L"No reliable matches. Try another app name.":iconAccount::message(r));return;}
            int picked=launcher::choose(names,L"",false,0,&icons);
            if(picked>=0&&!closing)try{saveOverride(a,files.at(picked));}catch(...){utility::tell(L"Could not save the icon.");}
        });
    });
}
void customizeApp(App a){
    if(a.id.empty()||test||health::safe||closing)return;
    int act=choose({L"Choose local PNG or ICO…",L"Keep Windows icon",L"Reset to pack icon",
        L"More macOS Icons…",L"Search macOSicons…"},L"");
    if(act<0)return;
    if(act>=3){
        NameDialog query{a.name,true,L"Search by application name"};
        if(act==4&&!inputName(query))return;
        alternatives(a,query.text);return;
    }
    Str file;
    if(act==1)file=packs::original;
    if(!act){
        file=chooseFile(L"Choose a local icon",L"Icon\0*.png;*.ico\0\0");
        if(file.empty())return;
        if(!packs::localFile(file)||!readStartArt(file,256)){utility::tell(L"Choose a valid local PNG or ICO up to 4 MB.");return;}
    }
    saveOverride(a,file);
}
void edit(Str path,Str name){
    try{
        auto id=packs::identity(path);
        auto label=packs::labels.find(id);
        if(label!=packs::labels.end())name=label->second;
        else if(!iconAccount::safeName(name)||id.ends_with(L".exe"))name=packs::query(path);
        customizeApp({name,id});
    }catch(...){utility::tell(L"Could not read or save this icon.");}
}
void customize(){
    auto apps=list.apps;
    for(auto& [key,value]:packs::preferences(lib::root()).overrides){
        if(key.starts_with(L"name:")||list.ids.contains(key))continue;
        apps.push_back({dockName(key),key});
    }
    stable_sort(apps.begin(),apps.end(),[](auto& a,auto& b){return StrCmpLogicalW(a.name.c_str(),b.name.c_str())<0;});
    vector<Str> labels;
    for(auto& a:apps)labels.push_back(a.name);
    if(labels.empty()){utility::tell(L"No application icons to edit yet.");return;}
    int i=choose(labels,L"");if(i>=0)customizeApp(apps[i]);
}
}
