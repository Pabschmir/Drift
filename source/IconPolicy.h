#pragma once
// Included in iconLibrary. No credentials, application names or paths in this ledger.
// Count attempts before dispatch, including interrupted requests across restarts.
struct Allowance {
    vector<long long> searches;
    map<wstring,long long> misses;
    long long retry=0;
    wstring cursor;
    static constexpr int limit=45;
    static wstring token(const wstring& key){return hash(winrt::to_string(key));}
    void readAt(const Path& base,long long now){
        auto file=base/L"allowance.json";
        if(!files::exists(file))return;
        auto doc=js::JsonObject::Parse(winrt::to_hstring(read(file)));
        retry=static_cast<long long>(doc.GetNamedNumber(L"retry"));
        cursor=field(doc,L"cursor");
        for(auto n:doc.GetNamedArray(L"searches")){
            auto when=static_cast<long long>(n.GetNumber());
            if(when+life>now)searches.push_back(when);
        }
        for(auto item:doc.GetNamedArray(L"misses")){
            auto o=item.GetObject();auto when=static_cast<long long>(o.GetNamedNumber(L"time"));
            if(when+7*86400>now)misses[field(o,L"id")]=when;
        }
    }
    void saveAt(const Path& base){
        js::JsonObject doc;js::JsonArray requests,absent;
        put(doc,L"cursor",cursor);
        for(auto n:searches)requests.Append(js::JsonValue::CreateNumberValue(double(n)));
        for(auto& [id,n]:misses){
            js::JsonObject o;put(o,L"id",id);
            o.SetNamedValue(L"time",js::JsonValue::CreateNumberValue(double(n)));absent.Append(o);
        }
        doc.SetNamedValue(L"searches",requests);doc.SetNamedValue(L"misses",absent);
        doc.SetNamedValue(L"retry",js::JsonValue::CreateNumberValue(double(retry)));
        atomicFile(base/L"allowance.json",winrt::to_string(doc.Stringify()));
    }
    void charge(const Path& base,long long now,const wstring& after={}){
        if(retry>now||searches.size()>=limit)throw Result::quota;
        if(!after.empty())cursor=after;
        searches.push_back(now);saveAt(base);
    }
};
