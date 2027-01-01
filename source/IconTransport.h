#pragma once
#include <windows.h>
#include <wincred.h>
#include <winhttp.h>
#include <shellapi.h>
#include <atomic>
#include <memory>
#include <string>
#include <vector>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
namespace iconAccount {
namespace json=winrt::Windows::Data::Json;
constexpr wchar_t target[]=L"Drift/macOSicons/v1";
enum class Result {pending,valid,denied,quota,unavailable,offline,missing,locked,failed,cancelled};
inline const wchar_t* message(Result r){
    switch(r){
    case Result::valid:return L"Connected";
    case Result::denied:return L"Invalid key or access denied";
    case Result::quota:return L"Rate limited. Try later";
    case Result::offline:return L"Offline. Check your connection";
    case Result::missing:return L"Not connected";
    case Result::locked:return L"Windows credential unavailable";
    case Result::pending:return L"Connecting...";
    case Result::failed:return L"Download failed";
    case Result::cancelled:return L"Cancelled";
    default:return L"Provider unavailable";
    }
}
inline Result classify(DWORD status){
    if(status==200)return Result::valid;
    if(status==401||status==403)return Result::denied;
    if(status==429)return Result::quota;
    return Result::unavailable;
}
struct Job {
    wchar_t key[513]{};
    std::atomic<Result> result{Result::pending};
    std::atomic<bool> cancelled{false};
    ~Job(){SecureZeroMemory(key,sizeof(key));}
    bool acceptable()const{
        if(!key[0])return false;
        for(auto c:key){
            if(!c)return true;
            if(c<33||c>126)return false;
        }
        return false;
    }
};
inline Result restore(Job& job){
    SecureZeroMemory(job.key,sizeof(job.key));
    PCREDENTIALW c=nullptr;
    if(!CredReadW(target,CRED_TYPE_GENERIC,0,&c))
        return GetLastError()==ERROR_NOT_FOUND?Result::missing:Result::locked;
    DWORD size=c->CredentialBlobSize;
    if(c->CredentialBlob){
        if(size&&size<sizeof(job.key)&&size%sizeof(wchar_t)==0)
            memcpy(job.key,c->CredentialBlob,size);
        SecureZeroMemory(c->CredentialBlob,size);
    }
    CredFree(c);
    return job.acceptable()&&wcslen(job.key)*sizeof(wchar_t)==size?Result::valid:Result::locked;
}
inline Result state(){Job j;return restore(j);}
inline bool save(Job& job){
    if(job.cancelled||job.result!=Result::valid||!job.acceptable())return false;
    CREDENTIALW c{};
    c.Type=CRED_TYPE_GENERIC;
    c.TargetName=const_cast<wchar_t*>(target);
    c.UserName=const_cast<wchar_t*>(L"macOSicons");
    c.Persist=CRED_PERSIST_LOCAL_MACHINE;
    c.CredentialBlob=reinterpret_cast<BYTE*>(job.key);
    c.CredentialBlobSize=DWORD(wcslen(job.key)*sizeof(wchar_t));
    Job check;
    return CredWriteW(&c,0)&&restore(check)==Result::valid&&!wcscmp(check.key,job.key);
}
struct Http {
    HINTERNET h;
    ~Http(){if(h)WinHttpCloseHandle(h);}
};
inline Result transportError(){
    auto e=GetLastError();
    return e==ERROR_WINHTTP_NAME_NOT_RESOLVED||e==ERROR_WINHTTP_CANNOT_CONNECT||
        e==ERROR_WINHTTP_CONNECTION_ERROR?Result::offline:Result::unavailable;
}
// The network boundary accepts a display name, never shell syntax or a file.
inline bool safeName(const std::wstring& text){
    if(text.empty()||text.size()>80||text.front()==L'.'||text.find(L"..")!=text.npos)return false;
    for(wchar_t c:text)if(c<32||c==127||wcschr(L"\\/:?*\"<>|%@$#=~",c))return false;
    auto dot=text.rfind(L'.');
    if(dot!=text.npos){
        auto ext=text.substr(dot);
        for(auto e:{L".exe",L".lnk",L".url",L".pdf",L".txt",L".docx",L".xlsx",L".bat",L".cmd",L".ps1"})
            if(!_wcsicmp(ext.c_str(),e))return false;
    }
    return true;
}
// POST only to the fixed provider. Never forward the header on asset requests.
inline Result request(Job& job,const std::wstring& query,const std::wstring& url,std::string& data){
    data.clear();
    const bool search=url.empty();
    std::wstring server=L"api.macosicons.com",path=L"/api/v1/search";
    std::string body;
    if(search){
        if(!safeName(query))return Result::failed;
        if(!job.acceptable())return Result::denied;
        json::JsonObject obj;
        obj.SetNamedValue(L"query",json::JsonValue::CreateStringValue(query));
        body=winrt::to_string(obj.Stringify());
    }else{
        if(!url.starts_with(L"https://")||url.size()>4096||url.find_first_of(L"\\\r\n#")!=url.npos||
            url.find(wchar_t(0))!=url.npos)return Result::failed;
        auto slash=url.find(L'/',8);
        if(slash==url.npos)return Result::failed;
        server=url.substr(8,slash-8);path=url.substr(slash);
        if(server.find_first_not_of(L"abcdefghijklmnopqrstuvwxyz0123456789.-")!=server.npos||
            !(server==L"macosicons.com"||server.ends_with(L".macosicons.com")||
              server==L"firebasestorage.googleapis.com"||server==L"storage.googleapis.com"||
              server.ends_with(L".supabase.co")||server.ends_with(L".cloudfront.net")||
              server.ends_with(L".r2.dev")))return Result::failed;
    }
    Http session{WinHttpOpen(L"Drift Icon Library",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
        WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)};
    if(!session.h||!WinHttpSetTimeouts(session.h,4000,4000,5000,7000))return Result::unavailable;
    Http host{WinHttpConnect(session.h,server.c_str(),INTERNET_DEFAULT_HTTPS_PORT,0)};
    if(!host.h)return transportError();
    Http req{WinHttpOpenRequest(host.h,search?L"POST":L"GET",path.c_str(),nullptr,
        WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE)};
    DWORD disabled=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
    if(!req.h||!WinHttpSetOption(req.h,WINHTTP_OPTION_DISABLE_FEATURE,&disabled,sizeof(disabled))
        ||job.cancelled)return Result::unavailable;
    wchar_t header[600]{};
    if(search)swprintf_s(header,L"Content-Type: application/json\r\nx-api-key: %ls",job.key);
    BOOL sent=WinHttpSendRequest(req.h,search?header:nullptr,search?DWORD(-1):0,
        search?body.data():nullptr,DWORD(body.size()),DWORD(body.size()),0);
    SecureZeroMemory(header,sizeof(header));
    DWORD code=0,len=sizeof(code);
    if(!sent||job.cancelled||!WinHttpReceiveResponse(req.h,nullptr)||
       !WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX,&code,&len,WINHTTP_NO_HEADER_INDEX))return transportError();
    if(code!=200)return search||code==429||code>=500?classify(code):Result::failed;
    char buf[16384];DWORD got=0;
    auto deadline=GetTickCount64()+20000;
    while(!job.cancelled&&GetTickCount64()<deadline){
        if(!WinHttpReadData(req.h,buf,sizeof(buf),&got))return transportError();
        if(!got)return data.empty()?Result::failed:Result::valid;
        if(data.size()+got>(search?524288u:4194304u))return Result::failed;
        data.append(buf,got);
    }
    return Result::unavailable;
}
inline json::JsonArray hits(const std::string& data){
    return json::JsonObject::Parse(winrt::to_hstring(data)).GetNamedArray(L"hits");
}
inline Result verify(Job& job){
    std::string data;
    auto r=request(job,L"Safari",L"",data);
    if(r==Result::valid)(void)hits(data);
    return r;
}
}
