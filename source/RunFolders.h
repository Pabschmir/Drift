// Included inside launcher::hub. Keep queries local. Only offer known directory
// variables so search never displays arbitrary environment values or runs a shell.
namespace runFolders {
constexpr PCWSTR names[]={L"%temp%",L"%localappdata%",L"%appdata%",L"%userprofile%",L"%programdata%",
    L"%programfiles%",L"%programfiles(x86)%",L"%windir%",L"%systemroot%",L"%public%",L"%tmp%",
    L"%onedrive%",L"%commonprogramfiles%",L"%commonprogramfiles(x86)%",L"%programw6432%"};
Str resolve(const Str& input){
    auto end=input.find(L'%',1);
    if(input.empty()||input[0]!=L'%'||end==Str::npos)return {};
    auto token=lower(input.substr(0,end+1));
    if(find(std::begin(names),std::end(names),token)==std::end(names))return {};
    auto tail=input.substr(end+1);
    replace(tail.begin(),tail.end(),L'/',L'\\');
    if((!tail.empty()&&tail[0]!=L'\\')||tail.find_first_of(L"%:*?\"<>|")!=Str::npos)return {};
    auto base=expandPath(token.c_str());
    if(base.size()<3||!iswalpha(base[0])||base[1]!=L':'||base[2]!=L'\\')return {};
    return (fs::path(base+tail)).lexically_normal().wstring();
}
bool directory(const Str& path){
    DWORD attr=path.empty()?INVALID_FILE_ATTRIBUTES:GetFileAttributesW(path.c_str());
    return attr!=INVALID_FILE_ATTRIBUTES&&(attr&FILE_ATTRIBUTE_DIRECTORY);
}
void open(const Str& path){
    if(test)return;
    if(!directory(path)){utility::tell(L"Folder not found");return;}
    hidePanel();
    run(path);
}
bool route(){
    auto first=query.find_first_not_of(L" \t");
    if(first==Str::npos||query[first]!=L'%')return false;
    auto input=query.substr(first,query.find_last_not_of(L" \t")-first+1);
    begin();
    if(input.find(L'%',1)==Str::npos){
        auto prefix=lower(input);
        for(auto name:names)if(Str(name).starts_with(prefix)){
            auto path=resolve(name);
            if(!path.empty())add(name,path,[path]{open(path);});
        }
    }else if(auto path=resolve(input);!path.empty()){
        add(L"Open folder in File Explorer",path,[path]{open(path);});
    }
    if(rows.empty())add(L"No matching folder shortcut",L"Try %temp% or %localappdata%");
    return true;
}
}
