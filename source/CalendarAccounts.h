#pragma once
namespace agenda {
HWND owner(){return preferencesWindow::visible()?preferencesWindow::window:bar;}
INT_PTR CALLBACK appleDialog(HWND window,UINT message,WPARAM key,LPARAM arg){
    if(message==WM_INITDIALOG){
        SetWindowLongPtrW(window,DWLP_USER,arg);
        SetDlgItemTextW(window,507,accounts[0].email.c_str());
        SendDlgItemMessageW(window,507,EM_SETLIMITTEXT,254,0);
        SendDlgItemMessageW(window,508,EM_SETLIMITTEXT,32,0);return TRUE;
    }
    if(message==WM_CLOSE||(message==WM_COMMAND&&LOWORD(key)==IDCANCEL)){
        SetDlgItemTextW(window,508,L"");EndDialog(window,IDCANCEL);return TRUE;
    }
    if(message!=WM_COMMAND)return FALSE;
    if(LOWORD(key)==509){
        if(INT_PTR(ShellExecuteW(window,L"open",L"https://account.apple.com/",nullptr,nullptr,SW_SHOWNORMAL))<=32)
            MessageBoxW(window,L"Open account.apple.com in your browser.",L"Apple Account",MB_OK);
        return TRUE;
    }
    if(LOWORD(key)!=IDOK)return FALSE;
    auto& grant=*reinterpret_cast<Grant*>(GetWindowLongPtrW(window,DWLP_USER));
    wchar_t name[256]{},password[34]{};
    GetDlgItemTextW(window,507,name,size(name));GetDlgItemTextW(window,508,password,size(password));
    grant.email=name;grant.secret=password;SecureZeroMemory(password,sizeof(password));
    if(!emailAddress(grant.email)||!appleKey(grant.secret)){
        wipe(grant.secret);
        MessageBoxW(window,L"Enter an email address and the four groups of letters from Apple, including hyphens. Use only an app-specific password.",L"Check your iCloud sign-in",MB_OK);
        SetDlgItemTextW(window,508,L"");return TRUE;
    }
    SetDlgItemTextW(window,508,L"");EndDialog(window,IDOK);return TRUE;
}
void connectAccount(bool g){
    if(test||busy||closing)return;
    if(health::blockLookups){showError(L"Online access is disabled. Enable it before connecting a calendar.");return;}
    if(g&&!*google::auth::clientId){showError(L"Google sign-in is currently unavailable. You can still link a local .ics file.");return;}
    auto grant=make_shared<Grant>();
    if(!g){
        auto result=DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(506),owner(),appleDialog,LPARAM(grant.get()));
        if(result==-1)showError(L"Could not open iCloud sign-in. Please try again.");
        if(result!=IDOK||busy||closing)return;
    }
    choices.clear();connecting=int(g);busy=true;
    status=g?L"Finish in browser…":L"Checking iCloud…";redraw();
    auto revision=++epoch;
    background([g,grant,revision,to=bar]{
        List found;Str error;
        try{
            if(g){
                auto access=google::auth::connect(revision,*grant);
                found=google::discover(google::Client(revision,std::move(access)));
            }else{
                for(auto& f:icloud::discover(icloud::Client{Transport{revision},grant.get()}))
                    found.push_back({false,f.location.url(),f.name,true,f.writable});
            }
        }catch(const Error& e){error=e.message;}catch(...){error=L"Could not read your calendars. Check your connection and retry.";}
        post(to,[g,grant,revision,found=std::move(found),error]()mutable{
            if(closing||epoch!=revision)return;
            busy=false;connecting=-1;
            if(preferencesWindow::visible()){
                auto w=preferencesWindow::window;if(IsIconic(w))ShowWindow(w,SW_RESTORE);
                SetForegroundWindow(w);
            }
            try{
                if(error.empty()){
                    validateOwner(g,accounts[g],calendars,*grant);
                    grant->store(g);accounts[g]={grant->email,{},true};
                    choices=std::move(found);status=L"Choose calendar";
                }
            }catch(const Error& e){error=e.message;}
            wipe(grant->secret);
            if(!error.empty()){
                status=L"Sign-in unsuccessful";
                if(!accounts[g].linked)accounts[g].problem=L"Sign-in failed · Retry";
                redraw();
                if(preferencesWindow::visible()&&MessageBoxW(owner(),error.c_str(),L"Calendar sign-in",MB_RETRYCANCEL|MB_ICONINFORMATION)==IDRETRY)
                    connectAccount(g);
                return;
            }
            redraw();chooseFolder();
        });
    });
}
// Use the same two-phase removal with a disposable credential sink in offline tests.
template<class Remove>void removeLocalAccount(bool g,Remove remove){
    auto list=calendars;
    erase_if(list,[&](auto& c){return c.google==g;});
    auto selected=defaultKey(list,preferred);auto times=lastSync;times[g].clear();
    if(!cache::save(list,selected,times))throw Error{L"Could not remove cached calendars. Your account is still connected."};
    if(!remove()){
        bool restored=cache::save(calendars,preferred,lastSync);
        throw Error{restored?L"Windows could not remove the login. Please try disconnecting again.":L"Windows could not remove the login or restore cached events. Please reconnect."};
    }
    ++epoch;accounts[g]={};lastSync=times;calendars=std::move(list);preferred=selected;
    if(!lookup(calendars,pendingRefresh))pendingRefresh.clear();
    choices.clear();status.clear();publish();
}
void disconnectAccount(bool g){
    if(!confirm(g?L"Remove Google from Drift on this PC? Cached events and the saved login will be removed. Online calendars stay intact. You can also revoke access from your Google Account.":
        L"Remove iCloud from Drift on this PC? Cached events and the saved login will be removed. Online calendars stay intact. You can revoke the app-specific password at Apple."))return;
    if(busy||closing)return;
    try{
        auto target=vaultName(g);
        removeLocalAccount(g,[target]{
            return CredDeleteW(target,CRED_TYPE_GENERIC,0)||GetLastError()==ERROR_NOT_FOUND;
        });
        redraw();
    }catch(const Error& error){showError(error.message);}
}
void accountMenu(bool g){
    if(connecting==int(g)){
        ++epoch;busy=false;connecting=-1;status=L"Sign-in cancelled";redraw();return;
    }
    if(busy)return;
    const auto& a=accounts[g];
    if(!a.linked&&none_of(calendars.begin(),calendars.end(),[g](auto& c){return c.google==g;})){connectAccount(g);return;}
    int action=choose({L"Add calendar…",L"Reconnect…",L"Account details…",L"Disconnect account…"},L"");
    if(busy||closing)return;
    if(action==0){choices.clear();sync(g?Google:Apple,{},L"",true);}
    if(action==1)connectAccount(g);
    if(action==2)showError((a.email.empty()?Str(g?L"Google":L"iCloud"):a.email)+L"\n"+a.state()+L"\nLast sync  "+(lastSync[g].empty()?Str(L"Never"):lastSync[g]));
    if(action==3)disconnectAccount(g);
}
}