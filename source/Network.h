// Native Wi-Fi list. Saved profile credentials remain with Windows.
struct WifiRow {
    Str name,profile;
    GUID adapter{};
    DWORD strength=0;
    bool connected=false,secure=true;
};
struct WifiList {
    Str current,reason;
    vector<WifiRow> rows;
};
WifiList networks;
int networkScroll=0;
bool wifiBusy=false;
Str connecting,selectedWifi;
int pressedWifi=-1;Str pressedProfile;
ULONGLONG deadline=0;
Str ssidText(const DOT11_SSID& id){
    wchar_t text[64]{};
    if(id.uSSIDLength>sizeof(id.ucSSID))return {};
    int count=MultiByteToWideChar(CP_UTF8,0,(const char*)id.ucSSID,(int)id.uSSIDLength,text,63);
    return compact(Str(text,count),64);
}
struct Wlan {
    HANDLE h=nullptr;
    Wlan(){DWORD version=0;if(WlanOpenHandle(2,nullptr,&version,&h)!=ERROR_SUCCESS)h=nullptr;}
    ~Wlan(){if(h)WlanCloseHandle(h,nullptr);}
};
Str activeNetwork(){
    namespace net=winrt::Windows::Networking::Connectivity;
    try{
        for(auto p:net::NetworkInformation::GetConnectionProfiles()){
            if(!p.IsWlanConnectionProfile()||p.GetNetworkConnectivityLevel()==net::NetworkConnectivityLevel::None)continue;
            Str name=p.ProfileName().c_str();
            try{auto details=p.WlanConnectionProfileDetails();if(details){auto id=details.GetConnectedSsid();if(!id.empty())name=id.c_str();}}catch(...){}
            return compact(name,64);
        }
    }catch(...){}
    return {};
}
WifiList listWifi(bool refresh){
    WifiList result;result.current=activeNetwork();
    Wlan client;PWLAN_INTERFACE_INFO_LIST adapters=nullptr;
    if(!client.h||WlanEnumInterfaces(client.h,nullptr,&adapters)!=ERROR_SUCCESS||!adapters){
        result.reason=L"Windows Wi-Fi service unavailable";return result;
    }
    if(!adapters->dwNumberOfItems)result.reason=L"No Wi-Fi adapter found";
    for(DWORD i=0;i<adapters->dwNumberOfItems;i++){
        GUID guid=adapters->InterfaceInfo[i].InterfaceGuid;
        if(refresh&&WlanScan(client.h,&guid,nullptr,nullptr,nullptr)==0)Sleep(1250);
        PWLAN_AVAILABLE_NETWORK_LIST list=nullptr;
        DWORD e=WlanGetAvailableNetworkList(client.h,&guid,0,nullptr,&list);
        if(e||!list){
            result.reason=e==ERROR_ACCESS_DENIED?L"Allow location access to see networks":L"Network list unavailable";continue;
        }
        for(DWORD j=0;j<list->dwNumberOfItems;j++){
            auto& row=list->Network[j];auto name=ssidText(row.dot11Ssid);
            if(name.empty())continue;
            bool connected=(row.dwFlags&WLAN_AVAILABLE_NETWORK_CONNECTED)!=0;
            if(connected)result.current=name;
            Str saved=(row.dwFlags&WLAN_AVAILABLE_NETWORK_HAS_PROFILE)?row.strProfileName:L"";
            WifiRow item{name,saved,guid,row.wlanSignalQuality,connected,row.bSecurityEnabled!=FALSE};
            auto it=find_if(result.rows.begin(),result.rows.end(),[&](auto& n){return n.name==name&&n.secure==item.secure;});
            if(it==result.rows.end())result.rows.push_back(item);
            else if(connected||(!it->connected&&it->profile.empty()&&!saved.empty()))*it=item;
        }
        WlanFreeMemory(list);
    }
    WlanFreeMemory(adapters);
    stable_sort(result.rows.begin(),result.rows.end(),[](const auto& a,const auto& b){
        if(a.connected!=b.connected)return a.connected;
        if(a.profile.empty()!=b.profile.empty())return !a.profile.empty();
        return a.strength>b.strength;
    });
    if(!result.rows.empty())result.reason.clear();
    return result;
}
void queryNetworks(bool refresh=false){
    if(test||wifiBusy)return;
    wifiBusy=true;
    background([to=bar,refresh]{
        auto found=listWifi(refresh);
        post(to,[found]{
            if(!found.rows.empty()||networks.rows.empty()||wifi==0||!found.reason.empty())networks=found;
            wifiBusy=false;
            if(!connecting.empty()){
                if(any_of(networks.rows.begin(),networks.rows.end(),[](auto& n){return n.profile==connecting&&n.connected;})){
                    connecting.clear();networkScroll=0;
                }else if(GetTickCount64()>=deadline){networks.reason=L"Could not connect. Try again.";connecting.clear();}
                else SetTimer(bar,26,1100,nullptr);
            }
            drawPanel();
        });
    });
}
void joinSaved(WifiRow item){
    if(test||item.profile.empty()||item.connected||!connecting.empty())return;
    connecting=item.profile;deadline=GetTickCount64()+16000;networks.reason.clear();drawPanel();
    background([item,to=bar]{
        Wlan client;
        WLAN_CONNECTION_PARAMETERS params{};
        params.wlanConnectionMode=wlan_connection_mode_profile;
        params.strProfile=item.profile.c_str();params.dot11BssType=dot11_BSS_type_any;
        auto status=client.h?WlanConnect(client.h,&item.adapter,&params,nullptr):ERROR_INVALID_HANDLE;
        post(to,[status]{
            if(status){connecting.clear();networks.reason=L"Windows could not use this profile";}
            else SetTimer(bar,26,800,nullptr);
            drawPanel();
        });
    });
}
// Prefer the physical uplink even when a VPN owns the Windows internet profile.
bool wired=false,readingLink=false;
enum class LinkState{Checking,Offline,Local,Online};
LinkState linkState=LinkState::Checking;
LinkState connectivity(){
    namespace net=winrt::Windows::Networking::Connectivity;
    try{
        auto p=net::NetworkInformation::GetInternetConnectionProfile();
        if(p&&p.GetNetworkConnectivityLevel()==net::NetworkConnectivityLevel::InternetAccess)return LinkState::Online;
        for(auto profile:net::NetworkInformation::GetConnectionProfiles()){
            auto level=profile.GetNetworkConnectivityLevel();
            if(level==net::NetworkConnectivityLevel::InternetAccess)return LinkState::Online;
        }
        return LinkState::Offline;
    }catch(...){return LinkState::Checking;}
}
bool ethernetActive(){
    MIB_IF_TABLE2* table=nullptr;
    if(GetIfTable2(&table)!=NO_ERROR)return false;
    bool ethernet=false,wlan=false;
    for(ULONG i=0;i<table->NumEntries;++i){
        auto& a=table->Table[i];
        if(a.OperStatus!=IfOperStatusUp||!a.InterfaceAndOperStatusFlags.HardwareInterface)continue;
        if(a.Type==IF_TYPE_ETHERNET_CSMACD)ethernet=true;
        if(a.Type==IF_TYPE_IEEE80211)wlan=true;
    }
    FreeMibTable(table);
    if(!ethernet||!wlan)return ethernet;
    try{
        auto profile=winrt::Windows::Networking::Connectivity::NetworkInformation::GetInternetConnectionProfile();
        if(profile&&profile.IsWlanConnectionProfile())return false;
    }catch(...){}
    return true;
}
void readNetworkName(){
    if(test||readingLink)return;
    readingLink=true;
    background([to=bar]{
        bool cable=ethernetActive();
        auto ssid=activeNetwork();
        auto state=connectivity();
        if(state==LinkState::Offline&&(cable||!ssid.empty()))state=LinkState::Local;
        post(to,[ssid,cable,state]{readingLink=false;wired=cable;linkState=state;if(!wifiBusy)networks.current=ssid;drawPanel();});
    });
}
