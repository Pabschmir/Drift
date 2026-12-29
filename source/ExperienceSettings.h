namespace plusui {
void openHub(Str text){
    hidePanel();showStart();launcher::query=text;launcher::filter();drawPanel();
}
void toggleStash(Str s){
    if(erase(stash,s)==0){
        if(stash.size()>=80){utility::tell(L"The stash is full. Remove an item first.");return;}
        stash.insert(stash.begin(),s);
    }
}

void alarm(){
    if(!due||GetTickCount64()<due||inMenu)return;
    due=0;KillTimer(bar,104);if(!shutdownDue)islandEvents::show(0xE916,L"Timer finished",L"Time’s up",0);
    if(shutdownDue)powerMenu::execute(3);
    else if(!quiet()&&!fullscreen&&toast&&!toastMove.captured)
        banner({0,0,L"Timer",L"drift.timer",L"Time’s up",L"Your countdown has finished."},true);
    else if(!quiet()&&!fullscreen)appearance::chime(studioPrefs::voices[studioPrefs::Timer]);
}
bool copyPreset(const Str& from,const Str& to,bool importing){
    vector<Str> sections={L"Personal",L"Experience",L"Zones",L"StartPins",L"StartPages",L"Pins",L"Tray"};
    for(int i=0;i<8;i++)sections.push_back(groupKey(i));
    vector<wchar_t> data(32768);
    for(auto& section:sections){
        auto n=GetPrivateProfileSectionW(section.c_str(),data.data(),DWORD(data.size()),from.c_str());
        if(n>=data.size()-2)return false;
        Str block;
        for(auto p=data.data();*p;p+=wcslen(p)+1){
            Str row=p,key=lower(row.substr(0,row.find(L'=')));
            if(section==L"Personal"&&(key==L"location"||key==L"calendar"||key==L"batterytool"||key==L"winstart"||
                key==L"startsource"||key==L"webpreview"||key==L"startimage"||key==L"aimimage"))continue;
            block+=row;block+=wchar_t(0);
        }
        if(importing&&section==L"Personal"){
            for(auto key:{L"Location",L"Calendar",L"BatteryTool",L"WinStart",L"StartSource",L"WebPreview",L"StartImage",L"AimImage"}){
                wchar_t value[4096]{};if(GetPrivateProfileStringW(L"Personal",key,L"",value,4096,to.c_str())){
                    block+=Str(key)+L"="+value;block+=wchar_t(0);
                }
            }
        }
        if(!WritePrivateProfileSectionW(section.c_str(),block.empty()?L"\0":block.c_str(),to.c_str()))return false;
    }
    for(auto key:{L"Zoom",L"CenteredClock",L"LowDock",L"Hide",L"DockSides",L"Groups",L"DockOrder"}){
        wchar_t value[4096]{};
        if(GetPrivateProfileStringW(L"Layout",key,L"",value,4096,from.c_str())&&!WritePrivateProfileStringW(L"Layout",key,value,to.c_str()))return false;
    }
    return true;
}
void profiles(bool importing){
    if(test)return;
    Str file;
    if(importing){
        file=chooseFile(L"Import a Drift layout",L"Drift layout\0*.drift\0\0");
        if(file.empty())return;
        if(GetPrivateProfileIntW(L"Drift",L"Preset",0,file.c_str())!=1||!GetPrivateProfileIntW(L"Layout",L"Groups",0,file.c_str())){
            utility::tell(L"This file isn’t a Drift layout.");return;
        }
        if(MessageBoxW(pop,L"Replace your layout and app shortcuts? Only import trusted files. Your previous settings will be backed up.",L"Import layout",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
    }else{
        wchar_t path[MAX_PATH]=L"My layout.drift";
        OPENFILENAMEW dialog{sizeof(dialog)};dialog.hwndOwner=pop;dialog.lpstrFilter=L"Drift layout\0*.drift\0\0";
        dialog.lpstrFile=path;dialog.nMaxFile=MAX_PATH;dialog.lpstrDefExt=L"drift";dialog.Flags=OFN_OVERWRITEPROMPT|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
        inMenu=true;bool ok=GetSaveFileNameW(&dialog);inMenu=false;
        if(!ok)return;
        file=path;if(!lower(file).ends_with(L".drift")){utility::tell(L"Use a .drift file name.");return;}
    }
    persist();launcher::readPins();launcher::savePages();launcher::savePins();settingsIO(true);
    auto dest=importing?settings:file;
    auto tmp=dest+L".tmp-"+to_wstring(GetTickCount64());
    if(importing){
        if(!CopyFileW(settings.c_str(),tmp.c_str(),TRUE)){utility::tell(L"Could not stage your layout.");return;}
    }else{
        auto f=_wfopen(tmp.c_str(),L"wbx");if(!f){utility::tell(L"Could not create a preset.");return;}
        WORD bom=0xfeff;fwrite(&bom,2,1,f);fclose(f);
        WritePrivateProfileStringW(L"Drift",L"Preset",L"1",tmp.c_str());
    }
    if(!copyPreset(importing?file:settings,tmp,importing)||
       (importing&&!CopyFileW(settings.c_str(),(settings+L".before-import").c_str(),FALSE))||
       !MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        DeleteFileW(tmp.c_str());utility::tell(L"Could not save the layout. Your current settings are unchanged.");return;
    }
    if(importing){
        hidePanel();undo.clear();launcher::pinned.clear();launcher::pinsRead=false;
        loadLayout();settingsIO(false);motion::preferences();crosshair::load();crosshair::sync();launcher::readPins();activeFolder=0;
        sampleGlass();position();rebuild(true);
    }else utility::tell(L"Saved the layout. The preset contains local shortcut paths.");
}
bool checking=false;
void checkUpdate(bool manual){
    if(test||checking||updater::busy)return;
    if(health::blockLookups){if(manual)utility::tell(L"Online lookups blocked in General.");return;}
    FILETIME ft{};GetSystemTimeAsFileTime(&ft);
    unsigned day=unsigned(((uint64_t(ft.dwHighDateTime)<<32)|ft.dwLowDateTime)/864000000000ULL);
    if(!manual&&GetPrivateProfileIntW(L"Updates",L"Day",0,settings.c_str())==day)return;
    checking=true;if(manual){lastUpdate=L"Checking GitHub…";drawPanel();}
    background([manual,day,to=bar]{
        Str tag,body;
        try{
            auto json=weatherJson(L"api.github.com",L"/repos/Pabschmir/Drift/releases/latest");
            tag=json.GetNamedString(L"tag_name").c_str();body=json.GetNamedString(L"body",L"").c_str();
        }catch(...){}
        post(to,[=]{
            checking=false;
            if(closing)return;
            array<int,3> available{},installed{};
            if(!updater::version(tag,available)||!updater::version(Str(L"v")+updater::release,installed)){
                lastUpdate=L"Check failed";drawPanel();if(manual)utility::tell(L"Could not check GitHub. Try again later.");return;
            }
            bool newer=available>installed;
            lastUpdate=newer?L"Available • "+tag:L"Up to date";
            WritePrivateProfileStringW(L"Updates",L"Day",to_wstring(day).c_str(),settings.c_str());
            if(manual&&newer){
                Str prompt=L"Download Drift "+tag+L" and restart? Your notes, pins and settings will be kept.\n\n"+body.substr(0,760);
                if(MessageBoxW(pop,prompt.c_str(),L"Drift update",MB_YESNO|MB_ICONINFORMATION)==IDYES)updater::download(tag);
            }
            drawPanel();
        });
    });
}
void action(int id){
    switch(id){
    case 80:checkUpdate(true);return;
    case 83:quick=!quick;break;
    case 84:toggleGame();drawPanel();return;
    case 86:reduced=!reduced;motion::preferences();rebuild(true);break;
    case 88:snap=!snap;break;
    case 89:screenSettings();break;
    case 90:case 91:profiles(id==91);return;
    case 92:undoLast();break;
    case 93:openHub(L"clip ");return;
    case 94:floating::open(SHELFVIEW);return;
    case 95:hidePanel();utility::scan::begin(true);return;
    case 96:updates=!updates;break;
    case 97:{
        auto file=fs::path(appPath()).parent_path()/L"Previous"/L"Drift-Setup.exe";
        if(PathFileExistsW(file.c_str()))ShellExecuteW(nullptr,L"open",file.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
        else utility::tell(L"No saved installer yet. Install an update using Drift Setup to enable rollback.");return;
    }
    }
    settingsIO(true);drawPanel();drawBar();
}
}
