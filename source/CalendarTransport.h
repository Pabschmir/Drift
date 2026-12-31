#pragma once
#include <wincrypt.h>
namespace agenda {
struct Error{PCWSTR message;};
bool strongTag(const Str& s){
    return s.size()>=3&&s.size()<256&&s.front()=='"'&&s.back()=='"'&&
        all_of(s.begin()+1,s.end()-1,[](wchar_t c){return c>32&&c<127&&c!=L'"';});
}
struct Reply{DWORD code;Str data,etag;};
struct Login{
    PCREDENTIALW record=nullptr;
    Login(bool google=false){
        if(!CredReadW(google?L"Drift.GoogleCalendar":L"Drift.AppleCalendar",CRED_TYPE_GENERIC,0,&record))throw Error{google?L"Connect Google with Connect-Google.ps1":L"Add Drift.AppleCalendar in Credential Manager"};
    }
    Login(const Login&)=delete;
    ~Login(){if(record){if(record->CredentialBlob)SecureZeroMemory(record->CredentialBlob,record->CredentialBlobSize);CredFree(record);}}
    void apply(HINTERNET request)const{
        auto n=record->CredentialBlobSize;
        if(!record->UserName||!*record->UserName||!n||n%2||n>512)throw Error{L"Check your calendar credential"};
        wchar_t password[257]{};
        memcpy(password,record->CredentialBlob,n);
        BOOL ok=WinHttpSetCredentials(request,WINHTTP_AUTH_TARGET_SERVER,WINHTTP_AUTH_SCHEME_BASIC,record->UserName,password,nullptr);
        SecureZeroMemory(password,sizeof(password));
        if(!ok)throw Error{L"Could not set calendar credentials"};
    }
};
atomic<unsigned> epoch{0};
struct Transport{
    unsigned generation;
    Reply request(PCWSTR verb,const Str& host,const Str& path,const Str& content,Str extra,PCWSTR type,const Login* account=nullptr)const{
        auto failed=Error{L"Calendar connection failed"};
        if(health::blockLookups||epoch!=generation)throw Error{L"Online access disabled"};
        InternetHandle s{WinHttpOpen(L"Drift Calendar/1",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};
        if(!s.h||!WinHttpSetTimeouts(s.h,4000,4000,7000,7000))throw failed;
        InternetHandle c{WinHttpConnect(s.h,host.c_str(),INTERNET_DEFAULT_HTTPS_PORT,0)};
        if(!c.h)throw failed;
        InternetHandle r{WinHttpOpenRequest(c.h,verb,path.c_str(),nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};
        DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
        if(!r.h||!WinHttpSetOption(r.h,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof(policy)))throw failed;
        if(account)account->apply(r.h);
        auto bytes=winrt::to_string(content);
        Str headers=L"Content-Type: "+Str(type)+L"\r\n";
        headers+=extra;
        if(epoch!=generation||health::blockLookups||!WinHttpSendRequest(r.h,headers.c_str(),DWORD(headers.size()),bytes.empty()?nullptr:bytes.data(),DWORD(bytes.size()),DWORD(bytes.size()),0)||
           !WinHttpReceiveResponse(r.h,nullptr))throw failed;
        Reply reply{};DWORD size=sizeof(reply.code);
        if(!WinHttpQueryHeaders(r.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&reply.code,&size,nullptr))throw failed;
        if(reply.code==412||reply.code==409)throw Error{L"Event changed. Refresh before editing."};
        if(reply.code==401)throw Error{L"Reconnect calendar account"};
        if(reply.code==403)throw Error{L"Calendar access denied"};
        if(reply.code==429)throw Error{L"Rate limited. Try later."};
        if(reply.code<200||reply.code>=300)throw Error{L"Calendar request rejected"};
        wchar_t etag[256]{};size=sizeof(etag);
        if(WinHttpQueryHeaders(r.h,WINHTTP_QUERY_ETAG,nullptr,etag,&size,nullptr))reply.etag=etag;
        string raw;char block[16384];DWORD n;
        auto started=GetTickCount64();
        do{
            if(!WinHttpReadData(r.h,block,sizeof(block),&n)||GetTickCount64()-started>20000||epoch!=generation)throw failed;
            if(raw.size()+n>4*1024*1024)throw Error{L"Calendar response too large"};
            raw.append(block,n);
        }while(n);
        if(!raw.empty())reply.data=winrt::to_hstring(raw).c_str();
        return reply;
    }
};
Str stamp(SYSTEMTIME t){
    wchar_t s[24]{};swprintf_s(s,L"%04d%02d%02dT%02d%02d%02dZ",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);
    return s;
}
Str windowDay(int days){
    FILETIME ft;GetSystemTimeAsFileTime(&ft);ULARGE_INTEGER n{};n.LowPart=ft.dwLowDateTime;n.HighPart=ft.dwHighDateTime;
    n.QuadPart+=days*864000000000LL;ft={n.LowPart,n.HighPart};
    SYSTEMTIME t{};FileTimeToSystemTime(&ft,&t);return stamp(t);
}

Str guid(){
    GUID g{};winrt::check_hresult(CoCreateGuid(&g));wchar_t buf[40]{};StringFromGUID2(g,buf,40);
    Str id=lower(Str(buf).substr(1,36));erase(id,L'-');return id;
}
Str todayKey(){SYSTEMTIME now{};GetLocalTime(&now);return dateKey(now);}
struct Calendar {
    bool google=false;
    Str path,name;
    bool visible=true,writable=true;
    UINT color=0x36BB86;
    vector<ui::Event> events;
    Str key()const{return (google?L"G:":L"A:")+path;}
};
}
