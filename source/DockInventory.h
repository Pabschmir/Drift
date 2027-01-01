#pragma once
namespace outputs {
struct Location {HMONITOR output{};DWORD pid=0;};
map<HWND,Location> locations;
vector<Item> inventory;
vector<Str> sharedOrder;
map<Str,Art> art;
bool customIcon(Paint& p,const Str& path){
    auto& icons=overrides();
    auto i=icons.find(path);
    if(i==icons.end()||i->second.empty()||PathIsUNCW(i->second.c_str()))return false;
    auto& file=i->second;
    if(!art.contains(file))art[file]=readStartArt(file);
    return art.at(file)&&paintLogo(p,art.at(file),2,2,60);
}
void scan(){
    vector<Item> next;
    EnumWindows(collect,reinterpret_cast<LPARAM>(&next));
    map<HWND,Location> live;
    for(const auto& app:next)for(HWND w:app.windows){
        DWORD pid=0;GetWindowThreadProcessId(w,&pid);
        HMONITOR output=MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST);
        if(IsIconic(w)){
            auto last=locations.find(w);
            if(last!=locations.end()&&last->second.pid==pid){
                MONITORINFO info{sizeof info};
                if(GetMonitorInfoW(last->second.output,&info))output=last->second.output;
            }
        }
        live[w]={output,pid};
    }
    inventory.swap(next);locations.swap(live);
}
bool filtered(){return local()||(separate()&&current->running==Here);}
bool allowed(HWND w){
    if(!filtered())return true;
    auto i=locations.find(w);
    if(i==locations.end()||i->second.output!=monitor())return false;
    if(!IsIconic(w)&&MonitorFromWindow(w,MONITOR_DEFAULTTONULL)!=monitor())return false;
    DWORD pid=0;
    return GetWindowThreadProcessId(w,&pid)&&pid==i->second.pid;
}
void append(vector<Item>& list){
    bool onlyPins=separate()&&current->running==Pins;
    HMONITOR screen=filtered()?monitor():nullptr;
    for(auto& app:inventory){
        if(onlyPins&&none_of(list.begin(),list.end(),[&](auto& a){return a.kind==APP&&a.key==app.key;}))continue;
        for(HWND w:app.windows){
            auto i=locations.find(w);
            if(screen&&(i==locations.end()||i->second.output!=screen))continue;
            addDockApp(list,app.path,app.key,w);
        }
    }
}
size_t rank(const vector<Item>& old,const Item& item){
    if(!separate()&&!local()){
        auto pos=find(sharedOrder.begin(),sharedOrder.end(),item.key);
        if(pos!=sharedOrder.end())return size_t(pos-sharedOrder.begin());
        if(extra())return sharedOrder.size()+dockOrder(::items,item);
    }
    return sharedOrder.size()+dockOrder(old,item);
}
void rememberOrder(){
    if(local()||separate())return;
    sharedOrder.clear();
    for(auto& app:items)if(app.kind==APP&&!app.pinned)sharedOrder.push_back(app.key);
    changed();
}
}
