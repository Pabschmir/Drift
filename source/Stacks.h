#pragma once
namespace stacks {
vector<Str> linkedItems;
unsigned serial=0;
bool loading=false;
bool linked(){return validGroup(activeFolder)&&!folders[activeFolder].linked.empty();}
auto& paths(){return linked()?linkedItems:folderApps();}
int mode(){return validGroup(activeFolder)?folders[activeFolder].view:0;}
int height(){
    int n=max(1,int(paths().size()));
    return 65+(mode()==0?78*((n+3)/4):n*34);
}
RECT cell(int i){
    if(!mode()){
        int x=12+80*(i%4),y=53+78*(i/4);return {x,y,x+80,y+78};
    }
    float t=(i+.5f)/max(1,int(paths().size()));
    int x=12+(mode()==2?int(55*t*t):0),y=53+i*34;
    return {x,y,x+(mode()==2?264:320),y+34};
}
void load(){
    unsigned id=++serial;linkedItems.clear();loading=linked();folderMenu=toolHover=-1;
    if(!loading||test)return;
    background([id,dir=folders[activeFolder].linked,to=bar]{
        vector<pair<ULONGLONG,Str>> latest;
        WIN32_FIND_DATAW f{};HANDLE h=FindFirstFileW((dir+L"\\*").c_str(),&f);
        if(h!=INVALID_HANDLE_VALUE){
            do{
                if(f.cFileName[0]==L'.'||(f.dwFileAttributes&(FILE_ATTRIBUTE_HIDDEN|FILE_ATTRIBUTE_SYSTEM)))continue;
                latest.emplace_back((ULONGLONG(f.ftLastWriteTime.dwHighDateTime)<<32)|f.ftLastWriteTime.dwLowDateTime,dir+L"\\"+f.cFileName);
                if(latest.size()>12)latest.erase(min_element(latest.begin(),latest.end()));
            }while(FindNextFileW(h,&f));FindClose(h);
        }
        sort(latest.rbegin(),latest.rend());
        post(to,[latest,id]{
            if(id!=serial||panel!=TOOLS)return;
            loading=false;for(auto& item:latest)linkedItems.push_back(item.second);drawPanel();
        });
    });
}
void options(){
    int k=activeFolder;
    vector<Str> choices{L"Grid",L"Compact list",L"Fan",L"Link folder…"};
    if(linked()){choices.push_back(L"Open folder");choices.push_back(L"Return to shortcuts");}
    int n=choose(choices,choices[mode()]);
    if(n<0||!validGroup(k))return;
    if(n<3)folders[k].view=n;
    if(n==3){
        BROWSEINFOW b{};b.hwndOwner=pop;b.lpszTitle=L"Show the 12 most recently modified items";b.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;
        inMenu=true;auto pid=SHBrowseForFolderW(&b);inMenu=false;
        if(!pid)return;
        wchar_t dir[MAX_PATH]{};bool ok=SHGetPathFromIDListW(pid,dir);CoTaskMemFree(pid);
        if(!ok)return;folders[k].linked=dir;
    }
    if(n==4){hidePanel();run(folders[k].linked);return;}
    if(n==5)folders[k].linked.clear();
    persist();load();drawPanel();
}
}
