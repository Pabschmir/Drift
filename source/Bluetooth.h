// Only send one-shot requests to the audio filters for the selected device.
// Re-enumerate for the result. A successful request is not a connection.
namespace blue {
namespace enumeration=winrt::Windows::Devices::Enumeration;
using Device=enumeration::DeviceInformation;
struct Row {Str id,name;bool connected=false;vector<Str> filters;Device nearby{nullptr};};
vector<Row> rows;
int scroll=0;
bool busy=false,reading=false,searching=false;
vector<Row> nearby;
bool scanning=false;
Str status,pendingId;
ULONGLONG deadline=0;
bool expected=false;
constexpr PROPERTYKEY containerKey={{0x8c7ed206,0x3f8a,0x4827,{0xb3,0xab,0xae,0x9e,0x1f,0xae,0xfc,0x6c}},2};
Str container(IMMDevice* endpoint){
    Ptr<IPropertyStore> props;PROPVARIANT value{};
    if(FAILED(endpoint->OpenPropertyStore(STGM_READ,&props)))return {};
    Str key;
    if(SUCCEEDED(props->GetValue(containerKey,&value))&&value.vt==VT_CLSID&&value.puuid){
        wchar_t s[64]{};StringFromGUID2(*value.puuid,s,64);key=lower(s);
    }
    PropVariantClear(&value);return key;
}
Ptr<IMMDeviceEnumerator> enumerator(){
    Ptr<IMMDeviceEnumerator> e;
    CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&e));return e;
}
vector<Row> paired(){
    map<Str,Row> found;
    namespace bt=winrt::Windows::Devices::Bluetooth;
    using Device=winrt::Windows::Devices::Enumeration::DeviceInformation;
    for(bool le:{false,true})try{
        auto match=le?bt::BluetoothLEDevice::GetDeviceSelectorFromPairingState(true):bt::BluetoothDevice::GetDeviceSelectorFromPairingState(true);
        vector<winrt::hstring> keys{L"System.Devices.Aep.ContainerId",L"System.Devices.Aep.IsConnected"};
        for(auto d:Device::FindAllAsync(match,std::move(keys),enumeration::DeviceInformationKind::AssociationEndpoint).get())try{
            Str id=d.Id().c_str(),name=d.Name().c_str();
            if(name.empty())continue;
            auto props=d.Properties();
            if(auto g=props.TryLookup(L"System.Devices.Aep.ContainerId")){
                auto key=winrt::unbox_value<winrt::guid>(g);
                if(key!=winrt::guid{})id=lower(winrt::to_hstring(key).c_str());
            }
            auto& r=found[id];r.id=id;r.name=name;
            r.connected|=winrt::unbox_value_or<bool>(props.TryLookup(L"System.Devices.Aep.IsConnected"),false);
        }catch(...){}
    }catch(...){}
    auto e=enumerator();Ptr<IMMDeviceCollection> endpoints;UINT count=0;
    if(e&&SUCCEEDED(e->EnumAudioEndpoints(eAll,DEVICE_STATE_ACTIVE|DEVICE_STATE_UNPLUGGED,&endpoints)))endpoints->GetCount(&count);
    for(UINT i=0;i<count;i++){
        Ptr<IMMDevice> endpoint;Ptr<IDeviceTopology> topology;Ptr<IConnector> connector;LPWSTR path=nullptr;
        if(FAILED(endpoints->Item(i,&endpoint))||FAILED(endpoint->Activate(__uuidof(IDeviceTopology),CLSCTX_ALL,nullptr,(void**)topology.GetAddressOf()))||
            FAILED(topology->GetConnector(0,&connector))||FAILED(connector->GetDeviceIdConnectedTo(&path))||!path)continue;
        Str filter=path;CoTaskMemFree(path);auto s=lower(filter);
        if(s.find(L"bthenum")==Str::npos&&s.find(L"bthhfenum")==Str::npos&&s.find(L"bthle")==Str::npos)continue;
        auto key=container(endpoint.Get());
        if(key.empty()){
            Ptr<IMMDevice> device;if(SUCCEEDED(e->GetDevice(filter.c_str(),&device)))key=container(device.Get());
        }
        if(key.empty())continue;
        auto& row=found[key];row.id=key;
        if(row.name.empty()){
            Ptr<IPropertyStore> props;PROPVARIANT v{};
            if(SUCCEEDED(endpoint->OpenPropertyStore(STGM_READ,&props))&&SUCCEEDED(props->GetValue(friendlyKey,&v))&&v.vt==VT_LPWSTR&&v.pwszVal)row.name=v.pwszVal;
            PropVariantClear(&v);
        }
        DWORD state=0;endpoint->GetState(&state);
        if(row.filters.empty())row.connected=false;
        row.connected|=state==DEVICE_STATE_ACTIVE;
        if(find(row.filters.begin(),row.filters.end(),filter)==row.filters.end())row.filters.push_back(filter);
    }
    vector<Row> result;
    for(auto& [key,r]:found)if(!r.name.empty())result.push_back(r);
    stable_sort(result.begin(),result.end(),[](auto& a,auto& b){return a.connected!=b.connected?a.connected>b.connected:a.name<b.name;});
    return result;
}
const auto& listed(){return searching?nearby:rows;}
int count(){return bluetooth==0?0:min(int(listed().size()),clamp(int((bottom-top)/dpi-160)/53,1,7));}
int height(){return 136+53*max(1,count());}
void refresh(){
    if(test||reading||busy)return;
    reading=true;
    background([to=bar]{
        vector<Row> next;
        try{next=paired();}catch(...){}
        post(to,[next]{
            rows=next;reading=false;
            if(!pendingId.empty()){
                auto found=find_if(rows.begin(),rows.end(),[](auto& row){return row.id==pendingId;});
                if(found!=rows.end()&&found->connected==expected){pendingId.clear();status.clear();readBluetoothNames();}
                else if(GetTickCount64()>=deadline){pendingId.clear();status=L"No change. Check the device and try again.";}
            }
            if(panel==BT_LIST)drawPanel();
        });
    });
}
void toggle(Row row){
    if(test||busy||!pendingId.empty()||row.filters.empty())return;
    busy=true;expected=!row.connected;status=expected?L"Connecting…":L"Disconnecting…";drawPanel();
    background([to=bar,row]{
        auto e=enumerator();bool sent=false;
        for(auto& path:row.filters){
            Ptr<IMMDevice> filter;Ptr<IKsControl> control;
            if(!e||FAILED(e->GetDevice(path.c_str(),&filter))||FAILED(filter->Activate(__uuidof(IKsControl),CLSCTX_ALL,nullptr,(void**)control.GetAddressOf())))continue;
            KSPROPERTY prop{};prop.Set={0x7fa06c40,0xb8f6,0x4c7e,{0x85,0x56,0xe8,0xc3,0x3a,0x12,0xe5,0x4d}};
            prop.Id=row.connected?1:0;prop.Flags=KSPROPERTY_TYPE_GET;ULONG bytes=0;
            sent|=SUCCEEDED(control->KsProperty(&prop,sizeof(prop),nullptr,0,&bytes));
        }
        post(to,[row,sent]{
            busy=false;
            if(sent){pendingId=row.id;deadline=GetTickCount64()+12000;}
            else status=L"Driver unavailable. Try Bluetooth settings.";
            refresh();drawPanel();
        });
    });
}
void discover(){
    if(scanning||busy||test||bluetooth!=1)return;
    searching=scanning=true;scroll=0;status.clear();nearby.clear();drawPanel();
    background([to=bar]{
        namespace bt=winrt::Windows::Devices::Bluetooth;
        vector<Row> result;
        for(bool le:{false,true})try{
            auto query=le?bt::BluetoothLEDevice::GetDeviceSelectorFromPairingState(false):bt::BluetoothDevice::GetDeviceSelectorFromPairingState(false);
            for(auto d:Device::FindAllAsync(query,{},enumeration::DeviceInformationKind::AssociationEndpoint).get()){
                if(!d.Name().empty()&&!d.Pairing().IsPaired()&&d.Pairing().CanPair())
                    result.push_back({d.Id().c_str(),d.Name().c_str(),false,{},d});
            }
        }catch(...){}
        post(to,[result]{scanning=false;nearby=result;if(panel==BT_LIST&&searching)drawPanel();});
    });
}
void pairDevice(Row row){
    if(test||busy||!row.nearby)return;
    busy=true;status=L"Pairing "+compact(row.name,22)+L"…";drawPanel();
    try{
        auto action=row.nearby.Pairing().PairAsync();
        action.Completed([to=bar](auto const& op,auto){
            bool ok=false;
            try{
                auto result=op.GetResults().Status();
                using Status=enumeration::DevicePairingResultStatus;
                ok=result==Status::Paired||result==Status::AlreadyPaired;
            }catch(...){}
            post(to,[ok]{
                busy=false;status=ok?L"Paired":L"Pairing failed. Try Windows settings.";
                if(ok){searching=false;scroll=0;refresh();}
                drawPanel();
            });
        });
    }catch(...){busy=false;status=L"Pairing unavailable. Try Windows settings.";drawPanel();}
}
void paint(Paint& p){
    p.glyph(0xE72B,29,28,15,dim);p.text(L"Bluetooth",53,7,150,40,18,white,false,true);
    p.glyph(0xE72C,241,28,15,dim);
    bool on=bluetooth==1;
    p.box(272,17,46,22,11,on?accent:slate);p.box(motion::radioSwitch[1].display(on?297:276),20,16,16,8,on?night:dim);
    Str line=!status.empty()?status:!controlHint.empty()?controlHint:bluetooth==0?L"Bluetooth is off":bluetooth<0?L"Bluetooth unavailable":searching?L"Nearby devices":L"Paired devices";
    p.text(compact(line,45),19,48,310,26,13,accent,false,true);
    scroll=clamp(scroll,0,max(0,int(listed().size())-count()));
    if(!count())p.text(bluetooth==0?L"Turn on Bluetooth to connect":searching?(scanning?L"Looking for nearby devices…":L"No discoverable devices found"):reading?L"Checking devices…":L"No paired devices found",12,79,320,46,13,dim,true);
    for(int i=0;i<count();i++){
        auto& r=listed()[scroll+i];int y=78+53*i;
        p.box(14,y,316,49,10,white,(r.connected?.13f:.07f)+.06f*motion::hover(i,14,y,316,49));
        p.glyph(r.filters.empty()?0xE702:0xE7F6,34,y+24,16);
        p.text(compact(r.name,23),55,y+3,170,23,13,white,false,true);
        p.text(searching?L"Nearby":r.connected?L"Connected":L"Paired",55,y+24,160,19,12,dim);
        p.text(searching?L"Pair":r.filters.empty()?L"Manage ↗":r.connected?L"Disconnect":L"Connect",221,y,105,49,12,accent,true,true);
    }
    p.box(14,height()-46,151,37,10,white,.08f);p.box(171,height()-46,159,37,10,white,.08f);
    p.text(searching?L"Paired devices":L"Add device",14,height()-47,151,39,12,bluetooth==1?accent:dim,true);
    p.text(L"Windows settings  ↗",171,height()-47,159,39,12,accent,true);
}
void click(int x,int y){
    if(y<50){
        if(x<65){if(searching){searching=false;status.clear();scroll=0;drawPanel();}else navigatePanel(CENTER);return;}
        if(x>=266&&(busy||radioBusy||!pendingId.empty()))return;
        if(x>=266&&(bluetooth==0||bluetooth==1)){status.clear();searching=false;toggleRadio(2);return;}
        if(x>=207&&x<266){if(searching)discover();else refresh();radios();return;}
        if(x<266)return;
    }else if(y>=78&&y<78+53*count()&&x>=14&&x<=330){
        auto row=listed()[scroll+(y-78)/53];
        if(row.nearby){pairDevice(row);return;}
        if(!row.filters.empty()){toggle(row);return;}
    }else if(y<height()-49)return;
    else if(x<166){if(searching){searching=false;scroll=0;status.clear();refresh();drawPanel();}else discover();return;}
    hidePanel();run(L"ms-settings:bluetooth");
}
}
