#pragma once
#include "IconLibrary.h"
namespace packs {
namespace lib=iconLibrary;
struct Source {Str file,hash;long long expires=0;};
using Index=map<Str,Source>;
Index images;
map<Str,Str> labels;
unsigned revision=0,generation=0;
map<Str,Art> decoded;
map<Str,Source> waiting;
set<Str> inflight;
bool decoding=false;
const Str online=L"drift:macosicons:",custom=L"drift:custom";
enum class Kind {System,Local,Remote,Overrides};
Kind kind(const Str& path){
    return path.empty()?Kind::System:path==custom?Kind::Overrides:path.starts_with(online)?Kind::Remote:Kind::Local;
}
map<Str,Str> titles;
const Str original=L"drift:original",variant=L"drift:asset:";
Str title(const Str& path){
    if(path.empty())return L"System icons";
    if(auto it=titles.find(path);it!=titles.end())return it->second;
    if(path==custom)return L"Custom";
    if(path==online+L"1")return L"macOS Icons";
    if(path.starts_with(online))return L"macOSicons "+path.substr(online.size());
    return PathFindFileNameW(path.c_str());
}
Str key(Str name){
    name=lib::fold(PathFindFileNameW(name.c_str()));
    if(name.starts_with(L"drift:"))name.erase(0,6);
    for(auto ext:{L".png",L".ico",L".lnk",L".exe",L".url"})if(name.ends_with(ext))name.resize(name.size()-wcslen(ext));
    return name;
}
Str identity(const Str& path){
    auto id=lib::fold(pinKey(path));
    // Browser profiles and installed sites may share a browser executable.
    if(key(path).size()&&lib::fold(path).ends_with(L".lnk")&&
        (key(id)==L"chrome"||key(id)==L"msedge"||key(id)==L"firefox"))return lib::fold(path);
    return id;
}
Str query(const Str& path){
    auto id=identity(path);
    if(auto i=labels.find(id);i!=labels.end())return i->second;
    auto name=dockName(dockTarget(id));
    if(name.starts_with(L"windows:"))return lib::alias(name);
    if(name.find(L'!')!=Str::npos||name.find_first_of(L"\\/:")!=Str::npos||name.size()>80)return {};
    return name;
}
const Source* resolve(const Index& index,const Str& path,const Str& id,const Str& display,const Str& other){
    if(index.empty())return nullptr;
    auto findOne=[&](const Str& k)->const Source*{
        auto i=index.find(k);
        if(i==index.end()||(i->second.expires&&i->second.expires<=time(nullptr)))return nullptr;
        return &i->second;
    };
    if(auto p=findOne(L"@"+id))return p;
    if(!display.empty())if(auto p=findOne(L"@name:"+lib::alias(display)))return p;
    if(!other.empty())if(auto p=findOne(L"@name:"+lib::alias(other)))return p;
    Str candidates[]={key(id),key(display),key(path),key(other)};
    for(auto& k:candidates)if(!k.empty()&&k.front()!=L'@'&&k.front()!=L'~')
        if(auto p=findOne(k))return p;
    for(auto& k:candidates)if(!k.empty()){
        if(auto p=findOne(L"~"+k))return p;
        auto alias=lib::alias(k);
        if(alias!=k)if(auto p=findOne(alias))return p;
    }
    return nullptr;
}
const Source* match(const Index& index,const Str& path,const Str& name){
    if(index.empty())return nullptr;
    auto id=identity(path);
    auto label=labels.find(id);
    return resolve(index,path,id,label==labels.end()?name:label->second,name.empty()?query(path):name);
}
void pump();
Art lookup(const Str& path,const Str& name,const Art& fallback={}){
    auto src=match(images,path,name);
    if(!src||src->file==original)return fallback;
    auto it=decoded.find(src->file);
    if(it!=decoded.end())return it->second?it->second:fallback;
    if(waiting.size()<256&&!inflight.contains(src->file))waiting[src->file]=*src;
    if(!decoding){decoding=true;post(bar,[]{pump();});}
    return fallback;
}
void load(Str path,bool save=false);
Art recent(const Str& path,const Str& name,const Art& fallback){
    auto ext=PathFindExtensionW(path.c_str());
    return !_wcsicmp(ext,L".exe")||!_wcsicmp(ext,L".lnk")||path.starts_with(L"shell:AppsFolder\\")?
        lookup(path,name,fallback):fallback;
}
}
namespace iconManager {void edit(Str,Str);}
