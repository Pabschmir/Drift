#pragma once
namespace desk {
namespace h=launcher::hub;
Str clean(Str s){
    auto i=s.find_first_not_of(L" \t\r\n");
    return i==Str::npos?Str{}:s.substr(i,s.find_last_not_of(L" \t\r\n")-i+1);
}
bool fuzzy(Str name,Str key){
    if(name.find(key)!=Str::npos)return true;
    if(key.size()<3||key.size()>48)return false;
    size_t i=0;
    for(auto c:name)if(c==key[i]&&++i==key.size())return true;
    for(size_t j=1;j<key.size();j++){
        swap(key[j-1],key[j]);if(name.starts_with(key))return true;swap(key[j-1],key[j]);
    }
    return false;
}
using Action=function<void()>;
using Rule=pair<Str,vector<Str>>;
void apply(){
    opt.profile(true);plusui::settingsIO(true);syncGlass();drawBar();rebuild(true);
}
bool step(Str s,bool execute){
    auto pos=s.find(L' ');if(pos==Str::npos)return false;
    Str cmd=lower(s.substr(0,pos)),arg=clean(s.substr(pos+1)),key=lower(arg);
    if(arg.empty())return false;
    if(cmd==L"terminal"){if(execute)terminal(arg);return true;}
    if(cmd==L"open"){if(execute)run(expandPath(arg.c_str()));return true;}
    if(cmd==L"output"){
        if(!execute)return true;
        enumeratePorts();
        for(auto& p:ports[0])if(lower(p.name).find(key)!=Str::npos&&setDefaultPort(0,p.id)){bindOutput();drawBar();return true;}
        return false;
    }
    if(cmd==L"profile"){
        for(int i=0;i<int(appearance::profileNames.size());i++)if(lower(appearance::profileNames[i])==key){
            if(execute)appearance::switchProfile(i);return true;
        }
        return false;
    }
    if(cmd==L"bar"){
        for(int i=0;i<int(plusui::barStyles.size());i++)if(lower(plusui::barStyles[i])==key){
            if(execute){plusui::island=i;plusui::settingsIO(true);position();}return true;
        }
    }
    if(cmd==L"theme"){
        for(int i=0;i<int(appearance::themes.size());i++)if(lower(appearance::themes[i])==key){
            if(execute){appearance::preset(i);apply();}return true;
        }
    }
    if(cmd==L"opacity"&&key.size()<=3&&key.find_first_not_of(L"0123456789")==Str::npos&&stoi(key)<=100){
        if(execute){opt.opacity=stoi(key);apply();}return true;
    }
    if(cmd==L"dnd"&&(key==L"on"||key==L"off")){
        if(execute){opt.quiet=key==L"on";apply();}return true;
    }
    if(cmd==L"show"||cmd==L"hide")for(int i:opt.widgets.order)if(lower(ui::labels[i])==key){
        if(execute){opt.widgets.move(i,cmd==L"show"?3:0);apply();}return true;
    }
    return false;
}
bool parseRules(Str data,vector<Rule>& out){
    wistringstream in(data);Str line;
    while(getline(in,line)){
        line=clean(line);if(line.empty()||line[0]==L';')continue;
        auto eq=line.find(L'=');
        auto name=clean(line.substr(0,eq));
        if(eq==Str::npos||name.empty()||name.size()>60||out.size()>=100)return false;
        for(auto& rule:out)if(lower(rule.first)==lower(name))return false;
        vector<Str> steps;line.erase(0,eq+1);
        for(;;){
            auto end=line.find(L" | ");Str part=clean(line.substr(0,end));
            if((end!=Str::npos&&lower(part).starts_with(L"terminal "))||!step(part,false)||steps.size()>=32)return false;
            steps.push_back(part);
            if(end==Str::npos)break;
            line.erase(0,end+3);
        }
        out.emplace_back(name,steps);
    }
    return true;
}
bool validateRules(Str data){vector<Rule> v;return parseRules(data,v);}
// Lazily index settings and command files once per launcher session.
optional<vector<Rule>> cachedRules;
vector<pair<Str,Str>> settingNames;
void resetIndex(){cachedRules.reset();settingNames.clear();}
const vector<Rule>& commands(){
    if(!cachedRules){
        cachedRules.emplace();
        if(!test&&!parseRules(readRules(),*cachedRules))cachedRules->clear();
    }
    return *cachedRules;
}
void suggest(const Rule& r){
    h::add(r.first,r.second.front()+(r.second.size()>1?L"  +"+to_wstring(r.second.size()-1):Str{}),[steps=r.second]{
        if(steps.size()>1||!lower(steps.front()).starts_with(L"terminal "))hidePanel();
        for(auto& s:steps)if(!step(s,true)){utility::tell(L"Workflow stopped at "+s);break;}
    });
}
struct Control{Str title,detail;Action invoke;};
vector<Control>& registry(){static vector<Control> all;return all;}
void registerAction(Str title,Str detail,Action fn){registry().push_back({title,detail,fn});}
void setup(){
    registerAction(L"Desktop widgets",L"Place widgets and edit the grid",[]{floating::manage();});
    registerAction(L"Workspace sessions",L"Save or restore windows",[]{workspace::manage();});
    registerAction(L"Control Center",L"Audio, display and quick controls",[]{showPanel(CENTER);});
    registerAction(L"Terminal",L"Open your default shell",[]{terminal();});
    registerAction(L"Commands & aliases",L"Edit local workflows",[]{manage();});
    registerAction(L"Favorites",L"File stash",[]{h::set(L">stash");});
    registerAction(L"Clipboard",L"Browse by category",[]{h::set(L"~");});
    registerAction(L"Switch windows",L"Search running apps",[]{switcher();});
}
void openSuggestion(Str query){h::set(query);}
void enrich(Str key){
    using namespace launcher;
    auto addResult=[&](Str name,Str target){
        if(picks.size()>=2||!fuzzy(lower(name),key))return;
        picks.push_back(int(suggestions.size()));suggestions.push_back({name,target,5});
    };
    for(auto& item:registry())addResult(item.title,L":"+item.title);
    for(auto& item:h::commands)addResult(item.name,L">"+Str(item.example));
    for(auto& item:commands())addResult(item.first,L":"+item.first);
    if(picks.size()>=2)return;
    if(settingNames.empty()){
        int saved=page;auto savedRows=std::move(::rows);
        for(int id:navOrder){
            page=id;buildRows();
            for(auto& row : ::rows)if(row.id)settingNames.emplace_back(lower(row.title),row.title);
        }
        page=saved;::rows=std::move(savedRows);
    }
    for(auto& [folded,name]:settingNames){
        if(folded.find(key)!=Str::npos)addResult(name,L":"+name);
        if(picks.size()>=2)break;
    }
}
void controls(Str key){
    key=lower(clean(key));h::begin();
    for(auto& r:commands())if(fuzzy(lower(r.first),key))suggest(r);
    auto offer=[&](Str name,Str hint,Action fn){if(fuzzy(lower(name),key))h::add(name,hint,fn);};
    for(auto& cmd:h::commands)offer(cmd.name,cmd.description,[s=Str(cmd.example)]{h::set(L">"+s);});
    for(auto& r:registry())offer(r.title,r.detail,r.invoke);
    auto direct=[&](Str title){offer(title,L"Apply now",[title]{hidePanel();step(title,true);});};
    if(key.starts_with(L"opacity ")&&step(key,false))direct(key);
    for(auto& style:plusui::barStyles)direct(L"Bar "+style);
    for(auto& theme:appearance::themes)direct(L"Theme "+theme);
    for(auto& profile:appearance::profileNames)direct(L"Profile "+profile);
    direct(L"DND on");direct(L"DND off");
    for(int i:opt.widgets.order)offer(Str(opt.widgets.zone[i]?L"Hide ":L"Show ")+ui::labels[i]+L" · Widgets",L"Top bar",[i]{
        hidePanel();opt.widgets.move(i,opt.widgets.zone[i]?0:3);apply();
    });
    for(auto& t:tray)if(!t.path.empty())offer(L"Tray · "+t.name,pinnedTray(t.path)?L"Unpin":L"Pin",[path=t.path]{hidePanel();pinTray(path);drawBar();});
    auto old=std::move(::rows);int saved=page;
    for(int target:navOrder){
        page=target;buildRows();
        for(int i=0;i<int(::rows.size());i++){
            auto r=::rows[i];if(!r.id||!fuzzy(lower(Str(pages[target])+L" "+r.title),key))continue;
            h::add(r.title,Str(pages[target])+L" · "+(r.toggle?(r.on?L"Turn off":L"Turn on"):r.value),[target,i,r]{
                if(r.toggle){
                    page=target;buildRows();prefQuery.clear();pageScroll=i;
                    if(i<int(::rows.size())&&::rows[i].id==r.id){
                        settingsClick(590+prefsExtra(),rowTop+16);if(panel==START_APPS)hidePanel();return;
                    }
                }
                openPrefs(target);highlightRow=i;pageScroll=max(0,i-pageRows()/2);drawPanel();
            });
        }
    }
    page=saved;::rows=std::move(old);
    if(h::rows.empty())h::emojis(key);
    if(!key.empty())stable_sort(h::rows.begin(),h::rows.end(),[&](auto& a,auto& b){
        auto score=[&](Str s){s=lower(s);return s==key?0:s.starts_with(key)?1:s.find(key)!=Str::npos?2:3;};
        return score(a.title)<score(b.title);
    });
}
bool routeCustom(Str q){
    auto key=lower(q);
    if(key[0]==L':'){controls(q.substr(1));return true;}
    if(key==L">terminal"||key==L">term"||key.starts_with(L"> ")){
        Str cmd=key.starts_with(L"> ")?clean(q.substr(2)):Str{};
        auto verb=lower(cmd.substr(0,cmd.find(L' ')));
        if(verb==L"shutdown"||verb==L"restart")return false;
        h::begin();
        for(auto& r:commands())if(lower(r.first)==lower(cmd))suggest(r);
        h::add(cmd.empty()?L"Open terminal":cmd,L"Run in "+studioPrefs::shells[studioPrefs::shell],[cmd]{terminal(cmd);});
        return true;
    }
    return false;
}
void switcher(bool reverse){PostMessageW(bar,WM_APP+193,reverse,1);}
void folder(Str path){
    error_code ec;fs::path root(path);
    fs::directory_iterator it(root,ec);if(ec){utility::tell(L"Cannot read this folder.");return;}
    h::begin();
    if(root.has_parent_path())h::add(L"↑ Parent folder",root.wstring(),[root]{folder(root.parent_path().wstring());});
    for(;!ec&&it!=fs::directory_iterator()&&h::rows.size()<500;it.increment(ec)){
        auto f=it->path();Str full=f.wstring();
        h::add(f.filename().wstring(),L"Tab · File actions",[full]{if(GetFileAttributesW(full.c_str())&FILE_ATTRIBUTE_DIRECTORY)folder(full);else{launcher::recordFile(full);hidePanel();run(full);}},[full]{fileMenu(full);},full);
    }
    drawPanel();
}
void fileMenu(Str path,bool suggestion){
    fs::path file(path);error_code ec;bool dir=fs::is_directory(file,ec);
    auto parent=dir?file:file.parent_path();
    bool saved=find(plusui::stash.begin(),plusui::stash.end(),path)!=plusui::stash.end();
    vector<Str> actions={L"Open",L"Show in Explorer",dir?L"Browse in Drift":L"Preview",L"Rename…",L"Move to…",L"Copy to…",L"Copy path",L"Terminal here",L"Share…",saved?L"Unpin from stash":L"Pin to stash"};
    if(suggestion)actions.push_back(L"Remove from suggestions");
    auto ext=lower(file.extension().wstring());
    bool pdf=ext==L".pdf";
    int tool=int(actions.size());
    if(!dir&&(pdf||ext==L".png"||ext==L".jpg"||ext==L".jpeg"||ext==L".webp"))
        actions.push_back(pdf?L"Split or compress PDF…":L"Resize, compress or convert…");
    int n=launcher::choose(actions,L"",true);
    if(n==tool){
        everyday::open(pdf);auto it=sticky::windows.find(pdf?-4:-3);
        if(it!=sticky::windows.end())static_pointer_cast<everyday::FileTools>(it->second)->importFile(path);
        return;
    }
    if(n==10)launcher::dismiss(path);
    if(n==0){launcher::recordFile(path);hidePanel();run(path);}
    if(n==1)launcher::revealPath(path);
    if(n==2){if(dir)folder(path);else h::preview(path);}
    if(n==3){
        NameDialog d{file.filename().wstring(),true,L"Rename"};
        if(inputName(d)&&!d.text.empty()&&d.text.find_first_of(L"\\/:*?\"<>|")==Str::npos){
            if(!health::confirm(L"Rename this item?\n"+path+L"\nNew name: "+d.text))return;
            if(!MoveFileW(path.c_str(),(file.parent_path()/d.text).c_str()))utility::tell(L"Could not rename this item.");
            else folder(file.parent_path().wstring());
        }
    }
    if(n==4||n==5){
        wchar_t to[MAX_PATH+2]{};BROWSEINFOW b{};b.hwndOwner=pop;b.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;
        auto id=SHBrowseForFolderW(&b);if(!id)return;
        bool ok=SHGetPathFromIDListW(id,to);CoTaskMemFree(id);if(!ok)return;
        if(n==4&&!health::confirm(L"Move this item?\n"+path+L"\nDestination: "+to))return;
        path.push_back(0);SHFILEOPSTRUCTW op{};op.hwnd=pop;op.wFunc=n==4?FO_MOVE:FO_COPY;op.pFrom=path.c_str();op.pTo=to;op.fFlags=FOF_ALLOWUNDO;
        if(!SHFileOperationW(&op)&&!op.fAnyOperationsAborted)folder(file.parent_path().wstring());
    }
    if(n==6)picker::copy(path);
    if(n==7)terminal({},parent.wstring());
    if(n==8){if(INT_PTR(ShellExecuteW(pop,L"ModernSharing",path.c_str(),nullptr,nullptr,SW_SHOW))<=32)launcher::revealPath(path);}
    if(n==9){
        plusui::toggleStash(path);
        if(lower(launcher::query).starts_with(L">stash"))h::set(launcher::query);
    }
}
}