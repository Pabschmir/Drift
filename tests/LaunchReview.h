// Read local registration metadata only. NEVER invoke the discovered apps.
void launchReview(){
    namespace al=appLaunch;
    vector<al::Route> index;
    auto rows=launcher::catalog(false,&index);
    if(index.empty()||rows.empty())throw E_FAIL;
    ofstream audit("launch-check.txt");
    for(PCWSTR name:{L"Steam",L"Epic Games Launcher",L"Discord",L"Spotify",L"WhatsApp",L"ChatGPT",
                     L"Microsoft Edge",L"Zen",L"File Explorer",L"Calculator",L"Notepad"}){
        int count=0,valid=0,parsed=0,links=0,packages=0,alternates=0,desktop=0;
        for(auto& app:rows)if(!app.folder&&!app.duplicate&&app.folded==lower(name)){
            ++count;auto target=launcher::pinTarget(app);
            auto source=al::inspect(target);
            PIDLIST_ABSOLUTE id=nullptr;
            if(SUCCEEDED(SHParseDisplayName(target.c_str(),nullptr,&id,0,nullptr))&&id)++parsed;
            CoTaskMemFree(id);
            valid+=source.available;
            links+=source.kind==al::Kind::Link;
            packages+=source.kind==al::Kind::Package;
            bool used=false;
            al::resolve(source,index,{},bool(app.item),[&](const al::Attempt& a)->DWORD{
                if(a.method==al::Method::Desktop){++desktop;used=true;return 0;}
                if(a.method==al::Method::ExactCommand){used=true;return 0;}
                return ERROR_FILE_NOT_FOUND;
            },[](const auto& p){return al::inspect(p);});
            alternates+=used;
        }
        audit<<winrt::to_string(name)<<" rows="<<count<<" parsed="<<parsed<<" valid="<<valid<<" links="<<links
             <<" packages="<<packages<<" desktop="<<desktop<<" desktopOrCommand="<<alternates<<endl;
    }
    for(auto user:{L"Alex",L"Riley"}){
        signature::Fields f;
        Str dir=Str(user)==L"Alex"?L"D:\\Apps":L"E:\\Tools";
        signature::pinsFor(f,[&](signature::Pin id)->Str{
            if(id==signature::Pin::Explorer)return L"C:\\Windows\\explorer.exe";
            if(id==signature::Pin::Edge)return dir+L"\\msedge.exe";
            if(id==signature::Pin::Discord)return L"C:\\Users\\"+Str(user)+L"\\Programs\\Launch.lnk";
            if(id==signature::Pin::WhatsApp)return whatsAppTarget;
            return {};
        });
        auto pins=f.at(L"Pins");
        if(pins.at(L"Count")!=L"6"||!pins.at(L"2").starts_with(dir)||pins.at(L"3").find(user)==Str::npos||
           pins.at(L"4")!=whatsAppTarget||pins.at(L"5")!=L"drift:music")throw E_FAIL;
    }
    audit<<"PASS local inventory, simulated failures and fresh default portability"<<endl;
}
