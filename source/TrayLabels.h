#pragma once
namespace trayLabel {
// Provider strings are UTF-16. Never classify a script, alphabet or a long
// localized status as corrupt. Some providers expose serialized bytes in a
// wide string. Look for repeated packed field names, even on odd boundaries.
inline bool malformed(const Str& s){
    size_t letters=0,fields=0;
    bool underscore=false;
    auto finish=[&]{
        if(underscore&&letters>=8)++fields;
        letters=0;underscore=false;
    };
    auto byte=[&](unsigned value){
        if((value>='a'&&value<='z')||(value>='A'&&value<='Z'))++letters;
        else if(value=='_'&&letters)underscore=true;
        else finish();
    };
    for(size_t i=0;i<s.size();++i){
        unsigned c=s[i];
        if(c>=0xd800&&c<=0xdbff){
            if(++i>=s.size()||s[i]<0xdc00||s[i]>0xdfff)return true;
            finish();continue;
        }
        if((c>=0xdc00&&c<=0xdfff)||c>=0xfffe||(c>=0xfdd0&&c<=0xfdef)||
           (c<32&&c!='\t'&&c!='\n'&&c!='\r')||(c>=0x7f&&c<=0x9f))return true;
        if(s.size()>=10){byte(c&255);byte(c>>8);}
    }
    finish();
    return fields>=2;
}
inline Str initial(const Str& name){
    return name.substr(0,!name.empty()&&name[0]>=0xd800&&name[0]<=0xdbff?2:1);
}
inline Str clip(const Str& text,int limit){
    auto result=compact(text,limit);
    if(result.size()>=2&&result.back()==L'…'&&
       result[result.size()-2]>=0xd800&&result[result.size()-2]<=0xdbff)
        result.erase(result.size()-2,1);
    return result;
}
// Ephemeral UI key only. Never use a rejected label as a path or save it
// as a pin. Click matching still uses the original host, runtime and name.
inline Str temporaryKey(HWND host,const vector<int>& runtime){
    Str key=L"uia:temporary/"+to_wstring(uintptr_t(host));
    for(int n:runtime)key+=L"/"+to_wstring(n);
    return key;
}
}
