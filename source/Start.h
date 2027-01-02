#pragma once
namespace launcher {
// Keep the actual shell item identity so links retain arguments and packaged apps
// open through Windows. Only visible icons are decoded on a worker thread.
using Pidl=shared_ptr<ITEMIDLIST>;
struct Entry {Str name,folded;Pidl item;Art image;bool fetched=false;Str parent;bool folder=false;Str target;bool duplicate=false,desktop=false;};
vector<Entry> apps;
vector<appLaunch::Route> routes;
ULONGLONG nextCatalog=0;
vector<int> results;
Str query,location,answer;
bool caret=true,copied=false;
#include "SearchNumbers.h"
struct Calculation {
    Str input;
    size_t at=0;
    bool ok=true,operation=false;
    wchar_t peek(){while(at<input.size()&&iswspace(input[at]))++at;return input[at];}
    bool take(wchar_t ch){if(peek()!=ch)return false;++at;return true;}
    double factor(){
        if(take(L'+'))return factor();
        if(take(L'-'))return -factor();
        if(take(L'(')){auto v=sum();if(!take(L')'))ok=false;return v;}
        if(!iswdigit(peek())&&peek()!=L'.'){ok=false;return 0;}
        wchar_t* end=nullptr;auto first=input.c_str()+at;
        double value=wcstod(first,&end);
        if(end==first)ok=false;
        at=end-input.c_str();return value;
    }
    double product(){
        double v=factor();
        while(ok){
            if(take(L'*')||take(L'x')||take(L'X')||take(L'×'))v*=factor();
            else if(take(L'/')||take(L'÷')){auto d=factor();if(d==0)ok=false;else v/=d;}
            else break;
            operation=true;
        }
        return v;
    }
    double sum(){
        double v=product();
        while(ok){
            if(take(L'+'))v+=product();
            else if(take(L'-'))v-=product();
            else break;
            operation=true;
        }
        return v;
    }
    Str result(){
        if(input.empty()||input.size()>120)return {};
        auto percent=lower(input).find(L"% of ");
        if(percent!=Str::npos)input.replace(percent,5,L"/100*");
        bool force=take(L'=');
        auto v=sum();
        if(peek()||!ok||(!operation&&!force)||!isfinite(v))return {};
        wchar_t text[64];swprintf(text,64,L"%.14g",v);return text;
    }
};
#include "StartSearch.h"
Str webAddress(Str term){
    if(term.starts_with(L"?"))term.erase(0,1);
    if(term.find_first_not_of(L" ")==Str::npos)return {};
    char bytes[512];
    int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,term.c_str(),int(term.size()),bytes,sizeof(bytes),nullptr,nullptr);
    if(!n)return {};
    Str url=L"https://www.google.com/search?q=";
    constexpr auto hex=L"0123456789ABCDEF";
    for(int i=0;i<n;i++){
        unsigned char c=bytes[i];
        if(isalnum(c))url+=wchar_t(c);
        else{url+=L"%";url+=hex[c>>4];url+=hex[c&15];}
    }
    return url;
}
void browserTab(const Str& url){
    if(test)return;
    wchar_t browser[4096]{};DWORD len=4096;
    if(SUCCEEDED(AssocQueryStringW(ASSOCF_IS_PROTOCOL,ASSOCSTR_EXECUTABLE,L"https",L"open",browser,&len))&&
       !_wcsicmp(PathFindFileNameW(browser),L"zen.exe")&&url.find_first_of(L"\"\r\n\\")==Str::npos){
        Str args=L"-new-tab \""+url+L"\"";
        if((INT_PTR)ShellExecuteW(nullptr,L"open",browser,args.c_str(),nullptr,SW_SHOWNORMAL)>32)return;
    }
    run(url);
}
void webSearch(){
    auto url=webAddress(query);
    if(url.empty()||test)return;
    remember();hidePanel();browserTab(url);
}
float textWidth(const Str& s,float fontSize=19){
    static map<pair<Str,float>,float> widths;
    static Str family;
    static int tracking=0;
    if(family!=style13::family||tracking!=design::tracking){
        family=style13::family;tracking=design::tracking;widths.clear();
    }
    auto key=make_pair(s,fontSize);if(auto it=widths.find(key);it!=widths.end())return it->second;
    if(widths.size()>=384)widths.clear();
    Ptr<IDWriteTextFormat> fmt;Ptr<IDWriteTextLayout> line;DWRITE_TEXT_METRICS m{};
    if(FAILED(dw->CreateTextFormat(style13::face(),style13::fonts(),DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,fontSize,L"en-US",&fmt))||
       FAILED(dw->CreateTextLayout(s.c_str(),UINT(s.size()),fmt.Get(),4096,30,&line)))return 0;
    if(tracking&&!s.empty()){
        Ptr<IDWriteTextLayout1> spaced;
        if(SUCCEEDED(line.As(&spaced)))spaced->SetCharacterSpacing(0,tracking*.05f,0,{0,UINT(s.size())});
    }
    if(FAILED(line->GetMetrics(&m)))return 0;
    return widths[key]=m.widthIncludingTrailingWhitespace;
}
Str pinFolder;
bool allApps=false,browseFolders=false,querySelected=false;
void replaceSelection(){
    if(querySelected)query.clear();
    querySelected=false;
}
int width(){return startDisplay::layout().width(appearance::launcherSize);}
int cols(){return min(opt.startColumns,(width()-32)/68);}
int pitch(){return (width()-32)/cols();}
constexpr int rowHeight=80;

int bottomLimit(){return startDisplay::layout().bottom();}
bool home();
extern bool historyOpen;
namespace hub {extern bool active;}
namespace resultsView {extern bool active;}
bool miniHome(){return !style13::applications&&home()&&!historyOpen&&!hub::active&&!resultsView::active;}
bool bare(){return miniHome()&&(!style13::suggested||opt.startSource==3);}
int header=39;
constexpr int footer=52;
int height(){
    if(bare())return header+81;
    int available=startDisplay::layout().capacity(appearance::launcherSize);
    return min(miniHome()?header+footer+275:828*appearance::launcherSize/100,available);
}
const vector<Str> placements={L"Default",L"Center",L"Top",L"Bottom",L"Left",L"Right"};
int originY(int h){return startDisplay::layout().y(h,opt.startPosition,appearance::launcherSize);}
int originX(int w){return startDisplay::layout().x(w,opt.startPosition);}
bool home(){return query.empty()&&!allApps&&!browseFolders&&location.empty()&&pinFolder.empty();}

int bodyHeight(){return height()-header-(bare()?0:footer);}
int homeRows(){if(!style13::suggested||opt.startSource==3)return 0;
    if(miniHome())return clamp((bodyHeight()-142)/31,0,4);
    return clamp((bodyHeight()-(width()<700?352:316))/31,0,4);}
int gridY(){return home()?((homeRows()?141+homeRows()*31:106)+(width()<700?106:74)):132;}
int gridRows(){return max(1,(bodyHeight()-gridY()-5)/rowHeight);}
bool keyboardFocus=false;
int scroll=0,selected=0,over=-1;
bool loading=false;
unsigned version=0;
namespace unified {
    extern bool active;
    int visible(int);
    bool wantsIndex();
    bool filesEnabled();
    bool foldersEnabled();
    bool maySuggest();
    void compose(Str);
    Str anchor();
    void reset();
    void windowsPrefix(Str);
}
void refreshSearchHistory();
bool searching(){return !query.empty();}
bool hasCard();
bool online();
int resultTop(){return hasCard()&&!online()?207:84;}
int capacity(){if(unified::active&&!hub::active)return max(1,unified::visible(scroll));return searching()?max(1,(bodyHeight()-67-resultTop())/50):cols()*gridRows();}
bool everything(){return lower(query).starts_with(L">everything ");}
bool filesOnly(){return everything()||query.starts_with(L"/");}
bool online(){return query.starts_with(L"?");}
Str term(){
    auto s=everything()?query.substr(12):filesOnly()||online()?query.substr(1):query;
    auto i=s.find_first_not_of(L" ");
    if(i==Str::npos)return {};
    return s.substr(i,s.find_last_not_of(L" ")-i+1);
}
Str site(Str s){
    if(s.empty()||s.find_first_of(L" \t\r\n\\\"<>")!=Str::npos)return {};
    auto folded=lower(s);
    size_t n=folded.starts_with(L"https://")?8:folded.starts_with(L"http://")?7:0;
    auto host=folded.substr(n,folded.find_first_of(L"/?#",n)-n);
    if(host.empty()||host.size()>253||host.find_first_not_of(L"abcdefghijklmnopqrstuvwxyz0123456789-.")!=Str::npos)return {};
    size_t i=0;
    while(i<host.size()){
        auto end=host.find(L'.',i);
        auto label=host.substr(i,end-i);
        if(label.empty()||label.size()>63||label.front()==L'-'||label.back()==L'-')return {};
        if(end==Str::npos)break;
        i=end+1;
    }
    auto ext=host.substr(i);
    if(!i||ext.size()<2||ext.find_first_not_of(L"abcdefghijklmnopqrstuvwxyz")!=Str::npos)return {};
    if(!n){
        static const Str docs=L" pdf doc docx xls xlsx ppt pptx txt md csv json xml html css exe msi dll zip rar jpg jpeg png gif svg webp mp3 mp4 wav mov mkv py cpp ini log lnk bat psd ";
        if(docs.find(L" "+ext+L" ")!=Str::npos)return {};
    }
    return n?s:L"https://"+s;
}
void matchHistory();
void loadIcons();
#include "Suggestions.h"
Str destination;
vector<int> picks;
int firstApps();
#include "LocalSearch.h"
void searchPC(){
    if(test||term().empty())return;
    FileQuery f(term());
    Str pattern=f.text;
    Str folder=f.drive.empty()?L"::{20D04FE0-3AEA-1069-A2D8-08002B30309D}":f.drive+L"\\";
    remember();hidePanel();
    if(pattern.empty()&&!f.drive.empty())run(folder);
    else run(L"search-ms:query="+::encoded(pattern)+L"&crumb=location:"+::encoded(folder));
}
void matchHistory(){
    picks.clear();auto needle=lower(term());
    erase_if(suggestions,[](auto& s){return s.kind==5;});

    if(online()||!destination.empty()||!answer.empty())return;
    for(int i=0;i<int(suggestions.size());i++){
        auto& s=suggestions[i];
        if(!searching()){
            if(s.kind!=tab&&!(tab==1&&s.kind==2))continue;
        }else{
            if(unified::active&&(s.kind==2?(s.folder?!unified::foldersEnabled():!unified::filesEnabled()):!unified::maySuggest()))continue;
            if(s.kind==5||picks.size()>=3||needle.empty()||(filesOnly()&&s.kind!=2))continue;
            auto visible=s.path.substr(0,s.path.find_first_of(L"?#"));
            if(lower(s.name+L" "+visible).find(needle)==Str::npos)continue;
        }
        picks.push_back(i);
        if(picks.size()>=(searching()?3u:6u))break;
    }
}
namespace unified {int count();int appAt(int);int fileAt(int);int lastScroll();}
int extra(){return searching()?int(files.size()+picks.size()):0;}
int total(){return unified::active?unified::count():int(results.size())+extra();}
int firstApps(){return min(3,int(results.size()));}
int appIndex(int i){
    if(unified::active)return unified::appAt(i);
    if(i<firstApps())return i;
    return i<firstApps()+extra()?-1:i-extra();
}
void shortcuts(vector<Entry>& out,const Str& root,const Str& parent,int depth,bool desktop=false){
    if(depth>10)return;
    WIN32_FIND_DATAW fd{};
    HANDLE h=FindFirstFileW((root+(desktop?L"\\*.lnk":L"\\*")).c_str(),&fd);
    if(h==INVALID_HANDLE_VALUE)return;
    do{
        Str name=fd.cFileName,path=root+L"\\"+name;
        if(name==L"."||name==L".."||(fd.dwFileAttributes&(FILE_ATTRIBUTE_HIDDEN|FILE_ATTRIBUTE_REPARSE_POINT)))continue;
        if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY){
            if(desktop)continue;
            auto count=out.size();
            shortcuts(out,path,parent+name+L"/",depth+1);
            if(out.size()>count&&none_of(out.begin(),out.end(),[&](auto& a){return a.folder&&a.name==name&&a.parent==parent;}))
                out.push_back({name,lower(name),{},{},true,parent,true});
        }else if(lower(name).ends_with(L".lnk")||lower(name).ends_with(L".url")){
            name.resize(name.size()-4);
            auto id=ILCreateFromPathW(path.c_str());if(!id)continue;
            out.push_back({name,lower(name),Pidl(id,CoTaskMemFree),{},false,parent,false,path});
        }
    }while(FindNextFileW(h,&fd));
    FindClose(h);
}
vector<Entry> catalog(bool installedOnly=false,vector<appLaunch::Route>* index=nullptr){
    constexpr GUID appsFolder{0x1e87508d,0x89c2,0x42f0,{0x8a,0x7e,0x64,0x5a,0x0f,0x50,0xca,0x58}};
    constexpr GUID enumerate{0x94f60519,0x2850,0x4924,{0xaa,0x5a,0xd1,0x5e,0x84,0x86,0x80,0x39}};
    Ptr<IShellItem> folder;Ptr<IEnumShellItems> list;
    // A broken AppsFolder registration must not disable either Programs tree.
    if(SUCCEEDED(SHGetKnownFolderItem(appsFolder,KF_FLAG_DEFAULT,nullptr,IID_PPV_ARGS(&folder))))
        folder->BindToHandler(nullptr,enumerate,IID_PPV_ARGS(&list));
    vector<Entry> out;
    vector<appLaunch::Route> shell;
    while(list){
        Ptr<IShellItem> child;ULONG n=0;
        if(list->Next(1,&child,&n)!=S_OK||!n)break;
        PWSTR raw=nullptr;
        if(FAILED(child->GetDisplayName(SIGDN_NORMALDISPLAY,&raw))||!raw)continue;
        Str title=raw;CoTaskMemFree(raw);
        PIDLIST_ABSOLUTE id=nullptr;
        if(title.empty()||FAILED(SHGetIDListFromObject(child.Get(),&id))||!id)continue;
        Str target=appLaunch::shellPath(child.Get());
        out.push_back({title,lower(title),Pidl(id,CoTaskMemFree),{},false,L"",false,target});
        if(!installedOnly)shell.push_back(appLaunch::inspect(target,child.Get()));
    }
    if(installedOnly)return out;
    vector<Entry> links;
    for(int folderId:{CSIDL_PROGRAMS,CSIDL_COMMON_PROGRAMS}){
        wchar_t path[MAX_PATH]{};
        if(SUCCEEDED(SHGetFolderPathW(nullptr,folderId,nullptr,SHGFP_TYPE_CURRENT,path)))shortcuts(links,path,L"",0);
    }
    auto desktopStart=links.size();
    for(int folderId:{CSIDL_DESKTOPDIRECTORY,CSIDL_COMMON_DESKTOPDIRECTORY}){
        wchar_t path[MAX_PATH]{};
        if(SUCCEEDED(SHGetFolderPathW(nullptr,folderId,nullptr,SHGFP_TYPE_CURRENT,path))&&appLaunch::local(path))
            shortcuts(links,path,L"",0,true);
    }
    // Index every usable representation, including hidden duplicates. Search
    // keeps distinct arguments, working directories, identities and folder views.
    vector<Entry> merged;
    vector<appLaunch::Route> all;
    vector<pair<size_t,size_t>> visible;
    for(size_t i=0;i<links.size();++i){
        auto& link=links[i];
        if(link.folder){merged.push_back(std::move(link));continue;}
        auto candidate=appLaunch::inspect(link.target);
        bool desktop=i>=desktopStart;
        candidate.desktop=link.desktop=desktop;
        if(desktop&&(!candidate.available||!candidate.simple))continue;
        if(appLaunch::broken(candidate))continue;
        auto prior=find_if(visible.begin(),visible.end(),[&](auto slot){
            auto& other=merged[slot.first];
            return other.folded==link.folded&&appLaunch::compatible(all[slot.second],candidate);
        });
        if(prior==visible.end()||(!desktop&&merged[prior->first].parent!=link.parent)){
            link.duplicate=prior!=visible.end();
            visible.emplace_back(merged.size(),all.size());
            merged.push_back(std::move(link));
        }
        all.push_back(std::move(candidate));
    }
    for(size_t i=0;i<out.size();++i){
        auto& candidate=shell[i];
        if(candidate.simple&&!appLaunch::exists(candidate.exe))continue;
        bool equivalent=any_of(visible.begin(),visible.end(),[&](auto slot){
            auto& r=all[slot.second];
            return merged[slot.first].folded==out[i].folded&&r.available&&appLaunch::compatible(r,candidate);
        });
        if(!equivalent)merged.push_back(std::move(out[i]));
        all.push_back(std::move(candidate));
    }
    if(index)*index=std::move(all);
    out=std::move(merged);
    stable_sort(out.begin(),out.end(),[](auto& a,auto& b){return a.folder!=b.folder?a.folder:StrCmpLogicalW(a.name.c_str(),b.name.c_str())<0;});
    return out;
}
Art artwork(const Pidl& item){
    PWSTR raw=nullptr;
    if(item&&SUCCEEDED(SHGetNameFromIDList(item.get(),SIGDN_PARENTRELATIVEPARSING,&raw))&&raw){
        Str appId=raw;CoTaskMemFree(raw);
        if(appId.find(L"!")!=Str::npos&&!lower(appId).starts_with(L"spotify"))try{
            auto app=winrt::Windows::ApplicationModel::AppInfo::GetFromAppUserModelId(appId);
            if(app)if(auto logo=logoFor(app.DisplayInfo(),L"",192.f)){
                // Some package logos are square Start tiles with a tiny mark and opaque padding.
                if(logo->w>=48&&logo->data[3]<245)return fitAppIcon(logo);
            }
        }catch(...){}
    }
    Ptr<IShellItemImageFactory> source;
    if(!item||FAILED(SHCreateItemFromIDList(item.get(),IID_PPV_ARGS(&source))))return {};
    HBITMAP image=nullptr;
    if((FAILED(source->GetImage({128,128},SIIGBF_ICONONLY|SIIGBF_BIGGERSIZEOK,&image))&&
       FAILED(source->GetImage({48,48},SIIGBF_ICONONLY,&image)))||!image)return {};
    Ptr<IWICImagingFactory> factory;Ptr<IWICBitmap> bitmap;Art result;
    if(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)))&&
       SUCCEEDED(factory->CreateBitmapFromHBITMAP(image,nullptr,WICBitmapUsePremultipliedAlpha,&bitmap)))result=fromWic(bitmap.Get());
    DeleteObject(image);return fitAppIcon(result);
}
#include "StartPins.h"
#include "LaunchUI.h"
#include "StartWeb.h"
#include "QuickAnswer.h"
void clearCard(){card={};previewPending=false;if(!test)KillTimer(pop,97);}
int last(){if(unified::active)return unified::lastScroll();if(searching())return max(0,total()-capacity());return max(0,((int(results.size())+cols()-1)/cols())*cols()-capacity());}
bool fetching=false;
void loadIcons(){
    if(showingPins()){pinArt();return;}
    if(!test&&panel==START_APPS&&searching()){
        vector<Str> paths;
        for(int i=scroll;i<min(total(),scroll+capacity());i++){
            int k=unified::active?unified::fileAt(i):i-firstApps()-int(picks.size());
            if(k<0||k>=int(files.size()))continue;
            auto& f=files[k];
            if(f.folder||f.requested||!previewable(f.path))continue;
            f.requested=true;paths.push_back(f.path);
        }
        if(!paths.empty())background([paths,to=bar,token=revision.load()]{
            for(auto& path:paths){
                if(token!=revision.load())return;
                auto art=thumbnail(path);if(!art)continue;
                post(to,[path,art,token]{
                    if(panel!=START_APPS||revision.load()!=token)return;
                    for(auto& f:files)if(f.path==path)f.preview=art;
                    queueSearchDraw();
                });
            }
        });
    }
    if(test||fetching||panel!=START_APPS)return;
    vector<pair<int,Pidl>> requests;
    for(int i=scroll;i<min(total(),scroll+capacity());i++){
        int index=appIndex(i);if(index<0)continue;
        int j=results[index];auto& a=apps[j];
        if(a.folder){
            int n=0;
            for(int k=0;k<int(apps.size());++k){
                auto& child=apps[k];if(child.parent!=a.parent+a.name+L"/")continue;
                if(!child.fetched){child.fetched=true;requests.emplace_back(k,child.item);}
                if(++n==4)break;
            }
        }
        if(a.fetched)continue;
        a.fetched=true;requests.emplace_back(j,a.item);
    }
    if(requests.empty())return;
    fetching=true;
    background([requests,rev=version,to=bar]{
        vector<pair<int,Art>> art;
        for(auto& [j,id]:requests)try{art.emplace_back(j,artwork(id));}catch(...){}
        post(to,[rev,art]{
            fetching=false;
            if(rev==version)for(auto& [j,img]:art)apps[j].image=img;
            if(panel==START_APPS){drawPanel();loadIcons();}
        });
    });
}
void recordLaunch(const Entry&);
void openEntry(Entry app){
    if(test)return;
    auto path=pinTarget(app);
    hidePanel();
    if(openApplication(path,app.item))recordLaunch(app);
}
#include "Hub.h"
Str launchKey(const Entry& e){
    return to_wstring(hash<Str>{}(e.parent+L"/"+e.folded));
}
void recordLaunch(const Entry& e){
    if(test||e.folder)return;
    auto key=launchKey(e);int& count=launchCounts[key];count=min(9999,count+1);
    WritePrivateProfileStringW(L"LaunchCounts",key.c_str(),to_wstring(count).c_str(),settings.c_str());
}
void rankMatches(vector<int>& matches){
    if(launchCounts.empty())return;
    map<int,int> scores;
    for(int i:matches){
        auto entry=launchCounts.find(launchKey(apps[i]));
        scores[i]=entry==launchCounts.end()?0:entry->second;
    }
    stable_sort(matches.begin(),matches.end(),[&](int a,int b){return scores.at(a)>scores.at(b);});
}
#include "UnifiedSearch.h"
#include "SearchView.h"
void refreshSearchHistory(){
    matchHistory();unified::compose();
}
void filter(){
    unified::reset();
    // Keep explicit routes and parameterized shortcuts. A bare name goes through All.
    if(unified::plainShortcut(query))hub::reset();
    else if(hub::route())return;
    if(query.empty())unified::current=opt.search.category;
    if(query.empty())querySelected=false;
    answer=convertQuery(query);
    if(answer.empty())answer=Calculation{query}.result();copied=false;caret=true;
    Str key=lower(term());results.clear();vector<int> other;
    bool intent=localIntent();
    destination=intent||online()?Str{}:site(term());
    unified::active=!key.empty()&&!intent&&!online()&&answer.empty()&&destination.empty();
    partial=false;scheduleFiles(intent);previewSearch();
    if(unified::active){
        unified::providers(key);
        keyboardFocus=false;over=-1;selected=scroll=0;
        refreshSearchHistory();loadIcons();return;
    }
    if(showingPins()){
        if(home()&&!style13::applications){keyboardFocus=false;over=-1;selected=scroll=0;matchHistory();return;}
        for(int i=0;i<int(pinned.size());i++)if(pinned[i].parent==currentParent())results.push_back(i);
    }else if(!localIntent()&&!online()&&destination.empty()&&answer.empty())for(int i=0;i<int(apps.size());i++){
        if(key.empty()&&!allApps&&apps[i].parent!=location)continue;
        if(key.empty()&&allApps&&apps[i].folder)continue;
        if((!key.empty()||allApps)&&apps[i].duplicate)continue;
        auto at=apps[i].folded.find(key);
        if(at==0)results.push_back(i);
        else if(at!=Str::npos||desk::fuzzy(apps[i].folded,key))other.push_back(i);
    }
    if(!key.empty()&&!showingPins()){rankMatches(results);rankMatches(other);}
    results.insert(results.end(),other.begin(),other.end());
    for(auto& glow:pinGlows)glow={};
    keyboardFocus=false;over=-1;selected=scroll=0;matchHistory();loadIcons();
}
void start(){
    unified::newSession();
    header=style13::headerMode?39:0;desk::resetIndex();
    static bool ranked=false;
    if(!test&&!ranked){
        vector<wchar_t> data(32768);
        GetPrivateProfileSectionW(L"LaunchCounts",data.data(),DWORD(data.size()),settings.c_str());
        for(auto p=data.data();*p;p+=wcslen(p)+1){
            Str row=p;auto at=row.find(L'=');
            if(at!=Str::npos)launchCounts[row.substr(0,at)]=clamp(_wtoi(p+at+1),0,9999);
        }
        ranked=true;
    }
    if(!test)SetTimer(pop,87,clamp(GetCaretBlinkTime(),250u,1200u),nullptr);
    historyOpen=false;readPins();category=0;pinFolder.clear();refreshSuggestions();location.clear();browseFolders=allApps=false;query.clear();filter();
    refreshCatalog();
}

void refreshCatalog(){
    if(loading||test||closing||inMenu||GetTickCount64()<nextCatalog)return;
    nextCatalog=GetTickCount64()+30000;
    loading=true;
    background([to=bar]{
        vector<Entry> data;vector<appLaunch::Route> index;try{data=catalog(false,&index);}catch(...){}
        post(to,[data=std::move(data),index=std::move(index)]()mutable{
            loading=false;
            if(!closing&&(!data.empty()||!index.empty())&&!hub::previewing){
                bool changed=index.size()!=routes.size()||!equal(index.begin(),index.end(),routes.begin(),[](auto& a,auto& b){
                    return a.path==b.path&&a.id==b.id&&a.exe==b.exe&&a.args==b.args&&a.work==b.work&&a.available==b.available;
                });
                routes=std::move(index);
                indexPins();
                bool same=!changed&&data.size()==apps.size()&&equal(data.begin(),data.end(),apps.begin(),[](auto& a,auto& b){return a.name==b.name&&a.parent==b.parent&&a.folder==b.folder&&a.target==b.target;});
                if(same){
                    for(int i=0;i<int(apps.size());i++)apps[i].item=std::move(data[i].item);
                }else{
                    auto keep=unified::anchor();
                    ++version;apps=std::move(data);
                    if(panel==START_APPS&&!hub::active){
                        if(unified::active){
                            results.clear();unified::local.clear();unified::providers(lower(term()));
                            unified::compose(keep);loadIcons();
                        }else filter();
                    }
                }
            }
            if(panel==START_APPS)drawPanel();
        });
    });
}

int hit(int x,int y){
    if(hub::active)return hub::hitRow(x,y);
    if(unified::active)return unified::hit(x,y);
    if(y>=bodyHeight()||x<16||x>=width()-16)return -1;
    if(searching()){
        if(y<resultTop()||y>=resultTop()+capacity()*50)return -1;
        int index=scroll+(y-resultTop())/50;return index<total()?index:-1;
    }
    if(home()&&y>=141&&y<141+homeRows()*31){
        int n=(y-141)/31;if(n<int(picks.size()))return -2-n;
    }
    if(y<gridY()||y>=gridY()+gridRows()*rowHeight)return -1;
    if((x-16)/pitch()>=cols()||(x-16)%pitch()<2||(x-16)%pitch()>=pitch()-2||(y-gridY())%rowHeight>=rowHeight-4)return -1;
    int n=scroll+(y-gridY())/rowHeight*cols()+(x-16)/pitch();
    return n<int(results.size())?n:-1;
}
void paintContent(Paint& p){
    int w=width(),h=bodyHeight();


    p.box(14,13,w-28,55,14,white,.067f);
    p.glyph(0xE721,43,40,20,accent);
    Str visible=query;float tw=textWidth(visible);
    while(!visible.empty()&&tw>w-176){
        visible.erase(0,IS_HIGH_SURROGATE(visible[0])?2:1);tw=textWidth(visible);
    }
    if(querySelected)p.box(66,26,tw+6,29,4,white,.28f);
    p.text(query.empty()?L"Search apps, files or the web, or enter an address":visible,69,13,w-173,55,19,query.empty()?dim:white);
    if(caret&&!querySelected)p.box(66+tw+(visible.empty()?0:4),28,1.6f,25,.8f,accent);
    p.glyph(0xE81C,w-82,40,18,historyOpen?white:dim);
    p.glyph(0xE711,w-41,40,13,dim);
    if(hub::active){hub::paint(p);return;}
    if(unified::active){unified::paint(p);return;}
    if(searching()){
        bool direct=!destination.empty(),math=!answer.empty();
        paintCard(p,online()?156:84);
        if(direct||math||online()){
            p.box(18,84,w-36,64,12,accent,.095f);
            p.glyph(math?0xE8EF:0xE774,48,116,22,accent);
            Str label=math?L"=  "+answer:direct?destination:L"Search Google for  "+term();
            p.text(compact(label,max(12,(w-220)/10)),77,84,w-223,64,math?22:16,white,false,true);
            if(!conversionInfo.empty())p.text(conversionInfo,27,153,w-55,30,12,dim);
            p.text(ratePending?L"":math?(copied?L"Copied":L"Copy   Ctrl+C"):direct?L"Open   Enter":L"Search   Enter",w-154,84,114,64,13,accent,false,true,false,true);
            return;
        }
        int originalWidth=w,selection=over<0?selected:over;
        int fileAt=selection-firstApps()-int(picks.size());
        if(appearance::previewPane&&plusui::quick&&w>=740&&appIndex(selection)<0&&fileAt>=0&&fileAt<int(files.size())){
            auto& f=files[fileAt];int side=222;w-=side;
            int top=resultTop(),room=h-62-top;
            p.box(w,top,side-16,room,14,white,.06f);
            if(!paintThumbnail(p,f.preview,w+103,top+90,142))p.glyph(f.folder?0xe8b7:0xe8a5,w+103,top+90,45,accent);
            p.text(compact(f.name,25),w+8,top+169,190,28,13,white,true,true);
            p.text(f.folder?L"Enter to open":L"Space for Quick View",w+8,top+198,190,24,12,dim,true);
        }
        for(int i=scroll;i<min(total(),scroll+capacity());i++){
            int y=resultTop()+(i-scroll)*50;
            if(i==(over<0?selected:over))p.box(15,y,w-30,48,10,white,.095f);
            int app=appIndex(i),k=i-firstApps();Str name,detail,kind;Art art;wchar_t symbol=0xE8A5;
            if(app>=0){
                auto& a=apps[results[app]];art=a.folder?a.image:packs::lookup(a.target,a.name,a.image);name=a.name;detail=a.parent;
                kind=a.folder?L"Folder":L"App";symbol=a.folder?0xE8B7:0xECAA;
            }else if(k<int(picks.size())){
                auto& s=suggestions[picks[k]];art=packs::recent(s.path,s.name,s.image);name=s.name;detail=s.path.substr(0,s.path.find_first_of(L"?#"));
                kind=s.kind==5?L"Drift":s.kind==2?L"Recent":s.kind==4?L"Last visited":s.kind?L"Suggested":L"Frequent";symbol=s.kind==5?0xE713:s.kind==2?0xE8A5:0xE774;
            }else{
                auto& file=files[k-picks.size()];art=packs::recent(file.path,file.name,file.preview);name=file.name;detail=file.path;
                kind=file.folder?L"Folder":L"File";if(file.folder)symbol=0xE8B7;
            }
            if(!paintThumbnail(p,art,43,y+24,app<0?38.f:28.f))p.glyph(symbol,43,y+24,18,dim);
            auto needle=lower(term());auto match=lower(name).find(needle);
            if(!needle.empty()&&match!=Str::npos&&match+needle.size()<size_t((w-188)/8)){
                float x=70+textWidth(name.substr(0,match),14);
                p.box(x-1,y+(detail.empty()?14:5),textWidth(name.substr(match,needle.size()),14)+4,19,4,accent,.19f);
            }
            p.text(compact(name,(w-188)/8),70,y+(detail.empty()?0:2),w-191,detail.empty()?48:25,14,white,false,true);
            if(!detail.empty())p.text(compact(detail,(w-180)/6),70,y+24,w-187,20,12,dim);
            if(selected==i&&app<0&&(k>=int(picks.size())||suggestions[picks[k]].kind==2))kind=L"Tab · Actions";
            if(over==i)p.glyph(0xE712,w-39,y+24,17,white);else p.text(kind,w-122,y,87,48,12,dim,false,false,false,true);
        }
        w=originalWidth;
        if(!total())p.text(looking?L"Searching files…":localIntent()?L"Try   / invoice *.pdf     ·     D: video:     ·     folder:photos":L"No local matches · Press Enter to search Google",24,resultTop()+2,w-48,53,14,dim,true);
        p.box(16,h-53,w-32,1,0,white,.09f);
        p.text(looking?L"Indexing…   ·   "+to_wstring(files.size())+L" files":partial?L"More in Explorer   Ctrl+F":L"Search PC   Ctrl+F    ·    Refresh   F5",26,h-51,w/2-28,45,13,accent,false,true);
        p.text(L"Google results  ›",w/2,h-51,w/2-27,45,13,dim,false,true,false,true);
        return;
    }
    if(bare())return;
    if(home()){
        const wchar_t* badges[]={L">",L"/",L"?",L"=",L"↗"};
        const wchar_t* labels[]={L"Commands",L"Find files",L"Search web",L"Calculate",L"All prefixes"};
        int count=w>=600?5:4;
        for(int i=0;i<count;i++){
            int x=22+i*(w-44)/count;
            p.box(x,79,24,21,6,white,.088f);if(i==4)p.glyph(0xE774,x+12,89,15,white);else p.text(badges[i],x,79,24,21,13,accent,true,true);
            p.text(w<520?(i==0?L"Help":i==1?L"Files":i==2?L"Web":L"Calc"):labels[i],x+29,78,(w-44)/count-30,23,12,dim);
        }
        if(homeRows()){
            p.text(sources[tab],26,109,w-100,27,13,white,false,true);
            if(picks.empty())p.text(L"No suggestions yet",26,140,w-54,30,13,dim);
        }
        for(int i=0;i<min(homeRows(),int(picks.size()));i++){
            auto& s=suggestions[picks[i]];int y=141+i*31;
            if(over==-2-i)p.box(16,y,w-32,30,8,white,.09f);
            if(!paintLogo(p,packs::recent(s.path,s.name,s.image),30,y+6,19)){
                if(s.path.starts_with(L"https://www.youtube.com/")||s.path.starts_with(L"https://youtube.com/")){
                    p.box(29,y+8,21,15,4,0xFF0033);p.glyph(0xE768,40,y+15,9,white);
                }else p.glyph(s.kind==2?0xE8A5:0xE774,39,y+15,14,dim);
            }
            Str title=compact(s.name,max(8,(w-180)/14));
            float left=60+textWidth(title,13)+6;
            p.text(title,60,y,left-60,30,13,white);
            Str hint=s.kind==2?L"Show in Explorer":shortAddress(s.path);
            p.text(L"—  "+hint,left,y,max(1.f,w-left-62),30,13,dim);
            if(over==-2-i)p.glyph(0xE712,w-39,y+15,17,white);
        }
    }
    if(miniHome())return;
    int top=gridY()-(home()?(width()<700?105:73):39);
    if(home())for(int i=0;i<int(categories.size());i++){
        int cell=categoryWidth(i),left=18+(width()<700?i%5:i)*cell,row=categoryTop()+(width()<700?i/5:0)*32;
        if(i==category||i==dragPin.page)p.box(left,row,cell-2,28,9,white,i==dragPin.page?.28f:.125f);
        if(i==dragPin.page)p.box(left,row,cell-2,28,9,white,.5f,true);
        p.text(compact(categories[i],max(4,(cell-5)/6)),left,row,cell-2,28,12,i==category?white:dim,true,i==category);
    }
    if(!home())p.glyph(0xE72B,34,top+17,15,white);
    Str heading=!pinFolder.empty()?pinFolder.substr(rootFor(category).size(),pinFolder.size()-rootFor(category).size()-1):allApps?L"All apps":location.empty()?(browseFolders?L"Folders":L"Applications"):location.substr(0,location.size()-1);
    p.text(compact(heading,max(6,(w-265)/8)),home()?25:55,top,w-270,34,15,white,false,true);
    if(showingPins()){p.box(w-217,top+3,80,28,9,white,.08f);p.text(L"+  Add",w-217,top+3,80,28,13,white,true,true);}
    p.text(allApps?L"Folders":L"All apps  ›",w-141,top,111,34,13,accent,false,true,false,true);
    if(showingPins()&&results.empty()){
        p.text(home()?L"Add apps or folders to this page":L"Add apps to this folder",18,gridY()+18,w-36,34,13,dim,true);
        return;
    }
    if(remaining()>0)motion::request();
    p.dc->PushAxisAlignedClip(D2D1::RectF(12,gridY()-3,w-12,bodyHeight()),D2D1_ANTIALIAS_MODE_ALIASED);
    if(dragPin.moved&&dragPin.merge<0&&dragPin.page<0){
        auto gap=slotPoint(dragPin.gap);
        p.box(gap.x-pitch()/2+3,gap.y,pitch()-6,rowHeight-5,13,white,.045f);
        p.box(gap.x-pitch()/2+3,gap.y,pitch()-6,rowHeight-5,13,white,.15f,true);
    }
    if(results.empty())p.text(loading?L"Loading apps…":L"No matching apps",10,gridY(),w-20,46,14,dim,true);
    for(int i=scroll;i<min(int(results.size()),scroll+capacity());i++){
        if(dragPin.moved&&i==dragPin.from)continue;
        auto& a=listing()[results[i]];auto [cx,y]=tilePoint(i);
        float left=cx-pitch()/2+2;
        if(dragPin.merge==i)p.box(left,y,pitch()-4,rowHeight-4,13,white,.55f,true);
        bool hovering=(i==over&&!dragPin.moved)||(keyboardFocus&&over==-1&&i==selected);
        float glow=pinGlows[(i-scroll)%128].display(hovering?1.f:0.f,false,115);
        if(glow>.001f)p.box(left,y,pitch()-4,rowHeight-4,13,white,.095f*glow);
        drawTile(p,a,cx,y);
        Str name=compact(a.name,max(6,(pitch()-6)/6));
        for(int n=int(name.size());n>5&&textWidth(name,12)>pitch()-8;)name=compact(a.name,--n);
        p.text(name,left,y+49,pitch()-4,23,12,white,true);
    }
    p.dc->PopAxisAlignedClip();
    if(last()){
        int length=gridRows()*rowHeight,t=max(22,length*capacity()/(last()+capacity()));
        p.box(w-9,gridY()+scroll*(length-t)/last(),3,t,1.5f,white,.32f);
    }

}
void launch(int i){
    if(test||i<0||i>=total())return;
    if(unified::active){
        using namespace unified;
        auto h=unified::list.at(i);
        if(h.kind==Expand){more(i);return;}
        if(h.kind==Destination){unified::open(unified::catalog[h.index]);return;}
        if(h.kind==Online){resultsView::open();return;}
        if(h.kind==Local){remember();revealPath(files[h.index].path);return;}
        if(h.kind==Recent){remember();useSuggestion(suggestions[picks[h.index]]);return;}
    }
    remember();int k=i-firstApps(),app=appIndex(i);
    if(app<0){
        if(k<int(picks.size()))useSuggestion(suggestions[picks[k]]);
        else revealPath(files[k-picks.size()].path);
        return;
    }
    i=app;
    auto& a=listing()[results[i]];
    if(showingPins()&&a.folder){pinFolder=a.parent+a.name+L"/";filter();drawPanel();return;}
    if(a.folder){pinFolder.clear();location=a.parent+a.name+L"/";allApps=false;query.clear();filter();drawPanel();return;}
    openEntry(a);
}
void back(){
    pinFolder.clear();allApps=false;
    if(location.empty())browseFolders=false;
    if(!location.empty()){location.pop_back();location.resize(location.find_last_of(L"/")+1);}
    query.clear();filter();
}
void accept(){
    if(!answer.empty())copyAnswer();
    else if(!destination.empty()){auto url=destination;remember();hidePanel();browserTab(url);}
    else if(online())resultsView::open();
    else if(total())launch(selected);
    else if(localIntent())searchPC();
    else if(!unified::active&&!looking&&searching()&&opt.search.enabled[searchPrefs::Suggestions])resultsView::open();
}
void click(int x,int y){
    querySelected=false;
    if(y<70){
        if(x>=width()-64){
            if(query.empty()){hidePanel();return;}
            query.clear();filter();
        }
        caret=true;drawPanel();return;
    }
    if(searching()){
        if(unified::active){
            int cat=unified::tabAt(x,y);if(cat>=0){unified::change(cat);return;}
            if(!card.url.empty()&&y>=112&&y<227){auto url=card.url;remember();hidePanel();browserTab(url);return;}
            launch(hit(x,y));return;
        }
        int cardY=online()?156:84;
        if(!card.url.empty()&&y>=cardY&&y<cardY+115){
            Str link=card.url;remember();hidePanel();browserTab(link);return;
        }
        if(!answer.empty()||!destination.empty()||online()){
            if(y>=84&&y<148)accept();
            return;
        }
        if(y>=bodyHeight()-53){if(x<width()/2)searchPC();else resultsView::open();return;}
    }else{
        if(bare())return;
        if(home()&&y>=77&&y<=102&&x>=22){
            int action=(x-22)/((width()-44)/(width()>=600?5:4));
            query=action==0?L">help":action==1?L"/":action==2?L"?":action==3?L"=":L">prefixes";
            filter();drawPanel();
            return;
        }
        if(!miniHome())if(int page=categoryAt(x,y);page>=0){selectPage(page);return;}
        if(!miniHome()&&y>=gridY()-(home()?(width()<700?105:73):39)&&y<gridY()){
            if(showingPins()&&x>=width()-225&&x<width()-141){addMenu();return;}
            if(x>=width()-141){pinFolder.clear();browseFolders=allApps;allApps=!allApps;location.clear();filter();}
            else if(!home()&&x<55)back();
            drawPanel();return;
        }
    }
    int i=hit(x,y);
    if(i<=-2){useSuggestion(suggestions[picks[-2-i]]);return;}
    launch(i);
}
void wheel(int step){
    if(resultsView::active)return;
    if(hub::active){hub::move(-step*(hub::grid?hub::limit():2));return;}
    if(resultsView::active||historyOpen)return;
    keyboardFocus=false;over=-1;scroll=clamp(scroll-(searching()?2:cols())*step,0,last());selected=scroll;loadIcons();drawPanel();
}
void key(WORD vk,bool ctrl=(GetKeyState(VK_CONTROL)&0x8000)!=0){
    if(resultsView::active){if(vk==VK_ESCAPE){resultsView::hide();drawPanel();}else if(!resultsView::movie.empty()){
        if(!ctrl)resultsView::videoKey(vk);
    }else if(ctrl&&vk==VK_RETURN)webSearch();return;}
    if(unified::active&&!hub::active&&!historyOpen){
        if((ctrl&&vk==VK_TAB)||(ctrl&&(vk==VK_LEFT||vk==VK_RIGHT))||(ctrl&&vk>='1'&&vk<='6')){
            int delta=(vk==VK_LEFT||(vk==VK_TAB&&GetKeyState(VK_SHIFT)<0))?-1:1;
            unified::change(vk>='1'&&vk<='6'?vk-'1':(unified::current+delta+searchPrefs::Tabs)%searchPrefs::Tabs);
            return;
        }
        if(vk==VK_TAB||vk==VK_APPS){unified::fileAction(selected,false);return;}
    }
    if(vk==VK_TAB&&!historyOpen){
        if(hub::active&&selected>=0&&selected<int(hub::rows.size())){
            auto path=hub::rows[selected].file;
            if(!path.empty()){desk::fileMenu(path);return;}
            if(query.starts_with(L"@")){int n=int(hub::rows.size());hub::move((selected+(GetKeyState(VK_SHIFT)<0?n-1:1))%n-selected);return;}
        }else if(!hub::active&&searching()){
            int pick=selected-firstApps();
            if(pick>=0&&pick<int(picks.size())&&suggestions[picks[pick]].kind==2){desk::fileMenu(suggestions[picks[pick]].path,true);return;}
            int k=pick-int(picks.size());
            if(k>=0&&k<int(files.size())){desk::fileMenu(files[k].path);return;}
        }
    }
    if(ctrl&&vk=='Z'){plusui::undoLast();filter();drawPanel();return;}
    if(!historyOpen&&hub::active){
        if(vk==VK_ESCAPE&&hub::previewing){hub::endPreview();return;}
        if(vk==VK_TAB&&!hub::rows.empty()&&hub::rows[selected].title.starts_with(L">")){hub::set(hub::rows[selected].title);return;}
        if(vk==VK_RETURN){hub::execute(selected);return;}
        if(vk==VK_UP||vk==VK_DOWN){hub::move((vk==VK_UP?-1:1)*(hub::grid?hub::columns():1));return;}
        if(hub::grid&&(vk==VK_LEFT||vk==VK_RIGHT||vk==VK_NEXT||vk==VK_PRIOR)){
            hub::move(vk==VK_LEFT?-1:vk==VK_RIGHT?1:vk==VK_NEXT?hub::limit():-hub::limit());return;
        }
    }
    if(vk==VK_F5&&searching()){refreshVersion=GetTickCount64()+1;nextCatalog=0;refreshCatalog();filter();drawPanel();return;}
    if(historyOpen&&vk!=VK_ESCAPE){historyOpen=false;if(vk==VK_RETURN){drawPanel();return;}}
    if(ctrl){
        if(vk==0x4C){querySelected=!query.empty();caret=true;drawPanel();return;}
        if(vk==0x41){querySelected=!query.empty();drawPanel();return;}
        if(querySelected&&(vk==0x43||vk==0x58)){
            if(picker::copy(query)&&vk==0x58){replaceSelection();filter();drawPanel();}
            return;
        }
        if(vk==VK_RETURN){webSearch();return;}
        if(vk==0x43){copyAnswer();return;}
        if(vk==0x46){if(term().empty()){query=L"/";filter();drawPanel();}else searchPC();return;}
        if(vk==0x56&&OpenClipboard(pop)){
            auto data=GetClipboardData(CF_UNICODETEXT);
            auto s=data?static_cast<const wchar_t*>(GlobalLock(data)):nullptr;
            if(s){
                if(*s>=32)replaceSelection();
                bool terminalText=query.starts_with(L"> ")||(query.empty()&&s[0]==L'>'&&s[1]==L' ')||(query==L">"&&s[0]==L' ');
                auto beforePaste=query;
                size_t maxLength=terminalText?4096:lower(query).starts_with(L">qr ")?1200:120;
                int i=0;
                for(;s[i]>=32&&query.size()<maxLength;++i)query+=s[i];
                if(terminalText&&s[i]){query=beforePaste;utility::tell(L"Paste long or multiline commands inside the terminal.");}
                else if(s[i]>=32&&maxLength>120)query.resize(1201,L' ');
                GlobalUnlock(data);
            }
            CloseClipboard();filter();drawPanel();return;
        }
    }
    if(querySelected&&vk==VK_DELETE){replaceSelection();filter();drawPanel();return;}
    if(querySelected&&(vk==VK_LEFT||vk==VK_RIGHT||vk==VK_HOME||vk==VK_END)){
        querySelected=false;caret=true;drawPanel();return;
    }
    if(vk==VK_ESCAPE){
        if(historyOpen){historyOpen=false;drawPanel();return;}
        if(!query.empty()){query.clear();filter();}
        else if(!home())back();
        else{hidePanel();return;}
    }else if(vk==VK_RETURN){accept();return;}
    else if(total()){
        int n=total(),step=searching()?1:cols();
        if(vk==VK_DOWN||vk==VK_UP)selected+=vk==VK_DOWN?step:-step;
        else if(vk==VK_LEFT||vk==VK_RIGHT)selected+=vk==VK_RIGHT?1:-1;
        else if(vk==VK_NEXT||vk==VK_PRIOR)selected+=vk==VK_NEXT?capacity():-capacity();
        else if(vk==VK_HOME||vk==VK_END)selected=vk==VK_HOME?0:n-1;
        else return;
        keyboardFocus=true;over=-1;selected=clamp(selected,0,n-1);if(unified::active)unified::ensure();else scroll=clamp(scroll,max(0,(selected/step+1)*step-capacity()),selected/step*step);
        loadIcons();
    }
    drawPanel();
}
void character(wchar_t c){
    // Backspace arrives as WM_CHAR. Consume it here so it cannot delete the query too.
    if(c==8&&resultsView::active&&!resultsView::movie.empty()){
        resultsView::hide();drawPanel();return;
    }
    if(resultsView::active)return;
    if(c==8&&hub::previewing){hub::endPreview();return;}
    if(c==L' '&&plusui::quick&&keyboardFocus&&hub::active&&selected>=0&&selected<int(hub::rows.size())&&!hub::rows[selected].file.empty()){
        hub::preview(hub::rows[selected].file);return;
    }
    if(c==L' '&&plusui::quick&&keyboardFocus&&searching()&&!historyOpen&&!hub::active&&unified::active&&unified::fileAction(selected,true))return;
    if(c==L' '&&plusui::quick&&keyboardFocus&&searching()&&!historyOpen&&!hub::active&&!unified::active){
        int pick=selected-firstApps();
        if(pick>=0&&pick<int(picks.size())){
            auto& suggestion=suggestions[picks[pick]];
            if(suggestion.kind==2){hub::preview(suggestion.path);return;}
        }
        int k=pick-int(picks.size());
        if(k>=0&&k<int(files.size())){hub::preview(files[k].path);return;}
    }
    caret=true;
    if(querySelected&&(c==8||c==127)){replaceSelection();filter();drawPanel();return;}
    if(c>=32)replaceSelection();
    if(c==8&&!query.empty()){
        bool pair=IS_LOW_SURROGATE(query.back());query.pop_back();
        if(pair&&!query.empty()&&IS_HIGH_SURROGATE(query.back()))query.pop_back();
    }else if(c==127)query.clear();
    else if(c>=32&&query.size()<(query.starts_with(L"> ")?4096:lower(query).starts_with(L">qr ")?1200:120))query+=c;
    else return;
    filter();drawPanel();
}
Str pagePrompt(Str existing);
#include "StartActions.h"
}
void showStart();
