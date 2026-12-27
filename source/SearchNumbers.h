#pragma once
bool normalizeNumber(Str& input,bool money){
    auto first=input.find_first_of(L"0123456789.,");
    if(first==Str::npos)return false;
    auto stop=input.find_first_not_of(L"0123456789.,",first);
    Str n=input.substr(first,stop-first);
    auto last=n.find_last_of(L".,");
    if(last==Str::npos)return true;
    auto sep=n.find_first_of(L".,");
    // A single three-digit group is ambiguous. Prefer grouping for money.
    bool grouped=sep>0&&sep<=3&&n.size()-last==4&&n.substr(0,sep)!=L"0"&&
                 (money||sep!=last)&&n.find(n[last]==L'.'?L',':L'.')==Str::npos;
    size_t decimal=grouped?n.size():last;
    if(sep<decimal){
        if(!sep||sep>3||(decimal-sep)%4||(!grouped&&n[sep]==n[last]))return false;
        for(size_t i=sep;i<decimal;i++)
            if((i-sep)%4==0?n[i]!=n[sep]:!iswdigit(n[i]))return false;
    }
    Str out=n.substr(0,decimal);if(sep<decimal)erase(out,n[sep]);
    if(!grouped)out+=L"."+n.substr(last+1);
    input.replace(first,n.size(),out);return true;
}
Str groupedCurrency(Str value){
    int point=int(value.find(L'.'));
    for(int i=point-3;i>(value.starts_with(L"-")?1:0);i-=3)value.insert(i,L",");
    return value;
}
