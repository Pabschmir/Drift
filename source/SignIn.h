#pragma once
// Only Windows can determine effective package startup state. An unpackaged
// Run command is evidence of registration, never proof it ran at sign-in.
namespace preferencesWindow {void paint();}
namespace signIn {
using Task=winrt::Windows::ApplicationModel::StartupTask;
using State=winrt::Windows::ApplicationModel::StartupTaskState;
constexpr PCWSTR key=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
struct Registration {
    Str value;
    LONG error=0;
    bool exists=false;
};
Registration readRun(){
    wchar_t buf[4096]{};DWORD bytes=sizeof(buf);
    LONG rc=RegGetValueW(HKEY_CURRENT_USER,key,L"Drift",RRF_RT_REG_SZ,nullptr,buf,&bytes);
    if(rc==ERROR_FILE_NOT_FOUND||rc==ERROR_PATH_NOT_FOUND)return {};
    if(rc||bytes!=(wcslen(buf)+1)*sizeof(wchar_t))return {{},rc?rc:ERROR_INVALID_DATA,false};
    return {buf,0,true};
}
enum class Kind { Missing, Current, Legacy, Conflict, Invalid };
Kind classify(const Registration& r,const Str& path,const Str& activation,bool identity){
    if(r.error)return Kind::Invalid;
    if(!r.exists)return Kind::Missing;
    Str quoted=L"\""+path+L"\"";
    auto equal=[&](const Str& v){return !v.empty()&&!_wcsicmp(v.c_str(),r.value.c_str());};
    if(equal(quoted+L" --startup")||equal(quoted)||(path.find(L' ')==Str::npos&&equal(path)))
        return identity?Kind::Legacy:Kind::Current;
    if(identity&&equal(activation))return Kind::Legacy;
    return Kind::Conflict;
}
Str legacyTarget(){
    UINT32 n=512;wchar_t id[512]{};
    auto get=reinterpret_cast<LONG(WINAPI*)(UINT32*,PWSTR)>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"GetCurrentApplicationUserModelId"));
    if(!get||get(&n,id)!=ERROR_SUCCESS||!*id)return {};
    return L"explorer.exe shell:AppsFolder\\"+Str(id);
}
Str command(const Str& path){return L"\""+path+L"\" --startup";}
bool effective(State v){return v==State::Enabled||v==State::EnabledByPolicy;}
bool editable(State v){return v==State::Disabled||v==State::Enabled;}
bool busy=false,on=false,known=false,packaged=false;
Str status=L"Check Windows";
void show(const Str& text,bool enabled=false,bool confirmed=false){
    busy=false;status=text;on=enabled;known=confirmed;
    if(!closing)preferencesWindow::paint();
}
void fail(LONG code){
    shellStage("startup.registration.failed",DWORD(code));
    show(L"Check installation");
}
void guide(){
    if((INT_PTR)ShellExecuteW(nullptr,L"open",L"ms-settings:startupapps",nullptr,nullptr,SW_SHOWNORMAL)<=32)
        MessageBoxW(bar,L"Open Windows Settings → Apps → Startup to check Drift.",L"Drift",MB_OK);
}
bool removeOwned(const Registration& before){
    auto current=readRun();
    if(!current.exists||current.error||before.value!=current.value){fail(ERROR_RETRY);return false;}
    LONG rc=RegDeleteKeyValueW(HKEY_CURRENT_USER,key,L"Drift");
    auto after=readRun();
    if(rc||after.error||after.exists){fail(rc?rc:ERROR_WRITE_FAULT);return false;}
    return true;
}
void inspect(bool change=false);
void finishPackage(Task task,bool change){
    if(closing)return;
    try{
        auto state=task.State();
        auto run=readRun();
        auto kind=classify(run,appPath(),legacyTarget(),true);
        bool enabled=effective(state);
        shellStage("startup.package.state",DWORD(state));
        if(kind==Kind::Legacy){
            if(change&&MessageBoxW(bar,L"Remove this installation’s old Run entry? This does not change the Windows startup task. Check Windows Startup apps before enabling it.",L"Drift",MB_YESNO|MB_DEFBUTTON2)==IDYES){
                if(!removeOwned(run))return;
                busy=false;inspect();return;
            }
            show(enabled?L"Duplicate · review":L"Legacy · review",enabled);return;
        }
        if(kind!=Kind::Missing){
            show(kind==Kind::Conflict?L"Other copy detected":L"Run entry unreadable",enabled);
            if(change)guide();
            return;
        }
        if(!editable(state)){
            show(state==State::DisabledByUser?L"Off in Windows":enabled?L"On by policy":L"Blocked by policy",enabled,true);
            if(change)guide();
            return;
        }
        if(!change){show(enabled?L"On":L"Off",enabled,true);return;}
        if(enabled){task.Disable();if(effective(task.State())){fail(ERROR_ACCESS_DENIED);return;}
            finishPackage(task,false);return;}
        // Begin the user-initiated request on the UI thread. Never block its apartment.
        task.RequestEnableAsync().Completed([to=bar,task](auto const& op,auto){
            post(to,[op,task]{
                if(closing)return;
                try{op.GetResults();finishPackage(task,false);}
                catch(const winrt::hresult_error& e){fail(e.code().value);}
            });
        });
    }catch(const winrt::hresult_error& e){fail(e.code().value);}
}
void inspect(bool change){
    if(test||closing||busy)return;
    packaged=hasIdentity();
    if(packaged){
        busy=true;status=L"Checking…";known=false;
        try{
            Task::GetAsync(L"DriftSignIn").Completed([to=bar,change](auto const& op,auto){
                post(to,[op,change]{
                    if(closing)return;
                    try{
                        auto task=op.GetResults();
                        if(task){finishPackage(task,change);return;}
                        fail(ERROR_NOT_FOUND);
                    }catch(const winrt::hresult_error& e){fail(e.code().value);}
                    if(change)MessageBoxW(bar,L"This package has no accessible DriftSignIn task. Check Windows Startup apps and update the registered package. No alternate entry was created.",L"Drift",MB_OK);
                });
            });
        }catch(const winrt::hresult_error& e){fail(e.code().value);}
        return;
    }
    auto reg=readRun();auto path=appPath();auto target=command(path);
    auto kind=classify(reg,path,{},false);
    if(kind==Kind::Invalid){fail(reg.error);if(change)guide();return;}
    if(kind==Kind::Conflict){
        show(L"Other copy detected");
        if(change)MessageBoxW(bar,L"Another Drift Run command exists. Check Startup apps and disable startup in the other copy before registering this copy. No entry was changed.",L"Drift",MB_OK);
        return;
    }
    if(change){
        if(kind==Kind::Current){
            if(!removeOwned(reg))return;
        }else{
            if(target.size()>260||path.empty()){show(L"Path too long");return;}
            auto check=readRun();
            if(check.exists||check.error){fail(ERROR_RETRY);return;}
            LONG rc=RegSetKeyValueW(HKEY_CURRENT_USER,key,L"Drift",REG_SZ,target.c_str(),DWORD((target.size()+1)*sizeof(wchar_t)));
            auto after=readRun();
            if(rc||after.error||after.value!=target){fail(rc?rc:ERROR_WRITE_FAULT);return;}
        }
        inspect();return;
    }
    on=kind==Kind::Current;known=true;status=on?L"Registered · check":L"Unregistered";
}
}
