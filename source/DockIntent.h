#pragma once
namespace dockIntent {
enum class Flag { Absent, Off, On, Invalid };
Flag read(PCWSTR name){
    wchar_t value[32]{};
    GetPrivateProfileStringW(L"Layout",name,L"<absent>",value,32,settings.c_str());
    if(!wcscmp(value,L"<absent>"))return Flag::Absent;
    if(!wcscmp(value,L"0"))return Flag::Off;
    if(!wcscmp(value,L"1"))return Flag::On;
    return Flag::Invalid;
}
bool store(bool next){
    if(!WritePrivateProfileStringW(L"Layout",L"ReplaceTaskbar",next?L"1":L"0",settings.c_str()))
        return shellFailure("config.replace.write.failed",GetLastError());
    if(read(L"ReplaceTaskbar")!=(next?Flag::On:Flag::Off))
        return shellFailure("config.replace.verify.failed");
    return true;
}
bool load(){
    auto saved=read(L"ReplaceTaskbar"),once=read(L"RestoreTaskbarReplacementOnce");
    if(saved==Flag::Invalid)return shellFailure("config.replace.invalid");
    bool intent=saved==Flag::On||(saved==Flag::Absent&&once==Flag::On);
    if(once==Flag::On&&(saved!=Flag::Absent||store(intent))){
        if(!WritePrivateProfileStringW(L"Layout",L"RestoreTaskbarReplacementOnce",nullptr,settings.c_str()))
            shellStage("config.migration.pending");
    }
    shellStage(saved==Flag::Absent?"config.replace.legacy":"config.replace.loaded",intent);
    return intent;
}
}
