// Explorer's per-user identifiers are read only. Use Task View for switching.
namespace desktops {
Str name=L"Task View";
int index=0;
bool refresh(){
    if(test||!opt.visible(ui::Desktops))return false;
    constexpr auto root=LR"(Software\Microsoft\Windows\CurrentVersion\Explorer\VirtualDesktops)";
    GUID ids[128]{},current{};DWORD bytes=sizeof(ids),n=sizeof(current);
    if(RegGetValueW(HKEY_CURRENT_USER,root,L"VirtualDesktopIDs",RRF_RT_REG_BINARY,nullptr,ids,&bytes)||
        !bytes||bytes%sizeof(GUID))return false;
    if(RegGetValueW(HKEY_CURRENT_USER,root,L"CurrentVirtualDesktop",RRF_RT_REG_BINARY,nullptr,&current,&n)||n!=sizeof(current)){
        DWORD session=0;ProcessIdToSessionId(GetCurrentProcessId(),&session);
        Str key=LR"(Software\Microsoft\Windows\CurrentVersion\Explorer\SessionInfo\)"+to_wstring(session)+L"\\VirtualDesktops";
        n=sizeof(current);
        if(RegGetValueW(HKEY_CURRENT_USER,key.c_str(),L"CurrentVirtualDesktop",RRF_RT_REG_BINARY,nullptr,&current,&n)||n!=sizeof(current)){
            if(bytes!=sizeof(GUID))return false;
            current=ids[0];
        }
    }
    for(unsigned i=0;i<bytes/sizeof(GUID);i++)if(ids[i]==current){
        wchar_t guid[48]{},value[512]{};StringFromGUID2(current,guid,48);
        auto key=Str(root)+L"\\Desktops\\"+guid;n=sizeof(value);
        if(RegGetValueW(HKEY_CURRENT_USER,key.c_str(),L"Name",RRF_RT_REG_SZ,nullptr,value,&n))value[0]=0;
        Str next=*value?Str(value):L"Desktop "+to_wstring(i+1);
        bool changed=next!=name||index!=int(i+1);
        index=i+1;name=next;return changed;
    }
    return false;
}
}
