#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include "../source/ApplicationLaunch.h"
#include <filesystem>
#include <fstream>
#include <cassert>
#include <iostream>
#include <memory>
#include <cwctype>
namespace al=appLaunch;
namespace fs=std::filesystem;
using namespace std;
using namespace appLaunch;

// Only the known-folder inputs and artwork type are substituted. Exercise the
// production enumerator, shortcut parser, merge, sorting and alternate index.
namespace startFixture {
using Str=Text;
using Pidl=shared_ptr<ITEMIDLIST>;
using Art=nullptr_t;
template<class T> using Ptr=Com<T>;
Str lower(Str s){for(auto& c:s)c=wchar_t(towlower(c));return s;}
HRESULT fixtureRoot(HWND,int id,HANDLE,DWORD,wchar_t* out){
    const wchar_t* leaf=nullptr;
    switch(id){
        case CSIDL_PROGRAMS:leaf=L"User Programs";break;
        case CSIDL_COMMON_PROGRAMS:leaf=L"Shared Programs";break;
        case CSIDL_DESKTOPDIRECTORY:leaf=L"User Desktop";break;
        case CSIDL_COMMON_DESKTOPDIRECTORY:leaf=L"Shared Desktop";break;
        default:return E_INVALIDARG;
    }
    auto path=fs::current_path()/L"Index"/leaf;
    if(path.native().size()>=MAX_PATH)return E_FAIL;
    wcscpy(out,path.c_str());return S_OK;
}
HRESULT noApps(REFKNOWNFOLDERID,DWORD,HANDLE,REFIID,void**){return E_FAIL;}
#define SHGetFolderPathW fixtureRoot
#define SHGetKnownFolderItem noApps
#include "StartCatalog.inc"
#undef SHGetKnownFolderItem
#undef SHGetFolderPathW
}

void shortcut(const fs::path& link,const fs::path& target,const fs::path& dir,const Text& args){
    Com<IShellLinkW> obj;Com<IPersistFile> save;
    assert(SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&obj))));
    assert(SUCCEEDED(obj->SetPath(target.c_str())));
    assert(SUCCEEDED(obj->SetArguments(args.c_str())));
    assert(SUCCEEDED(obj->SetWorkingDirectory(dir.c_str())));
    assert(SUCCEEDED(obj.As(&save))&&SUCCEEDED(save->Save(link.c_str(),TRUE)));
}
void indexCases(const fs::path& exe,const fs::path& dir){
    namespace sf=startFixture;
    auto root=fs::current_path()/L"Index";
    auto user=root/L"User Programs",shared=root/L"Shared Programs";
    auto desktop=root/L"User Desktop",common=root/L"Shared Desktop";
    auto absent=root/L"v1"/exe.filename();
    for(auto& path:{user,shared,desktop,common})fs::create_directories(path);
    fs::create_directory(desktop/L"Nested");
    shortcut(desktop/L"Nested"/L"Private.lnk",exe,dir,L"");
    ofstream(desktop/L"Document.txt")<<"fixture";
    auto args=L"--fixture \"two words\"";
    vector<Route> routes;
    for(auto name:{L"Steam",L"Epic Games Launcher",L"Discord",L"Spotify",L"WhatsApp",L"ChatGPT",
                   L"Microsoft Edge",L"Zen",L"File Explorer",L"Calculator",L"Notepad"}){
        auto leaf=Text(name)+L".lnk";
        auto a=user/leaf,b=shared/leaf,c=desktop/leaf,d=common/leaf;
        shortcut(a,absent,dir,args);
        ofstream(b)<<"malformed";
        shortcut(d,exe,dir,args);
        auto rows=sf::catalog(false,&routes);
        assert(rows.size()==1&&rows.front().desktop&&rows.front().target==d&&routes.size()==1);
        assert(routes[0].args==args&&routes[0].work==dir);
        fs::remove(b);shortcut(b,exe,dir,args);shortcut(c,exe,dir,args);
        rows=sf::catalog(false,&routes);
        assert(rows.size()==1&&rows[0].target==b&&routes.size()==3);
        fs::remove(a);shortcut(a,exe,dir,L"--different");
        rows=sf::catalog(false,&routes);
        assert(rows.size()==2&&routes.size()==4&&routes[0].args==L"--different");
        fs::remove(b);fs::remove(c);
        rows=sf::catalog(false,&routes);
        assert(rows.size()==2&&routes.size()==2&&routes[1].desktop&&routes[1].args==args);
        fs::remove(a);fs::remove(d);
    }
    assert(sf::catalog(false,&routes).empty()&&routes.empty());
    puts("PASS real Start index for 11 names, stale and corrupt Programs links, desktop recovery, duplicates, distinct arguments, refresh and folder scope");
}
int wmain(int argc,wchar_t** argv){
    if(argc>1){
        if(argc!=3||Text(argv[1])!=L"--fixture"||Text(argv[2])!=L"two words")return 5;
        ofstream("observed.txt")<<"exact";
        return 0;
    }
    assert(SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)));
    auto root=fs::current_path(),exe=fs::absolute(argv[0]);
    auto start=root/L"Programs",desktop=root/L"Public Desktop";
    fs::create_directory(start);fs::create_directory(desktop);
    auto dir=root/L"Working Directory";fs::create_directory(dir);
    indexCases(exe,dir);
    auto args=L"--fixture \"two words\"";
    shortcut(start/L"Example.lnk",exe,dir,args);
    shortcut(desktop/L"Example.lnk",exe,dir,args);
    shortcut(start/L"Outdated.lnk",root/L"Old"/L"Example.exe",dir,args);
    auto s=inspect((start/L"Example.lnk").wstring()),d=inspect((desktop/L"Example.lnk").wstring());
    auto stale=inspect((start/L"Outdated.lnk").wstring());
    assert(s.simple&&s.available&&compatible(s,d));
    assert(broken(stale)&&!compatible(stale,d));
    auto reader=[](const auto& p){return inspect(p);};
    d.desktop=true;
    for(auto method:{Method::File,Method::Desktop,Method::ExactCommand}){
        auto invoke=[&](const Attempt& a)->DWORD{
            if(a.method!=method)return ERROR_FILE_NOT_FOUND;
            if(method==Method::Desktop)assert(a.path==d.path);
            if(method==Method::ExactCommand)assert(a.path==exe&&a.args==args&&a.work==dir);
            return execute(a);
        };
        assert(!resolve(s,{d},{},false,invoke,reader));
        auto signal=dir/L"observed.txt";
        for(int i=0;i<200&&!fs::exists(signal);++i)Sleep(20);
        string value;
        for(int i=0;i<30&&value.empty();++i){Sleep(10);ifstream(signal)>>value;}
        assert(value=="exact");fs::remove(signal);
    }
    auto missing=s;missing.loaded=false;
    assert(!resolve(missing,{d},{},false,[](const Attempt& a)->DWORD{
        assert(a.method==Method::Desktop);return 0;
    },reader));
    d.desktop=false;
    puts("PASS real Shell shortcut, missing Start link, forced desktop fallback and exact command with arguments and working directory");
    int tries=0;
    auto deny=[&](const auto&)->DWORD{++tries;return ERROR_ACCESS_DENIED;};
    assert(resolve(s,{d},{},false,deny,reader)==ERROR_ACCESS_DENIED&&tries==1);
    for(auto code:{ERROR_CANCELLED,ERROR_ACCESS_DISABLED_BY_POLICY,ERROR_ELEVATION_REQUIRED}){
        tries=0;
        assert(resolve(s,{d},{},false,[&](const auto&)->DWORD{++tries;return code;},reader)==code&&tries==1);
    }
    auto onlyAlt=[](const Attempt& a)->DWORD{return a.method==Method::Equivalent?0:ERROR_FILE_NOT_FOUND;};
    auto reject=[&](Route other){assert(resolve(s,{other},{},false,onlyAlt,[&](const auto&){return other;})!=0);};
    auto changed=d;changed.args+=L" --background";reject(changed);
    assert(resolve(s,{d},{},false,onlyAlt,[&](const auto&){return changed;})!=0);
    changed=d;changed.work+=L"2";reject(changed);
    changed=d;changed.simple=false;reject(changed);
    changed=d;changed.exe=L"E:\\Elsewhere\\"+exe.filename().wstring();reject(changed);
    assert(resolve(stale,{d},{},false,onlyAlt,reader)!=0);
    for(auto name:{L"Steam",L"Epic Games",L"Discord",L"Spotify",L"WhatsApp",L"ChatGPT",L"Edge",L"Zen",L"File Explorer",L"Other"}){
        Route old=stale,fresh=d;
        old.id=fresh.id=L"Vendor."+Text(name);
        erase(old.id,L' ');fresh.id=old.id;
        old.exe=L"C:\\Users\\A\\app-1\\App.exe";old.work=L"C:\\Users\\A\\app-1";
        fresh.exe=L"E:\\Users\\B\\app-2\\App.exe";fresh.work=L"E:\\Users\\B\\app-2";
        Route app=fresh;app.kind=Kind::Shell;app.path=folder+fresh.id;app.work.clear();
        auto recheck=[&](const auto& path){return path==app.path?app:fresh;};
        assert(!resolve(old,{fresh,app},{},false,onlyAlt,recheck));
        fresh.args+=L" --different";assert(resolve(old,{fresh,app},{},false,onlyAlt,recheck));
        fresh=d;fresh.id=old.id+L".Other";assert(resolve(old,{fresh,app},{},false,onlyAlt,recheck));
    }
    Route pack;pack.path=folder+Text(L"Vendor.X_12345!Client");pack.id=L"Vendor.X_12345!Client";pack.kind=Kind::Package;
    int n=0;assert(!resolve(pack,{},L"",true,[&](const Attempt& a)->DWORD{
        if(n++==0){assert(a.method==Method::Activation&&a.path==pack.id);return ERROR_FILE_NOT_FOUND;}
        assert(a.method==Method::FreshItem&&a.path==pack.path);return 0;
    },reader)&&n==2);
    Route app=d;app.args.clear();app.work.clear();app.kind=Kind::Shell;app.path=folder+Text(L"Vendor.Client");app.id=L"Vendor.Client";
    Route pin=app;pin.kind=Kind::Program;pin.path=pin.exe;pin.id.clear();
    assert(al::identity(pin,{app})==app.id);
    auto conflict=app;conflict.id=L"Other.Client";assert(al::identity(pin,{app,conflict}).empty());
    auto ini=(root/L"profile.ini").wstring();
    assert(bindTarget(ini,pin.path,app.path)&&binding(ini,pin.path)==app.path&&binding(ini,L"unrelated").empty());
    pin.available=false;app.exe=L"D:\\V2\\Client.exe";
    assert(!resolve(pin,{},binding(ini,pin.path),false,[&](const Attempt& a)->DWORD{
        return a.method==Method::Repair&&a.path==app.path?0:ERROR_FILE_NOT_FOUND;
    },[&](const auto&){return app;}));
    puts("PASS stale link, duplicate, cancellation, ambiguity, updated local identities, 10 synthetic apps and package activation");
    CoUninitialize();
}
