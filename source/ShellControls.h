// Never simulate Win+A/Win+N. Unknown Windows formats are read-only.
namespace switches {
int state[2]={-1,-1};
const wchar_t* label(int i){return state[i]<0?L"Unavailable":state[i]?L"On":L"Off";}
struct Quiet: IUnknown {
    virtual HRESULT STDMETHODCALLTYPE selected(PWSTR*)=0;
    virtual HRESULT STDMETHODCALLTYPE selectProfile(PCWSTR)=0;
};
int quiet(bool change){
    static constexpr GUID cls={0xf53321fa,0x34f8,0x4b7f,{0xb9,0xa3,0x36,0x18,0x77,0xcb,0x94,0xcf}};
    static constexpr GUID iid={0x6bff4732,0x81ec,0x4ffb,{0xae,0x67,0xb6,0xc1,0xbc,0x29,0x63,0x1f}};
    Ptr<Quiet> q;
    if(FAILED(CoCreateInstance(cls,nullptr,CLSCTX_ALL,iid,(void**)q.GetAddressOf())))return -1;
    constexpr auto off=L"Microsoft.QuietHoursProfile.Unrestricted",on=L"Microsoft.QuietHoursProfile.PriorityOnly";
    auto read=[&](){
        PWSTR s=nullptr;
        if(FAILED(q->selected(&s))||!s)return -1;
        int value=!wcscmp(s,off)?0:(!wcscmp(s,on)||!wcscmp(s,L"Microsoft.QuietHoursProfile.AlarmsOnly"))?1:-1;
        CoTaskMemFree(s);return value;
    };
    int value=read();
    if(change&&value>=0){q->selectProfile(value?off:on);return read();}
    return value;
}
int nightState(const vector<BYTE>& b){
    constexpr BYTE head[]={0x43,0x42,1,0,10,2,1,0,42,6};
    if((b.size()!=41&&b.size()!=43)||!equal(begin(head),end(head),b.begin())||
        b[18]!=b.size()-22||!equal(head,head+4,b.begin()+19)||b[15]!=42||b[16]!=43||b[17]!=14)return -1;
    for(int i=10;i<=14;i++)if(bool(b[i]&128)!=(i!=14))return -1;
    int n=b.size()==43?25:23;
    if(n==25&&(b[23]!=16||b[24]!=0))return -1;
    if(b[n]!=208||b[n+1]!=10||b[n+3]!=198||b[n+4]!=20)return -1;
    return n==25;
}
bool flipNight(vector<BYTE>& b){
    int old=nightState(b);if(old<0)return false;
    unsigned long long stamp=0;
    for(int i=14;i>=10;i--)stamp=(stamp<<7)|(b[i]&127);
    stamp=max(stamp+1,(unsigned long long)time(nullptr));
    if(stamp>=(1ULL<<35))return false;
    for(int i=10;i<=14;i++,stamp>>=7)b[i]=BYTE((stamp&127)|(i<14?128:0));
    if(old)b.erase(b.begin()+23,b.begin()+25);else b.insert(b.begin()+23,{16,0});
    b[18]=BYTE(b.size()-22);b[old?25:27]=2; // manual override
    return nightState(b)==!old;
}
int nightLight(bool change){
    constexpr auto key=LR"(Software\Microsoft\Windows\CurrentVersion\CloudStore\Store\DefaultAccount\Current\default$windows.data.bluelightreduction.bluelightreductionstate\windows.data.bluelightreduction.bluelightreductionstate)";
    auto read=[&](){
        vector<BYTE> data(64);DWORD n=DWORD(data.size());
        if(RegGetValueW(HKEY_CURRENT_USER,key,L"Data",RRF_RT_REG_BINARY,nullptr,data.data(),&n))n=0;
        data.resize(n);return data;
    };
    auto original=read(),next=original;
    if(!change||!flipNight(next))return nightState(original);
    HKEY h{};
    if(!RegOpenKeyExW(HKEY_CURRENT_USER,key,0,KEY_SET_VALUE,&h)){
        if(read()==original)RegSetValueExW(h,L"Data",0,REG_BINARY,next.data(),DWORD(next.size()));
        RegCloseKey(h);
    }
    return nightState(read());
}
bool refresh(){
    if(test)return false;
    int a=nightLight(false),b=quiet(false);
    bool changed=a!=state[0]||b!=state[1];state[0]=a;state[1]=b;return changed;
}
}
void systemSwitch(bool dnd){
    if(test)return;
    switches::refresh();
    int old=switches::state[dnd];
    if(old>=0)switches::state[dnd]=dnd?switches::quiet(true):switches::nightLight(true);
    controlHint=old<0||old==switches::state[dnd]?L"Windows did not change this setting":L"";
    drawPanel();drawBar();
}
#include "Preview.h"
