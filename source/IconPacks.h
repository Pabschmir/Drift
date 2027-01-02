#pragma once
namespace packs {
struct Preferences {
    vector<Str> folders;
    map<Str,Str> overrides;
};
Preferences preferences(const lib::Path& base){
    Preferences pref;
    if(!lib::files::exists(base/L"local.json"))return pref;
    auto doc=lib::js::JsonObject::Parse(winrt::to_hstring(lib::read(base/L"local.json")));
    for(auto raw:doc.GetNamedArray(L"folders")){
        Str dir=raw.GetString().c_str();
        if(dir.size()<MAX_PATH&&dir.size()>2&&dir[1]==L':'&&pref.folders.size()<32)pref.folders.push_back(dir);
    }
    for(auto raw:doc.GetNamedArray(L"overrides")){
        auto obj=raw.GetObject();
        auto file=lib::field(obj,L"file");
        if(((file.size()>2&&file[1]==L':')||file==original||file.starts_with(variant))&&pref.overrides.size()<256)
            pref.overrides[lib::field(obj,L"identity")]=file;
    }
    return pref;
}
void remember(const lib::Path& base,const Preferences& p){
    lib::js::JsonObject doc;lib::js::JsonArray dirs,customs;
    for(auto& dir:p.folders)dirs.Append(lib::js::JsonValue::CreateStringValue(dir));
    for(auto& [id,file]:p.overrides){
        lib::js::JsonObject o;lib::put(o,L"identity",id);lib::put(o,L"file",file);customs.Append(o);
    }
    doc.SetNamedValue(L"folders",dirs);doc.SetNamedValue(L"overrides",customs);
    lib::atomicFile(base/L"local.json",winrt::to_string(doc.Stringify()));
}
bool localFile(const Str& path){
    if(path.size()<3||path[1]!=L':'||PathIsNetworkPathW(path.c_str()))return false;
    WIN32_FILE_ATTRIBUTE_DATA a{};
    auto ext=PathFindExtensionW(path.c_str());
    return (!_wcsicmp(ext,L".png")||!_wcsicmp(ext,L".ico"))&&
        GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&a)&&
        !(a.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))&&
        !a.nFileSizeHigh&&a.nFileSizeLow&&a.nFileSizeLow<=lib::fileLimit;
}
Art decode(const Source& src){
    if(!localFile(src.file)||(src.expires&&src.expires<=time(nullptr)))return {};
    if(!src.hash.empty()&&lib::hash(lib::read(src.file))!=src.hash)return {};
    return readStartArt(src.file,256);
}
}
#include "IconManifest.h"
namespace packs {
Index scan(const Str& path,const lib::Path& base,const Preferences& pref,bool validate,Str* title=nullptr){
    Index index;
    if(path.empty())return index;
    if(kind(path)==Kind::Remote){
        auto pack=lib::load(base/L"pack.json",time(nullptr));
        int slot=clamp(_wtoi(path.c_str()+online.size()),1,3)-1;
        for(auto& [name,v]:pack.apps){
            auto& a=v[slot<int(v.size())?slot:0];
            if(localFile(a.path(base).wstring()))index[name]={a.path(base).wstring(),a.content,a.synced+lib::life};
        }
    }else if(kind(path)==Kind::Local){
        if(PathIsUNCW(path.c_str())||PathIsNetworkPathW(path.c_str()))return {};
        if(lib::files::exists(lib::Path(path)/L"drift-icons.json"))index=manifest(path,title);
        else {
        WIN32_FIND_DATAW file{};
        HANDLE h=FindFirstFileW((path+L"\\*").c_str(),&file);
        if(h!=INVALID_HANDLE_VALUE){
            int scanned=0;
            do{
                if(++scanned>8192||index.size()>=256)break;
                auto full=path+L"\\"+file.cFileName;
                if(localFile(full))index[key(file.cFileName)]={full};
            }while(FindNextFileW(h,&file));
            FindClose(h);
        }
        }
    }
    if(validate&&path!=custom&&!path.starts_with(online)&&none_of(index.begin(),index.end(),[](auto& kv){return bool(decode(kv.second));}))return {};
    map<Str,Source> options;
    if(any_of(pref.overrides.begin(),pref.overrides.end(),[](auto& p){return p.second.starts_with(variant);})){
        auto pack=lib::load(base/L"pack.json",time(nullptr));
        for(auto& [name,entries]:pack.apps)for(auto& a:entries)
            options[variant+a.version]={a.path(base).wstring(),a.content,a.synced+lib::life};
    }
    for(auto& [id,file]:pref.overrides){
        if(file==original||localFile(file))index[L"@"+id]={file};
        else if(options.contains(file))index[L"@"+id]=options.at(file);
    }
    return index;
}
void invalidate(){
    ++generation;waiting.clear();inflight.clear();decoded.clear();
    outputs::Scope primary(static_cast<outputs::Surface*>(nullptr));
    rebuild(true);outputs::refreshAll(true);drawPanel();
}
void pump(){
    if(closing||waiting.empty()){decoding=false;return;}
    Index batch;
    while(!waiting.empty()&&batch.size()<16)batch.insert(waiting.extract(waiting.begin()));
    for(auto& [file,src]:batch)inflight.insert(file);
    background([to=bar,stamp=generation,batch=std::move(batch)]{
        map<Str,Art> ready;
        for(auto& [file,src]:batch){
            try{ready[file]=decode(src);}catch(...){ready[file]={};}
        }
        post(to,[stamp,ready=std::move(ready)]{
            inflight.clear();
            if(closing)return;
            if(stamp==generation){
                for(auto& [file,art]:ready){
                    waiting.erase(file);
                    decoded[file]=art;
                }
                // Keep dock entries resident when scrolling through Start results.
                if(decoded.size()>96){
                    set<Str> pinned;
                    for(auto& item:items)if(auto p=match(images,item.path,item.name))pinned.insert(p->file);
                    for(auto it=decoded.begin();it!=decoded.end()&&decoded.size()>96;){
                        if(!pinned.contains(it->first)&&!ready.contains(it->first))it=decoded.erase(it);else ++it;
                    }
                    while(decoded.size()>96)decoded.erase(decoded.begin());
                }
                vector<IconKey> changed;
                outputs::Scope primary(static_cast<outputs::Surface*>(nullptr));
                vector<Str> links;
                outputs::collectArt(changed,links,false);
                erase_if(changed,[&](auto& k){auto p=match(images,k.first,L"");return !p||!ready.contains(p->file);});
                for(auto& item:items)if(auto p=match(images,item.path,item.name);p&&ready.contains(p->file))changed.push_back(appIconKey(item));
                for(auto& it:folders)for(auto& path:it.apps)if(auto p=match(images,path,L"");p&&ready.contains(p->file))changed.push_back(folderIconKey(path));
                if(!changed.empty()){repaintIcons(changed);outputs::redrawArt(changed);}
                if(panel)drawPanel();
                drawBar();
            }
            pump();
        });
    });
}
void load(Str path,bool save){
    if(test||health::safe)return;
    auto ticket=++revision;
    if(path.empty()){
        images.clear();personal::pack.clear();if(save)personal::io(true);
        invalidate();return;
    }
    background([to=bar,ticket,path,save]{
        Index index;Str name;
        try{
            auto base=lib::root();Preferences p;
            try{p=preferences(base);}catch(...){}
            index=scan(path,base,p,save,&name);
        }catch(...){}
        post(to,[ticket,path,save,name,index=std::move(index)]()mutable{
            if(closing||ticket!=revision)return;
            if(index.empty()&&save&&path!=custom&&!path.starts_with(online)){
                utility::tell(L"No usable icons found. Check the folder or refresh the download.");return;
            }
            if(!name.empty())titles[path]=name;
            personal::pack=path;images=std::move(index);
            if(save)personal::io(true);
            invalidate();
        });
    });
}
}
