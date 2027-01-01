#pragma once
#include <wincrypt.h>
namespace agenda {
struct Error{PCWSTR message;};
bool strongTag(const Str& s){
    return s.size()>=3&&s.size()<256&&s.front()=='"'&&s.back()=='"'&&
        all_of(s.begin()+1,s.end()-1,[](wchar_t c){return c>32&&c<127&&c!=L'"';});
}
struct Reply{DWORD code;Str data,etag;};
}
#include "CalendarIdentity.h"
namespace agenda {
atomic<unsigned> epoch{0};
void checkReply(DWORD code,bool apple,bool token){
    if(code==412||code==409)throw Error{L"Event changed. Refresh before editing."};
    if(code==400&&token)throw Error{L"Google could not renew access. Reconnect Google Calendar."};
    if(code==401)throw Error{apple?L"iCloud rejected the email or app-specific password. Generate a new one and retry.":L"Google access expired. Reconnect Google Calendar."};
    if(code==403)throw Error{L"Calendar access denied"};
    if(code==429)throw Error{L"Rate limited. Try later."};
    if(code<200||code>=300)throw Error{L"Calendar request rejected"};
}
struct Transport{
    unsigned generation;
    Reply request(PCWSTR verb,const Str& host,const Str& path,const Str& content,Str extra,PCWSTR type,const Login* account=nullptr)const{
        auto failed=Error{L"Calendar connection failed"};
        if(test||health::blockLookups||epoch!=generation)throw Error{L"Online access disabled"};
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
        wipe(bytes);wipe(headers);wipe(extra);
        Reply reply{};DWORD size=sizeof(reply.code);
        if(!WinHttpQueryHeaders(r.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&reply.code,&size,nullptr))throw failed;
        checkReply(reply.code,account!=nullptr,host==L"oauth2.googleapis.com");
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
