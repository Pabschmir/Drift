#pragma once
// Calendar days use local civil time. Relative hours are elapsed time.
namespace reminder {
struct Request { Str label,stamp,display; };
inline int number(const Str& text){
    if(text.empty()||text.size()>6||text.find_first_not_of(L"0123456789")!=Str::npos)return -1;
    return int(wcstol(text.c_str(),nullptr,10));
}
inline Request parse(Str phrase,time_t now){
    Str q=phrase;for(auto& ch:q)ch=towlower(ch);
    if(q.starts_with(L"me ")){q.erase(0,3);phrase.erase(0,3);}
    auto sep=q.find(L" to ");if(sep==Str::npos)return {};
    Str label=phrase.substr(sep+4);
    if(label.find_first_not_of(L" \t")==Str::npos)return {};
    q.resize(sep);tm t{};if(localtime_s(&t,&now))return {};
    time_t when=0;
    if(q.starts_with(L"in ")){
        auto end=q.find_first_not_of(L"0123456789",3);
        if(end==Str::npos)return {};
        int amount=number(q.substr(3,end-3));if(amount<=0)return {};
        auto unit=q.substr(end);unit.erase(0,unit.find_first_not_of(L' '));
        int scale=unit==L"m"||unit==L"min"||unit==L"mins"||unit==L"minute"||unit==L"minutes"?1:
            unit==L"h"||unit==L"hr"||unit==L"hours"||unit==L"hour"?60:
            unit==L"d"||unit==L"day"||unit==L"days"?1440:0;
        if(!scale||amount>525600/scale)return {};
        if(scale==1440){t.tm_mday+=amount;t.tm_isdst=-1;when=mktime(&t);}
        else when=now+amount*scale*60;
    }else{
        bool tomorrow=q==L"tomorrow"||q.starts_with(L"tomorrow ");
        bool today=q==L"today"||q.starts_with(L"today ");
        if(tomorrow||today)q.erase(0,tomorrow?9:6);
        if(q.empty()&&tomorrow)q=L"9am";
        if(q.starts_with(L"at "))q.erase(0,3);
        bool pm=q.ends_with(L"pm"),ampm=pm||q.ends_with(L"am");
        if(ampm){q.resize(q.size()-2);if(q.ends_with(L" "))q.pop_back();}
        auto colon=q.find(L':');int h=number(q.substr(0,colon)),m=colon==Str::npos?0:number(q.substr(colon+1));
        if(h<0||h>23||m<0||m>59||(ampm&&(h<1||h>12)))return {};
        if(ampm)h=h%12+(pm?12:0);
        t.tm_hour=h;t.tm_min=m;t.tm_sec=0;t.tm_isdst=-1;t.tm_mday+=tomorrow;
        when=mktime(&t);
        if(!today&&!tomorrow&&when<=now){++t.tm_mday;t.tm_isdst=-1;when=mktime(&t);}
        if(t.tm_hour!=h||t.tm_min!=m)return {};
    }
    if(when<=now||localtime_s(&t,&when))return {};
    wchar_t stamp[24]{},display[48]{};
    wcsftime(stamp,24,L"%Y%m%d%H%M",&t);wcsftime(display,48,L"%Y-%m-%d  %H:%M",&t);
    return {label,stamp,display};
}
}