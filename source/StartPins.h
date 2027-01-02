#pragma once
// Home pins are independent of shell folders and the dock.
vector<Entry> pinned;
vector<Str> categories={L"Home",L"Browser",L"AI",L"Work",L"Social",L"Media",L"Games",L"Tools",L"Productivity"};
int category=0;
Str rootFor(int i){return i?L"@"+to_wstring(i)+L"/":Str{};}
Str currentParent(){return pinFolder.empty()?rootFor(category):pinFolder;}
int categoryTop(){return gridY()-(width()<700?67:35);}
int categoryWidth(int id){
    int count=int(categories.size());
    return (width()-36)/(width()<700?(id<5?min(5,count):max(1,count-5)):count);
}
int categoryAt(int x,int y){
    int dy=y-categoryTop();
    if(!style13::applications||!home()||dy<0||dy>=(width()<700?62:30)||x<18||x>=width()-18)return -1;
    int first=dy>=32?5:0;
    int page=first+(x-18)/categoryWidth(first);
    return page<int(categories.size())&&(width()>=700||first||page<5)?page:-1;
}
#include "StartMenu.h"
Str pagePrompt(Str existing);
void savePages(){
    if(test)return;
    for(int i=1;i<int(categories.size());++i)WritePrivateProfileStringW(L"StartPages",to_wstring(i).c_str(),categories[i].c_str(),settings.c_str());
    WritePrivateProfileStringW(L"StartPages",L"Count",to_wstring(categories.size()).c_str(),settings.c_str());
}
void removePage(int page){
    if(page<=0||page>=int(categories.size()))return;
    auto root=rootFor(page);
    set<Str> homeApps;
    for(auto& entry:pinned)if(entry.parent.empty()&&!entry.folder)homeApps.insert(entry.target);
    erase_if(pinned,[&](auto& entry){return entry.parent==root&&!entry.folder&&homeApps.contains(entry.target);});
    for(auto& entry:pinned)for(int i=page;i<int(categories.size());++i){
        auto prefix=rootFor(i);
        if(entry.parent.starts_with(prefix)){entry.parent.replace(0,prefix.size(),rootFor(i==page?0:i-1));break;}
    }
    categories.erase(categories.begin()+page);category=0;pinFolder.clear();savePages();
}
bool showingPins(){return !searching()&&(home()||!pinFolder.empty());}
vector<Entry>& listing(){return showingPins()?pinned:apps;}
Str userLabel(){
    wchar_t user[260]{};DWORD len=260;
    return GetUserNameW(user,&len)?Str(user):L"Windows account";
}
Str account;
Str folderPrompt(Str existing);
void filter();
Str pinTarget(const Entry& a){
    if(!a.target.empty())return a.target;
    PWSTR path=nullptr;
    if(!a.item||FAILED(SHGetNameFromIDList(a.item.get(),SIGDN_DESKTOPABSOLUTEPARSING,&path))||!path)return {};
    Str result=path;CoTaskMemFree(path);
    if(result.find(L"\\")==Str::npos&&result.find(L":")==Str::npos)result=L"shell:AppsFolder\\"+result;
    return result;
}
bool pinExists(const Str& path){
    Str root=rootFor(category);
    return any_of(pinned.begin(),pinned.end(),[&](auto& a){return !a.folder&&a.target==path&&(root.empty()?!a.parent.starts_with(L"@"):a.parent.starts_with(root));});
}
void storePins(const Str& file){
    Str block;
    auto save=[&](Str key,Str value){block+=key+L"="+value;block.push_back(0);};
    int i=0;
    for(auto& a:pinned){
        Str n=to_wstring(i++);
        save(L"Name"+n,a.name);save(L"Parent"+n,a.parent);save(L"Target"+n,a.folder?L"-":a.target);
    }
    save(L"Count",to_wstring(i));
    if(block.size()<32766&&WritePrivateProfileSectionW(L"StartPins",block.c_str(),file.c_str()))return;
    for(auto p=block.c_str();*p;p+=wcslen(p)+1){
        Str row=p;auto eq=row.find(L"=");
        WritePrivateProfileStringW(L"StartPins",row.substr(0,eq).c_str(),p+eq+1,file.c_str());
    }
}
void savePins(){if(!test)storePins(settings);}
bool pinsRead=false;
void readPins(){
    if(test||pinsRead)return;
    pinsRead=true;account=userLabel();
    categories.resize(clamp(int(GetPrivateProfileIntW(L"StartPages",L"Count",9,settings.c_str())),1,9));
    for(int i=1;i<int(categories.size());i++){
        wchar_t name[80]{};
        GetPrivateProfileStringW(L"StartPages",to_wstring(i).c_str(),L"",name,80,settings.c_str());
        if(*name)categories[i]=name;
    }
    int count=clamp(int(GetPrivateProfileIntW(L"StartPins",L"Count",0,settings.c_str())),0,512);
    auto read=[](Str key){
        wchar_t value[4096]{};
        GetPrivateProfileStringW(L"StartPins",key.c_str(),L"",value,4096,settings.c_str());return Str(value);
    };
    for(int i=0;i<count;i++){
        auto n=to_wstring(i),name=read(L"Name"+n),target=read(L"Target"+n);
        if(name.empty()||target.empty())continue;
        pinned.push_back({name,lower(name),{},{},false,read(L"Parent"+n),target==L"-",target});
    }
}
void pinArt(){
    if(test)return;
    vector<Str> pending;
    for(auto& a:pinned)if(!a.folder&&!a.fetched){a.fetched=true;pending.push_back(a.target);}
    if(pending.empty())return;
    background([pending,to=bar,file=settings]{
        for(auto& path:pending){
            PIDLIST_ABSOLUTE raw=nullptr;
            auto target=path;
            if(appLaunch::local(path)&&!appLaunch::exists(path)){
                auto alternate=appLaunch::binding(file,path);
                if(!alternate.empty())target=alternate;
            }
            SHParseDisplayName(target.c_str(),nullptr,&raw,0,nullptr);
            Pidl id(raw,CoTaskMemFree);auto art=artwork(id);
            post(to,[path,id,art]{
                for(auto& a:pinned)if(a.target==path){a.item=id;a.image=art;}
                if(panel==START_APPS&&showingPins())queueSearchDraw();
            });
        }
    });
}
void changedPins(){
    savePins();pinArt();filter();drawPanel();
}
void pinApp(Entry a,Str parent={}){
    auto path=pinTarget(a);
    if(path.empty()||a.folder){utility::tell(L"This item could not be pinned.");return;}
    if(pinExists(path)){utility::tell(L"Already pinned to Start");return;}
    if(pinned.size()>=512){utility::tell(L"Start is full");return;}
    a.target=path;a.parent=parent.empty()?rootFor(category):parent;a.fetched=bool(a.image);
    pinned.push_back(a);changedPins();
}
bool validName(const Str& name,int except=-1){
    if(name.empty()||name.find_first_of(L"/\\\r\n@")!=Str::npos)return false;
    for(int i=0;i<int(pinned.size());i++)if(i!=except&&pinned[i].folder&&lower(pinned[i].name)==lower(name))return false;
    return true;
}
void newFolder(int rename=-1){
    if(rename<0&&pinned.size()>=512)return;
    auto name=folderPrompt(rename<0?L"":pinned[rename].name);
    if(name.empty())return;
    if(!validName(name,rename)){utility::tell(L"Choose a unique folder name without slashes.");return;}
    if(rename<0)pinned.push_back({name,lower(name),{},{},true,rootFor(category),true});
    else{
        for(auto& child:pinned)if(child.parent==pinned[rename].parent+pinned[rename].name+L"/")child.parent=pinned[rename].parent+name+L"/";
        pinned[rename].name=name;
    }
    changedPins();
}
void addMenu(){
    bool root=pinFolder.empty();
    vector<Str> options={L"Pin an app…",L"Choose an EXE or shortcut…"};
    if(root)options.push_back(L"New folder");
    if(root&&categories.size()<9)options.push_back(L"New page");
    int choice=choose(options,L"");
    if(choice==3){
        auto name=pagePrompt({});
        if(!name.empty()&&name.size()<=16){categories.push_back(name);category=int(categories.size())-1;savePages();changedPins();}
        return;
    }
    if(choice==2){newFolder();return;}
    if(choice==1){
        auto path=chooseFile(L"Pin to Start",L"Apps and shortcuts\0*.exe;*.lnk\0\0");
        if(path.empty())return;
        Str name=PathFindFileNameW(path.c_str());name=name.substr(0,name.find_last_of(L'.'));
        pinApp({name,lower(name),{},{},false,L"",false,path},pinFolder);return;
    }
    if(choice!=0)return;
    vector<Str> names;vector<Entry> optionsApps;
    for(auto& a:apps)if(!a.folder){names.push_back(a.name);optionsApps.push_back(a);}
    if(names.empty()){utility::tell(L"Applications are still loading");return;}
    int id=choose(names,L"");if(id>=0)pinApp(optionsApps[id],pinFolder);
}
void ungroup(int i){
    if(pinned[i].folder)for(auto& child:pinned)if(child.parent==pinned[i].parent+pinned[i].name+L"/")child.parent=pinned[i].parent;
    pinned.erase(pinned.begin()+i);
}
bool combine(int from,int to){
    if(from==to||min(from,to)<0||max(from,to)>=int(pinned.size())||pinned[from].folder)return false;
    if(pinned[to].folder){pinned[from].parent=pinned[to].parent+pinned[to].name+L"/";return true;}
    if(pinned.size()>=512)return false;
    Str name=L"Folder";for(int n=2;!validName(name);n++)name=L"Folder "+to_wstring(n);
    Str root=pinned[to].parent;
    pinned[from].parent=pinned[to].parent=root+name+L"/";
    pinned.insert(pinned.begin()+to,{name,lower(name),{},{},true,root,true});return true;
}
#include "PinMotion.h"
void pinMenu(int i){
    bool folder=pinned[i].folder;
    vector<Str> choices=folder?vector<Str>{L"Rename folder",L"Ungroup apps"}:vector<Str>{L"Unpin from Start"};
    vector<int> targets;
    if(!folder){
        if(!pinFolder.empty())choices.push_back(L"Move out of folder");
        else for(int j=0;j<int(pinned.size());j++)if(pinned[j].folder&&pinned[j].parent==rootFor(category)){
            targets.push_back(j);choices.push_back(L"Move to "+pinned[j].name);
        }
    }
    int move=int(choices.size());choices.push_back(L"Move to page…");
    if(!folder)choices.push_back(L"Edit icon…");
    int choice=choose(choices,L"");if(choice<0)return;
    if(!folder&&choice==move+1){iconManager::edit(pinned[i].target,pinned[i].name);return;}
    if(choice==move){
        int page=choose(categories,categories[category]);if(page<0)return;
        movePage(i,page);savePins();selectPage(page,i);return;
    }
    if(folder&&!choice){newFolder(i);return;}
    if(folder||choice==0){
        auto removed=pinned[i];
        if(!folder)plusui::push([removed,i]{
            if(none_of(pinned.begin(),pinned.end(),[&](auto& e){return e.target==removed.target&&e.parent==removed.parent;})){
                pinned.insert(pinned.begin()+min(i,int(pinned.size())),removed);changedPins();
            }
        });
        ungroup(i);
    }
    else if(!pinFolder.empty())pinned[i].parent=rootFor(category);
    else combine(i,targets[choice-1]);
    changedPins();
}

bool switchAllowed(){
    if(GetSystemMetrics(SM_REMOTESESSION))return false;
    DWORD session=0;
    if(!ProcessIdToSessionId(GetCurrentProcessId(),&session)||session!=WTSGetActiveConsoleSessionId())return false;
    DWORD hide=0,bytes=sizeof(hide);
    auto result=RegGetValueW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\System",
        L"HideFastUserSwitching",RRF_RT_REG_DWORD,nullptr,&hide,&bytes);
    return result==ERROR_FILE_NOT_FOUND||result==ERROR_PATH_NOT_FOUND||(result==ERROR_SUCCESS&&!hide);
}
vector<Str> accountActions(bool allowed){
    vector<Str> options{L"Account settings"};
    if(allowed)options.push_back(L"Switch user");
    options.push_back(L"Sign out");
    return options;
}
void profileMenu(){
    auto options=accountActions(switchAllowed());
    int choice=choose(options,L"");
    if(choice<0||test)return;
    if(!choice){hidePanel();run(L"ms-settings:yourinfo");return;}
    if(choice>=int(options.size()))return;
    if(options[choice]==L"Sign out"){powerMenu::execute(4);return;}
    if(options[choice]!=L"Switch user")return;
    hidePanel();
    // Disconnect only this local console session. Windows owns sign-in.
    if(switchAllowed()){
        if(auto dll=LoadLibraryExW(L"wtsapi32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32)){
            using Disconnect=BOOL(WINAPI*)(HANDLE,DWORD,BOOL);
            auto fn=reinterpret_cast<Disconnect>(GetProcAddress(dll,"WTSDisconnectSession"));
            bool ok=fn&&fn(nullptr,DWORD(-1),FALSE);
            FreeLibrary(dll);
            if(ok)return;
        }
    }
    utility::tell(L"Switch user is unavailable in this Windows session.");
}
void powerOptions(){
    if(test)return;
    vector<Str> entries;
    for(int i:powerMenu::order)entries.emplace_back(powerMenu::labels[i]);
    int choice=choose(entries,L"");
    if(choice>=0&&choice<int(size(powerMenu::order)))powerMenu::execute(powerMenu::order[choice]);
}
