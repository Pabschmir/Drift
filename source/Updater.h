#pragma once
#include <wincrypt.h>
namespace updater {
constexpr PCWSTR release=L"0.9.14";
constexpr PCWSTR publisher=L"b2a72fd52cb9eff16c5c3d4fc34b2c2a1625f942aa35251750e559d960ecf8e0";
enum Method {Portable,Classic,Bundle,Preview};
Method method(){
    auto root=fs::path(appPath()).parent_path();
    if(PathFileExistsW((root/L"Drift.msix.txt").c_str()))return Bundle;
    if(lower(root.wstring())==lower(expandPath(L"%LOCALAPPDATA%\\Programs\\Drift")))return Classic;
    if(lower(root.filename().wstring())==L"registereddrift"&&PathFileExistsW((root/L"AppxManifest.xml").c_str()))return Preview;
    return Portable;
}
Str asset(Method kind){return kind==Bundle?L"Drift.msixbundle":L"Drift-Setup.exe";}
bool version(Str tag,array<int,3>& v){
    wchar_t extra{};
    if(tag.size()>19||swscanf_s(tag.c_str(),L"v%d.%d.%d%c",&v[0],&v[1],&v[2],&extra,1)!=3)return false;
    for(int n:v)if(n<0||n>65535)return false;
    return tag==L"v"+to_wstring(v[0])+L"."+to_wstring(v[1])+L"."+to_wstring(v[2]);
}
Str sha(const void* data,size_t size){
    BYTE digest[32];DWORD bytes=sizeof(digest);
    if(size>MAXDWORD||!CryptHashCertificate2(L"SHA256",0,nullptr,(BYTE*)data,DWORD(size),digest,&bytes)||bytes!=32)throw 1;
    Str hex;for(auto b:digest){wchar_t s[3];swprintf_s(s,L"%02x",unsigned(b));hex+=s;}return hex;
}
Str checkFeed(const string& data,const Str& tag,Method kind){
    CRYPT_VERIFY_MESSAGE_PARA opts{sizeof(opts),X509_ASN_ENCODING|PKCS_7_ASN_ENCODING};
    BYTE message[4096]{};DWORD size=sizeof(message);PCCERT_CONTEXT cert=nullptr;
    if(!CryptVerifyMessageSignature(&opts,0,(BYTE*)data.data(),DWORD(data.size()),message,&size,&cert)||!cert)throw 1;
    unique_ptr<const CERT_CONTEXT,decltype(&CertFreeCertificateContext)> owner(cert,CertFreeCertificateContext);
    if(sha(cert->pbCertEncoded,cert->cbCertEncoded)!=publisher||CertVerifyTimeValidity(nullptr,cert->pCertInfo))throw 1;
    auto json=JObject::Parse(utf16(string((char*)message,size)));
    if(Str(json.GetNamedString(L"tag").c_str())!=tag)throw 1;
    auto digest=lower(json.GetNamedString(asset(kind)).c_str());
    if(digest.size()!=64||digest.find_first_not_of(L"0123456789abcdef")!=Str::npos)throw 1;
    return digest;
}
bool busy=false;
void progress(Str message){
    post(bar,[message]{if(!closing&&busy){plusui::lastUpdate=message;if(panel==PREFS&&page==14)drawPanel();}});
}
string fetch(const Str& tag,const Str& file,size_t limit){
    if(health::blockLookups)throw 1;
    InternetHandle session{WinHttpOpen(L"Drift Updater",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};
    if(!session.h)throw 1;
    WinHttpSetTimeouts(session.h,8000,8000,15000,30000);
    InternetHandle host{WinHttpConnect(session.h,L"github.com",443,0)};
    if(!host.h)throw 1;
    Str path=L"/Pabschmir/Drift/releases/download/"+tag+L"/"+file;
    InternetHandle req{WinHttpOpenRequest(host.h,L"GET",path.c_str(),nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};
    if(!req.h||!WinHttpSendRequest(req.h,nullptr,0,nullptr,0,0,0)||!WinHttpReceiveResponse(req.h,nullptr))throw 1;
    DWORD code=0,len=4;
    if(!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&code,&len,nullptr)||code!=200)throw 1;
    string result;char buffer[65536];DWORD count=0;
    do{
        if(!WinHttpReadData(req.h,buffer,sizeof(buffer),&count)||result.size()+count>limit)throw 1;
        auto prev=result.size();result.append(buffer,count);
        if(prev/1048576!=result.size()/1048576)progress(L"Downloaded "+to_wstring(result.size()/1048576)+L" MB");
    }while(count);
    if(result.empty())throw 1;return result;
}
Str quote(Str s){
    for(size_t p=0;(p=s.find(L'\'',p))!=Str::npos;p+=2)s.insert(p,1,L'\'');
    return L"'"+s+L"'";
}
void install(Str path,Method kind,Str hash){
    HANDLE lock=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(lock==INVALID_HANDLE_VALUE)throw 1;
    try{
        auto bytes=localBytes(path,128*1024*1024);
        if(bytes.empty()||sha(bytes.data(),bytes.size())!=hash)throw 1;
        persist();plusui::settingsIO(true);utility::pad::save();
        sticky::rememberWindows();
        Str program=path,args=L" /update";
        if(kind==Preview)args=L" /preview-update "+to_wstring(GetCurrentProcessId());
        if(kind==Bundle){
            wchar_t physical[4096]{};
            auto length=GetFinalPathNameByHandleW(lock,physical,4096,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
            if(!length||length>=4096)throw 1;
            path=physical;
            if(path.starts_with(L"\\\\?\\"))path.erase(0,4);
            wchar_t dir[MAX_PATH]{};GetSystemDirectoryW(dir,MAX_PATH);
            program=Str(dir)+L"\\WindowsPowerShell\\v1.0\\powershell.exe";
            args=L" -NoProfile -NonInteractive -Command \""
                L"$ErrorActionPreference='Stop';$f="+quote(path)+L";"
                L"$p=Get-Process -Id "+to_wstring(GetCurrentProcessId())+L" -ErrorAction SilentlyContinue;"
                L"if($p -and !$p.WaitForExit(20000)){exit 1};"
                L"try{if((Get-FileHash -LiteralPath $f).Hash -ne '"+hash+L"'){throw 'Verification failed'};"
                L"Add-AppxPackage -Path $f -ErrorAction Stop}"
                L"catch{Add-Type -AssemblyName System.Windows.Forms;[Windows.Forms.MessageBox]::Show($_.Exception.Message,'Drift update')};"
                L"Start-Process explorer.exe 'shell:AppsFolder\\Drift.Desktop_sdwnykv89he3t!Drift'\"";
        }
        Str cmd=L"\""+program+L"\""+args;
        STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION proc{};
        if(!CreateProcessW(program.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&proc))throw 1;
        CloseHandle(proc.hThread);CloseHandle(proc.hProcess);
        if(kind==Bundle)PostMessageW(bar,WM_CLOSE,0,0);
    }catch(...){CloseHandle(lock);throw;}
    CloseHandle(lock);
}
Action whenSaved;
ULONGLONG timeout;
void CALLBACK waitForNotes(HWND w,UINT,UINT_PTR timer,DWORD){
    if(!closing&&!sticky::canUpdate()&&GetTickCount64()<timeout)return;
    KillTimer(w,timer);
    auto callback=std::move(whenSaved);
    if(!closing&&callback)callback();
}
void download(Str tag){
    auto kind=method();
    if(busy||test)return;
    if(kind==Portable){utility::tell(L"Portable build · Use the official release page to install Drift.");return;}
    busy=true;plusui::lastUpdate=L"Checking signature…";drawPanel();
    background([tag,kind]{
        Str file,hash,error=L"Could not verify the signed update from GitHub.";
        try{
            auto digest=checkFeed(fetch(tag,L"Drift-update.p7m",65536),tag,kind);
            error=L"Download interrupted or checksum mismatch. No changes made.";
            auto data=fetch(tag,asset(kind),128*1024*1024);
            if(sha(data.data(),data.size())!=digest)throw 1;
            auto folder=fs::path(settings).parent_path()/L"Updates"/tag;
            fs::create_directories(folder);file=(folder/asset(kind)).wstring();
            if(!recorder::saveFile(file,data,true))throw 1;
            hash=digest;error.clear();
        }catch(...){}
        post(bar,[=]{
            if(closing)return;
            if(!error.empty()){busy=false;plusui::lastUpdate=L"Retry update";drawPanel();utility::tell(error);return;}
            plusui::lastUpdate=L"Saving notes…";drawPanel();sticky::flush();
            timeout=GetTickCount64()+8000;
            whenSaved=[=]{
                busy=false;
                if(!sticky::canUpdate()){
                    plusui::lastUpdate=L"Retry update";drawPanel();utility::tell(L"Resolve unsaved Quick Notes before updating.");return;
                }
                try{
                    plusui::lastUpdate=L"Installing…";drawPanel();install(file,kind,hash);
                }catch(...){
                    WritePrivateProfileStringW(L"Updates",L"ReopenNotes",nullptr,settings.c_str());
                    plusui::lastUpdate=L"Retry update";drawPanel();utility::tell(L"Unable to start the verified installer.");
                }
            };
            if(!SetTimer(bar,617,80,waitForNotes)){busy=false;whenSaved={};plusui::lastUpdate=L"Retry update";drawPanel();}
        });
    });
}
}
