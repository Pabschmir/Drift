#pragma once
Str conversionInfo;
bool ratePending=false;
Str normalizedUnit(Str s){
    s=lower(s);erase_if(s,[](auto c){return iswspace(c);});
    static const map<Str,Str> aliases={
        {L"c",L"°c"},{L"celsius",L"°c"},{L"f",L"°f"},{L"fahrenheit",L"°f"},{L"kelvin",L"k"},
        {L"miles",L"mi"},{L"mile",L"mi"},{L"feet",L"ft"},{L"foot",L"ft"},{L"inches",L"in"},{L"inch",L"in"},
        {L"kilometer",L"km"},{L"kilometers",L"km"},{L"kilometres",L"km"},{L"meters",L"m"},{L"metres",L"m"},
        {L"pounds",L"lb"},{L"pound",L"lb"},{L"lbs",L"lb"},{L"kgs",L"kg"},{L"kilograms",L"kg"},{L"grams",L"g"},
        {L"litres",L"l"},{L"liters",L"l"},{L"gallons",L"usgal"},{L"gal",L"usgal"},{L"kph",L"km/h"},
        {L"kmh",L"km/h"},{L"m2",L"m²"},{L"ft2",L"ft²"},{L"sqft",L"ft²"},{L"sqm",L"m²"},
        {L"swedishcrown",L"sek"},{L"swedishcrowns",L"sek"},{L"swedishkronor",L"sek"},{L"kronor",L"sek"},
        {L"norwegiankroner",L"nok"},{L"danishkroner",L"dkk"},{L"icelandickrona",L"isk"},
        {L"dollars",L"usd"},{L"euros",L"eur"},{L"yen",L"jpy"},{L"rupiah",L"idr"},
        {L"£",L"gbp"},{L"$",L"usd"},{L"€",L"eur"},{L"rp",L"idr"}
    };
    if(s.size()>3)for(auto u:units::groups.back()){
        Str name=lower(u.description);erase_if(name,[](auto c){return iswspace(c);});
        if(s==name||s==name+L"s")return lower(u.name);
    }
    auto it=aliases.find(s);return it==aliases.end()?s:it->second;
}
Str convertQuery(Str s,bool request=true){
    conversionInfo.clear();ratePending=false;
    s=lower(s);
    if(s.starts_with(L"="))s.erase(0,1);
    auto split=s.find(L" to ");if(split==Str::npos)return {};
    Str left=s.substr(0,split),right=normalizedUnit(s.substr(split+4));
    if(right.empty())return {};
    bool money=any_of(units::groups.back().begin(),units::groups.back().end(),[&](auto u){return normalizedUnit(u.name)==right;});
    if(!normalizeNumber(left,money))return {};
    wchar_t* end=nullptr;double value=wcstod(left.c_str(),&end);
    if(end==left.c_str()||!isfinite(value))return {};
    auto source=normalizedUnit(end);
    for(auto& group:units::groups){
        auto findUnit=[&](const Str& name){return find_if(group.begin(),group.end(),[&](auto u){return normalizedUnit(u.name)==name;});};
        auto from=findUnit(source),to=findUnit(right);
        if(from==group.end()||to==group.end())continue;
        bool currency=&group==&units::groups.back();
        if(currency){
            namespace pad=utility::pad;
            if(request&&!test)pad::fetchRates();
            if(!pad::rates.contains(from->name)||!pad::rates.contains(to->name)){
                ratePending=true;return pad::loading?L"Getting reference rates…":L"Rates unavailable · Enter to retry";
            }
            value=value/pad::rates.at(from->name)*pad::rates.at(to->name);
            conversionInfo=L"Frankfurter · Reference rates "+pad::rateDate;
        }else value=units::convert(value,*from,*to);
        if(!isfinite(value))return {};
        if(abs(value)<1e-12)value=0;
        wchar_t text[384]{};swprintf(text,384,currency?L"%.2f":L"%.10g",value);
        return (currency?groupedCurrency(text):Str(text))+L" "+to->name;
    }
    return {};
}
// Keep only explicit actions in memory for this Drift session.
vector<Str> history;
bool historyOpen=false;
ULONGLONG historyStart=0;
void remember(){
    if(test||query.empty())return;
    auto value=query;
    if(value.find(L"://")!=Str::npos)value=value.substr(0,value.find_first_of(L"?#"));
    erase(history,value);history.insert(history.begin(),value);
    if(history.size()>10)history.pop_back();
}
void blink(){
    caret=!caret;
    if(ratePending&&!utility::pad::loading)answer=convertQuery(query,false);
    drawPanel();
}
void copyAnswer(){
    if(ratePending){answer=convertQuery(query);drawPanel();return;}
    if(!answer.empty()){copied=picker::copy(answer);if(copied)remember();drawPanel();}
}
