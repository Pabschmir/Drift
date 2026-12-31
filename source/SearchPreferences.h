#pragma once
// Section IDs are persistent. Tabs are filters and have their own independent IDs.
namespace searchPrefs {
enum Section { Applications, ModernPages, Classic, Drift, Files, Folders, Other, Count };
enum Tab { All, Apps, Settings, Documents, Directories, Web, Tabs };
const vector<Str> tabs{L"All",L"Apps",L"Settings",L"Files",L"Folders",L"Web"};
constexpr PCWSTR names[]={L"Applications",L"Windows Settings",L"Control Panel",L"Drift Settings",L"Files",L"Folders",L"Other results"};
constexpr PCWSTR labels[]={L"Prioritize applications",L"Show Windows settings",L"Show Control Panel",L"Show Drift settings",L"Show folders",L"Show files",L"Show web suggestions"};
enum Option { Priority, Modern, Panel, Internal, Dirs, Items, Suggestions, Options };
constexpr int first=4640,customize=first+1+Options,slot=customize+1;
bool customizing=false;
struct Config {
    int category=All;
    array<bool,Options> enabled{true,true,true,true,true,true,false};
    array<int,Count> order{Applications,ModernPages,Classic,Drift,Files,Folders,Other};
    void move(int from,int to){
        if(from<0||from>=Count||to<0||to>=Count)return;
        if(from<to)rotate(order.begin()+from,order.begin()+from+1,order.begin()+to+1);
        if(from>to)rotate(order.begin()+to,order.begin()+from,order.begin()+from+1);
    }
    Str encode()const{
        Str s=L"1";s+=wchar_t('0'+category);
        for(auto b:enabled)s+=b?L'1':L'0';
        for(auto n:order)s+=wchar_t('0'+n);
        return s;
    }
    static Config decode(const Str& s){
        Config c;
        if(s.size()!=2+Options+Count||s[0]!=L'1'||s[1]<L'0'||s[1]>=L'0'+Tabs)return {};
        c.category=s[1]-L'0';
        for(int i=0;i<Options;i++){
            if(s[i+2]!=L'0'&&s[i+2]!=L'1')return {};
            c.enabled[i]=s[i+2]==L'1';
        }
        int seen=0;
        for(int i=0;i<Count;i++){
            int v=s[2+Options+i]-L'0';
            if(v<0||v>=Count||(seen&(1<<v)))return {};
            c.order[i]=v;seen|=1<<v;
        }
        return c;
    }
    static Config read(const Str& path){
        wchar_t buf[48]{};
        GetPrivateProfileStringW(L"Launcher",L"SearchPreferences",L"",buf,48,path.c_str());
        return decode(buf);
    }
    bool save(const Str& path)const{
        return WritePrivateProfileStringW(L"Launcher",L"SearchPreferences",encode().c_str(),path.c_str())&&read(path).encode()==encode();
    }
};
}
