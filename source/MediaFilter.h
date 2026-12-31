#pragma once
namespace shelfui {inline Str mediaToken(Str);}
// Stable Windows media identities only. No playback titles or browsing history.
struct MediaFilter {
    static constexpr int limit=24;
    bool browsers=true;
    vector<Str> excluded;
    bool operator==(const MediaFilter&)const=default;
    static bool browser(const Str& key){
        for(auto name:{L"chrome",L"msedge",L"firefox",L"zen",L"brave",L"opera",L"opera_gx",L"vivaldi",L"chromium",L"waterfox",L"librewolf",L"arc",L"floorp"})
            if(key==name)return true;
        return key.starts_with(L"bravesoftware.brave")||key.starts_with(L"mozilla.firefox")||key.starts_with(L"operasoftware.opera");
    }
    bool listed(const Str& key)const{return find(excluded.begin(),excluded.end(),key)!=excluded.end();}
    bool accepts(const Str& id)const{
        if(browsers&&excluded.empty())return true;
        auto key=shelfui::mediaToken(id);
        return (browsers||!browser(key))&&!listed(key);
    }
    bool add(const Str& id){
        auto key=shelfui::mediaToken(id);
        if(key.empty()||key.size()>160||key.find_first_of(L"\r\n\"")!=Str::npos||listed(key)||excluded.size()>=limit)return false;
        excluded.push_back(key);return true;
    }
    int score(const Str& id,const Str& wanted,const Str& source,bool command,bool playing,bool active,bool current)const{
        if(!accepts(id))return -1;
        if(command&&!source.empty()){
            if(id!=source)return -1;
        }else if(wanted!=L"Automatic"&&wanted!=L"Spotify"&&wanted!=id&&accepts(wanted))return -1;
        return 8*playing+4*active+2*(wanted==L"Spotify"&&shelfui::mediaToken(id)==L"spotify")+current;
    }
};