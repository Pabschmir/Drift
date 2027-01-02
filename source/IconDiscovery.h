#pragma once
// Worker-only. Shell metadata is never part of a request or a launch command.
namespace iconManager {
bool generic(const Str& name){
    static const set<Str> weak{L"app",L"application",L"update",L"setup",L"helper",L"launch",L"launcher",
        L"game",L"client",L"play",L"start",L"uninstall",L"electron",L"javaw",L"applicationframehost",
        L"rundll32",L"host",L"crashpad_handler",L"microsoft® windows® operating system"};
    return weak.contains(lib::fold(name));
}
Str productLabel(const Str& stem,const Str& product,const Str& publisher){
    auto normalized=lib::alias(stem);
    if(normalized!=lib::fold(stem))return normalized;
    if(iconAccount::safeName(product)&&!generic(product)){
        auto value=lib::fold(product);
        if(value==L"windows explorer"&&lib::fold(publisher)!=L"microsoft corporation")return {};
        if(!publisher.empty()||value==lib::fold(stem))return product;
    }
    return generic(stem)?Str{}:stem;
}
Str executableLabel(const Str& path){
    auto stem=dockName(path);
    if(!path.ends_with(L".exe")||path.size()<4||path[1]!=L':')return stem;
    Ptr<IShellItem2> item;
    if(SUCCEEDED(SHCreateItemFromParsingName(path.c_str(),nullptr,IID_PPV_ARGS(&item))))
        return productLabel(stem,appLaunch::property(item.Get(),L"System.Software.ProductName"),
            appLaunch::property(item.Get(),L"System.Company"));
    return productLabel(stem,{},{});
}
Str candidateId(const Str& path){
    if(path.empty()||path.starts_with(L"drift:")||PathIsUNCW(path.c_str())||PathIsNetworkPathW(path.c_str()))return {};
    auto id=lib::fold(dockKey(path));
    if(id.ends_with(L".lnk")){
        auto link=appLaunch::inspect(path);
        if(!link.simple||!link.available)return {};
        id=lib::fold(dockKey(link.exe));
    }
    if(id==L"windows:notepad"||packageTarget(id))return id;
    return id.size()>3&&id[1]==L':'&&id.ends_with(L".exe")&&!PathIsNetworkPathW(id.c_str())?id:Str{};
}
void discover(Inventory& next,vector<App>& cache,const vector<Str>& paths,bool catalog){
    if(catalog){
        vector<App> data;
        for(auto& a:launcher::catalog(true)){
            auto target=launcher::pinTarget(a);
            if(a.folder||target.empty()||!iconAccount::safeName(a.name)||generic(a.name))continue;
            data.push_back({a.name,lib::fold(dockKey(target))});
        }
        if(!data.empty())cache=std::move(data);
    }
    map<Str,Str> registered;
    for(auto& a:cache)registered[a.id]=a.name;
    for(auto& path:paths)try{
        auto id=candidateId(path);
        if(id.empty())continue;
        auto name=registered.contains(id)?registered.at(id):id==L"windows:notepad"?Str(L"Notepad"):executableLabel(id);
        if(name.find(L'!')!=Str::npos||!iconAccount::safeName(name)||generic(name))continue;
        next.add(name,id);
        next.labels[lib::fold(dockKey(path))]=name;
    }catch(...){}
    next.priority=next.names.size();
    for(auto& a:cache)next.add(a.name,a.id);
}
}
