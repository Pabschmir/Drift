// Isolated integration tests. Root and transport are always test doubles.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <shlwapi.h>
#include <psapi.h>
#include <cassert>
#include <thread>
#include <cstdio>
#include "../source/IconLibrary.h"
using namespace std;
using namespace iconLibrary;
using Str=wstring;
template<class T> using Ptr=Microsoft::WRL::ComPtr<T>;
struct Pixels{UINT w=0,h=0;vector<BYTE> data;};
using Art=shared_ptr<Pixels>;
Art fromWic(IWICBitmapSource* src){
    Ptr<IWICBitmapSource> raw;
    auto p=make_shared<Pixels>();
    if(FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA,src,&raw))||
       FAILED(raw->GetSize(&p->w,&p->h)))return {};
    p->data.resize(p->w*p->h*4);
    if(FAILED(raw->CopyPixels(nullptr,p->w*4,UINT(p->data.size()),p->data.data())))return {};
    return p;
}
#include "../source/IconDecode.h"
Str label(Str s){s=PathFindFileNameW(s.c_str());return s.substr(0,s.rfind(L'.'));}
#include "../source/DockGroups.h"
Str pinKey(Str s){return dockKey(s);}
HWND bar=nullptr;
bool test=false,closing=false;
namespace health {bool safe=false;atomic<bool> blockLookups{false};}
namespace personal {Str pack;void io(bool){}}
namespace utility {void tell(Str){assert(false);}}
int panel=0,START_APPS=1;
vector<Item> items;
struct MockFolder {vector<Str> apps;};
vector<MockFolder> folders;
using IconKey=pair<Str,HWND>;
IconKey appIconKey(const Item& app){return {app.path,nullptr};}
IconKey folderIconKey(const Str& path){return {path,nullptr};}
void repaintIcons(const vector<IconKey>&){}
void rebuild(bool){}
void drawPanel(){}
void drawBar(){}
void background(function<void()> f){f();}
void post(HWND,function<void()> f){f();}
namespace outputs {
struct Surface{};
struct Scope {explicit Scope(Surface*){}};
int redraws=0;
void refreshAll(bool){}
void collectArt(vector<IconKey>& keys,vector<Str>&,bool){keys.emplace_back(L"Alpha.exe",nullptr);}
void redrawArt(const vector<IconKey>& keys){if(!keys.empty())++redraws;}
}
Path sandbox;
namespace iconLibrary {Path fakeRoot(){return sandbox;}}
#define root fakeRoot
#include "../source/IconIndex.h"
#include "../source/IconPacks.h"
#undef root
static size_t memory(){
    PROCESS_MEMORY_COUNTERS_EX p{};assert(GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&p,sizeof(p)));
    return p.PrivateUsage;
}
int wmain(int argc,wchar_t** argv){
    assert(argc==2);winrt::init_apartment();
    auto fixture=Path(argv[1]);sandbox=fixture/L"store";
    if(files::exists(sandbox)){
        // The second test process uses the previous process's pack without a network.
        auto p=load(sandbox/L"pack.json",time(nullptr));
        assert(p.apps.size()>=3&&p.variants()==2);
        packs::load(packs::online+L"1",false);
        assert(packs::decoded.empty());
        packs::lookup(L"Alpha.exe",L"");assert(packs::lookup(L"Alpha.exe",L""));
        puts("Fresh process recovered manifest, local overrides and offline icons.");
        return 0;
    }
    auto raw=read(fixture/L"Alpha.png");
    auto alt=read(fixture/L"Beta.png");
    assert(png(raw)&&png(alt)&&!png(raw.substr(0,100))&&!png("bogus"));
    auto now=time(nullptr);auto active=sandbox/L"pack.json";
    auto provider=[&](iconAccount::Job&,const Str& name,const Str& url,string& data){
        if(name.empty())data=url.ends_with(L"B")?alt:raw;
        else{
            auto q=winrt::to_string(name);
            data="{\"hits\":[{\"appName\":\""+q+"\",\"credit\":\"Artist\",\"uploadedBy\":\"Tester\",\"lowResPngUrl\":\"https://macosicons.com/"+q+"\"}]}";
        }
        return Result::valid;
    };
    auto fail=[&](Task& t,Result expected){
        try{t.run(sandbox,now);assert(false);}catch(Result r){assert(r==expected);}
    };
    Task first;first.names={L"Alpha",L"Alpha"};first.transport=provider;
    auto ms=GetTickCount64();
    first.run(sandbox,now);
    printf("Initial sync %llu ms, %zu bytes\n",GetTickCount64()-ms,usage(sandbox));
    assert(first.done==2&&first.searches==1&&first.downloads==1);
    const auto original=read(active);
    assert(original.find("Artist")!=string::npos&&original.find("https://")==string::npos);
    Task offline;offline.names={L"Alpha"};
    offline.transport=[](auto&,auto&,auto&,auto&){assert(false);return Result::failed;};
    offline.run(sandbox,now);
    assert(offline.searches==0&&offline.downloads==0&&read(active)==original);
    for(auto result:{Result::denied,Result::offline,Result::quota,Result::unavailable}){
        Task t;t.names={L"Beta"};t.transport=[result](auto&,auto&,auto&,auto&){return result;};
        fail(t,result);assert(t.searches==1&&read(active)==original);
    }
    Task interrupt;interrupt.names={L"B",L"C"};
    interrupt.transport=[&](auto& j,auto& q,auto& url,auto& d){
        if(q==L"C")interrupt.auth.cancelled=true;
        return provider(j,q,url,d);
    };
    fail(interrupt,Result::cancelled);
    assert(read(active)==original&&files::exists(sandbox/L"pending.json"));
    Task resume;resume.names=interrupt.names;resume.transport=provider;resume.paused=true;
    thread wake([&]{Sleep(120);resume.paused=false;});
    resume.run(sandbox,now);wake.join();
    assert(resume.downloads==1&&resume.searches==1&&resume.done==2&&!files::exists(sandbox/L"pending.json"));
    auto stable=read(active);
    Task bad;bad.names={L"D"};
    bad.transport=[&](auto& j,auto& q,auto& url,auto& d){
        if(q.empty()){d="bad";return Result::valid;}return provider(j,q,url,d);
    };
    fail(bad,Result::failed);assert(read(active)==stable);
    auto alpha=load(active,now).apps.at(L"alpha").front();
    atomicFile(alpha.path(sandbox),"corrupt");
    assert(!intact(alpha,sandbox));
    Task repair;repair.names={L"Alpha"};repair.transport=provider;
    repair.run(sandbox,now);assert(repair.downloads==1&&intact(alpha,sandbox));
    Task update;update.names={L"Alpha"};update.update=true;update.transport=provider;
    update.run(sandbox,now);assert(update.searches==1&&update.downloads==0);
    Task retry;retry.names={L"Retry"};
    retry.transport=[&](auto& j,auto& q,auto& url,auto& d){
        if(q.empty()&&retry.downloads==1)return Result::unavailable;
        return provider(j,q,url,d);
    };
    retry.run(sandbox,now);assert(retry.downloads==2&&retry.searches==1);
    Task multi;multi.count=3;multi.names={L"Alpha"};multi.update=true;
    multi.transport=[&](auto& j,auto& q,auto& url,auto& d){
        if(q.empty())return provider(j,q,url,d);
        d=R"({"hits":[{"appName":"Other","lowResPngUrl":"wrong"},{"appName":"Alpha","lowResPngUrl":"https://macosicons.com/Alpha"},{"appName":"Alpha","lowResPngUrl":"https://macosicons.com/B"}]})";
        return Result::valid;
    };
    multi.run(sandbox,now);assert(multi.downloads==0&&load(active,now).variants()==2);
    // No shell strings, documents, shortcuts or absolute paths are queries.
    for(auto name:{L"C:\\Users\\Person\\App.exe",L"../file",L"\\\\server\\docs",L"Doc.pdf",L"file.lnk",L"Bad\nHeader",L"shell:AppsFolder\\Test"})
        assert(!iconAccount::safeName(name));
    auto automatic=sandbox/L"automatic";
    Task firstRun;firstRun.automatic=true;firstRun.names={L"Alpha",L"Absent",L"Beta"};
    firstRun.transport=[&](auto& j,auto& name,auto& url,auto& body){
        if(name==L"Absent"){body=R"({"hits":[]})";return Result::valid;}
        if(name==L"Beta")return Result::quota;
        return provider(j,name,url,body);
    };
    try{firstRun.run(automatic,now);assert(false);}catch(Result r){assert(r==Result::quota);}
    assert(load(automatic/L"pack.json",now).apps.contains(L"alpha"));
    Task limited;limited.names=firstRun.names;limited.automatic=true;limited.transport=offline.transport;
    try{limited.run(automatic,now+60);assert(false);}catch(Result r){assert(r==Result::quota);}
    assert(!limited.searches&&limited.matched==1&&limited.missing==1);
    Task added;added.automatic=true;added.names={L"Alpha",L"Absent",L"New app"};added.transport=provider;
    added.run(automatic,now+86401);
    assert(added.searches==1&&added.matched==2&&added.missing==1);
    Task again;again.automatic=true;again.names=added.names;again.transport=offline.transport;
    again.run(automatic,now+86402);assert(!again.searches&&!again.downloads);
    Task blocked;blocked.automatic=true;blocked.names={L"Blocked"};blocked.blocked=[](){return true;};
    try{blocked.run(automatic,now);assert(false);}catch(Result r){assert(r==Result::offline);}
    assert(!blocked.searches);
    auto community=sandbox/L"community";
    files::create_directories(community);
    atomicFile(community/L"light.png",raw);atomicFile(community/L"dark.png",alt);
    atomicFile(community/L"drift-icons.json",R"({"version":1,"name":"Paper","mappings":[
        {"application":"Google Chrome","icon":"light.png","aliases":["chrome","browser","web"]},
        {"application":"Chrome.exe","icon":"dark.png","aliases":["web"]},
        {"application":"escape","icon":"../Alpha.png"}]})");
    auto local=community.wstring();Str title;
    auto mapped=packs::scan(local,sandbox,{},true,&title);
    assert(title==L"Paper");
    assert(packs::match(mapped,L"chrome.exe",L"Google Chrome")->file.ends_with(L"dark.png"));
    assert(packs::match(mapped,L"browser.exe",L"")->file.ends_with(L"light.png"));
    assert(!packs::match(mapped,L"web.exe",L"")&&!packs::match(mapped,L"escape.exe",L""));
    packs::Preferences originalOnly;originalOnly.overrides[L"chrome.exe"]=packs::original;
    auto keep=packs::scan(local,sandbox,originalOnly,true);
    assert(packs::match(keep,L"chrome.exe",L"")->file==packs::original);
    atomicFile(community/L"drift-icons.json",R"({"version":2,"name":"Unknown","mappings":[]})");
    assert(packs::scan(local,sandbox,{},true).empty());
    auto mock=sandbox/L"activation";
    Task setup;setup.automatic=true;setup.names={L"File Explorer",L"Steam",L"No match"};
    setup.transport=[&](auto& j,auto& name,auto& url,auto& data){
        if(name==L"File Explorer")data=R"({"hits":[
            {"appName":"File Explorer","description":"red bars","lowResPngUrl":"decorated"},
            {"appName":"File Explorer","lowResPngUrl":"broken"},
            {"appName":"Windows Explorer","lowResPngUrl":"clean"}]})";
        else if(name==L"No match")data=R"({"hits":[{"appName":"Nearby","lowResPngUrl":"wrong"}]})";
        else if(url==L"broken")data="bad";
        else if(url==L"clean")data=alt;
        else {assert(url!=L"decorated"&&url!=L"wrong");return provider(j,name,url,data);}
        return Result::valid;
    };
    setup.run(mock,now);
    assert(setup.matched==2&&setup.missing==1&&setup.downloads==3);
    assert(load(mock/L"pack.json",now).apps.at(L"file explorer").front().content==iconLibrary::hash(alt));
    Task resumeOffline;resumeOffline.names=setup.names;resumeOffline.automatic=true;resumeOffline.transport=offline.transport;
    resumeOffline.run(mock,now+1);
    assert(resumeOffline.searches==0&&resumeOffline.matched==2&&resumeOffline.missing==1);
    puts("Pack priority, original override, unsafe asset, ambiguous alias, upgrade and activation checks passed. 2/3 matched, 1 fallback, zero offline searches.");
    // A renewed rolling budget still starts with pins, then resumes the catalog.
    auto rotation=sandbox/L"rotation";
    Task full;full.automatic=true;full.priority=1;full.names={L"Pin"};
    for(int n=0;n<48;++n)full.names.push_back(L"Sample "+to_wstring(n));
    vector<Str> order;
    full.transport=[&](auto&,auto& name,auto&,auto& body){
        order.push_back(name);body=R"({"hits":[]})";return Result::valid;
    };
    try{full.run(rotation,now);assert(false);}catch(Result r){assert(r==Result::quota);}
    assert(order.size()==45&&order.back()==L"Sample 43");
    order.clear();
    Task renewed;renewed.automatic=true;renewed.priority=1;renewed.names=full.names;renewed.transport=full.transport;
    try{renewed.run(rotation,now+life+1);assert(false);}catch(Result r){assert(r==Result::quota);}
    assert(order.size()==45&&order.front()==L"Pin"&&order[1]==L"Sample 44");
    assert(load(active,now+life).apps.empty());
    items={{L"C:\\v2\\Alpha.exe",L"Alpha"},{L"C:\\Unknown.exe",L"Unknown"}};
    auto path=items[0].path;
    auto one=packs::online+L"1",two=packs::online+L"2";
    packs::load(one,true);assert(packs::decoded.empty());
    assert(!packs::lookup(path,L""));auto art=packs::lookup(path,L"");
    assert(outputs::redraws>0);assert(art&&art->w==256&&art->h==256&&!art->data[3]);
    assert(packs::lookup(L"C:\\v3\\Alpha.exe",L"")==art);
    assert(packs::lookup(L"Other.exe",L"",art)==art);
    packs::load(two,true);packs::lookup(path,L"");assert(packs::lookup(path,L"")->data!=art->data);
    packs::Preferences pref;
    pref.folders={fixture.wstring()};pref.overrides[packs::identity(path)]=(fixture/L"Beta.png").wstring();
    packs::remember(sandbox,pref);
    packs::load(fixture.wstring(),true);
    assert(packs::match(packs::images,path,L"")->file==pref.overrides.begin()->second);
    assert(packs::match(packs::images,L"C:\\v3\\Alpha.exe",L"")->file==(fixture/L"Alpha.png").wstring());
    pref.overrides.clear();packs::remember(sandbox,pref);packs::load(one,true);
    assert(packs::match(packs::images,path,L"")->file==alpha.path(sandbox).wstring());
    pref.overrides[packs::identity(path)]=(fixture/L"Beta.png").wstring();
    packs::remember(sandbox,pref);
    assert(packs::identity(L"C:\\WindowsApps\\X_2.3_x64__A\\X.exe")==packs::identity(L"C:\\WindowsApps\\X_4.5_x64__A\\X.exe"));
    packs::Index index{{L"spotify",{L"a"}},{L"google chrome",{L"b"}},{L"pkg!app",{L"c"}}};
    assert(packs::match(index,spotifyTarget,L"")&&packs::match(index,L"chrome.exe",L"")&&
        packs::match(index,L"shell:AppsFolder\\Pkg!App",L""));
    packs::load({},true);assert(packs::images.empty()&&personal::pack.empty());
    auto baseline=memory();ms=GetTickCount64();
    for(int i=0;i<96;i++){
        auto aliasPath=fixture/(L"Mock"+to_wstring(i)+L".png");
        files::copy_file(fixture/L"Alpha.png",aliasPath);
    }
    ms=GetTickCount64();baseline=memory();
    packs::load(fixture.wstring(),false);
    assert(packs::decoded.empty()&&packs::images.size()>=96);
    printf("Local index %zu entries: %llu ms, private delta %lld KiB, 0 decodes\n",
        packs::images.size(),GetTickCount64()-ms,(int64_t(memory())-int64_t(baseline))/1024);
    baseline=memory();ms=GetTickCount64();
    vector<Art> previous;
    for(int i=0;i<96;i++)previous.push_back(readStartArt((fixture/L"Alpha.png").wstring(),128));
    printf("128 px baseline, 96 decodes: %llu ms, private delta %lld KiB\n",
        GetTickCount64()-ms,(int64_t(memory())-int64_t(baseline))/1024);
    baseline=memory();ms=GetTickCount64();
    vector<Art> eager;
    for(int i=0;i<96;i++)eager.push_back(readStartArt((fixture/L"Alpha.png").wstring(),256));
    printf("96 decodes: %llu ms, private delta %lld KiB, %zu bytes/decoded icon, library %zu bytes\n",
        GetTickCount64()-ms,(int64_t(memory())-int64_t(baseline))/1024,art->data.size(),usage(sandbox));
    puts("Mock library, recovery, mapping, secondary refresh and offline checks passed.");
}
