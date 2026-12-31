// Build with source/IconAccount.rc. No real account, network or credential store.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincred.h>
#include <winhttp.h>
#include <shellapi.h>
#include <cassert>
#include <string>

static std::wstring stored;
static bool writable=true;
static BOOL fakeRead(LPCWSTR,DWORD,DWORD,PCREDENTIALW* out){
    static CREDENTIALW c{};
    *out=&c;return !stored.empty();
}
static BOOL fakeWrite(PCREDENTIALW c,DWORD){
    assert(c->Persist==CRED_PERSIST_LOCAL_MACHINE&&c->Type==CRED_TYPE_GENERIC);
    if(!writable)return FALSE;
    stored.assign(reinterpret_cast<wchar_t*>(c->CredentialBlob),c->CredentialBlobSize/sizeof(wchar_t));
    return TRUE;
}
#define CredReadW fakeRead
#define CredWriteW fakeWrite
#define CredFree(x) ((void)0)
#define CredDeleteW(...) (stored.clear(),TRUE)
#define MessageBoxW(...) IDYES
#define TrySubmitThreadpoolCallback(...) FALSE
#include "../source/IconAccount.h"

int main(){
    using namespace iconAccount;
    assert(classify(200)==Result::valid&&classify(401)==Result::denied);
    assert(classify(403)==Result::denied&&classify(429)==Result::quota);
    assert(classify(302)==Result::unavailable&&classify(503)==Result::unavailable);
    std::atomic<bool> blocked{true};
    Dialog d{blocked,{}};
    auto w=CreateDialogParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(7100),nullptr,
        procedure,reinterpret_cast<LPARAM>(&d));
    assert(w&&!IsWindowVisible(w));
    assert(!IsWindowEnabled(GetDlgItem(w,IDOK))&&!IsWindowEnabled(GetDlgItem(w,7101)));
    assert(GetWindowLongW(GetDlgItem(w,7102),GWL_STYLE)&ES_PASSWORD);
    blocked=false;
    d.controls(w);
    assert(IsWindowEnabled(GetDlgItem(w,IDOK)));
    SetDlgItemTextW(w,7102,L"synthetic");
    d.start(w);
    assert(!busy&&!d.job&&stored.empty());
    auto complete=[&](Result result,const wchar_t* key){
        d.job=std::make_shared<Job>();
        wcscpy_s(d.job->key,key);
        d.job->result=result;
        d.poll(w);
    };
    complete(Result::valid,L"original");
    assert(stored==L"original"&&IsWindowEnabled(GetDlgItem(w,7104)));
    for(auto r:{Result::denied,Result::quota,Result::unavailable})complete(r,L"replacement");
    complete(Result::valid,L"bad\r\nheader");
    complete(Result::valid,L"");
    writable=false;
    complete(Result::valid,L"fail");
    writable=true;blocked=true;
    complete(Result::valid,L"blocked");
    assert(stored==L"original");
    SendMessageW(w,WM_COMMAND,7104,0);
    assert(stored.empty());
    blocked=false;
    auto pending=d.job=std::make_shared<Job>();
    wcscpy_s(pending->key,L"cancelled");
    DestroyWindow(w);
    pending->result=Result::valid;
    assert(pending->cancelled&&!save(*pending)&&stored.empty());
}
