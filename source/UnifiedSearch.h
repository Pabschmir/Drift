#pragma once
namespace unified {
using namespace searchPrefs;
#include "SearchCatalog.h"
enum Kind { App, Destination, Local, Recent, Online, Expand };
struct Hit {
    Kind kind;
    int index,group,score;
    bool heading=false,best=false;
    int height()const{return (heading?24:0)+(kind==Expand?34:48);}
};
bool active=false;
int current=All,hot=-1;
array<bool,Count> expanded{};
vector<Hit> list,local;
size_t fixedLinks=0;
void reset(){
    active=false;hot=-1;list.clear();local.clear();expanded.fill(false);
}
void newSession(){
    reset();current=opt.search.category;
    if(fixedLinks)catalog.resize(fixedLinks);
}
bool filesEnabled(){
    return (current==All||current==Documents)&&opt.search.enabled[Items];
}
bool foldersEnabled(){
    return (current==All||current==Directories)&&opt.search.enabled[Dirs];
}
bool wantsIndex(){return !active||filesEnabled()||foldersEnabled();}
bool maySuggest(){
    return opt.search.enabled[Suggestions]&&(current==All||current==Web);
}
int groupTab(int group){
    if(group==Applications)return Apps;
    if(group==Files)return Documents;
    if(group==Folders)return Directories;
    return group==Other?All:Settings;
}
bool shown(int group){
    if(current!=All&&current!=groupTab(group))return false;
    if(group==ModernPages)return opt.search.enabled[Modern];
    if(group==Classic)return opt.search.enabled[searchPrefs::Panel];
    if(group==Drift)return opt.search.enabled[Internal];
    if(group==Files)return filesEnabled();
    if(group==Folders)return foldersEnabled();
    return true;
}
// Single adjacent swap, missing letter, extra letter or substitution in a long word.
bool nearWord(wstring_view a,wstring_view b){
    if(a.size()<5||b.size()<4)return false;
    if(a.size()<b.size())swap(a,b);
    if(a.size()>b.size()+1)return false;
    size_t i=0;while(i<b.size()&&a[i]==b[i])++i;
    if(i==b.size())return true;
    if(a.size()!=b.size())return a.substr(i+1)==b.substr(i);
    return a.substr(i+1)==b.substr(i+1)||(i+1<a.size()&&a[i]==b[i+1]&&a[i+1]==b[i]&&a.substr(i+2)==b.substr(i+2));
}
struct Matcher {
    wstring_view key;
    vector<wstring_view> words;
    explicit Matcher(wstring_view k):key(k){
        for(size_t p=0;p<k.size();){
            auto end=k.find(' ',p);if(end!=p)words.push_back(k.substr(p,end-p));
            if(end==k.npos)break;
            p=end+1;
        }
    }
    int score(wstring_view name,wstring_view alias={})const{
        if(name.starts_with(L">"))name.remove_prefix(1);
        if(key.empty())return 0;
        if(name==key)return 100;
        if(name.starts_with(key))return 90;
        if(!alias.empty()&&alias==key)return 89;
        if(name.find(key)!=key.npos)return 82;
        if(key.size()<2)return 0;
        int rank=78;
        for(auto word:words){
            if(name.find(word)!=key.npos)continue;
            auto match=alias.find(word);
            if(match!=key.npos&&(word.size()>=3||!match||alias[match-1]==' ')){
                bool exact=(!match||alias[match-1]==' ')&&(match+word.size()==alias.size()||alias[match+word.size()]==' ');
                rank=min(rank,exact?76:61);continue;
            }
            if(word.size()<5||word.size()>28)return 0;
            bool similar=false;
            for(auto field:{name,alias}){
                while(!field.empty()){
                    auto end=field.find(' ');
                    if(nearWord(word,field.substr(0,end))){similar=true;break;}
                    if(end==field.npos)break;
                    field.remove_prefix(end+1);
                }
                if(similar)break;
            }
            if(!similar)return 0;
            rank=44;
        }
        return words.empty()?0:rank;
    }
};
wstring_view aliasFor(wstring_view name){
    if(name==L"visual studio code")return L"vscode vs code editor";
    if(name==L"microsoft edge")return L"edge browser internet";
    if(name==L"google chrome"||name==L"mozilla firefox"||name==L"zen browser")return L"browser internet";
    if(name==L"windows terminal")return L"terminal command line";
    if(name==L"command prompt")return L"cmd console";
    if(name==L"file explorer")return L"explorer files folders this pc";
    if(name==L"notepad")return L"text editor notes";
    if(name==L"calculator")return L"calc math";
    return {};
}
void providers(const Str& key){
    initialize();
    if(!fixedLinks)fixedLinks=catalog.size();
    if(catalog.size()==fixedLinks)addLocalCommands();
    Matcher m(key);
    // The catalog already merged equivalent launch commands. Titles are only
    // used to suppress the built-in destination when a real app is present.
    set<wstring_view> titles;
    struct Ranked{int index,score,count;};
    vector<Ranked> matches;
    for(int i=0;i<int(apps.size());i++){
        auto& a=apps[i];int section=a.folder?Folders:Applications;
        if(!shown(section)||a.duplicate)continue;
        int score=m.score(a.folded,aliasFor(a.folded));if(!score)continue;
        if(!a.folder)titles.insert(a.folded);
        int launches=0;
        if(!launchCounts.empty())if(auto it=launchCounts.find(launchKey(a));it!=launchCounts.end())launches=it->second;
        matches.push_back({i,score,launches});
    }
    stable_sort(matches.begin(),matches.end(),[](auto& a,auto& b){return pair{a.score,a.count}>pair{b.score,b.count};});
    for(auto& a:matches){
        int g=apps[a.index].folder?Folders:Applications;
        local.push_back({App,int(results.size()),g,a.score+(g==Applications&&opt.search.enabled[Priority]?6:0)});
        results.push_back(a.index);
    }
    for(int i=0;i<int(catalog.size());i++){
        auto& d=catalog[i];if(!d.available||!shown(d.group))continue;
        int score=m.score(d.folded,d.aliases);if(!score||!available(d))continue;
        if((d.group==Applications||d.group==Classic)&&titles.contains(d.folded))continue;
        if(d.group==Other)score=min(66,score-14);
        else if(d.group!=Applications&&!opt.search.enabled[Priority])score++;
        else if(d.group==Applications&&opt.search.enabled[Priority])score+=6;
        local.push_back({Destination,i,d.group,score});
    }
}
int top(){return hasCard()?235:112;}
int room(){return max(72,bodyHeight()-top()-47);}
int visible(int first){
    int n=0,left=room();
    for(int i=first;i<int(list.size());i++){
        left-=list[i].height();if(left<0&&n)break;++n;
    }
    return n;
}
int lastScroll(){
    int i=int(list.size()),left=room();
    while(i>0&&(left-=list[i-1].height())>=0)--i;
    return min(i,max(0,int(list.size())-1));
}
void ensure(){
    selected=clamp(selected,0,max(0,int(list.size())-1));
    scroll=clamp(scroll,0,min(selected,lastScroll()));
    while(scroll<selected&&scroll+visible(scroll)<=selected)++scroll;
}
int indexAt(int n,Kind kind){return n>=0&&n<int(list.size())&&list[n].kind==kind?list[n].index:-1;}
Str identity(const Hit& h){
    switch(h.kind){
        case App:{auto& a=apps[results[h.index]];return L"a"+a.parent+L"/"+a.folded+L"|"+a.target;}
        case Destination:return L"d"+to_wstring(h.index);
        case Local:return L"f"+files[h.index].path;
        case Recent:{auto& s=suggestions[picks[h.index]];return (s.kind==2?L"f":L"r")+s.path;}
        case Expand:return L"e"+to_wstring(h.group);
        case Online:return L"w";
    }
    return {};
}
Str anchor(){
    if(!active||selected<0||selected>=int(list.size()))return {};
    if(!keyboardFocus&&!scroll&&selected==0)return {};
    return identity(list[selected]);
}
void compose(Str keep={}){
    if(!active)return;
    array<vector<Hit>,Count> groups;
    for(auto h:local)groups[h.group].push_back(h);
    set<Str> paths;
    for(int i=0;i<int(files.size());i++){
        auto& f=files[i];int g=f.folder?Folders:Files;
        if(!shown(g)||!paths.insert(lower(f.path)).second)continue;
        groups[g].push_back({Local,i,g,clamp(71-f.rank*9,30,74)});
    }
    for(int i=0;i<int(picks.size());i++){
        auto& s=suggestions[picks[i]];
        if(s.kind==2){
            int g=s.folder?Folders:Files;
            if(shown(g)&&paths.insert(lower(s.path)).second)groups[g].push_back({Recent,i,g,35});
        }else if(maySuggest()&&paths.insert(s.path).second)groups[Other].push_back({Recent,i,Other,25});
    }
    if(current==Web||maySuggest())groups[Other].push_back({Online,0,Other,1});
    list.clear();
    int best=-1,score=0;
    for(int g:opt.search.order){
        auto& v=groups[g];if(v.empty())continue;
        stable_sort(v.begin(),v.end(),[](auto& a,auto& b){return a.score>b.score;});
        if(current==All&&v[0].score>score){best=g;score=v[0].score;}
    }
    if(best>=0){
        auto h=groups[best].front();h.best=h.heading=true;list.push_back(h);
    }
    for(int g:opt.search.order){
        auto& v=groups[g];int from=g==best?1:0,count=int(v.size())-from;
        if(count<=0)continue;
        // An arriving batch must not fold the user's selection behind Show more.
        if(!keep.empty()&&current==All&&!expanded[g])
            for(int i=from+3;i<int(v.size());i++)if(identity(v[i])==keep){expanded[g]=true;break;}
        int n=current==All&&!expanded[g]?min(count,3):count;
        for(int i=0;i<n;i++){
            auto h=v[from+i];h.heading=!i&&(current==All||current==Settings);
            list.push_back(h);
        }
        if(n<count)list.push_back({Expand,count-n,g,0});
    }
    if(!keep.empty())for(int i=0;i<int(list.size());i++)if(identity(list[i])==keep){selected=i;break;}
    over=-1;ensure();
}
int tabAt(int x,int y){
    if(!active||y<74||y>=106||x<16||x>=width()-16)return -1;
    return ((x-15)*int(Tabs)-1)/(width()-32);
}
int previewWidth();
int hit(int x,int y){
    if(x<16||x>=width()-16-previewWidth()||y<top()||y>=bodyHeight()-46)return -1;
    int pos=top(),end=scroll+visible(scroll);
    for(int n=scroll;n<end;n++){
        auto& h=list[n];if(y<pos+h.height())return y>=pos+(h.heading?24:0)?n:-1;
        pos+=h.height();
    }
    return -1;
}
void change(int n){
    if(n==current||n<0||n>=Tabs)return;
    current=n;filter();keyboardFocus=true;drawPanel();
}
void more(int i){
    auto g=list[i].group;expanded[g]=true;compose();selected=i;ensure();loadIcons();drawPanel();
}
int count(){return int(list.size());}
int appAt(int i){return indexAt(i,App);}
int fileAt(int i){return indexAt(i,Local);}
bool fileAction(int i,bool preview){
    auto j=fileAt(i),k=indexAt(i,Recent);
    Str path;
    if(j>=0)path=files[j].path;
    else if(k>=0&&suggestions[picks[k]].kind==2)path=suggestions[picks[k]].path;
    else return false;
    if(!test){
        if(preview)hub::preview(path);else desk::fileMenu(path,k>=0);
    }
    return true;
}
bool plainShortcut(const Str& s){
    static const set<Str> simple{L"power",L"wifi",L"audio",L"bluetooth",L"crosshair",L"xhair",L"notes",L"converter",L"translate",L"screenshot",L"ocr",L"gamemode",L"clip",L"stash",L"recent",L"pin screenshot",L"undo",L"speedtest",L"uninstall"};
    return simple.contains(lower(s));
}
void windowsPrefix(Str q){
    initialize();Matcher m(q);
    for(auto& d:catalog)if(d.group==ModernPages&&d.available&&(q.empty()||m.score(d.folded,d.aliases)||d.target.substr(12).find(q)!=Str::npos)){
        hub::add(d.title,L"Windows Settings",[d]{open(d);});
        hub::rows.back().symbol=d.icon;
    }
}

}
