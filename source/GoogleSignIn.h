#pragma once
// Desktop public client ID supplied by the packager. Never bundle a web client secret.
#ifndef DRIFT_GOOGLE_DESKTOP_ID
#define DRIFT_GOOGLE_DESKTOP_ID L""
#endif
namespace agenda::google::auth {
constexpr PCWSTR clientId=DRIFT_GOOGLE_DESKTOP_ID;
constexpr PCWSTR scopes=L"openid email https://www.googleapis.com/auth/calendar.calendarlist.readonly https://www.googleapis.com/auth/calendar.events";
constexpr Error invalid{L"Could not verify the Google response. Try connecting again."};
Str base64url(const BYTE* raw,DWORD n){
    wchar_t buffer[96]{};DWORD len=size(buffer);
    if(!CryptBinaryToStringW(raw,n,CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF,buffer,&len))throw invalid;
    Str out=buffer;SecureZeroMemory(buffer,sizeof(buffer));
    replace(out.begin(),out.end(),L'+',L'-');replace(out.begin(),out.end(),L'/',L'_');erase(out,L'=');
    return out;
}
struct Crypto{
    HCRYPTPROV provider{};
    Crypto(){if(!CryptAcquireContextW(&provider,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT))throw invalid;}
    ~Crypto(){CryptReleaseContext(provider,0);}
    Str random(){
        BYTE raw[32]{};if(!CryptGenRandom(provider,sizeof(raw),raw))throw invalid;
        auto value=base64url(raw,sizeof(raw));SecureZeroMemory(raw,sizeof(raw));return value;
    }
    Str challenge(const Str& verifier){
        HCRYPTHASH hash{};if(!CryptCreateHash(provider,CALG_SHA_256,0,0,&hash))throw invalid;
        auto bytes=winrt::to_string(verifier);
        BYTE digest[32]{};DWORD n=sizeof(digest);
        bool ok=CryptHashData(hash,reinterpret_cast<BYTE*>(bytes.data()),DWORD(bytes.size()),0)&&CryptGetHashParam(hash,HP_HASHVAL,digest,&n,0);
        CryptDestroyHash(hash);wipe(bytes);if(!ok||n!=32)throw invalid;
        return base64url(digest,n);
    }
};
Str authorizeUrl(const Str& id,const Str& redirect,const Str& state,const Str& challenge){
    return L"https://accounts.google.com/o/oauth2/v2/auth?response_type=code&access_type=offline&prompt=consent%20select_account&client_id="+
        encode(id)+L"&redirect_uri="+encode(redirect)+L"&scope="+encode(scopes)+L"&state="+encode(state)+
        L"&code_challenge_method=S256&code_challenge="+encode(challenge);
}
Str decode(const string& value){
    Str out;
    for(size_t i=0;i<value.size();++i){
        int c=value[i];
        if(c=='%'){
            if(i+2>=value.size()||!isxdigit((unsigned char)value[i+1])||!isxdigit((unsigned char)value[i+2]))throw invalid;
            c=int(strtoul(value.substr(i+1,2).c_str(),nullptr,16));i+=2;
        }
        if(c<33||c>126)throw invalid;
        out+=wchar_t(c);
    }
    return out;
}
struct Callback{Str code;bool denied=false;};
Callback callback(const string& request,const string& host,const Str& state){
    constexpr string_view start="GET /?";
    auto end=request.find(" HTTP/1.1\r\n");
    if(!request.starts_with(start)||end==string::npos||end<=start.size()||request.size()>8192||
       request.find("\r\n")!=end+9||!request.ends_with("\r\n\r\n"))throw invalid;
    bool matched=false;
    for(size_t i=end+11;i+2<request.size();){
        auto j=request.find("\r\n",i);if(j==string::npos||i==j)throw invalid;
        auto line=request.substr(i,j-i);
        if(!_strnicmp(line.c_str(),"Host:",5)){
            if(matched||line.substr(5)!=" "+host)throw invalid;
            matched=true;
        }
        i=j+2;
    }
    if(!matched)throw invalid;
    map<string,Str> fields;
    for(size_t pos=start.size();pos<end;){
        auto cut=min(end,request.find('&',pos)),eq=request.find('=',pos);
        if(eq>=cut)throw invalid;
        auto name=request.substr(pos,eq-pos);
        if(name=="code"||name=="state"||name=="error"){
            if(fields.contains(name))throw invalid;
            fields[name]=decode(request.substr(eq+1,cut-eq-1));
        }
        pos=cut+1;
    }
    if(state.empty()||fields["state"]!=state||fields.contains("code")==fields.contains("error"))throw invalid;
    if(fields.contains("error"))return {{},true};
    if(fields["code"].empty()||fields["code"].size()>2048)throw invalid;
    return {fields["code"],false};
}
struct Winsock{
    Winsock(){WSADATA w{};if(WSAStartup(MAKEWORD(2,2),&w))throw invalid;}
    ~Winsock(){WSACleanup();}
};
struct Socket{SOCKET s=INVALID_SOCKET;~Socket(){if(s!=INVALID_SOCKET)closesocket(s);}};
struct Listener{
    Winsock network;
    Socket listener{socket(AF_INET,SOCK_STREAM,IPPROTO_TCP)};
    string host;
    Listener(){
        BOOL exclusive=TRUE;auto s=listener.s;
        sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);int n=sizeof(addr);
        if(s==INVALID_SOCKET||setsockopt(s,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,(const char*)&exclusive,sizeof(exclusive))||
           ::bind(s,(sockaddr*)&addr,n)||getsockname(s,(sockaddr*)&addr,&n)||listen(s,4))
            throw Error{L"Windows could not start the local sign-in connection. Try again."};
        host="127.0.0.1:"+to_string(ntohs(addr.sin_port));
    }
    Str redirect()const{return L"http://"+Str(host.begin(),host.end());}
    Str wait(unsigned revision,const Str& state)const{
        auto deadline=GetTickCount64()+180000;
        while(epoch==revision&&!health::blockLookups&&GetTickCount64()<deadline){
            fd_set rd{};FD_ZERO(&rd);FD_SET(listener.s,&rd);timeval span{0,300000};
            int ready=select(0,&rd,nullptr,nullptr,&span);if(ready<0)throw invalid;if(!ready)continue;
            sockaddr_in peer{};int n=sizeof(peer);Socket conn{accept(listener.s,(sockaddr*)&peer,&n)};
            if(conn.s==INVALID_SOCKET||peer.sin_addr.s_addr!=htonl(INADDR_LOOPBACK))continue;
            DWORD timeout=650;
            if(setsockopt(conn.s,SOL_SOCKET,SO_RCVTIMEO,(const char*)&timeout,sizeof(timeout))||
               setsockopt(conn.s,SOL_SOCKET,SO_SNDTIMEO,(const char*)&timeout,sizeof(timeout)))continue;
            string request;char part[1024];auto limit=GetTickCount64()+2200;
            while(request.size()<8192&&request.find("\r\n\r\n")==string::npos&&GetTickCount64()<limit&&epoch==revision){
                int count=recv(conn.s,part,sizeof(part),0);if(count<=0)break;request.append(part,count);
            }
            Callback result;
            try{result=callback(request,host,state);}catch(const Error&){continue;}
            wipe(request);SecureZeroMemory(part,sizeof(part));
            constexpr char page[]="HTTP/1.1 200 OK\r\nConnection: close\r\nCache-Control: no-store\r\nReferrer-Policy: no-referrer\r\nContent-Security-Policy: default-src 'none'\r\nContent-Type: text/html; charset=utf-8\r\n\r\n<title>Drift Calendar</title><h2>Return to Drift</h2>You can close this tab. Check Calendar settings for the result.";
            send(conn.s,page,sizeof(page)-1,0);
            if(result.denied)throw Error{L"Google sign-in was cancelled or access was denied. Try again when ready."};
            return result.code;
        }
        throw Error{L"Sign-in ended. Try connecting again."};
    }
};
template<class Request>Str exchangeCode(Request request,Grant& login,const Str& id,const Str& redirect,const Str& verifier,const Str& code){
    Str form=L"grant_type=authorization_code&client_id="+encode(id)+L"&redirect_uri="+encode(redirect)+L"&code="+encode(code)+L"&code_verifier="+encode(verifier);
    auto tokens=JObject::Parse(request(L"oauth2.googleapis.com",L"/token",form,Str{}));wipe(form);
    Str access=field(tokens,L"access_token"),refresh=field(tokens,L"refresh_token");
    if(access.empty()||refresh.empty()||access.find_first_of(L"\r\n")!=Str::npos)throw Error{L"Allow ongoing access to your Google calendars, then try again."};
    auto scope=field(tokens,L"scope");
    if(!scope.empty()){
        wistringstream in(scope);set<Str> granted;Str key;while(in>>key)granted.insert(key);
        if(!granted.contains(L"https://www.googleapis.com/auth/calendar.calendarlist.readonly")||
           !granted.contains(L"https://www.googleapis.com/auth/calendar.events"))
            throw Error{L"Allow both calendar permissions to see calendars and manage events."};
    }
    auto user=JObject::Parse(request(L"openidconnect.googleapis.com",L"/v1/userinfo",Str{},L"Authorization: Bearer "+access+L"\r\n"));
    login.email=field(user,L"email");
    if(!user.GetNamedBoolean(L"email_verified",false)||!emailAddress(login.email))throw invalid;
    JObject secret;secret.Insert(L"client_id",Value::CreateStringValue(id));
    secret.Insert(L"refresh_token",Value::CreateStringValue(refresh));wipe(refresh);
    login.secret=secret.Stringify().c_str();return access;
}
Str connect(unsigned revision,Grant& login){
    if(test||!*clientId)throw Error{L"Google sign-in is unavailable in this build. You can still link a local .ics file."};
    Crypto rng;Str verifier=rng.random(),state=rng.random(),redirect,code;
    {
        Listener receiver;redirect=receiver.redirect();
        auto url=authorizeUrl(clientId,redirect,state,rng.challenge(verifier));
        if(epoch!=revision||health::blockLookups)throw invalid;
        if(INT_PTR(ShellExecuteW(nullptr,L"open",url.c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)
            throw Error{L"Windows could not open your default browser. Check your browser settings and retry."};
        code=receiver.wait(revision,state);
    }
    auto access=exchangeCode([&](PCWSTR host,PCWSTR path,const Str& body,const Str& headers){
        return Transport{revision}.request(body.empty()?L"GET":L"POST",host,path,body,headers,L"application/x-www-form-urlencoded").data;
    },login,clientId,redirect,verifier,code);
    wipe(verifier);wipe(code);return access;
}
}
