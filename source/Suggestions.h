#pragma once
// Included inside launcher. No history database or profile is copied.
struct Suggestion {Str name,path;int kind;Art image;bool folder=false;Str shortcut;}; // 0 frequent, 1 last visited, 2 recent Windows item
vector<Suggestion> suggestions;
int tab=0;
unsigned generation=0;
Str shortAddress(Str url){
    size_t start=url.find(L"://");if(start!=Str::npos)url.erase(0,start+3);
    if(url.starts_with(L"www."))url.erase(0,4);
    auto end=url.find_first_of(L"?#");if(end!=Str::npos)url.resize(end);
    if(!url.empty()&&url.back()==L'/')url.pop_back();
    return url;
}
Str siteName(const Str& url){
    Str host=shortAddress(url);host=host.substr(0,host.find(L"/"));
    static const map<Str,Str> brands={{L"youtube",L"YouTube"},{L"chatgpt",L"ChatGPT"},{L"github",L"GitHub"},{L"openai",L"OpenAI"},{L"linkedin",L"LinkedIn"},{L"whatsapp",L"WhatsApp"},{L"tiktok",L"TikTok"},{L"reddit",L"Reddit"},{L"nexusmods",L"Nexus Mods"},{L"gmail",L"Gmail"}};
    Str label=host.substr(0,host.find(L"."));
    if(label==L"app"||label==L"open"||label==L"accounts"||label==L"www"||label==L"m"){
        auto dot=host.find(L".");if(dot!=Str::npos){label=host.substr(dot+1);label=label.substr(0,label.find(L"."));}
    }
    if(brands.contains(label))return brands.at(label);
    if(!label.empty())label[0]=towupper(label[0]);
    return label;
}
Str zenDatabase(){
    wchar_t base[MAX_PATH]{},sections[8192]{},value[4096]{};
    if(FAILED(SHGetFolderPathW(nullptr,CSIDL_APPDATA,nullptr,0,base)))return {};
    Str root=Str(base)+L"\\zen\\",ini=root+L"profiles.ini";
    GetPrivateProfileSectionNamesW(sections,8192,ini.c_str());
    for(auto prefix:{L"Install",L"Profile"})for(auto s=sections;*s;s+=wcslen(s)+1){
        if(!Str(s).starts_with(prefix))continue;
        bool install=Str(s).starts_with(L"Install");
        if(!install&&!GetPrivateProfileIntW(s,L"Default",0,ini.c_str()))continue;
        GetPrivateProfileStringW(s,install?L"Default":L"Path",L"",value,4096,ini.c_str());
        if(!*value||PathIsUNCW(value))continue;
        Str path=(PathIsRelativeW(value)?root:Str{})+value+L"\\places.sqlite";
        if(PathFileExistsW(path.c_str()))return path;
    }
    return {};
}
void zenSuggestions(vector<Suggestion>& out){
    auto path=zenDatabase();if(path.empty())return;
    static auto dll=LoadLibraryExW(L"winsqlite3.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!dll)return;
    auto openDB=(int(*)(const char*,void**,int,const char*))GetProcAddress(dll,"sqlite3_open_v2");
    auto prepare=(int(*)(void*,const char*,int,void**,const char**))GetProcAddress(dll,"sqlite3_prepare_v2");
    auto step=(int(*)(void*))GetProcAddress(dll,"sqlite3_step");
    auto column=(const wchar_t*(*)(void*,int))GetProcAddress(dll,"sqlite3_column_text16");
    auto finish=(int(*)(void*))GetProcAddress(dll,"sqlite3_finalize");
    auto closeDB=(int(*)(void*))GetProcAddress(dll,"sqlite3_close");
    if(!openDB||!prepare||!step||!column||!finish||!closeDB)return;
    char file[16384]{};
    if(!WideCharToMultiByte(CP_UTF8,0,path.c_str(),-1,file,sizeof(file),nullptr,nullptr))return;
    void* db=nullptr;
    if(openDB(file,&db,1,nullptr)!=0){if(db)closeDB(db);return;}
    const char* sql[]={
        "SELECT o.host, 'https://' || o.host || '/' FROM moz_places p JOIN moz_origins o ON p.origin_id=o.id "
        "WHERE o.prefix IN ('https://','http://') AND p.hidden=0 AND p.visit_count>0 GROUP BY o.host ORDER BY SUM(p.visit_count) DESC LIMIT 48",
        "SELECT title,url FROM moz_places WHERE hidden=0 AND last_visit_date IS NOT NULL AND (url LIKE 'https://%' OR url LIKE 'http://%') ORDER BY last_visit_date DESC LIMIT 75"
    };
    for(int i=0;i<2;i++){
        void* stmt=nullptr;
        if(prepare(db,sql[i],-1,&stmt,nullptr)!=0)continue;
        while(step(stmt)==100){
            auto raw=column(stmt,1);if(!raw)continue;
            Str link=raw;if(link.size()>2048||site(link).empty())continue;
            auto label=column(stmt,0);
            Str name=label&&*label?Str(label):link.substr(0,link.find_first_of(L"?#"));
            out.push_back({i==0?siteName(link):compact(name,160),link,i});
        }
        finish(stmt);
    }
    closeDB(db);
}
void recentWindows(vector<Suggestion>& out){
    wchar_t root[MAX_PATH]{};
    if(FAILED(SHGetFolderPathW(nullptr,CSIDL_RECENT,nullptr,0,root)))return;
    WIN32_FIND_DATAW fd{};auto h=FindFirstFileW((Str(root)+L"\\*.lnk").c_str(),&fd);
    if(h==INVALID_HANDLE_VALUE)return;
    vector<WIN32_FIND_DATAW> links;
    do{links.push_back(fd);}while(FindNextFileW(h,&fd));FindClose(h);
    sort(links.begin(),links.end(),[](auto& a,auto& b){return CompareFileTime(&a.ftLastWriteTime,&b.ftLastWriteTime)>0;});
    for(size_t i=0;i<min<size_t>(links.size(),48);++i){
        Ptr<IShellLinkW> link;Ptr<IPersistFile> file;WIN32_FIND_DATAW dest{};wchar_t target[4096]{};
        if(FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link)))||FAILED(link.As(&file))||
           FAILED(file->Load((Str(root)+L"\\"+links[i].cFileName).c_str(),STGM_READ))||
           link->GetPath(target,4096,&dest,SLGP_RAWPATH)!=S_OK||!*target||PathIsUNCW(target)||PathIsRelativeW(target))continue;
        out.push_back({PathFindFileNameW(target),target,2,{},bool(dest.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY),Str(root)+L"\\"+links[i].cFileName});
    }
}
const vector<Str> sources={L"Frequent",L"Suggested",L"Windows recent",L"Off",L"Last visited"};
Str hiddenKey(const Str& value){return to_wstring(std::hash<Str>{}(value));}
bool hiddenItem(const Str& path){
    return !test&&GetPrivateProfileIntW(L"StartHidden",hiddenKey(path).c_str(),0,settings.c_str());
}
void siteIcons(vector<Suggestion>& data){
    if(data.empty())return;
    auto path=zenDatabase();if(path.empty())return;
    path=path.substr(0,path.find_last_of(L"\\/")+1)+L"favicons.sqlite";
    static auto dll=LoadLibraryExW(L"winsqlite3.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!dll)return;
    auto openDB=(int(*)(const char*,void**,int,const char*))GetProcAddress(dll,"sqlite3_open_v2");
    auto prepare=(int(*)(void*,const char*,int,void**,const char**))GetProcAddress(dll,"sqlite3_prepare_v2");
    auto step=(int(*)(void*))GetProcAddress(dll,"sqlite3_step");
    auto bind=(int(*)(void*,int,const wchar_t*,int,void*))GetProcAddress(dll,"sqlite3_bind_text16");
    auto blob=(const BYTE*(*)(void*,int))GetProcAddress(dll,"sqlite3_column_blob");
    auto bytes=(int(*)(void*,int))GetProcAddress(dll,"sqlite3_column_bytes");
    auto finish=(int(*)(void*))GetProcAddress(dll,"sqlite3_finalize");
    auto closeDB=(int(*)(void*))GetProcAddress(dll,"sqlite3_close");
    if(!openDB||!prepare||!step||!bind||!blob||!bytes||!finish||!closeDB)return;
    char file[16384]{};
    if(!WideCharToMultiByte(CP_UTF8,0,path.c_str(),-1,file,sizeof(file),nullptr,nullptr))return;
    void* db=nullptr;
    if(openDB(file,&db,1,nullptr)!=0){if(db)closeDB(db);return;}
    Ptr<IWICImagingFactory> factory;
    CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory));
    map<Str,Art> icons;
    for(auto& s:data){
        auto origin=s.path.substr(0,s.path.find(L'/',8))+L"/";
        if(!icons.contains(origin)&&factory){
            icons[origin]={};
            void* stmt=nullptr;
            const char* query="SELECT DISTINCT i.data FROM moz_icons i JOIN moz_icons_to_pages l ON i.id=l.icon_id JOIN moz_pages_w_icons p ON p.id=l.page_id WHERE p.page_url>=?1 AND p.page_url<?2 AND i.width<=256 AND length(i.data)<262144 ORDER BY abs(i.width-32) LIMIT 4";
            if(prepare(db,query,-1,&stmt,nullptr)!=0)continue;
            Str end=origin;end.back()=L'0';
            bind(stmt,1,origin.c_str(),-1,nullptr);bind(stmt,2,end.c_str(),-1,nullptr);
            while(step(stmt)==100){
                auto raw=blob(stmt,0);int len=bytes(stmt,0);if(!raw||len<=0)continue;
                Ptr<IStream> stream;stream.Attach(SHCreateMemStream(raw,len));
                Ptr<IWICBitmapDecoder> decoder;Ptr<IWICBitmapFrameDecode> frame;
                if(stream&&SUCCEEDED(factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&decoder))&&
                   SUCCEEDED(decoder->GetFrame(0,&frame))&&(icons[origin]=fromWic(frame.Get())))break;
            }
            finish(stmt);
        }
        s.image=icons[origin];
    }
    closeDB(db);
}
void blendSites(vector<Suggestion>& data){
    // Alternate recent pages with favorite sites. One row per host.
    vector<Suggestion> mix;
    set<Str> seen;
    size_t cursor[2]={0,0};
    for(int turn=0;turn<48;turn++){
        int kind=turn%2?0:1;
        auto& i=cursor[kind];
        while(i<data.size()){
            auto& s=data[i++];
            if(s.kind!=kind)continue;
            auto host=lower(shortAddress(s.path));
            host.resize(min(host.size(),host.find(L'/')));
            if(!seen.insert(host).second)continue;
            mix.push_back({siteName(s.path),s.path,1});break;
        }
    }
    data=std::move(mix);
}
void mixLocal(vector<Suggestion>& sites,vector<Suggestion> local){
    vector<Suggestion> rows;
    for(size_t i=0;i<max(local.size(),sites.size())&&rows.size()<24;i++){
        if(i<local.size())rows.push_back(std::move(local[i]));
        if(i<sites.size()&&rows.size()<24)rows.push_back(std::move(sites[i]));
    }
    sites=std::move(rows);
}
void addLocalSuggestions(vector<Suggestion>& sites){
    vector<Suggestion> recent,local;
    recentWindows(recent);
    set<Str> seen;
    auto add=[&](Suggestion s){
        if(s.path.size()<3||s.path[1]!=L':'||!seen.insert(lower(s.path)).second||hiddenItem(s.path))return;
        wchar_t root[]={s.path[0],L':',L'\\',0};
        if(GetDriveTypeW(root)!=DRIVE_FIXED)return;
        auto attr=GetFileAttributesW(s.path.c_str());
        if(attr==INVALID_FILE_ATTRIBUTES||(attr&(FILE_ATTRIBUTE_HIDDEN|FILE_ATTRIBUTE_SYSTEM)))return;
        s.folder=bool(attr&FILE_ATTRIBUTE_DIRECTORY);local.push_back(std::move(s));
    };
    for(auto& s:recent){
        add(std::move(s));
        if(local.size()>=24)break;
    }
    if(local.empty()){
        for(auto folder:{&FOLDERID_Downloads,&FOLDERID_Documents}){
            PWSTR path=nullptr;
            if(SUCCEEDED(SHGetKnownFolderPath(*folder,KF_FLAG_DONT_VERIFY,nullptr,&path)))
                add({PathFindFileNameW(path),path,2});
            CoTaskMemFree(path);
        }
    }
    mixLocal(sites,std::move(local));
    for(auto& s:sites)if(s.kind==2)s.image=fileArt(s.path);
}
void refreshSuggestions(){
    auto serial=++generation;suggestions.clear();tab=opt.startSource;
    if(test||tab==3||!style13::suggested)return;
    background([serial,to=bar,source=tab]{
        vector<Suggestion> data;
        if(source==2)recentWindows(data);else zenSuggestions(data);
        erase_if(data,[&](auto& s){return (source!=1&&s.kind!=(source==4?1:source))||hiddenItem(s.path);});
        if(source==1)blendSites(data);
        if(source==4)for(auto& s:data)s.kind=4;
        if(data.size()>24)data.resize(24);
        if(source!=2)siteIcons(data);
        else for(auto& s:data)s.image=fileArt(s.path);
        if(source==1)addLocalSuggestions(data);
        post(to,[serial,data=std::move(data)]()mutable{
            if(panel!=START_APPS||serial!=generation)return;
            if(hub::active)return;
            auto keep=unified::anchor();
            suggestions=std::move(data);matchHistory();unified::compose(keep);loadIcons();drawPanel();
        });
    });
}
map<Str,int> launchCounts;
Str fileKey(const Str& path){return L"f"+to_wstring(hash<Str>{}(lower(path)));}
void recordFile(const Str& path){
    if(test)return;
    auto key=fileKey(path);auto& count=launchCounts[key];count=min(9999,count+1);
    WritePrivateProfileStringW(L"LaunchCounts",key.c_str(),to_wstring(count).c_str(),settings.c_str());
}
void revealPath(Str path){
    if(test)return;
    hidePanel();
    auto pidl=ILCreateFromPathW(path.c_str());
    if(!pidl){utility::tell(L"This item is no longer available.");return;}
    if(FAILED(SHOpenFolderAndSelectItems(pidl,0,nullptr,0)))utility::tell(L"Could not show this item in Explorer.");
    else recordFile(path);
    CoTaskMemFree(pidl);
}
void useSuggestion(Suggestion s){
    if(s.kind==5)desk::openSuggestion(s.path);
    else if(s.kind==2&&!s.folder&&appLaunch::application(s.path)){
        // Recent application links can carry launch arguments. Documents still reveal in Explorer.
        auto original=s.shortcut.empty()?s.path:s.shortcut;
        if(!s.shortcut.empty()&&!appLaunch::equal(appLaunch::inspect(original).exe,s.path)){
            utility::tell(L"This recent shortcut changed. Refresh Start and select it again.");return;
        }
        hidePanel();if(openApplication(original))recordFile(s.path);
    }else if(s.kind==2)revealPath(s.path);
    else if(!test&&!site(s.path).empty()){hidePanel();browserTab(s.path);}
}
