#pragma once
namespace shellGuard {
// The guard may be waiting for Explorer to finish a synchronous notification
// to this thread. Service sent messages only, never queued input or timers.
bool waiting=false;
DWORD waitForGuard(DWORD count,HANDLE* events,DWORD budget){
    struct Scope{Scope(){waiting=true;} ~Scope(){waiting=false;}} scope;
    auto end=GetTickCount64()+budget;
    for(;;){
        auto now=GetTickCount64();
        if(now>=end)return WaitForMultipleObjects(count,events,FALSE,0);
        auto result=MsgWaitForMultipleObjectsEx(count,events,DWORD(end-now),QS_SENDMESSAGE,MWMO_INPUTAVAILABLE);
        if(result!=WAIT_OBJECT_0+count)return result;
        MSG message{};
        PeekMessageW(&message,nullptr,0,0,PM_NOREMOVE|PM_QS_SENDMESSAGE);
    }
}
}
