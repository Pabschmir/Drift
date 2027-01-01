#pragma once
namespace agenda {
inline PCWSTR vaultName(bool google){
    if(test)throw Error{L"Test sessions cannot access accounts."};
    return google?L"Drift.GoogleCalendar":L"Drift.AppleCalendar";
}
template<typename T>void wipe(T& value){
    if(!value.empty())SecureZeroMemory(value.data(),value.size()*sizeof(value[0]));
    value.clear();
}
bool emailAddress(const Str& s){
    auto at=s.find(L'@');
    return s.size()<=254&&at!=Str::npos&&at&&at==s.rfind(L'@')&&at+1<s.size()&&
        none_of(s.begin(),s.end(),[](wchar_t c){return c<33||c==127;});
}
bool appleKey(const Str& s){
    if(s.size()!=19)return false;
    for(size_t i=0;i<s.size();i++){
        if(i%5==4?s[i]!=L'-':s[i]<L'a'||s[i]>L'z')return false;
    }
    return true;
}
// Only the authorization operation owns the uncommitted credential.
// Keep the last working login until the provider returns a calendar list.
struct Grant {
    Str email,secret;
    Grant()=default;
    Grant(const Grant&)=delete;
    ~Grant(){wipe(secret);}
    CREDENTIALW credential(bool google){
        if(!emailAddress(email)||secret.empty()||secret.size()>CRED_MAX_CREDENTIAL_BLOB_SIZE/sizeof(wchar_t))
            throw Error{L"Could not securely store this login."};
        CREDENTIALW c{};c.Type=CRED_TYPE_GENERIC;c.TargetName=const_cast<wchar_t*>(vaultName(google));
        c.UserName=email.data();c.CredentialBlob=reinterpret_cast<BYTE*>(secret.data());
        c.CredentialBlobSize=DWORD(secret.size()*sizeof(wchar_t));c.Persist=CRED_PERSIST_LOCAL_MACHINE;
        return c;
    }
    void store(bool google){
        auto c=credential(google);
        if(!CredWriteW(&c,0))throw Error{L"Windows could not save the account. Try again after signing into Windows."};
    }
};
struct Login{
    CREDENTIALW transient{};
    PCREDENTIALW record=nullptr;
    Login(bool google=false,Grant* staged=nullptr){
        if(staged){transient=staged->credential(google);record=&transient;return;}
        if(!CredReadW(vaultName(google),CRED_TYPE_GENERIC,0,&record))
            throw Error{google?L"Sign in again to Google Calendar.":L"Connect iCloud with an app-specific password."};
    }
    Login(const Login&)=delete;
    ~Login(){if(record&&record!=&transient){if(record->CredentialBlob)SecureZeroMemory(record->CredentialBlob,record->CredentialBlobSize);CredFree(record);}}
    void apply(HINTERNET request)const{
        auto n=record->CredentialBlobSize;
        if(!record->UserName||!*record->UserName||!n||n%2||n>512)throw Error{L"Reconnect iCloud Calendar."};
        wchar_t password[257]{};
        memcpy(password,record->CredentialBlob,n);
        BOOL ok=WinHttpSetCredentials(request,WINHTTP_AUTH_TARGET_SERVER,WINHTTP_AUTH_SCHEME_BASIC,record->UserName,password,nullptr);
        SecureZeroMemory(password,sizeof(password));
        if(!ok)throw Error{L"Windows could not authenticate iCloud."};
    }
};
struct Account {
    Str email,problem;
    bool linked=false;
    Str state()const{return !problem.empty()?problem:linked?L"Connected":L"Connect…";}
};
array<Account,2> accounts;
using Times=array<Str,2>;
Times lastSync;
Str syncTime(){
    SYSTEMTIME t{};GetLocalTime(&t);
    wchar_t b[42]{};swprintf_s(b,L"%04d-%02d-%02d  %02d:%02d",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute);return b;
}
void loadAccounts(){
    for(bool g:{false,true})try{
        Login login(g);
        auto user=login.record->UserName;
        accounts[g]={user&&emailAddress(user)?Str(user):L"",{},true};
    }catch(const Error&){}
}
}
