#include "JumpModel.h"
namespace jumps {
struct Task {Str title,exe,args;Art image;wchar_t glyph=0xE8A7;bool document=false;};
using List=vector<Task>;
constexpr PROPERTYKEY titleKey={{0xf29f85e0,0x4ff9,0x1068,{0xab,0x91,0x08,0x00,0x2b,0x27,0xb3,0xd9}},2};
constexpr PROPERTYKEY appIdKey={{0x9f4c2855,0x9f79,0x4b39,{0xa8,0xd0,0xe1,0xd4,0x2d,0xe1,0xd5,0xf3}},5};
Str property(IPropertyStore* store,const PROPERTYKEY& key){
    if(!store)return {};
    PROPVARIANT v{};wchar_t result[1024]{};
    if(SUCCEEDED(store->GetValue(key,&v)))PropVariantToString(v,result,1024);
    PropVariantClear(&v);return result;
}
Str identity(const Item& item){
    Ptr<IPropertyStore> store;
    if(item.hwnd&&SUCCEEDED(SHGetPropertyStoreForWindow(item.hwnd,IID_PPV_ARGS(&store)))){
        auto id=property(store.Get(),appIdKey);if(!id.empty())return id;
    }
    if(auto id=packageId(item.hwnd);!id.empty())return id;
    store.Reset();
    if(!item.path.empty()&&SUCCEEDED(SHGetPropertyStoreFromParsingName(item.path.c_str(),nullptr,GPS_FASTPROPERTIESONLY,IID_PPV_ARGS(&store)))){
        auto id=property(store.Get(),appIdKey);if(!id.empty())return id;
    }
    if(item.key.ends_with(L"\\explorer.exe"))return L"Microsoft.Windows.Explorer";
    return {};
}
Str target(const Item& item){
    if(item.key.ends_with(L"\\steam.exe")&&PathFileExistsW(item.key.c_str()))return item.key;
    if(item.hwnd&&matchesDockWindow(item,item.hwnd))return windowExe(item.hwnd);
    if(!dockKey(item.path).ends_with(L".lnk"))return item.path;
    Ptr<IShellLinkW> link;Ptr<IPersistFile> file;
    wchar_t path[4096]{};
    if(SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link)))&&
       SUCCEEDED(link.As(&file))&&SUCCEEDED(file->Load(item.path.c_str(),STGM_READ))&&
       link->GetPath(path,int(size(path)),nullptr,0)==S_OK)return path;
    return {};
}
Art taskArt(const Str& file,int index){
    if(!shelfui::localPath(file))return {};
    HICON h=nullptr;
    if(ExtractIconExW(file.c_str(),index,nullptr,&h,1)!=1||!h)return {};
    Ptr<IWICImagingFactory> factory;Ptr<IWICBitmap> bmp;Art art;
    if(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)))&&
        SUCCEEDED(factory->CreateBitmapFromHICON(h,&bmp)))art=fitAppIcon(fromWic(bmp.Get()));
    DestroyIcon(h);return art;
}
bool safeLocalDrive(const Str& path){
    if(!shelfui::localPath(path))return false;
    auto type=GetDriveTypeW(path.substr(0,3).c_str());
    return type==DRIVE_FIXED||type==DRIVE_REMOVABLE;
}
// Load only links for the chosen executable. Do not resolve shortcuts, follow
// a shortcut to another program, or run a task while reading a menu.
List custom(const Str& exe){
    List tasks;
    if(!safeLocalDrive(exe)||!shelfui::appLink(exe,exe,L"check"))return tasks;
    PWSTR raw=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_Recent,KF_FLAG_DONT_VERIFY,nullptr,&raw)))return tasks;
    Str root=Str(raw)+L"\\CustomDestinations\\";CoTaskMemFree(raw);
    if(!safeLocalDrive(root))return tasks;
    WIN32_FIND_DATAW info{};
    HANDLE h=FindFirstFileW((root+L"*.customDestinations-ms").c_str(),&info);
    if(h==INVALID_HANDLE_VALUE)return tasks;
    vector<pair<ULONGLONG,Str>> files;
    do{
        if(info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE))continue;
        if(info.nFileSizeHigh||info.nFileSizeLow>2*1024*1024)continue;
        auto stamp=info.ftLastWriteTime;
        files.emplace_back((ULONGLONG(stamp.dwHighDateTime)<<32)|stamp.dwLowDateTime,root+info.cFileName);
    }while(files.size()<256&&FindNextFileW(h,&info));
    FindClose(h);
    sort(files.rbegin(),files.rend());
    auto name=lower(PathFindFileNameW(exe.c_str()));
    string narrow(name.begin(),name.end());
    string wide(reinterpret_cast<const char*>(name.data()),name.size()*sizeof(wchar_t));
    size_t budget=12*1024*1024;
    for(auto& [time,file]:files){
        if(budget<76)break;
        auto blob=localBytes(file,DWORD(min<size_t>(budget,2*1024*1024)));
        budget-=blob.size();
        string filter=blob;
        for(char& c:filter)if(c>='A'&&c<='Z')c+=32;
        if(filter.find(narrow)==string::npos&&filter.find(wide)==string::npos)continue;
        auto offsets=shelfui::linkOffsets(blob);
        for(size_t j=0;j<offsets.size()&&tasks.size()<18;j++){
            size_t at=offsets[j],end=j+1<offsets.size()?offsets[j+1]:blob.size();
            if(end-at>256*1024)continue;
            Ptr<IStream> input;
            input.Attach(SHCreateMemStream((const BYTE*)blob.data()+at,UINT(end-at)));
            Ptr<IShellLinkW> link;Ptr<IPersistStream> reader;Ptr<IPropertyStore> props;
            if(!input||FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link)))||
               FAILED(link.As(&reader))||FAILED(reader->Load(input.Get())))continue;
            wchar_t path[4096]{},args[4096]{};
            if(link->GetPath(path,int(size(path)),nullptr,SLGP_RAWPATH)!=S_OK||
               link->GetArguments(args,int(size(args)))!=S_OK||!shelfui::appLink(exe,expandPath(path),args))continue;
            if(FAILED(link.As(&props)))continue;
            Str title=property(props.Get(),titleKey);
            if(title.empty()){
                wchar_t desc[256]{};link->GetDescription(desc,256);title=desc;
            }
            if(lower(title).starts_with(L"@"+lower(exe)+L",")){
                wchar_t resolved[256]{};
                if(SUCCEEDED(SHLoadIndirectString(title.c_str(),resolved,256,nullptr)))title=resolved;
            }
            if(title.empty()||title[0]==L'@'||any_of(tasks.begin(),tasks.end(),[&](auto& t){return t.args==args||t.title==title;}))continue;
            wchar_t source[4096]{};int index=0;Art art;
            if(SUCCEEDED(link->GetIconLocation(source,4096,&index))){
                auto icon=expandPath(source);
                if(safeLocalDrive(icon)&&(!_wcsicmp(icon.c_str(),exe.c_str())||dockKey(icon).ends_with(L".ico")))art=taskArt(icon,index);
            }
            tasks.push_back({compact(title,46),exe,args,art});
        }
        if(!tasks.empty())break;
    }
    return tasks;
}
void recent(List& out,const Str& id){
    if(id.empty())return;
    Ptr<IApplicationDocumentLists> lists;
    if(FAILED(CoCreateInstance(__uuidof(ApplicationDocumentLists),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&lists)))||
        FAILED(lists->SetAppID(id.c_str())))return;
    Ptr<IObjectArray> records;
    if(FAILED(lists->GetList(ADLT_RECENT,8,IID_PPV_ARGS(&records)))||!records)return;
    UINT total=0;records->GetCount(&total);
    int count=0;
    for(UINT i=0;i<min(8u,total)&&count<4;i++){
        Ptr<IShellItem> item;PWSTR value=nullptr;
        if(FAILED(records->GetAt(i,IID_PPV_ARGS(&item)))||FAILED(item->GetDisplayName(SIGDN_FILESYSPATH,&value)))continue;
        Str path=value;CoTaskMemFree(value);
        if(!safeLocalDrive(path))continue;
        DWORD attributes=GetFileAttributesW(path.c_str());
        if(attributes==INVALID_FILE_ATTRIBUTES||(attributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE)))continue;
        bool folder=attributes&FILE_ATTRIBUTE_DIRECTORY;
        if(!folder&&!shelfui::safeDocument(path))continue;
        out.push_back({compact(PathFindFileNameW(path.c_str()),42),path,L"",{},wchar_t(folder?0xE8B7:0xE8A5),true});
        ++count;
    }
}
List collect(const Item& item){
    auto exe=target(item);
    List result=custom(exe);
    auto key=dockKey(exe);
    if(result.empty()&&safeLocalDrive(exe)){
        // If the app hasn't populated its task list, use ordinary launch options.
        if(key.ends_with(L"\\zen.exe")||key.ends_with(L"\\firefox.exe")){
            result.push_back({L"Open new tab",exe,L"-new-tab about:newtab",{},0xE8F5});
            result.push_back({L"Open new window",exe,L"-new-window about:blank",{},0xE78B});
            result.push_back({L"New private window",exe,L"-private-window",{},0xE72E});
        }else if(key.ends_with(L"\\steam.exe")){
            result.push_back({L"Store",exe,L"steam://store",{},0xE719});
            result.push_back({L"Library",exe,L"steam://open/games",{},0xE8F1});
            result.push_back({L"Friends",exe,L"steam://open/friends",{},0xE716});
        }
    }
    recent(result,identity(item));
    return result;
}
void invoke(Task t,const Item& item){
    if(test||t.exe.empty())return;
    if(t.document){run(t.exe);return;}
    if(!shelfui::appLink(target(item),t.exe,t.args))return;
    // No shell command string. The file and its argument list are separate.
    if((INT_PTR)ShellExecuteW(bar,L"open",t.exe.c_str(),t.args.c_str(),nullptr,SW_SHOWNORMAL)<=32)
        MessageBoxW(bar,L"Windows could not open this task.",L"Drift",MB_OK|MB_ICONINFORMATION);
}
}

// Let Explorer display its own pinned and custom destinations when its task
// button is accessible. Never open a generic app or an ambiguous task group.
namespace jumps {
bool shellMenu(const Item& item){
    auto id=lower(identity(item));
    auto name=lower(item.name);
    if(name.empty())return false;
    HWND shell=explorerTaskbar();
    Ptr<IUIAutomation> uia;Ptr<IUIAutomationElement> root;
    if(!shell||FAILED(CoCreateInstance(__uuidof(CUIAutomation),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&uia)))||
       FAILED(uia->ElementFromHandle(shell,&root))||!root)return false;
    VARIANT v{};v.vt=VT_I4;v.lVal=UIA_ButtonControlTypeId;
    Ptr<IUIAutomationCondition> condition;Ptr<IUIAutomationElementArray> list;
    if(FAILED(uia->CreatePropertyCondition(UIA_ControlTypePropertyId,v,&condition))||
       FAILED(root->FindAll(TreeScope_Descendants,condition.Get(),&list))||!list)return false;
    Ptr<IUIAutomationElement> choice;int n=0;list->get_Length(&n);bool ambiguous=false;
    for(int i=0;i<n;++i){
        Ptr<IUIAutomationElement> el;
        if(FAILED(list->GetElement(i,&el))||!el)continue;
        Str clsName=uiaText(el.Get(),1),key=uiaText(el.Get(),2);
        if(clsName.find(L"tasklistbutton")==Str::npos&&!key.starts_with(L"appid: "))continue;
        if(!id.empty()&&(key==L"appid: "+id||key==L"appid:"+id)){choice=el;ambiguous=false;break;}
        auto title=uiaText(el.Get(),0);
        if(title==name||title.starts_with(name+L" - ")||title.starts_with(name+L", ")||title.starts_with(name+L" (")){
            if(choice)ambiguous=true;
            choice=el;
        }
    }
    if(!choice||ambiguous)return false;
    Ptr<IUIAutomationElement3> menu;
    return SUCCEEDED(choice.As(&menu))&&menu->ShowContextMenu()==S_OK;
}
}
