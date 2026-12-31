#pragma once
#include <windows.h>
#include <wincred.h>
#include <winhttp.h>
#include <shellapi.h>
#include <atomic>
#include <memory>
#include <new>

namespace iconAccount {
constexpr wchar_t target[]=L"Drift/macOSicons/v1";
enum class Result { pending, valid, denied, quota, unavailable };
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
inline bool saved(){
    PCREDENTIALW c=nullptr;
    if(!CredReadW(target,CRED_TYPE_GENERIC,0,&c))return false;
    if(c->CredentialBlob)SecureZeroMemory(c->CredentialBlob,c->CredentialBlobSize);
    CredFree(c);
    return true;
}
inline bool save(Job& job){
    if(job.cancelled||job.result!=Result::valid||!job.acceptable())return false;
    CREDENTIALW c{};
    c.Type=CRED_TYPE_GENERIC;
    c.TargetName=const_cast<wchar_t*>(target);
    c.UserName=const_cast<wchar_t*>(L"macOSicons");
    c.Persist=CRED_PERSIST_LOCAL_MACHINE;
    c.CredentialBlob=reinterpret_cast<BYTE*>(job.key);
    c.CredentialBlobSize=DWORD(wcslen(job.key)*sizeof(wchar_t));
    return CredWriteW(&c,0);
}
struct Http {
    HINTERNET h;
    ~Http(){if(h)WinHttpCloseHandle(h);}
};
inline Result verify(Job& job){
    Http session{WinHttpOpen(L"Drift Icon Setup",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
        WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)};
    if(!session.h||!WinHttpSetTimeouts(session.h,4000,4000,5000,7000))return Result::unavailable;
    Http host{WinHttpConnect(session.h,L"api.macosicons.com",INTERNET_DEFAULT_HTTPS_PORT,0)};
    if(!host.h)return Result::unavailable;
    Http request{WinHttpOpenRequest(host.h,L"POST",L"/api/v1/search",nullptr,
        WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE)};
    DWORD disabled=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
    if(!request.h||!WinHttpSetOption(request.h,WINHTTP_OPTION_DISABLE_FEATURE,&disabled,sizeof(disabled))
        ||job.cancelled)return Result::unavailable;
    wchar_t header[600]{};
    swprintf_s(header,L"Content-Type: application/json\r\nx-api-key: %ls",job.key);
    char body[]=R"({"query":"Safari"})";
    BOOL sent=WinHttpSendRequest(request.h,header,DWORD(-1),body,sizeof(body)-1,sizeof(body)-1,0);
    SecureZeroMemory(header,sizeof(header));
    DWORD code=0,len=sizeof(code);
    if(!sent||job.cancelled||!WinHttpReceiveResponse(request.h,nullptr)||
       !WinHttpQueryHeaders(request.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX,&code,&len,WINHTTP_NO_HEADER_INDEX))return Result::unavailable;
    return classify(code);
}
// One outstanding request, including while a cancelled dialog's transport drains.
// The callback never owns an HWND and cannot persist credentials.
inline std::atomic<bool> busy{false};
using Ticket=std::shared_ptr<Job>;
inline void CALLBACK worker(PTP_CALLBACK_INSTANCE,void* raw){
    std::unique_ptr<Ticket> ticket(static_cast<Ticket*>(raw));
    Job& job=**ticket;
    auto result=job.cancelled?Result::unavailable:verify(job);
    busy=false;
    job.result=result;
}
struct Dialog {
    const std::atomic<bool>& blocked;
    Ticket job;
    void controls(HWND w){
        EnableWindow(GetDlgItem(w,7101),!blocked&&!job);
        EnableWindow(GetDlgItem(w,7102),!blocked&&!job);
        EnableWindow(GetDlgItem(w,IDOK),!blocked&&!job);
        EnableWindow(GetDlgItem(w,7104),!job&&saved());
    }
    void status(HWND w,const wchar_t* s){SetDlgItemTextW(w,7103,s);}
    void start(HWND w){
        if(job||blocked)return;
        auto next=std::make_shared<Job>();
        GetDlgItemTextW(w,7102,next->key,513);
        if(GetWindowTextLengthW(GetDlgItem(w,7102))>512||!next->acceptable()){
            status(w,L"Paste a key without spaces or line breaks.");return;
        }
        if(busy.exchange(true)){status(w,L"A previous check is finishing. Try again shortly.");return;}
        auto ticket=new(std::nothrow) Ticket(next);
        if(!ticket||!SetTimer(w,1,125,nullptr)||!TrySubmitThreadpoolCallback(worker,ticket,nullptr)){
            delete ticket;busy=false;KillTimer(w,1);status(w,L"Could not start verification.");return;
        }
        job=next;
        SetDlgItemTextW(w,7102,L"");
        SendDlgItemMessageW(w,7102,EM_EMPTYUNDOBUFFER,0,0);
        controls(w);status(w,L"Checking your key with macOSicons...");
    }
    void poll(HWND w){
        if(!job)return;
        auto result=job->result.load();
        if(result==Result::pending)return;
        KillTimer(w,1);
        if(blocked)status(w,L"Online lookups are blocked. Key not saved.");
        else if(result==Result::valid)status(w,save(*job)?L"Connected. Your key is saved on this PC.":L"Verified, but Windows could not save the key.");
        else if(result==Result::denied)status(w,L"Access denied. Check the key and try again.");
        else if(result==Result::quota)status(w,L"Request limit reached. Try later. Key not saved.");
        else status(w,L"Could not verify the key. Check your connection and try again.");
        job.reset();controls(w);
    }
};
inline INT_PTR CALLBACK procedure(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    auto d=reinterpret_cast<Dialog*>(GetWindowLongPtrW(w,DWLP_USER));
    if(msg==WM_INITDIALOG){
        d=reinterpret_cast<Dialog*>(lp);
        SetWindowLongPtrW(w,DWLP_USER,lp);
        SendDlgItemMessageW(w,7102,EM_SETLIMITTEXT,513,0);
        d->controls(w);
        d->status(w,d->blocked?L"Online lookups are blocked in General.":saved()?
            L"Key saved. Verify a new key to replace it.":L"No key saved.");
        return TRUE;
    }
    if(!d)return FALSE;
    if(msg==WM_DESTROY){
        KillTimer(w,1);
        if(d->job)d->job->cancelled=true;
        SetWindowLongPtrW(w,DWLP_USER,0);
    }
    if(msg==WM_TIMER&&wp==1){d->poll(w);return TRUE;}
    if(msg==WM_CLOSE){EndDialog(w,0);return TRUE;}
    if(msg!=WM_COMMAND)return FALSE;
    switch(LOWORD(wp)){
    case IDCANCEL:EndDialog(w,0);return TRUE;
    case IDOK:d->start(w);return TRUE;
    case 7101:
        if(!d->blocked&&reinterpret_cast<INT_PTR>(ShellExecuteW(w,L"open",
           L"https://macosicons.com/developers",nullptr,nullptr,SW_SHOWNORMAL))<=32)
            d->status(w,L"Open https://macosicons.com/developers in your browser.");
        return TRUE;
    case 7104:
        if(!d->job&&MessageBoxW(w,L"Remove the saved macOSicons key from this PC?",
           L"Disconnect macOSicons",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)==IDYES){
            d->status(w,CredDeleteW(target,CRED_TYPE_GENERIC,0)||GetLastError()==ERROR_NOT_FOUND?
                L"Disconnected.":L"Windows could not remove the saved key.");
            d->controls(w);
        }
        return TRUE;
    }
    return FALSE;
}
inline void open(HWND parent,const std::atomic<bool>& blocked){
    Dialog dialog{blocked,{}};
    if(DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(7100),parent,procedure,
        reinterpret_cast<LPARAM>(&dialog))==-1)
        MessageBoxW(parent,L"Could not open icon settings.",L"Drift",MB_ICONERROR);
}
}
