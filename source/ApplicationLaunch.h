#pragma once
// Launch identity is independent of search labels, icon aliases and window grouping.
// Shell calls are confined to discovery workers or an explicit open request.
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <propsys.h>
#include <wrl/client.h>
#include <string>
#include <vector>
#include <algorithm>
#include <functional>
#include <iterator>
namespace appLaunch {
using Text=std::wstring;
template<class T> using Com=Microsoft::WRL::ComPtr<T>;
inline constexpr wchar_t folder[]=L"shell:AppsFolder\\";
inline bool equal(const Text& a,const Text& b){return CompareStringOrdinal(a.c_str(),-1,b.c_str(),-1,TRUE)==CSTR_EQUAL;}
inline bool prefix(const Text& text,const Text& start){return text.size()>=start.size()&&equal(text.substr(0,start.size()),start);}
inline bool extension(const Text& path,const Text& ext){return equal(PathFindExtensionW(path.c_str()),ext);}
inline bool application(const Text& path){
    return prefix(path,folder)||extension(path,L".exe")||extension(path,L".lnk")||extension(path,L".url");
}
inline bool local(const Text& path){
    return path.size()>=4&&path[1]==L':'&&path[2]==L'\\'&&path.find_first_of(L"\r\n\t\"",0)==Text::npos&&
           path.find(L':',2)==Text::npos&&GetDriveTypeW(path.substr(0,3).c_str())==DRIVE_FIXED;
}
inline bool exists(const Text& path){
    if(!local(path))return false;
    auto a=GetFileAttributesW(path.c_str());
    return a!=INVALID_FILE_ATTRIBUTES&&!(a&FILE_ATTRIBUTE_DIRECTORY);
}
inline bool stable(const Text& id){
    return !id.empty()&&id.size()<=128&&id.find_first_of(L"\\/:\" \t\r\n")==Text::npos;
}
inline Text expand(const Text& path){
    if(path.find(L'%')==Text::npos)return path;
    wchar_t value[4096]{};
    DWORD n=ExpandEnvironmentStringsW(path.c_str(),value,4096);
    return n&&n<=4096?value:Text{};
}
inline Text property(IShellItem2* item,PCWSTR name){
    PROPERTYKEY key{};PWSTR raw=nullptr;
    if(!item||FAILED(PSGetPropertyKeyFromName(name,&key))||FAILED(item->GetString(key,&raw))||!raw)return {};
    Text value=raw;CoTaskMemFree(raw);return value;
}
enum class Kind {Link,Program,Shell,Package,Other};
struct Route {
    Text path,exe,args,work,id;
    Kind kind=Kind::Other;
    bool simple=false,available=false,loaded=false,desktop=false;
    int show=SW_SHOWNORMAL;
};
inline Text shellPath(IShellItem* item){
    Com<IShellItem2> details;
    item->QueryInterface(IID_PPV_ARGS(&details));
    auto id=property(details.Get(),L"System.AppUserModel.ID");
    if(!id.empty()&&id.find_first_of(L"\t\r\n")==Text::npos)return folder+id;
    PWSTR raw=nullptr;
    if(FAILED(item->GetDisplayName(SIGDN_DESKTOPABSOLUTEPARSING,&raw))||!raw)return {};
    Text path=raw;CoTaskMemFree(raw);
    return stable(path)?folder+path:path;
}
inline Route inspect(Text path,IShellItem* known=nullptr){
    Route r;r.path=path;
    if(prefix(path,folder)){
        r.id=path.substr(std::size(folder)-1);
        r.kind=stable(r.id)&&r.id.find(L'!')!=Text::npos?Kind::Package:Kind::Shell;
        Com<IShellItem2> item;
        if(known)known->QueryInterface(IID_PPV_ARGS(&item));
        else SHCreateItemFromParsingName(path.c_str(),nullptr,IID_PPV_ARGS(&item));
        if(!item)return r;
        auto actual=property(item.Get(),L"System.AppUserModel.ID");
        if(!actual.empty()&&!equal(actual,r.id))return r;
        r.available=true;
        r.exe=expand(property(item.Get(),L"System.Link.TargetParsingPath"));
        r.args=property(item.Get(),L"System.Link.Arguments");
        r.simple=r.kind==Kind::Shell&&local(r.exe)&&extension(r.exe,L".exe");
    }else if(extension(path,L".exe")){
        r.kind=Kind::Program;r.exe=path;r.available=exists(path);r.simple=local(path);
    }else if(extension(path,L".lnk")){
        r.kind=Kind::Link;
        if(!exists(path))return r;
        Com<IShellLinkW> link;Com<IPersistFile> file;Com<IShellLinkDataList> data;
        if(FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link)))||
           FAILED(link.As(&file))||FAILED(file->Load(path.c_str(),STGM_READ)))return r;
        r.loaded=true;
        Com<IPropertyStore> store;
        if(SUCCEEDED(link.As(&store))){
            PROPERTYKEY appId{};PROPVARIANT v{};
            if(SUCCEEDED(PSGetPropertyKeyFromName(L"System.AppUserModel.ID",&appId))&&
                SUCCEEDED(store->GetValue(appId,&v))&&v.vt==VT_LPWSTR&&v.pwszVal)r.id=v.pwszVal;
            PropVariantClear(&v);
        }
        wchar_t exe[4096]{},cwd[4096]{};
        std::vector<wchar_t> args(32768);
        DWORD flags=0;
        if(link->GetPath(exe,4096,nullptr,SLGP_RAWPATH)!=S_OK||!*exe||wcslen(exe)>=4095||
           FAILED(link->GetArguments(args.data(),int(args.size())))||wcslen(args.data())>=args.size()-1||
           FAILED(link->GetWorkingDirectory(cwd,4096))||wcslen(cwd)>=4095||
           FAILED(link->GetShowCmd(&r.show))||FAILED(link.As(&data))||FAILED(data->GetFlags(&flags)))return r;
        r.exe=expand(exe);r.args=args.data();r.work=expand(cwd);
        // Do not unwrap advertised, RunAs, shimmed or other special Shell operations.
        r.simple=local(r.exe)&&extension(r.exe,L".exe")&&(!*cwd||local(r.work))&&
            !(flags&(SLDF_HAS_DARWINID|SLDF_RUNAS_USER|SLDF_HAS_EXP_SZ|SLDF_RUN_IN_SEPARATE|SLDF_RUN_WITH_SHIMLAYER));
        r.available=exists(r.exe);
    }
    return r;
}
inline bool broken(const Route& r){
    return r.kind==Kind::Link&&(!r.loaded||(!r.exe.empty()&&local(r.exe)&&extension(r.exe,L".exe")&&!r.available));
}
inline bool compatible(const Route& a,const Route& b){
    if(!a.simple||!b.simple||a.exe.empty()||!equal(a.exe,b.exe)||a.args!=b.args||a.show!=b.show)return false;
    if(!a.id.empty()&&!b.id.empty()&&!equal(a.id,b.id))return false;
    if(a.kind==Kind::Link&&b.kind==Kind::Link)return equal(a.work,b.work);
    auto implicit=[](const Route& r){return r.work.empty()||equal(r.work,r.exe.substr(0,r.exe.find_last_of(L'\\')));};
    return implicit(a)&&implicit(b);
}
inline bool durable(const Route& r){
    return r.simple&&r.args.empty()&&r.show==SW_SHOWNORMAL&&
        (r.work.empty()||equal(r.work,r.exe.substr(0,r.exe.find_last_of(L'\\'))));
}
inline Text identity(const Route& r,const std::vector<Route>& catalog){
    if(!durable(r))return {};
    Text found;
    for(auto& other:catalog){
        if(other.kind!=Kind::Shell||!other.available||!stable(other.id)||!compatible(r,other))continue;
        if(!found.empty()&&!equal(found,other.id))return {};
        found=other.id;
    }
    return found;
}
// An exact app ID can bridge an update only for the same invocation. The
// registration must confirm the new executable, never infer it from a file name.
inline bool updated(const Route& old,const Route& now,const std::vector<Route>& catalog){
    if(old.available||old.kind!=Kind::Link||now.kind!=Kind::Link||!old.simple||!now.simple||
       !stable(old.id)||!equal(old.id,now.id)||old.args!=now.args||old.show!=now.show)return false;
    if(!equal(old.work,now.work)&&!(equal(old.work,old.exe.substr(0,old.exe.find_last_of(L'\\')))&&
                                    equal(now.work,now.exe.substr(0,now.exe.find_last_of(L'\\')))))return false;
    return std::any_of(catalog.begin(),catalog.end(),[&](auto& shell){
        return shell.kind==Kind::Shell&&shell.available&&equal(shell.id,now.id)&&equal(shell.exe,now.exe);
    });
}
// Binding keys never participate in icon lookup. Keep the original slot and its
// exact source, including its folder, as a collision check. Excluded from presets.
inline Text key(const Text& path){return std::to_wstring(std::hash<Text>{}(path));}
inline Text binding(const Text& file,const Text& path){
    if(file.empty()||path.empty())return {};
    wchar_t buf[8192]{};
    auto count=GetPrivateProfileStringW(L"LaunchBindings",key(path).c_str(),L"",buf,8192,file.c_str());
    if(count>=8191||!Text(buf).starts_with(path+L"|"))return {};
    return Text(buf+path.size()+1);
}
inline bool bindTarget(const Text& file,const Text& path,const Text& target){
    if(file.empty()||path.empty()||path.find_first_of(L"\r\n|")!=Text::npos||target.find_first_of(L"\r\n|")!=Text::npos||
       path.size()+target.size()>=8188)return false;
    return WritePrivateProfileStringW(L"LaunchBindings",key(path).c_str(),(path+L"|"+target).c_str(),file.c_str())!=FALSE;
}
enum class Method {File,FreshItem,Activation,Equivalent,ExactCommand,Repair,OriginalItem,Desktop};
struct Attempt {Method method;Text path,args,work;int show=SW_SHOWNORMAL;};
inline bool terminal(DWORD error){
    return error==ERROR_CANCELLED||error==ERROR_ACCESS_DENIED||error==ERROR_ELEVATION_REQUIRED||
           error==ERROR_ACCESS_DISABLED_BY_POLICY||error==ERROR_INVALID_IMAGE_HASH||error==ERROR_PRIVILEGE_NOT_HELD;
}
inline DWORD execute(const Attempt& a,PCIDLIST_ABSOLUTE original=nullptr){
    if(a.method==Method::Activation){
        Com<IApplicationActivationManager> manager;DWORD pid=0;
        HRESULT hr=CoCreateInstance(CLSID_ApplicationActivationManager,nullptr,CLSCTX_LOCAL_SERVER,IID_PPV_ARGS(&manager));
        if(SUCCEEDED(hr))hr=manager->ActivateApplication(a.path.c_str(),nullptr,AO_NONE,&pid);
        return SUCCEEDED(hr)?0:HRESULT_FACILITY(hr)==FACILITY_WIN32?HRESULT_CODE(hr):DWORD(hr);
    }
    SHELLEXECUTEINFOW s{sizeof(s)};
    s.fMask=SEE_MASK_FLAG_NO_UI|SEE_MASK_NOASYNC;s.nShow=a.show;
    PIDLIST_ABSOLUTE fresh=nullptr;
    if(a.method==Method::FreshItem||a.method==Method::OriginalItem){
        if(a.method==Method::FreshItem){
            HRESULT h=SHParseDisplayName(a.path.c_str(),nullptr,&fresh,0,nullptr);
            if(FAILED(h)||!fresh)return HRESULT_FACILITY(h)==FACILITY_WIN32?HRESULT_CODE(h):DWORD(FAILED(h)?h:E_FAIL);
        }
        s.fMask|=SEE_MASK_IDLIST;s.lpIDList=const_cast<ITEMIDLIST*>(fresh?fresh:original);
        if(!s.lpIDList)return ERROR_FILE_NOT_FOUND;
    }else{
        s.lpFile=a.path.c_str();
        if(!a.args.empty())s.lpParameters=a.args.c_str();
        if(!a.work.empty())s.lpDirectory=a.work.c_str();
    }
    SetLastError(0);
    BOOL ok=ShellExecuteExW(&s);DWORD error=GetLastError();
    CoTaskMemFree(fresh);
    return ok?0:error?error:ERROR_GEN_FAILURE;
}
template<class Invoke,class Inspect>
DWORD resolve(const Route& r,const std::vector<Route>& catalog,const Text& saved,bool original,Invoke invoke,Inspect inspectNow){
    DWORD error=ERROR_FILE_NOT_FOUND;
    auto send=[&](Attempt a){error=invoke(a);return error==0||terminal(error);};
    if(r.kind==Kind::Package&&send({Method::Activation,r.id}))return error;
    if(r.kind==Kind::Shell||r.kind==Kind::Package){
        if(send({Method::FreshItem,r.path})||send({Method::File,r.path}))return error;
        if(original&&send({Method::OriginalItem,r.path}))return error;
    }else{
        if(!r.path.empty()&&(!broken(r)||!local(r.path))&&send({Method::File,r.path}))return error;
        if(r.kind==Kind::Link&&!broken(r)&&send({Method::FreshItem,r.path}))return error;
        if(r.kind==Kind::Other&&original&&send({Method::OriginalItem,r.path}))return error;
    }
    for(auto& alt:catalog){
        if(equal(alt.path,r.path)||!alt.available||(!compatible(r,alt)&&!updated(r,alt,catalog)))continue;
        if(alt.kind!=Kind::Link&&alt.kind!=Kind::Shell)continue;
        // A shortcut may have been edited since discovery. Never trust the index alone.
        auto fresh=inspectNow(alt.path);
        if(!fresh.available)continue;
        if(!compatible(r,fresh)){
            if(!updated(r,fresh,catalog))continue;
            auto registration=inspectNow(folder+fresh.id);
            if(!registration.available||!equal(registration.id,fresh.id)||!equal(registration.exe,fresh.exe))continue;
        }
        if(send({alt.desktop?Method::Desktop:Method::Equivalent,alt.path}))return error;
    }
    if(r.kind==Kind::Link&&r.simple&&r.available&&
       send({Method::ExactCommand,r.exe,r.args,r.work,r.show}))return error;
    Text repair=saved;
    if(repair.empty()&&r.kind==Kind::Link&&!r.available&&durable(r)&&stable(r.id))repair=folder+r.id;
    if(!repair.empty()&&(r.kind==Kind::Program||r.kind==Kind::Link)){
        auto fresh=inspectNow(repair);
        if(fresh.available&&((fresh.kind==Kind::Shell&&stable(fresh.id)&&durable(fresh)&&!r.available&&
            (r.kind==Kind::Program||r.exe.empty()||(durable(r)&&equal(r.id,fresh.id))))||
            (local(repair)&&fresh.kind==r.kind&&fresh.simple))){
            if(send({Method::Repair,repair}))return error;
        }
    }
    return error;
}
}
