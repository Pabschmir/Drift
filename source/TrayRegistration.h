#pragma once
// Only the discovery worker calls this, and only for a rejected name. A
// rectangle can identify artwork. It can never authorize an action or menu.
namespace trayRegistration {
struct Hit {
    size_t index;
    NOTIFYICONIDENTIFIER identity;
    RECT bounds;
};
inline const Hit* unique(const vector<Hit>& hits,const RECT& bounds){
    if(IsRectEmpty(&bounds))return nullptr;
    const Hit* match=nullptr;
    for(auto& h:hits)if(EqualRect(&bounds,&h.bounds)){
        if(match)return nullptr; // e.g. several hidden icons at the chevron
        match=&h;
    }
    return match;
}
struct Catalog {
    bool attempted=false,complete=false;
    vector<Hit> hits;
    bool collect(const vector<TrayItem>& list,const Ticket& request){
        // Never publish a partial search as a unique match.
        auto until=min<uint64_t>(request->deadline,GetTickCount64()+250);
        auto active=[&]{return request->active()&&GetTickCount64()<until;};
        HKEY key=nullptr;
        if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Control Panel\\NotifyIconSettings",0,KEY_READ,&key)!=ERROR_SUCCESS)return false;
        struct Close{HKEY key;~Close(){RegCloseKey(key);}} close{key};
        int calls=0,entries=0;
        auto query=[&](size_t index,NOTIFYICONIDENTIFIER id){
            if(!active()||++calls>256)return false;
            RECT r{};
            if(Shell_NotifyIconGetRect(&id,&r)==S_OK&&!IsRectEmpty(&r))hits.push_back({index,id,r});
            return true;
        };
        // One executable can have active and obsolete IDs. Do not assume
        // the most recently changed registry record identifies the button.
        map<DWORD,vector<pair<size_t,DWORD>>> byPid;
        for(size_t i=0;i<list.size();++i){
            auto& app=list[i];
            if(app.key.empty()||!app.process.pid)continue;
            auto pid=app.process.pid;
            if(!active())return false;
            if(traySession::process(pid)!=app.process||_wcsicmp(processPath(pid).c_str(),app.path.c_str()))continue;
            auto record=[&](const Str& k){
                if(!active()||++entries>256)return false;
                if(_wcsicmp(trayExecutable(key,k.c_str()).c_str(),app.path.c_str()))return true;
                NOTIFYICONIDENTIFIER id{sizeof(id)};
                wchar_t guid[48]{};DWORD bytes=sizeof(guid);
                auto result=RegGetValueW(key,k.c_str(),L"IconGuid",RRF_RT_REG_SZ,nullptr,guid,&bytes);
                if(result==ERROR_SUCCESS){
                    if(guid[0]!='{'||FAILED(CLSIDFromString(guid,&id.guidItem))||IsEqualGUID(id.guidItem,GUID_NULL))return true;
                    return query(i,id);
                }
                DWORD uid=0;bytes=sizeof(uid);
                if(result==ERROR_FILE_NOT_FOUND&&
                   RegGetValueW(key,k.c_str(),L"UID",RRF_RT_REG_DWORD,nullptr,&uid,&bytes)==ERROR_SUCCESS)
                    byPid[pid].push_back({i,uid});
                return true;
            };
            if(!record(app.key))return false;
            for(auto& k:app.alternateKeys)if(!record(k))return false;
        }
        if(!byPid.empty())for(HWND parent:{HWND(nullptr),HWND_MESSAGE}){
            int windows=0;
            for(HWND w=nullptr;(w=FindWindowExW(parent,w,nullptr,nullptr));){
                if(!active()||++windows>4096)return false;
                auto it=byPid.find(appbars::owner(w));
                if(it==byPid.end())continue;
                for(auto [index,uid]:it->second)
                    if(!query(index,{sizeof(NOTIFYICONIDENTIFIER),w,uid}))return false;
            }
        }
        return active()&&request->valid();
    }
    TrayItem* resolve(vector<TrayItem>& list,const TrayButton& button,const vector<TrayButton>& group,const Ticket& request){
        RECT before{},after{},current{};
        if(button.runtime.empty()||!request->active()||
           FAILED(button.element->get_CurrentBoundingRectangle(&before))||IsRectEmpty(&before))return nullptr;
        if(!attempted){attempted=true;complete=collect(list,request);}
        auto hit=complete?unique(hits,before):nullptr;
        if(!hit||!request->active())return nullptr;
        auto& app=list[hit->index];
        if(!app.liveName.empty()||app.name.empty()||trayLabel::malformed(app.name))return nullptr;
        for(auto& other:group)if(&button!=&other){
            RECT r{};
            if(!request->active()||FAILED(other.element->get_CurrentBoundingRectangle(&r))||EqualRect(&before,&r))return nullptr;
        }
        auto& id=hit->identity;
        if(!sameButton(button,request)||(id.hWnd&&appbars::owner(id.hWnd)!=app.process.pid)||
           traySession::process(app.process.pid)!=app.process||
           Shell_NotifyIconGetRect(&id,&current)!=S_OK||!EqualRect(&current,&before)||
           FAILED(button.element->get_CurrentBoundingRectangle(&after))||!EqualRect(&before,&after)||
           !request->valid())return nullptr;
        return &app;
    }
};
}
