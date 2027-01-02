#pragma once
// Local Drift pack v1. Assets are relative to the manifest. Never follow a link.
namespace packs {
Str asset(const Str& root,const Str& relative){
    if(relative.empty()||relative.size()>220||relative.find_first_of(L"\\:*?<>\"|")!=Str::npos)return {};
    Str path=root;
    size_t from=0;
    for(;;){
        size_t end=relative.find(L'/',from);
        auto part=relative.substr(from,end-from);
        if(part.empty()||part.back()==L'.'||part.back()==L' ')return {};
        path+=L"\\"+part;
        auto flags=GetFileAttributesW(path.c_str());
        if(flags==INVALID_FILE_ATTRIBUTES||(flags&FILE_ATTRIBUTE_REPARSE_POINT))return {};
        if(end==Str::npos)return localFile(path)?path:Str{};
        if(!(flags&FILE_ATTRIBUTE_DIRECTORY))return {};
        from=end+1;
    }
}
Index manifest(const Str& root,Str* title=nullptr){
    Index exact,aliases;set<Str> ambiguous;
    auto path=lib::Path(root)/L"drift-icons.json";
    if(GetFileAttributesW(root.c_str())&FILE_ATTRIBUTE_REPARSE_POINT||
       GetFileAttributesW(path.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)return {};
    auto doc=lib::js::JsonObject::Parse(winrt::to_hstring(lib::read(path)));
    auto name=lib::field(doc,L"name");
    if(doc.GetNamedNumber(L"version")!=1||name.empty()||name.size()>64)return {};
    if(title)*title=name;
    auto entries=doc.GetNamedArray(L"mappings");
    if(entries.Size()>512)return {};
    for(auto raw:entries){
        auto entry=raw.GetObject();
        auto id=key(lib::field(entry,L"application"));
        if(id.empty()||id.size()>160||id.front()==L'@'||id.front()==L'~'||exact.contains(id))return {};
        auto file=asset(root,lib::field(entry,L"icon"));
        if(file.empty())continue;
        exact[id]={file};
        if(!entry.HasKey(L"aliases"))continue;
        auto list=entry.GetNamedArray(L"aliases");
        if(list.Size()>16)return {};
        for(auto item:list){
            auto a=key(item.GetString().c_str());
            if(a.empty()||a.size()>160)continue;
            if(!aliases.emplace(L"~"+a,Source{file}).second)ambiguous.insert(L"~"+a);
        }
    }
    for(auto& [id,src]:aliases)if(!ambiguous.contains(id))exact.emplace(id,src);
    return exact;
}
}
