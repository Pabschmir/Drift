#pragma once
// Included inside launcher. The shell can pump messages during activation. Always
// retain a copy of the selected entry and snapshot before invoking external code.
void refreshCatalog();
void rememberIdentity(const Str& path,const appLaunch::Route& route){
    if(test||health::safe||settings.empty()||!route.available||!appLaunch::local(path))return;
    auto id=appLaunch::identity(route,routes);
    if(!id.empty()&&appLaunch::binding(settings,path)!=appLaunch::folder+id)
        appLaunch::bindTarget(settings,path,appLaunch::folder+id);
}
void indexPins(){
    if(test||health::safe)return;
    set<Str> paths;
    auto collect=[&](auto& shortcuts,auto& groups){
        paths.insert(shortcuts.begin(),shortcuts.end());
        for(auto& group:groups)paths.insert(group.apps.begin(),group.apps.end());
    };
    collect(::pins,::folders);
    for(auto& [key,p]:outputs::profiles)if(p.mode==outputs::Independent)collect(p.layout.shortcuts,p.layout.groups);
    for(auto& e:pinned)if(!e.folder)paths.insert(e.target);
    for(auto& path:paths){
        if(!appLaunch::application(path)||!appLaunch::local(path))continue;
        auto it=find_if(routes.begin(),routes.end(),[&](auto& r){return appLaunch::equal(path,r.path);});
        if(it!=routes.end())rememberIdentity(path,*it);
        else if(appLaunch::extension(path,L".exe")){
            appLaunch::Route r;r.kind=appLaunch::Kind::Program;r.exe=r.path=path;r.simple=r.available=true;
            rememberIdentity(path,r);
        }
    }
}
bool openApplication(Str path,Pidl original){
    if(test||closing)return false;
    namespace al=appLaunch;
    auto source=al::inspect(path);
    auto saved=health::safe?Str{}:al::binding(settings,path);
    auto candidates=routes;
    if(source.kind==al::Kind::Link&&!source.loaded&&!al::exists(path)){
        // The selected Start record can disappear while the results are visible.
        // Recover the exact invocation from this session, never its display name.
        for(auto& old:candidates)if(al::equal(old.path,path)&&old.simple){
            source=old;source.loaded=false;source.available=al::exists(old.exe);break;
        }
    }
    auto invoke=[&](const al::Attempt& a){
        auto error=al::execute(a,original.get());
        if(error||a.method==al::Method::Repair||a.method==al::Method::Equivalent||a.method==al::Method::Desktop||a.method==al::Method::ExactCommand){
            constexpr const char* types[]={"link","program","shell","package","other"};
            constexpr const char* methods[]={"file","parse","activate","equivalent","command","repair","original","desktop"};
            char tag[76]{};
            snprintf(tag,sizeof(tag),"launch.%s.%s.%s",types[int(source.kind)],methods[int(a.method)],error?"failed":"ok");
            shellStage(tag,error);
        }
        return error;
    };
    if(al::broken(source))shellStage("launch.link.validate.failed",ERROR_FILE_NOT_FOUND);
    auto error=al::resolve(source,candidates,saved,bool(original),invoke,[](const Str& target){return al::inspect(target);});
    if(!error){
        if(al::broken(source)){nextCatalog=0;refreshCatalog();}
        if(!closing&&source.available&&(source.kind==al::Kind::Link||source.kind==al::Kind::Program))rememberIdentity(path,source);
        return true;
    }
    if(closing||error==ERROR_CANCELLED)return false;
    nextCatalog=0;refreshCatalog();
    if(al::terminal(error)){
        utility::tell(L"Windows blocked this launch. Check app permissions or your device policy.");return false;
    }
    bool repair=!health::safe&&al::local(path)&&(source.kind==al::Kind::Link||source.kind==al::Kind::Program);
    vector<Str> actions={error==ERROR_FILE_NOT_FOUND||error==ERROR_PATH_NOT_FOUND?L"App not found · Close":L"App unavailable · Close",
                         L"Refresh Start apps",L"Show installed apps"};
    if(repair)actions.push_back(source.kind==al::Kind::Link?L"Locate replacement shortcut…":L"Locate replacement program…");
    int choice=choose(actions,actions[0]);
    if(choice==1){
        nextCatalog=0;
        for(auto& a:pinned)if(!a.folder){a.fetched=false;a.item.reset();a.image.reset();}
        pinArt();showStart();
    }else if(choice==2)run(L"ms-settings:appsfeatures");
    else if(choice==3&&repair){
        auto chosen=source.kind==al::Kind::Link?chooseFile(L"Choose the app shortcut",L"Shortcuts\0*.lnk\0\0"):
                    chooseFile(L"Choose the program",L"Applications\0*.exe\0\0");
        if(chosen.empty())return false;
        auto replacement=al::inspect(chosen);
        if(replacement.kind!=source.kind||!replacement.simple||!replacement.available||al::equal(chosen,path)){
            utility::tell(L"Choose an available local app of the same type.");return false;
        }
        if(choose({L"Cancel",L"Use selected file for this unavailable item"},L"Cancel")!=1)return false;
        if(al::bindTarget(settings,path,chosen)){
            nextCatalog=0;utility::tell(L"Replacement saved. Open the item again to launch it.");
        }else utility::tell(L"Could not save the replacement. Check your profile folder.");
    }
    return false;
}
