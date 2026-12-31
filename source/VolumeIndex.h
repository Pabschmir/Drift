#pragma once
// One resumable, in-memory filename catalog per local volume. A directory
// shares one path prefix across all its entries. Never read file contents.
struct VolumeIndex {
    mutex gate;
    DWORD serial=0;
    ULONGLONG touched=0,checked=0;
    deque<Str> pending;
    struct Directory{Str path;vector<wchar_t> names;};
    deque<Directory> catalog;
    size_t bytesUsed=0;
    HANDLE changes=INVALID_HANDLE_VALUE;
    OVERLAPPED watch{};
    vector<DWORD> buffer;
    bool listen(){
        buffer.resize(16384);
        watch={};
        return ReadDirectoryChangesW(changes,buffer.data(),DWORD(buffer.size()*4),TRUE,
            FILE_NOTIFY_CHANGE_FILE_NAME|FILE_NOTIFY_CHANGE_DIR_NAME,nullptr,&watch,nullptr)!=FALSE;
    }
    void refresh(const Str& root){
        // Receive only names that changed, without polling each directory.
        if(changes==INVALID_HANDLE_VALUE){
            if(GetTickCount64()-checked>120000)begin(root,serial);
            return;
        }
        DWORD bytes=0;
        if(!GetOverlappedResult(changes,&watch,&bytes,FALSE)){
            if(GetLastError()==ERROR_IO_INCOMPLETE)return;
            begin(root,serial);return;
        }
        if(!bytes){begin(root,serial);return;}
        set<Str> dirty;
        for(DWORD i=0;i<bytes;){
            auto& record=*reinterpret_cast<FILE_NOTIFY_INFORMATION*>((BYTE*)buffer.data()+i);
            Str path=root+L"\\"+Str(record.FileName,record.FileNameLength/2);
            dirty.insert(lower(path.substr(0,path.rfind(L'\\'))));
            if(!record.NextEntryOffset)break;
            i+=record.NextEntryOffset;
        }
        if(!listen()){CloseHandle(changes);changes=INVALID_HANDLE_VALUE;}
        erase_if(catalog,[&](auto& d){
            if(!dirty.contains(lower(d.path)))return false;
            pending.push_front(d.path);
            bytesUsed-=d.names.size()*2+d.path.size()*2+96;
            return true;
        });
    }
    void clear(){
        if(changes!=INVALID_HANDLE_VALUE){
            CancelIoEx(changes,&watch);DWORD count=0;
            GetOverlappedResult(changes,&watch,&count,TRUE);
            CloseHandle(changes);
        }
        vector<DWORD>().swap(buffer);
        changes=INVALID_HANDLE_VALUE;
        pending.clear();catalog.clear();bytesUsed=touched=checked=0;
    }
    void begin(const Str& root,DWORD volume){
        clear();serial=volume;checked=GetTickCount64();
        if(GetDriveTypeW((root+L"\\").c_str())==DRIVE_FIXED){
            changes=CreateFileW((root+L"\\").c_str(),FILE_LIST_DIRECTORY,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED|FILE_FLAG_BACKUP_SEMANTICS,nullptr);
            if(changes!=INVALID_HANDLE_VALUE&&!listen()){CloseHandle(changes);changes=INVALID_HANDLE_VALUE;}
        }
        for(auto id:{&FOLDERID_Desktop,&FOLDERID_Documents,&FOLDERID_Downloads,&FOLDERID_Pictures,&FOLDERID_Music,&FOLDERID_Videos,&FOLDERID_Profile}){
            PWSTR raw=nullptr;
            if(SUCCEEDED(SHGetKnownFolderPath(*id,KF_FLAG_DONT_VERIFY,nullptr,&raw))){
                if(!_wcsnicmp(raw,root.c_str(),2))pending.emplace_back(raw);
                CoTaskMemFree(raw);
            }
        }
        pending.push_back(root);
    }
};
auto& volumes=*new array<VolumeIndex,26>;
atomic<ULONGLONG> refreshVersion{0};
void expireVolumes(bool clearAll=false,ULONGLONG idle=600000){
    for(auto& v:volumes){
        unique_lock lock(v.gate,try_to_lock);
        if(lock&&v.touched&&(clearAll||GetTickCount64()-v.touched>idle))v.clear();
    }
}
bool partial=false;
set<Str> hiddenPaths;
void scanVolume(Str root,FileQuery q,unsigned token,HWND to){
    SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
    SetThreadErrorMode(SEM_FAILCRITICALERRORS,nullptr);
    auto& index=volumes[root[0]-L'A'];
    unique_lock lock(index.gate);
    if(token!=revision)return;
    vector<LocalMatch> hits;
    auto flush=GetTickCount64()+100;
    auto better=[&](auto& a,auto& b){
        return pair{a.rank,a.name.size()}<pair{b.rank,b.name.size()};
    };
    auto send=[&](bool done,bool limited=false){
        limited|=hits.size()==512;
        if(token!=revision)return;
        post(to,[token,batch=std::move(hits),done,limited]()mutable{
            if(token!=revision||panel!=START_APPS)return;
            partial|=limited;
            if(done)looking=--workers>0;
            auto keep=unified::anchor();
            Str active=!unified::active&&keyboardFocus&&selected>=firstApps()+int(picks.size())&&selected<firstApps()+int(picks.size()+files.size())?
                files[selected-firstApps()-picks.size()].path:Str{};
            for(auto& hit:batch)if(!hiddenPaths.contains(hiddenKey(hit.path))){
                auto it=launchCounts.find(fileKey(hit.path));
                if(it!=launchCounts.end())hit.rank-=min(3,it->second);
                files.push_back(std::move(hit));
            }
            stable_sort(files.begin(),files.end(),[&](auto& a,auto& b){
                return pair{a.rank,a.name.size()}<pair{b.rank,b.name.size()};
            });
            if(files.size()>512){files.resize(512);partial=true;}
            if(!active.empty())for(int i=0;i<int(files.size());i++)if(files[i].path==active){
                selected=firstApps()+int(picks.size())+i;scroll=clamp(scroll,max(0,selected-capacity()+1),selected);break;
            }
            unified::compose(keep);
            queueSearchDraw();
        });
        hits.clear();flush=GetTickCount64()+260;
    };
    auto base=root+L"\\";
    DWORD serial=0;int kind=GetDriveTypeW(base.c_str());
    if((kind!=DRIVE_FIXED&&kind!=DRIVE_REMOVABLE)||!GetVolumeInformationW(base.c_str(),nullptr,0,&serial,nullptr,nullptr,nullptr,0)){
        index.clear();send(true);return;
    }
    auto now=GetTickCount64();
    if(!index.touched||!index.checked||index.serial!=serial||index.checked<refreshVersion.load())index.begin(root,serial);
    index.touched=now;
    index.refresh(root);
    auto visit=[&](const VolumeIndex::Directory& dir){
        Str name,path;name.reserve(128);
        for(size_t i=0;i<dir.names.size()&&token==revision;){
            bool folder=dir.names[i++]!=0;
            name.assign(&dir.names[i]);i+=name.size()+1;
            if(q.paths)path=dir.path+L"\\"+name;
            if(!q.matches(path,name,folder))continue;
            if(hits.size()>=512&&pair{q.score(name),name.size()}>=pair{hits[0].rank,hits[0].name.size()})continue;
            if(!q.paths)path=dir.path+L"\\"+name;
            if(GetFileAttributesW(path.c_str())==INVALID_FILE_ATTRIBUTES)continue;
            if(hits.size()==512){pop_heap(hits.begin(),hits.end(),better);hits.pop_back();}
            hits.push_back({name,path,folder,{},false,q.score(name)});push_heap(hits.begin(),hits.end(),better);
        }
        if(!hits.empty()&&GetTickCount64()>flush)send(false);
    };
    for(auto& d:index.catalog){if(token!=revision)return;if(plusui::deferIndex.load()){send(true,true);return;}visit(d);}
    if(!hits.empty()&&!index.pending.empty())send(false);
    if(index.pending.empty()||token!=revision){send(true);return;}
    set<Str> seen;
    for(auto& d:index.catalog){if(token!=revision)return;seen.insert(lower(d.path));}
    deque<Str> overflow;bool deferred=false;
    while(!index.pending.empty()&&token==revision){
        if(token!=revision)return;
        if(plusui::deferIndex.load()){deferred=true;break;}
        auto dir=std::move(index.pending.front());index.pending.pop_front();
        if(!seen.insert(lower(dir)).second)continue;
        WIN32_FIND_DATAW data{};
        HANDLE h=FindFirstFileExW((dir+L"\\*").c_str(),FindExInfoBasic,&data,FindExSearchNameMatch,nullptr,FIND_FIRST_EX_LARGE_FETCH);
        if(h==INVALID_HANDLE_VALUE)continue;
        VolumeIndex::Directory page{dir,{}};

        do{
            auto name=data.cFileName;
            if(!wcscmp(name,L".")||!wcscmp(name,L"..")||(data.dwFileAttributes&(FILE_ATTRIBUTE_SYSTEM|FILE_ATTRIBUTE_HIDDEN)))continue;
            bool folder=data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY;
            page.names.push_back(folder);page.names.insert(page.names.end(),name,name+wcslen(name)+1);
            if(folder&&!(data.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))index.pending.push_back(dir+L"\\"+name);
        }while(token==revision&&FindNextFileW(h,&data));
        FindClose(h);
        if(token!=revision){index.pending.push_front(dir);break;}
        visit(page);
        index.bytesUsed+=page.names.size()*2+dir.size()*2+96;
        if(index.bytesUsed>24*1024*1024){
            index.bytesUsed-=page.names.size()*2+dir.size()*2+96;
            overflow.push_back(dir);continue;
        }
        page.names.shrink_to_fit();index.catalog.push_back(std::move(page));
    }
    index.pending.insert(index.pending.end(),make_move_iterator(overflow.begin()),make_move_iterator(overflow.end()));
    index.touched=GetTickCount64();send(true,deferred);
}
