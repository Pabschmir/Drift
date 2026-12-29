#pragma once
namespace transfers {
struct Entry{Str path;uint64_t size,stamp;bool partial;};
struct Scan{Str folder;vector<Entry> files;bool ok=false;};
Scan scan(Str root={}){
    Scan out;
    if(root.empty()){
        PWSTR path=nullptr;
        if(FAILED(SHGetKnownFolderPath(FOLDERID_Downloads,KF_FLAG_DONT_VERIFY,nullptr,&path)))return out;
        root=path;CoTaskMemFree(path);
    }
    out.folder=std::move(root);
    WIN32_FIND_DATAW f{};
    auto h=FindFirstFileExW((out.folder+L"\\*").c_str(),FindExInfoBasic,&f,FindExSearchNameMatch,nullptr,FIND_FIRST_EX_LARGE_FETCH);
    if(h==INVALID_HANDLE_VALUE)return out;
    out.ok=true;
    auto order=[](auto& a,auto& b){
        if(a.partial!=b.partial)return a.partial;
        return a.stamp!=b.stamp?a.stamp>b.stamp:a.path<b.path;
    };
    do{
        if(f.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_SYSTEM|FILE_ATTRIBUTE_HIDDEN))continue;
        Str name=f.cFileName,ext=lower(PathFindExtensionW(name.c_str()));
        bool active=ext==L".part"||ext==L".crdownload"||ext==L".download";
        out.files.push_back({out.folder+L"\\"+name,(uint64_t(f.nFileSizeHigh)<<32)|f.nFileSizeLow,
            (uint64_t(f.ftLastWriteTime.dwHighDateTime)<<32)|f.ftLastWriteTime.dwLowDateTime,active});
        if(out.files.size()==256){
            partial_sort(out.files.begin(),out.files.begin()+50,out.files.end(),order);
            out.files.resize(50);
        }
    }while(FindNextFileW(h,&f));
    FindClose(h);
    size_t count=min<size_t>(50,out.files.size());
    partial_sort(out.files.begin(),out.files.begin()+count,out.files.end(),order);
    out.files.resize(count);return out;
}
Str amount(uint64_t n){
    wchar_t s[40]{};StrFormatByteSizeW(n,s,40);return s;
}
unsigned token=0;
bool pending=false;
ULONGLONG last=0;
map<Str,uint64_t> sizes;
void tick(){
    if(!token||!active||token!=revision.load()||pending||previewing||test||inMenu||GetTickCount64()<last+1800)return;
    pending=true;
    background([id=token,to=bar]{
        auto data=scan();
        post(to,[id,data=std::move(data)]{
            pending=false;
            if(!active||id!=revision.load()||inMenu)return;
            auto now=GetTickCount64();
            Str keep=selected>=0&&selected<int(rows.size())?rows[selected].file:Str{};
            rows.clear();map<Str,uint64_t> latest;
            add(L"Downloads",data.ok?L"Open folder  ·  Latest 50 files  ·  Tab for actions":L"Cannot read Downloads  ·  Try opening the folder",
                [dir=data.folder]{if(!dir.empty()){hidePanel();run(dir);}});
            rows.back().symbol=0xE8B7;
            if(items.size()==sprites.size()&&appearance::progress)for(size_t i=0;i<items.size();++i){
                auto& s=sprites[i];if(s.progress<0)continue;
                Str state=s.status==2?L"Failed":s.status==1?L"Paused":L"Transferring";
                add(items[i].name+L"   ·   "+to_wstring(s.progress)+L"%",state+L"  ·  Reported by app");
                rows.back().symbol=0xE896;
            }
            for(auto& d:data.files){
                Str path=d.path,label=PathFindFileNameW(path.c_str()),detail=amount(d.size);
                if(d.partial){
                    latest[path]=d.size;
                    if(last&&now>last&&sizes.contains(path)&&sizes[path]<d.size)
                        detail+=L" received  ·  "+amount((d.size-sizes[path])*1000/(now-last))+L"/s";
                    else detail+=L"  ·  Incomplete";
                    add(label,detail,[path]{revealPath(path);});rows.back().symbol=0xE896;
                }else{
                    add(label,detail+L"  ·  Show in Explorer",[path]{revealPath(path);},[path]{desk::fileMenu(path);},path);
                }
                if(!keep.empty()&&keep==path)selected=int(rows.size())-1;
            }
            if(rows.size()==1&&data.ok)add(L"No downloads yet",L"New files will appear here.");
            sizes=std::move(latest);last=now;
            selected=clamp(selected,0,int(rows.size())-1);
            scroll=clamp(scroll,max(0,selected-limit()+1),selected);drawPanel();
        });
    });
}
void start(){
    add(L"Open Downloads",L"Checking for transfers…",[]{set(L">downloads");});
    token=revision.load();last=0;sizes.clear();tick();
}
}
