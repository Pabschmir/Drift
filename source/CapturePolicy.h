#pragma once
// Included in captureUI. Preferences are portable. Grants never travel in a profile.
int activation=0,gameVideo=0,delay=10,gate=0,sensitivity=-40,borderless=0,external=0,rate=30;
bool remembered=false,automatic=false;
vector<Str> included,excluded;
const vector<Str> triggers={L"Manual",L"When playing games",L"At sign-in"};
const vector<Str> sources={L"Entire display",L"Game window only"};
int captureChoice(const vector<Str>& choices,const Str& current){
    // Don't elide a consent prompt or make similar endpoint names indistinguishable.
    size_t longest=0;
    for(const auto& s:choices)longest=max(longest,s.size());
    return launcher::choose(choices,current,false,clamp(64+int(longest)*7,252,548));
}
Str grantKey(bool mic){
    return Str(L"Drift.Capture.")+(mic?L"Microphone.":L"Replay.")+displays::fingerprint(lower(appPath()));
}
Str grantValue(bool mic){
    if(mic)return L"Mic v1\n"+devices[1];
    Str scope=L"Replay v1\n"+to_wstring(activation)+L"\n"+screen+L"\n"+to_wstring(mode)+L"\n"+devices[0]+L"\n"+directory;
    scope+=voice?L"\nMic:"+devices[1]:L"\nNo mic";
    if(activation==1){
        // Earlier permissions covered foreground discovery only.
        scope+=L"\nEligible windows v2";
        scope+=detect?L"\nKnown":L"\nList";
        if(detect)scope+=L"\n"+lower(plusui::gamePath);
        for(auto& p:included)scope+=L"\n+"+p;
        for(auto& p:excluded)scope+=L"\n-"+p;
    }
    return scope;
}
// Store a fixed-size scope digest so long executable lists fit Credential Manager.
bool grantDigest(bool mic,array<BYTE,32>& digest){
    const auto value=grantValue(mic);
    DWORD n=DWORD(digest.size());
    return CryptHashCertificate2(L"SHA256",0,nullptr,reinterpret_cast<const BYTE*>(value.data()),
        DWORD(value.size()*sizeof(wchar_t)),digest.data(),&n)&&n==digest.size();
}
bool granted(bool mic){
    if(test||health::safe)return false;
    PCREDENTIALW entry=nullptr;
    if(!CredReadW(grantKey(mic).c_str(),CRED_TYPE_GENERIC,0,&entry))return false;
    array<BYTE,32> digest{};
    bool ok=grantDigest(mic,digest)&&entry->CredentialBlobSize==digest.size()&&!memcmp(entry->CredentialBlob,digest.data(),digest.size());
    CredFree(entry);return ok;
}
bool permit(bool mic,bool save){
    if(test||health::safe)return false;
    auto name=grantKey(mic);
    if(!save)return CredDeleteW(name.c_str(),CRED_TYPE_GENERIC,0)||GetLastError()==ERROR_NOT_FOUND;
    CREDENTIALW entry{};
    entry.Type=CRED_TYPE_GENERIC;entry.TargetName=name.data();entry.Persist=CRED_PERSIST_LOCAL_MACHINE;
    array<BYTE,32> digest{};
    if(!grantDigest(mic,digest))return false;
    entry.CredentialBlob=digest.data();
    entry.CredentialBlobSize=DWORD(digest.size());
    return entry.CredentialBlobSize<=CRED_MAX_CREDENTIAL_BLOB_SIZE&&CredWriteW(&entry,0)&&granted(mic);
}
bool eligibleApp(const Str& path){
    auto v=lower(path);
    if(!v.ends_with(L".exe")||find(excluded.begin(),excluded.end(),v)!=excluded.end())return false;
    return find(included.begin(),included.end(),v)!=included.end()||(detect&&gameApp(path));
}
ULONGLONG born(DWORD pid){
    auto process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    FILETIME start{},end{},kernel{},user{};
    if(!process)return 0;
    bool ok=GetProcessTimes(process,&start,&end,&kernel,&user)!=FALSE;
    CloseHandle(process);
    return ok?(ULONGLONG(start.dwHighDateTime)<<32)|start.dwLowDateTime:0;
}
struct Game {
    HWND window{};DWORD pid{};Str path;ULONGLONG birth{};
    bool same(const Game& other)const{
        return pid&&pid==other.pid&&birth==other.birth&&path==other.path;
    }
    bool valid()const{
        DWORD current=0;
        return window&&IsWindowVisible(window)&&GetWindowThreadProcessId(window,&current)&&current==pid&&birth&&birth==born(pid)&&processPath(pid)==path&&eligibleApp(path);
    }
};
Game inspectGame(HWND w){
    DWORD pid=0,cloaked=0;RECT r{};
    if(!w||!GetWindowThreadProcessId(w,&pid)||pid==GetCurrentProcessId()||w==GetShellWindow()||
       IsIconic(w)||!IsWindowVisible(w)||!GetClientRect(w,&r)||r.right<64||r.bottom<64||
       (GetWindowLongPtrW(w,GWL_EXSTYLE)&WS_EX_TOOLWINDOW))return {};
    if(SUCCEEDED(DwmGetWindowAttribute(w,DWMWA_CLOAKED,&cloaked,sizeof cloaked))&&cloaked)return {};
    auto path=processPath(pid);
    if(!eligibleApp(path))return {};
    Game game{w,pid,path,born(pid)};
    return game.valid()?game:Game{};
}
Game blockedGame;
Game runningGame(HMONITOR monitor=nullptr,bool skipStopped=false){
    struct Lookup{HMONITOR monitor;Game found;bool skip;}lookup{monitor,{},skipStopped};
    if(!test)EnumWindows([](HWND w,LPARAM l)->BOOL{
        auto& data=*reinterpret_cast<Lookup*>(l);
        if(data.monitor&&MonitorFromWindow(w,MONITOR_DEFAULTTONULL)!=data.monitor)return TRUE;
        data.found=inspectGame(w);
        if(data.skip&&data.found.same(blockedGame))data.found={};
        return data.found.window==nullptr;
    },LPARAM(&lookup));
    return lookup.found;
}
bool gameAuto(){return activation==1&&automatic;}
void disableAutomatic();
void checkScope();
void setBorder(bool on);
bool borderAllowed();
void syncBadge();
void placeBadge(int n);
Str badgeLabel();
void stopPreview();
void reconcileAudio();
void autoTick();
void atSignIn();
