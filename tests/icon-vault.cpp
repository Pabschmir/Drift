// Native round trip with a fresh, synthetic target. Never access Drift's account.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#include <wincred.h>
#include <string>
#include <cstdio>
static std::wstring testTarget;
static BOOL writeSynthetic(PCREDENTIALW c,DWORD flags){
    if(testTarget.empty()||wcscmp(c->TargetName,L"Drift/macOSicons/v1"))return FALSE;
    CREDENTIALW copy=*c;
    copy.TargetName=testTarget.data();
    return CredWriteW(&copy,flags);
}
static BOOL readSynthetic(LPCWSTR target,DWORD type,DWORD flags,PCREDENTIALW* out){
    if(testTarget.empty()||wcscmp(target,L"Drift/macOSicons/v1"))return FALSE;
    return CredReadW(testTarget.c_str(),type,flags,out);
}
#define CredReadW readSynthetic
#define CredWriteW writeSynthetic
#include "../source/IconTransport.h"
#undef CredReadW
#undef CredWriteW
int wmain(int argc,wchar_t** argv){
    using namespace iconAccount;
    GUID id{};
    if(argc==1){
        if(FAILED(CoCreateGuid(&id)))return 1;
    }else if(argc!=2||FAILED(CLSIDFromString(argv[1],&id)))return 2;
    wchar_t suffix[40]{};
    if(!StringFromGUID2(id,suffix,40))return 3;
    testTarget=std::wstring(L"Drift.TestOnly/")+suffix;
    Job j;
    if(argc==2)return restore(j)==Result::valid&&!wcscmp(j.key,L"synthetic-credential-fixture")?0:4;
    if(state()!=Result::missing){puts("SKIP: fresh Windows credential namespace unavailable.");return 5;}
    wcscpy_s(j.key,L"synthetic-credential-fixture");j.result=Result::valid;
    bool ok=save(j);
    DWORD code=GetLastError();
    if(ok){
        wchar_t exe[4096]{};
        GetModuleFileNameW(nullptr,exe,4096);
        auto cmd=std::wstring(L"\"")+exe+L"\" "+suffix;
        STARTUPINFOW startup{sizeof(startup)};PROCESS_INFORMATION pi{};
        ok=CreateProcessW(exe,cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&startup,&pi);
        if(ok){
            DWORD status=1;
            ok=WaitForSingleObject(pi.hProcess,15000)==WAIT_OBJECT_0&&GetExitCodeProcess(pi.hProcess,&status)&&status==0;
            CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
        }
    }
    if(!CredDeleteW(testTarget.c_str(),CRED_TYPE_GENERIC,0)&&GetLastError()!=ERROR_NOT_FOUND)return 6;
    if(!ok){printf("Synthetic vault check unavailable or failed, Windows status %lu.\n",code);return 7;}
    if(state()!=Result::missing)return 8;
    puts("Native Windows credential write, second process read and test-only cleanup passed.");
}
