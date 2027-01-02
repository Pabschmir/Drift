#pragma once
#include "IconTransport.h"
#include <filesystem>
#include <fstream>
#include <wincrypt.h>
#include <shlobj.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <map>
#include <set>
#include <algorithm>
#include <functional>
#include <ctime>
namespace iconLibrary {
using namespace std;
using iconAccount::Result;
namespace js=iconAccount::json;
namespace files=std::filesystem;
using Path=files::path;
constexpr auto life=30LL*86400;
constexpr size_t fileLimit=4194304, diskLimit=128*1024*1024;
inline Path root(){
    PWSTR local=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&local)))throw Result::failed;
    Path p(local);CoTaskMemFree(local);return p/L"Drift"/L"IconLibrary"/L"v1";
}
inline wstring fold(wstring s){
    for(auto& c:s)c=towlower(c);
    return s;
}
inline wstring alias(wstring s){
    s=fold(s);
    if(s==L"discordptb"||s==L"discordcanary")return L"discord";
    if(s==L"steamwebhelper")return L"steam";
    if(s==L"epicgameslauncher")return L"epic games launcher";
    if(s==L"battle.net launcher")return L"battle.net";
    if(s==L"vlc media player")return L"vlc";
    if(s==L"windows explorer")return L"file explorer";
    if(s==L"microsoft.windowscalculator_8wekyb3d8bbwe!app")return L"calculator";
    if(s==L"microsoft.windowsterminal_8wekyb3d8bbwe!app")return L"windows terminal";
    if(s==L"microsoft.windowsnotepad_8wekyb3d8bbwe!app")return L"notepad";
    if(s==L"msedge")return L"microsoft edge";
    if(s==L"chrome")return L"google chrome";
    if(s==L"code")return L"visual studio code";
    if(s==L"explorer")return L"file explorer";
    if(s==L"firefox")return L"mozilla firefox";
    if(s==L"whatsapp.root")return L"whatsapp";
    if(s==L"windows:notepad")return L"notepad";
    return s;
}
inline wstring hash(const string& raw){
    BYTE digest[32];DWORD bytes=32;
    if(!CryptHashCertificate2(L"SHA256",0,nullptr,(BYTE*)raw.data(),DWORD(raw.size()),digest,&bytes)||bytes!=32)
        throw Result::failed;
    wstring s;
    for(auto b:digest){s+=L"0123456789abcdef"[b>>4];s+=L"0123456789abcdef"[b&15];}
    return s;
}
inline bool digest(const wstring& s){return s.size()==64&&s.find_first_not_of(L"0123456789abcdef")==s.npos;}
inline string read(const Path& p){
    ifstream f(p,ios::binary|ios::ate);
    auto n=f.tellg();
    if(n<=0||n>streamoff(fileLimit))return {};
    string s(size_t(n),0);f.seekg(0);if(!f.read(s.data(),n))return {};
    return s;
}
inline void atomicFile(const Path& p,const string& bytes){
    if(bytes.empty()||bytes.size()>fileLimit)throw Result::failed;
    files::create_directories(p.parent_path());
    Path temp=p;temp+=L".part";
    HANDLE h=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)throw Result::failed;
    DWORD n=0;bool ok=WriteFile(h,bytes.data(),DWORD(bytes.size()),&n,nullptr)&&n==bytes.size()&&FlushFileBuffers(h);
    CloseHandle(h);
    if(!ok||!MoveFileExW(temp.c_str(),p.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))throw Result::failed;
}
// Serialize updates and expiry work even across portable and packaged instances
// when Windows maps both to the same directory.
struct Writer {
    HANDLE h=INVALID_HANDLE_VALUE;
    explicit Writer(const Path& base){
        files::create_directories(base);
        h=CreateFileW((base/L"writer.lock").c_str(),GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,
            FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,nullptr);
        if(h==INVALID_HANDLE_VALUE)throw Result::failed;
    }
    ~Writer(){CloseHandle(h);}
    Writer(const Writer&)=delete;
};
// Force a complete decode before committing any downloaded PNG.
inline bool png(const string& s){
    if(s.size()<33||s.size()>fileLimit||memcmp(s.data(),"\x89PNG\r\n\x1a\n",8))return false;
    using Microsoft::WRL::ComPtr;
    ComPtr<IWICImagingFactory> f;ComPtr<IWICStream> stream;ComPtr<IWICBitmapDecoder> d;
    ComPtr<IWICBitmapFrameDecode> b;ComPtr<IWICFormatConverter> c;
    UINT w=0,h=0;
    if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&f)))||
       FAILED(f->CreateStream(&stream))||FAILED(stream->InitializeFromMemory((BYTE*)s.data(),DWORD(s.size())))||
       FAILED(f->CreateDecoder(GUID_ContainerFormatPng,nullptr,&d))||FAILED(d->Initialize(stream.Get(),WICDecodeMetadataCacheOnDemand))||
       FAILED(d->GetFrame(0,&b))||FAILED(b->GetSize(&w,&h))||w<16||h<16||w>2048||h>2048||
       FAILED(f->CreateFormatConverter(&c))||FAILED(c->Initialize(b.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)))return false;
    vector<BYTE> pixels(w*h*4);
    if(FAILED(c->CopyPixels(nullptr,w*4,UINT(pixels.size()),pixels.data())))return false;
    for(size_t i=3;i<pixels.size();i+=4)if(pixels[i])return true;
    return false;
}
struct Asset {
    wstring version,content,credit,uploadedBy,creditUrl;
    long long synced=0;
    bool fresh(long long now)const{return synced>0&&synced<=now&&now-synced<life;}
    Path path(const Path& base)const{return base/(content+L".png");}
};
// Known decorated Explorer download from 0.11.5. Never touch a local override.
inline bool unsuitable(const wstring& key,const wstring& content){
    return key==L"file explorer"&&content==L"cef973df402bf32d39154efc11ec49e4d7006c560665f64eb960779821a19010";
}
struct Pack {
    map<wstring,vector<Asset>> apps;
    long long sync=0;
    bool expired=false;
    int variants()const{
        size_t n=0;for(auto& [k,v]:apps)n=max(n,v.size());return int(n);
    }
};
inline wstring field(const js::JsonObject& o,const wchar_t* key){
    auto v=o.GetNamedString(key,L"");
    if(v.size()>4096||wcslen(v.c_str())!=v.size())throw Result::failed;
    return v.c_str();
}
inline void put(const js::JsonObject& o,const wchar_t* key,const wstring& v){
    o.SetNamedValue(key,js::JsonValue::CreateStringValue(v));
}
inline void writePack(const Path& path,const Pack& pack,bool complete){
    js::JsonObject doc;js::JsonArray list;
    put(doc,L"id",L"macosicons-v1");put(doc,L"name",L"macOSicons");
    doc.SetNamedValue(L"complete",js::JsonValue::CreateBooleanValue(complete));
    doc.SetNamedValue(L"sync",js::JsonValue::CreateNumberValue(double(pack.sync)));
    for(auto& [app,variants]:pack.apps)for(auto& a:variants){
        js::JsonObject item;put(item,L"app",app);put(item,L"version",a.version);
        put(item,L"file",a.content);put(item,L"credit",a.credit);put(item,L"uploadedBy",a.uploadedBy);
        put(item,L"creditUrl",a.creditUrl);
        item.SetNamedValue(L"synced",js::JsonValue::CreateNumberValue(double(a.synced)));
        list.Append(item);
    }
    doc.SetNamedValue(L"variants",list);
    atomicFile(path,winrt::to_string(doc.Stringify()));
}
inline Pack load(const Path& path,long long now,bool complete=true){
    Pack p;
    if(!files::exists(path))return p;
    auto doc=js::JsonObject::Parse(winrt::to_hstring(read(path)));
    if(field(doc,L"id")!=L"macosicons-v1"||doc.GetNamedBoolean(L"complete")!=complete)throw Result::failed;
    p.sync=static_cast<long long>(doc.GetNamedNumber(L"sync"));
    for(auto raw:doc.GetNamedArray(L"variants")){
        auto o=raw.GetObject();
        Asset a{field(o,L"version"),field(o,L"file"),field(o,L"credit"),field(o,L"uploadedBy"),field(o,L"creditUrl"),
            static_cast<long long>(o.GetNamedNumber(L"synced"))};
        if(!digest(a.content)||!digest(a.version))throw Result::failed;
        if(!a.fresh(now)){p.expired=true;continue;}
        auto name=field(o,L"app");
        if(unsuitable(name,a.content)){p.expired=true;continue;}
        auto& v=p.apps[name];
        if(v.size()>=3||p.apps.size()>256)throw Result::failed;
        v.push_back(a);
    }
    return p;
}
inline size_t usage(const Path& base){
    size_t n=0;
    if(files::exists(base))for(auto& e:files::directory_iterator(base))if(e.is_regular_file())n+=size_t(e.file_size());
    return n;
}
inline bool intact(const Asset& a,const Path& base){
    auto s=read(a.path(base));return !s.empty()&&hash(s)==a.content;
}
inline void sweep(const Path& base,const Pack& live,const Pack& stage){
    set<wstring> keep;
    for(auto p:{&live,&stage})for(auto& [k,v]:p->apps)for(auto& a:v)keep.insert(a.content);
    if(files::exists(base))for(auto& e:files::directory_iterator(base)){
        auto stem=e.path().stem().wstring();
        if(e.path().extension()==L".png"&&digest(stem)&&!keep.contains(stem)){
            error_code ec;files::remove(e.path(),ec);
        }
    }
}
#include "IconPolicy.h"
struct Task {
    iconAccount::Job auth;
    atomic<bool> paused{false};
    atomic<int> done{0},missing{0},searches{0},downloads{0};
    atomic<int> matched{0};
    bool automatic=false;
    atomic<size_t> bytes{0};
    vector<wstring> names;
    size_t priority=0;
    int count=1;
    bool update=false;
    bool changed=false;
    function<bool()> blocked=[](){return false;};
    function<Result(iconAccount::Job&,const wstring&,const wstring&,string&)> transport=iconAccount::request;
    void check(){
        while(paused&&!auth.cancelled&&!blocked())Sleep(80);
        if(auth.cancelled)throw Result::cancelled;
        if(blocked())throw Result::offline;
    }
    string fetch(const wstring& name,const wstring& url){
        string data;
        for(int i=0;;i++){
            check();
            if(url.empty())++searches;else ++downloads;
            auto r=transport(auth,name,url,data);
            check();
            if(r==Result::valid)return data;
            // A second POST could consume quota. Retry only transient asset GETs.
            if(!name.empty()||i>=2||r!=Result::unavailable)throw r;
            for(int j=0;j<(5<<i);j++){check();Sleep(100);}
        }
    }
    void run(const Path& base,long long now){
        Writer writer(base);
        auto active=base/L"pack.json",journal=base/L"pending.json";
        auto live=load(active,now);
        Pack stage;
        try{stage=load(journal,now,false);}catch(...){stage={};}
        sweep(base,live,stage);bytes=usage(base);
        map<wstring,Asset> known;
        for(auto p:{&live,&stage})for(auto& [k,v]:p->apps)for(auto& a:v)known[a.version]=a;
        set<wstring> seen;
        Allowance budget;
        if(automatic)budget.readAt(base,now);
        // Pins first. Resume the remaining catalog after the last attempted
        // name so a small monthly allowance does not always cover the same apps.
        auto order=names;
        auto first=order.begin()+min(priority,order.size());
        if(automatic&&!budget.cursor.empty()){
            auto at=find_if(first,order.end(),[&](auto& s){return Allowance::token(alias(s))==budget.cursor;});
            if(at!=order.end())rotate(first,at+1,order.end());
        }
        Result stopped=Result::valid;
        // Keep the chosen variant alongside refreshed results until its normal expiry.
        set<wstring> selected;
        if(files::exists(base/L"local.json"))try{
            auto prefs=js::JsonObject::Parse(winrt::to_hstring(read(base/L"local.json")));
            for(auto value:prefs.GetNamedArray(L"overrides")){
                auto file=field(value.GetObject(),L"file");
                if(file.starts_with(L"drift:asset:"))selected.insert(file.substr(12));
            }
        }catch(...){}
        try{
        for(auto it=order.begin();it!=order.end();++it){
            auto& label=*it;
            check();auto key=alias(label);
            if(!iconAccount::safeName(label)){++missing;++done;continue;}
            if(!seen.insert(key).second){++done;continue;}
            auto usable=[&](const vector<Asset>& v){
                return int(v.size())>=count&&all_of(v.begin(),v.end(),[&](auto& a){return intact(a,base);});
            };
            if(stage.apps.contains(key)&&usable(stage.apps.at(key))){++matched;++done;continue;}
            if(!update&&live.apps.contains(key)&&usable(live.apps.at(key))){++matched;++done;continue;}
            auto token=Allowance::token(key);
            if(automatic){
                if(!update&&budget.misses.contains(token)){++missing;++done;continue;}
                budget.charge(base,now,it<first?L"":token);
            }
            auto results=iconAccount::hits(fetch(label,L""));
            vector<Asset> found;
            set<wstring> unique;
            vector<pair<int,js::JsonObject>> ranked;
            for(auto value:results)try{
                auto hit=value.GetObject();auto title=field(hit,L"appName");
                if(alias(title)!=key||field(hit,L"lowResPngUrl").empty())continue;
                auto tags=fold(field(hit,L"description")+L" "+field(hit,L"style"));
                if(tags.find(L"broken")!=wstring::npos||tags.find(L"red bars")!=wstring::npos)continue;
                ranked.emplace_back(fold(title)==fold(label)?0:1,hit);
            }catch(...){}
            stable_sort(ranked.begin(),ranked.end(),[](auto& a,auto& b){return a.first<b.first;});
            bool bad=false;
            for(auto& [score,hit]:ranked){
                auto url=field(hit,L"lowResPngUrl");
                if(url.empty())continue;
                auto version=hash(winrt::to_string(url));
                if(!unique.insert(version).second)continue;
                if(int(unique.size())>count+2)break;
                Asset a{version,L"",field(hit,L"credit"),field(hit,L"uploadedBy"),field(hit,L"creditUrl"),now};
                if(known.contains(version)&&intact(known.at(version),base)&&
                    !(update&&now-known.at(version).synced>=life-3*86400)){
                    a.content=known.at(version).content;
                    a.synced=known.at(version).synced;
                }else{
                    string raw;
                    try{raw=fetch(L"",url);}catch(Result r){
                        if(!automatic||r!=Result::failed)throw;
                        bad=true;continue;
                    }
                    if(!png(raw)){
                        if(!automatic)throw Result::failed;
                        bad=true;continue;
                    }
                    a.content=hash(raw);
                    if(unsuitable(key,a.content)){bad=true;continue;}
                    if(!intact(a,base)){
                        if(bytes+raw.size()>diskLimit)throw Result::failed;
                        atomicFile(a.path(base),raw);bytes+=raw.size();
                    }
                    known[version]=a;
                }
                if(any_of(found.begin(),found.end(),[&](auto& b){return a.content==b.content;}))continue;
                found.push_back(a);
                stage.apps[key]=found;
                writePack(journal,stage,false);
                if(int(found.size())>=count)break;
            }
            if(bad&&found.empty())stopped=Result::failed;
            if(found.empty()&&!(live.apps.contains(key)&&usable(live.apps.at(key))))++missing;else ++matched;
            if(automatic){
                if(found.empty())budget.misses[token]=now;
                else budget.misses.erase(token);
                budget.saveAt(base);
            }
            ++done;
        }
        check();
        }catch(Result r){
            if(!automatic||r==Result::cancelled)throw;
            stopped=r;
            if(r==Result::quota&&budget.searches.size()<Allowance::limit&&budget.retry<=now){
                budget.retry=now+86400;budget.saveAt(base);
            }
            if(r==Result::offline||r==Result::unavailable||r==Result::failed){
                budget.retry=now+3600;budget.saveAt(base);
            }
        }
        catch(...){
            if(!automatic)throw;
            stopped=Result::failed;budget.retry=now+3600;budget.saveAt(base);
        }
        for(auto& [k,v]:stage.apps){
            if(!seen.contains(k))continue;
            auto& dest=live.apps[k];
            for(auto& old:dest)if(selected.contains(old.version)&&intact(old,base)&&
                none_of(v.begin(),v.end(),[&](auto& a){return a.version==old.version;})){
                if(v.size()==3)v.pop_back();
                v.push_back(old);
            }
            if(dest.empty()||dest.size()<v.size()||!equal(v.begin(),v.end(),dest.begin(),
                [](auto& a,auto& b){return a.content==b.content;}))changed=true;
            for(auto& old:dest)if(v.size()<3&&intact(old,base)&&none_of(v.begin(),v.end(),
                [&](auto& a){return a.content==old.content;}))v.push_back(old);
            dest=v;
        }
        if(live.apps.size()>256)throw Result::failed;
        if(stopped==Result::valid)live.sync=now;
        if(auth.cancelled)throw Result::cancelled;
        if(changed||!stage.apps.empty()||live.expired||live.sync==now)writePack(active,live,true);
        for(auto& k:seen)stage.apps.erase(k);
        if(stage.apps.empty()){error_code ec;files::remove(journal,ec);}
        else writePack(journal,stage,false);
        sweep(base,live,stage);bytes=usage(base);
        if(stopped!=Result::valid)throw stopped;
    }
};
}
