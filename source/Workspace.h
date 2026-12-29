#pragma once
namespace workspace {
struct Entry {
    Str path;bool folder=false;
    RECT rect{};int state=SW_SHOWNORMAL;
    HWND window=nullptr;
};
using List=vector<Entry>;
Str file(){return (fs::path(settings).parent_path()/L"Workspaces.json").wstring();}
using Array=sticky::json::JsonArray;
Array sessions(){
    auto s=localBytes(file(),2097152);
    if(s.empty()&&!PathFileExistsW(file().c_str()))return {};
    return Array::Parse(utf16(s));
}
void write(Array data){
    auto bytes=winrt::to_string(data.Stringify());
    if(bytes.size()>2097152||!recorder::saveFile(file(),bytes,true))utility::tell(L"Could not save workspace changes.");
}
map<HWND,Str> explorer(){
    map<HWND,Str> paths;
    Ptr<IShellWindows> shell;
    if(FAILED(CoCreateInstance(CLSID_ShellWindows,nullptr,CLSCTX_LOCAL_SERVER,IID_PPV_ARGS(&shell))))return paths;
    long count=0;shell->get_Count(&count);
    for(long i=0;i<count;i++){
        VARIANT index{};index.vt=VT_I4;index.lVal=i;
        Ptr<IDispatch> disp;Ptr<IWebBrowser2> browser;SHANDLE_PTR hwnd=0;BSTR url=nullptr;
        if(FAILED(shell->Item(index,&disp))||!disp||FAILED(disp.As(&browser))||FAILED(browser->get_HWND(&hwnd)))continue;
        if(SUCCEEDED(browser->get_LocationURL(&url))&&url){
            wchar_t path[4096]{};DWORD size=4096;
            if(Str(url).starts_with(L"file:")&&SUCCEEDED(PathCreateFromUrlW(url,path,&size,0))&&!PathIsUNCW(path))paths[(HWND)hwnd]=path;
            SysFreeString(url);
        }
    }
    return paths;
}
bool local(const Str& path){
    if(path.size()<4||!iswalpha(path[0])||path[1]!=L':'||path[2]!=L'\\'||path.find_first_of(L"\"\r\n")!=Str::npos||path.find(L':',2)!=Str::npos)return false;
    return GetDriveTypeW(path.substr(0,3).c_str())==DRIVE_FIXED;
}
List capture(){
    auto folders=explorer();List list;set<HWND> seen;
    for(auto& item:items)for(HWND w:item.windows){
        if(!w||!seen.insert(w).second||list.size()>=64)continue;
        DWORD pid=0;GetWindowThreadProcessId(w,&pid);
        if(!pid||pid==GetCurrentProcessId())continue;
        bool folder=folders.contains(w);
        auto path=folder?folders[w]:processPath(pid);
        if(!local(path))continue;
        Str exe=lower(PathFindFileNameW(path.c_str()));
        if(!folder&&(exe==L"explorer.exe"||exe==L"applicationframehost.exe"||!exe.ends_with(L".exe")))continue;
        WINDOWPLACEMENT p{sizeof(p)};
        if(GetWindowPlacement(w,&p))list.push_back({path,folder,p.rcNormalPosition,int(p.showCmd),w});
    }
    return list;
}
JObject encode(const Entry& e){
    JObject o;sticky::put(o,L"path",e.path);
    auto put=[&](PCWSTR name,int n){o.SetNamedValue(name,sticky::Val::CreateNumberValue(n));};
    put(L"folder",e.folder);put(L"x",e.rect.left);put(L"y",e.rect.top);
    put(L"width",e.rect.right-e.rect.left);put(L"height",e.rect.bottom-e.rect.top);put(L"state",e.state);
    return o;
}
Entry decode(JObject o){
    auto num=[&](PCWSTR key){return int(clamp(o.GetNamedNumber(key),-100000.,100000.));};
    int x=num(L"x"),y=num(L"y"),w=clamp(num(L"width"),100,32768),h=clamp(num(L"height"),60,32768);
    return {sticky::text(o,L"path"),num(L"folder")!=0,{x,y,x+w,y+h},num(L"state")};
}
void save()try{
    auto data=sessions();NameDialog d{L"Desktop "+to_wstring(data.Size()+1),true,L"Save workspace"};
    if(!inputName(d)||d.text.empty())return;
    for(auto x:data)if(lower(sticky::text(x.GetObject(),L"name"))==lower(d.text)){utility::tell(L"Choose a different workspace name.");return;}
    auto windows=capture();if(windows.empty()){utility::tell(L"No supported application windows to save.");return;}
    JObject entry;sticky::put(entry,L"name",d.text);
    entry.SetNamedValue(L"profile",sticky::Val::CreateNumberValue(appearance::current));
    Array list;for(auto& e:windows)list.Append(encode(e));entry.SetNamedValue(L"windows",list);
    data.Append(entry);write(data);
}catch(...){utility::tell(L"Could not read Workspaces.json. Existing sessions were left alone.");}
List waiting;
set<HWND> placed;
int tries=0;
struct Slide {HWND window;DWORD pid;RECT from;WINDOWPLACEMENT goal;double start;};
vector<Slide> slides;
void animate(bool finish=false){
    auto now=motion::nowMs();
    erase_if(slides,[&](Slide& s){
        DWORD pid=0;GetWindowThreadProcessId(s.window,&pid);
        if(pid!=s.pid||!pid)return true;
        float t=finish||!motion::enabled?0.f:clamp(1.f-float(now-s.start)/motion::scaledDuration(290),0.f,1.f);
        auto step=[&](LONG a,LONG b){return LONG(lround(b+(a-b)*t*t*t));};
        auto p=s.goal;auto& r=p.rcNormalPosition;
        r={step(s.from.left,r.left),step(s.from.top,r.top),step(s.from.right,r.right),step(s.from.bottom,r.bottom)};
        return !SetWindowPlacement(s.window,&p)||t<=0;
    });
    if(slides.empty())KillTimer(bar,124);
}
void positionWindows(List current){
    for(auto& w:current){
        if(placed.contains(w.window)||!IsWindow(w.window))continue;
        auto i=find_if(waiting.begin(),waiting.end(),[&](auto& e){return e.folder==w.folder&&!_wcsicmp(e.path.c_str(),w.path.c_str());});
        if(i==waiting.end())continue;
        WINDOWPLACEMENT p{sizeof(p)};
        p.flags=WPF_ASYNCWINDOWPLACEMENT;p.rcNormalPosition=i->rect;
        p.showCmd=i->state==SW_SHOWMAXIMIZED?SW_SHOWMAXIMIZED:i->state==SW_SHOWMINIMIZED?SW_SHOWMINNOACTIVE:SW_SHOWNOACTIVATE;
        DWORD pid=0;GetWindowThreadProcessId(w.window,&pid);
        bool glide=pid&&motion::enabled&&!plusui::conserve()&&p.showCmd==SW_SHOWNOACTIVATE&&
            w.state==SW_SHOWNORMAL&&!EqualRect(&w.rect,&i->rect)&&SetTimer(bar,124,16,nullptr);
        if(glide)slides.push_back({w.window,pid,w.rect,p,motion::nowMs()});
        if(glide||SetWindowPlacement(w.window,&p)){placed.insert(w.window);waiting.erase(i);}
    }
}
void tick(){
    if(!waiting.empty())positionWindows(capture());
    if(waiting.empty()||!--tries){
        KillTimer(bar,122);
        if(!waiting.empty())utility::tell(to_wstring(waiting.size())+L" windows could not be restored. Some apps reuse a single window.");
        waiting.clear();placed.clear();
    }
}
void selectSession(bool remove)try{
    auto data=sessions();vector<Str> choices;
    for(auto x:data)choices.push_back(sticky::text(x.GetObject(),L"name")+L"   ·   "+to_wstring(x.GetObject().GetNamedArray(L"windows").Size())+L" windows");
    if(choices.empty()){utility::tell(L"Save a session first with >workspace save.");return;}
    int n=choose(choices,L"");if(n<0)return;
    if(remove){
        if(MessageBoxW(pop,choices[n].c_str(),L"Remove saved workspace?",MB_YESNO|MB_DEFBUTTON2)==IDYES){data.RemoveAt(n);write(data);}return;
    }
    auto entry=data.GetObjectAt(n);List target;set<Str> launch;
    auto live=capture();
    for(auto row:entry.GetNamedArray(L"windows")){
        Entry e=decode(row.GetObject());
        if(!local(e.path)||target.size()>=64)continue;
        if(!e.folder&&!lower(e.path).ends_with(L".exe"))continue;
        target.push_back(e);
        if(none_of(live.begin(),live.end(),[&](auto& a){return !_wcsicmp(a.path.c_str(),e.path.c_str());}))launch.insert(e.path);
    }
    if(target.empty()){utility::tell(L"No supported windows in this session.");return;}
    Str message=L"Restore "+choices[n]+L" and its desktop profile?";
    if(!launch.empty()){message+=L"\n\nOpen these missing apps and folders?";for(auto& path:launch)message+=L"\n"+path;}
    if(MessageBoxW(pop,message.c_str(),L"Restore workspace",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
    hidePanel();
    int profile=int(clamp(entry.GetNamedNumber(L"profile",0),0.,4.));
    animate(true);appearance::switchProfile(profile);
    islandEvents::show(0xE8A7,sticky::text(entry,L"name"),L"Restoring workspace");
    waiting=std::move(target);placed.clear();positionWindows(live);
    for(auto& path:launch){
        auto attr=GetFileAttributesW(path.c_str());if(attr==INVALID_FILE_ATTRIBUTES)continue;
        bool folder=(attr&FILE_ATTRIBUTE_DIRECTORY)!=0;
        if(any_of(waiting.begin(),waiting.end(),[&](auto& e){return e.folder==folder&&e.path==path;}))run(path);
    }
    tries=10;SetTimer(bar,122,1100,nullptr);
}catch(...){utility::tell(L"Could not restore this workspace.");}
void restore(){selectSession(false);}
void manage(){
    int n=choose({L"Save current workspace…",L"Restore workspace…",L"Remove saved workspace…"},L"");
    if(n==0)save();else if(n>0)selectSession(n==2);
}
}