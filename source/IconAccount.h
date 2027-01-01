#pragma once
#include "IconTransport.h"
namespace iconAccount {
// One outstanding request, including while a cancelled dialog's transport drains.
// The callback never owns an HWND and cannot persist credentials.
inline std::atomic<bool> busy{false};
using Ticket=std::shared_ptr<Job>;
inline void CALLBACK worker(PTP_CALLBACK_INSTANCE,void* raw){
    std::unique_ptr<Ticket> ticket(static_cast<Ticket*>(raw));
    Job& job=**ticket;
    auto result=Result::unavailable;
    try{
        winrt::init_apartment();
        try{if(!job.cancelled)result=verify(job);}catch(...){}
        winrt::uninit_apartment();
    }catch(...){}
    busy=false;
    job.result=result;
}
struct Dialog {
    const std::atomic<bool>& blocked;
    Ticket job;
    bool editing=false,connected=false;
    Result current=Result::missing;
    void controls(HWND w){
        bool entry=editing||current==Result::missing;
        for(int i:{7101,7102,7106,7107,7108,IDOK})ShowWindow(GetDlgItem(w,i),entry?SW_SHOW:SW_HIDE);
        ShowWindow(GetDlgItem(w,7105),entry?SW_HIDE:SW_SHOW);
        EnableWindow(GetDlgItem(w,7105),!blocked&&!job&&current==Result::valid);
        EnableWindow(GetDlgItem(w,7101),!blocked&&!job);
        EnableWindow(GetDlgItem(w,7102),!blocked&&!job);
        EnableWindow(GetDlgItem(w,IDOK),!blocked&&!job);
        EnableWindow(GetDlgItem(w,7104),!job&&current==Result::valid);
    }
    void status(HWND w,const wchar_t* s){SetDlgItemTextW(w,7103,s);}
    void start(HWND w){
        if(job||blocked||(!editing&&current!=Result::missing))return;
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
        controls(w);status(w,L"Checking your key with macOSicons...");
    }
    void poll(HWND w){
        if(!job)return;
        auto result=job->result.load();
        if(result==Result::pending)return;
        KillTimer(w,1);
        if(blocked)status(w,L"Online lookups are blocked. Key not saved.");
        else if(result==Result::valid){
            connected=save(*job);
            current=state();
            if(connected){
                SetDlgItemTextW(w,7102,L"");
                SendDlgItemMessageW(w,7102,EM_EMPTYUNDOBUFFER,0,0);
                editing=false;EndDialog(w,IDOK);return;
            }
            status(w,L"Windows could not confirm the saved key. Check Credential Manager.");
        }else status(w,message(result));
        job.reset();controls(w);
    }
};
inline INT_PTR CALLBACK procedure(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    auto d=reinterpret_cast<Dialog*>(GetWindowLongPtrW(w,DWLP_USER));
    if(msg==WM_INITDIALOG){
        d=reinterpret_cast<Dialog*>(lp);
        SetWindowLongPtrW(w,DWLP_USER,lp);
        SendDlgItemMessageW(w,7102,EM_SETLIMITTEXT,513,0);
        d->current=state();
        d->controls(w);
        d->status(w,d->blocked?L"Offline. Online lookups are blocked in General.":message(d->current));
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
    case 7105:
        d->editing=true;d->controls(w);SetFocus(GetDlgItem(w,7102));return TRUE;
    case 7104:
        if(!d->job&&MessageBoxW(w,L"Remove the saved macOSicons key from this PC?",
           L"Disconnect macOSicons",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)==IDYES){
            d->status(w,CredDeleteW(target,CRED_TYPE_GENERIC,0)||GetLastError()==ERROR_NOT_FOUND?
                L"Disconnected.":L"Windows could not remove the saved key.");
            d->current=state();d->controls(w);
        }
        return TRUE;
    }
    return FALSE;
}
inline bool open(HWND parent,const std::atomic<bool>& blocked){
    Dialog dialog{blocked,{}};
    if(DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(7100),parent,procedure,
        reinterpret_cast<LPARAM>(&dialog))==-1)
        MessageBoxW(parent,L"Could not open icon settings.",L"Drift",MB_ICONERROR);
    return dialog.connected;
}
}
