#pragma once
// Inline Settings view. Row IDs address a frozen inventory until an explicit
// refresh or an edit. Keep shell icon extraction off the compositor thread.
namespace games {
constexpr int first=8200;
struct Entry {Str path,name,note,action;Art art;};
bool expanded=false,awaitingCatalog=false;
void refresh();
int backTab=0;
unsigned generation=0;
vector<Entry> items;
int addedEnd=0,detectedEnd=0;
bool has(const vector<Str>& list,const Str& path){return find(list.begin(),list.end(),path)!=list.end();}
void close(){
    expanded=awaitingCatalog=false;++generation;items.clear();
}
void collect(map<Str,Str>& catalog){
    for(auto& a:launcher::routes)if(a.available&&gameApp(a.exe))catalog[lower(a.exe)]=a.exe;
    for(auto& a:launcher::apps)if(gameApp(a.target))catalog[lower(a.target)]=a.target;
    if(!test)EnumWindows([](HWND w,LPARAM data)->BOOL{
        DWORD pid=0;
        if(IsWindowVisible(w)&&GetWindowThreadProcessId(w,&pid)&&pid!=GetCurrentProcessId()){
            auto path=processPath(pid);
            if(gameApp(path))(*reinterpret_cast<map<Str,Str>*>(data))[lower(path)]=path;
        }
        return TRUE;
    },LPARAM(&catalog));
}
void populate(const map<Str,Str>& catalog){
    items.clear();
    auto add=[&](Str path,Str status,Str action){
        auto it=catalog.find(path);
        auto full=fs::path(it==catalog.end()?path:it->second);
        auto name=dockName(full.wstring());
        if(name.empty())name=full.stem().wstring();
        if(!name.empty())name[0]=towupper(name[0]);
        items.push_back({path,name,status+L"  ·  "+full.wstring(),action,{}});
    };
    for(auto& p:included)add(p,has(excluded,p)?L"Excluded":detect&&gameApp(p)?L"Eligible by detection too":L"Eligible",L"Remove");
    addedEnd=int(items.size());
    for(auto& [path,raw]:catalog)if(!has(included,path)&&!has(excluded,path)&&path.ends_with(L".exe"))
        add(path,detect?L"Eligible":L"Detection off",detect?L"Exclude":L"Add");
    detectedEnd=int(items.size());
    for(auto& p:excluded)add(p,L"Excluded from game replay",L"Remove");
}
void poll(){
    if(expanded&&awaitingCatalog&&!launcher::loading&&prefQuery.empty()&&settingControl::pressed<0){
        awaitingCatalog=false;refresh();
    }
}
void refresh(){
    map<Str,Str> catalog;collect(catalog);populate(catalog);
    auto revision=++generation;
    settingsHover=highlightRow=settingControl::focus=-1;pageScroll=0;
    if(!test&&!items.empty()){
        // Only application artwork and existence are read in this worker.
        vector<Str> paths;
        for(auto& item:items)paths.push_back(item.path);
        background([paths=std::move(paths),revision,owner=bar]{
            vector<Art> images;
            vector<bool> missing;
            for(auto& path:paths){
                bool local=path.size()>3&&path[1]==L':'&&path[2]==L'\\'&&GetDriveTypeW(path.substr(0,3).c_str())==DRIVE_FIXED;
                error_code ec;bool absent=local&&!fs::is_regular_file(path,ec)&&!ec;
                if(ec==errc::no_such_file_or_directory)absent=true;
                missing.push_back(absent);
                images.push_back(local&&!absent?fitAppIcon(fileArt(path)):Art{});
            }
            post(owner,[revision,images=std::move(images),missing=std::move(missing)]{
                if(closing||!expanded||generation!=revision||images.size()!=items.size())return;
                for(size_t i=0;i<items.size();++i){
                    items[i].art=images[i];
                    if(missing[i])items[i].note=L"File missing  ·  "+items[i].path;
                }
                if(page==18&&preferencesWindow::visible())preferencesWindow::paint();
            });
        });
    }
    redraw();
}
void rescan(){
    if(!test)launcher::refreshCatalog();
    awaitingCatalog=!test&&launcher::loading;refresh();
}
void show(bool enable){
    if(enable){backTab=section;section=2;expanded=true;rescan();}
    else{close();section=backTab;pageScroll=0;settingsHover=highlightRow=settingControl::focus=-1;redraw();}
}
bool addPath(bool exclude,Str path){
    auto& list=exclude?excluded:included;
    path=lower(path);
    if(has(list,path))return false;
    if(!exclude&&has(excluded,path)){if(!test)utility::tell(L"Remove this app from Excluded applications first.");return false;}
    if(list.size()>=32||path.size()>1000||!path.ends_with(L".exe")){
        if(!test)utility::tell(L"Choose an installed executable. Each list holds 32 apps.");return false;
    }
    list.push_back(path);return true;
}
// Renegotiate only on scope expansion. A verified automatic permission is
// safe to narrow by removing a game or adding an exclusion.
void commit(bool narrower){
    if(narrower)permit(false,true);
    checkScope();prefs(true);refresh();
}
void browse(bool exclude){
    auto path=chooseFile(exclude?L"Exclude an application":L"Add a game",L"Application\0*.exe\0\0");
    if(path.empty())return;
    error_code ec;
    if(!fs::is_regular_file(path,ec)){utility::tell(L"Choose an installed application.");return;}
    bool narrow=exclude&&gameAuto()&&granted(false);
    if(addPath(exclude,path))commit(narrow);
}
bool entry(int id){return expanded&&id>=first&&id-first<int(items.size());}
void edit(int id){
    if(state.pending||!entry(id))return;
    int index=id-first;
    auto path=items[index].path;
    bool narrow=(index<addedEnd||(index<detectedEnd&&detect))&&gameAuto()&&granted(false);
    if(index<addedEnd)erase(included,path);
    else if(index>=detectedEnd)erase(excluded,path);
    else if(!addPath(detect,path))return;
    commit(narrow);
}
template<class Row,class Toggle> void rows(Row row,Toggle toggle){
    row(GameBack,L"Manage games",L"Back");
    toggle(AutoGames,L"Automatic game replay",gameAuto());
    toggle(Detect,L"Recognize installed games",detect);
    row(Include,L"Added games",L"Browse to add");
    auto group=[&](int begin,int end,PCWSTR empty){
        if(begin==end)row(0,empty,L"");
        for(int i=begin;i<end;i++)row(first+i,items[i].name,items[i].action);
    };
    group(0,addedEnd,L"No games added");
    row(RefreshGames,L"Detected games",L"Refresh");
    group(addedEnd,detectedEnd,awaitingCatalog?L"Looking for games…":L"No other games found");
    row(Exclude,L"Excluded applications",L"Browse to exclude");
    group(detectedEnd,int(items.size()),L"No applications excluded");
}
template<class Colors> bool paint(Paint& p,int id,int y,int extra,const Colors& c){
    if(!entry(id))return false;
    auto& e=items[id-first];
    if(!paintLogo(p,packs::lookup(e.path,e.name,e.art),210,y+6,29))p.glyph(0xE7FC,224,y+20,18,c.muted);
    p.text(e.name,248,y,275+extra,23,design::type::label,c.ink,false,true);
    p.text(e.note,248,y+22,275+extra,18,design::type::secondary,c.muted);
    p.box(533+extra,y+6,91,29,10,c.mark,c.hc?.04f:.14f);
    p.text(e.action,533+extra,y+6,91,29,design::type::label,c.ink,true);
    return true;
}
}
