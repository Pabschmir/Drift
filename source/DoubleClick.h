#pragma once
namespace doubleClick {
enum Action {Desktop,Icons,Next,Play,Previous,Mute,Start,Switch,Open,Manager,AutoHide,Align,Shortcut,View};
const vector<Str> names{
    L"Show desktop",L"Hide desktop icons",L"Media · Next track",L"Media · Play / pause",
    L"Media · Previous track",L"Mute system volume",L"Open Start menu",L"Switch virtual desktop",
    L"Open app, path or URL",L"Task Manager",L"Taskbar auto-hide",L"Taskbar alignment",
    L"Virtual key press",L"Win + Tab"
};
const vector<Str> directions{L"Next",L"Previous"};
int action=Desktop,direction=0;
Str target,shortcut;
constexpr PCWSTR section=L"DoubleClick";
int valid(int n){return n>=0&&n<int(names.size())?n:Desktop;}
void load(){
    auto get=[](PCWSTR k){wchar_t buf[2049]{};GetPrivateProfileStringW(section,k,L"",buf,size(buf),settings.c_str());return Str(buf);};
    action=valid(int(GetPrivateProfileIntW(section,L"Action",Desktop,settings.c_str())));
    direction=GetPrivateProfileIntW(section,L"Previous",0,settings.c_str())==1;
    target=get(L"Target");shortcut=get(L"Shortcut");
}
void save(){
    if(test)return;
    auto put=[](PCWSTR k,const Str& v){WritePrivateProfileStringW(section,k,v.c_str(),settings.c_str());};
    put(L"Previous",to_wstring(direction));put(L"Target",target);put(L"Shortcut",shortcut);put(L"Action",to_wstring(action));
}
vector<WORD> parse(Str text){
    text=lower(text);erase_if(text,[](auto c){return iswspace(c);});
    static const map<Str,WORD> keys={
        {L"ctrl",VK_CONTROL},{L"control",VK_CONTROL},{L"alt",VK_MENU},{L"shift",VK_SHIFT},{L"win",VK_LWIN},
        {L"space",VK_SPACE},{L"enter",VK_RETURN},{L"tab",VK_TAB},{L"esc",VK_ESCAPE},{L"escape",VK_ESCAPE},
        {L"backspace",VK_BACK},{L"delete",VK_DELETE},{L"del",VK_DELETE},{L"insert",VK_INSERT},{L"home",VK_HOME},
        {L"end",VK_END},{L"pgup",VK_PRIOR},{L"pgdn",VK_NEXT},{L"left",VK_LEFT},{L"right",VK_RIGHT},
        {L"up",VK_UP},{L"down",VK_DOWN},{L"printscreen",VK_SNAPSHOT},{L"pause",VK_PAUSE}
    };
    vector<WORD> out;
    for(;;){
        auto sep=text.find(L'+');Str token=text.substr(0,sep);WORD code=0;
        if(keys.contains(token))code=keys.at(token);
        else if(token.size()==1&&((token[0]>='a'&&token[0]<='z')||(token[0]>='0'&&token[0]<='9')))code=WORD(towupper(token[0]));
        else if(token.starts_with(L"f")&&token.size()<=3){
            int n=_wtoi(token.c_str()+1);if(n>=1&&n<=24&&token==L"f"+to_wstring(n))code=VK_F1+n-1;
        }else if(token.starts_with(L"0x")&&token.size()==4&&iswxdigit(token[2])&&iswxdigit(token[3])){
            auto n=wcstoul(token.c_str(),nullptr,16);if(n>=8&&n<255)code=WORD(n);
        }
        if(!code||find(out.begin(),out.end(),code)!=out.end())return {};
        bool mod=code==VK_LWIN||code==VK_CONTROL||code==VK_MENU||code==VK_SHIFT;
        if((sep!=Str::npos)!=mod)return {};
        out.push_back(code);
        if(sep==Str::npos)return out;
        text.erase(0,sep+1);
    }
}
void send(const vector<WORD>& keys){
    if(test||keys.empty())return;
    vector<INPUT> events;
    auto add=[&](WORD k,bool up){
        INPUT e{};e.type=INPUT_KEYBOARD;e.ki.wVk=k;
        bool ext=k==VK_LWIN||k==VK_RWIN||(k>=VK_PRIOR&&k<=VK_DOWN)||k==VK_INSERT||k==VK_DELETE||k==VK_SNAPSHOT||(k>=VK_VOLUME_MUTE&&k<=VK_MEDIA_PLAY_PAUSE);
        e.ki.dwFlags=(ext?KEYEVENTF_EXTENDEDKEY:0)|(up?KEYEVENTF_KEYUP:0);
        events.push_back(e);
    };
    for(auto k:keys)add(k,false);
    for(auto i=keys.rbegin();i!=keys.rend();++i)add(*i,true);
    if(SendInput(UINT(events.size()),events.data(),sizeof(INPUT))!=events.size())utility::tell(L"Windows could not send that shortcut.");
}
bool allowedTarget(const Str& path){
    auto s=lower(path);
    if(s.starts_with(L"https://")||s.starts_with(L"http://"))return s.find(L"://")+3<s.size()&&s.find_first_of(L" \r\n\t")==Str::npos;
    return !path.empty()&&!PathIsRelativeW(path.c_str())&&GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES;
}
bool configure(int next){
    if(next==Switch){
        int n=choose(directions,directions[direction]);if(n<0)return false;direction=n;
    }else if(next==Open){
        int n=choose({L"Choose an app or file…",L"Enter a path or URL…"},L"");if(n<0)return false;
        Str path;
        if(!n)path=chooseFile(L"Open on double-click",L"Applications and files\0*.*\0\0");
        else{
            NameDialog d{target,true,L"Full path or web URL"};if(!inputName(d))return false;
            path=d.text;
            if(path.size()>1&&path.front()=='"'&&path.back()=='"')path=path.substr(1,path.size()-2);
        }
        if(path.empty())return false;
        if(!allowedTarget(path)||path.size()>2048){utility::tell(L"Choose an existing file, folder or full HTTP or HTTPS URL.");return false;}
        target=path;
    }else if(next==Shortcut){
        NameDialog d{shortcut,true,L"Shortcut, e.g. Win+Shift+S"};
        if(!inputName(d))return false;
        if(parse(d.text).empty()){utility::tell(L"Try Ctrl+Alt+K, Win+Tab, F8 or a key code such as 0xB3.");return false;}
        shortcut=d.text;
    }
    action=next;save();return true;
}
void icons(){
    // Invoke Explorer's View > Show desktop icons command on its desktop view only.
    HWND view=nullptr;
    for(auto cls:{L"Progman",L"WorkerW"}){
        HWND owner=nullptr;
        while((owner=FindWindowExW(nullptr,owner,cls,nullptr))){
            view=FindWindowExW(owner,nullptr,L"SHELLDLL_DefView",nullptr);
            if(view)break;
        }
        if(view)break;
    }
    if(!view||!PostMessageW(view,WM_COMMAND,0x7402,0))utility::tell(L"Windows desktop view is unavailable.");
}
void align(){
    DWORD build=0,bytes=sizeof(build);wchar_t version[32]{};
    bytes=sizeof(version);
    if(RegGetValueW(HKEY_LOCAL_MACHINE,LR"(SOFTWARE\Microsoft\Windows NT\CurrentVersion)",L"CurrentBuildNumber",RRF_RT_REG_SZ,nullptr,version,&bytes)==ERROR_SUCCESS)build=_wtoi(version);
    if(build<22000){utility::tell(L"Taskbar alignment requires Windows 11.");return;}
    constexpr auto key=LR"(Software\Microsoft\Windows\CurrentVersion\Explorer\Advanced)";
    DWORD value=1;bytes=sizeof(value);
    auto err=RegGetValueW(HKEY_CURRENT_USER,key,L"TaskbarAl",RRF_RT_REG_DWORD,nullptr,&value,&bytes);
    if(err==ERROR_FILE_NOT_FOUND)value=1;
    else if(err!=ERROR_SUCCESS){utility::tell(L"Windows taskbar settings are unavailable.");return;}
    value=!value;
    if(RegSetKeyValueW(HKEY_CURRENT_USER,key,L"TaskbarAl",REG_DWORD,&value,sizeof(value))!=ERROR_SUCCESS){
        utility::tell(L"Windows blocked the taskbar alignment change.");return;
    }
    DWORD_PTR result{};
    if(auto task=explorerTaskbar())SendMessageTimeoutW(task,WM_SETTINGCHANGE,0,LPARAM(L"TraySettings"),SMTO_ABORTIFHUNG,400,&result);
    if(replaceBar)utility::tell(value?L"Windows taskbar · Center aligned":L"Windows taskbar · Left aligned");
}
void autoHide(){
    if(replaceBar){
        auto name=guardName(GetCurrentProcessId())+L".AutoHide";
        auto pref=OpenEventW(EVENT_MODIFY_STATE|SYNCHRONIZE,FALSE,name.c_str());
        if(!pref){utility::tell(L"Taskbar guard unavailable.");return;}
        bool on=WaitForSingleObject(pref,0)!=WAIT_OBJECT_0;
        if(on)SetEvent(pref);else ResetEvent(pref);
        CloseHandle(pref);
        utility::tell(on?L"Windows auto-hide will be on when Drift releases the taskbar.":L"Windows auto-hide will be off when Drift releases the taskbar.");
        return;
    }
    APPBARDATA ab{sizeof(ab)};ab.hWnd=explorerTaskbar();
    ab.lParam=SHAppBarMessage(ABM_GETSTATE,&ab)^ABS_AUTOHIDE;
    if(!ab.hWnd||!SHAppBarMessage(ABM_SETSTATE,&ab))utility::tell(L"Windows could not change taskbar auto-hide.");
}
void execute(){
    if(test||closing||inMenu)return;
    hidePanel();
    switch(action){
        case Icons:icons();break;
        case Next:syncTrack(3);break;
        case Play:syncTrack(2);break;
        case Previous:syncTrack(1);break;
        case Mute:send({VK_VOLUME_MUTE});break;
        case Start:send({VK_LWIN});break;
        case Switch:send({VK_LWIN,VK_CONTROL,WORD(direction?VK_LEFT:VK_RIGHT)});break;
        case Open:
            if(!allowedTarget(target)||INT_PTR(ShellExecuteW(nullptr,L"open",target.c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)
                utility::tell(L"Could not open the double-click target. Check Desktop bar settings.");
            break;
        case Manager:run(sysFile(L"Taskmgr.exe"));break;
        case AutoHide:autoHide();break;
        case Align:align();break;
        case Shortcut:send(parse(shortcut));break;
        case View:send({VK_LWIN,VK_TAB});break;
        default:sendKey('D',true);SetTimer(bar,3,170,nullptr);break;
    }
}
}
