#ifndef BEFORE
Art fileArt(const Str& path){++loads;return path==exe?make_shared<int>(9):nullptr;}
Str trayExecutable(HKEY,const wchar_t*){return mode==WrongPath?L"old":exe;}
LSTATUS fixtureOpen(HKEY,const wchar_t*,DWORD,REGSAM,HKEY* out){++scans;*out=HKEY(8);return ERROR_SUCCESS;}
LSTATUS fixtureClose(HKEY){return ERROR_SUCCESS;}
LSTATUS fixtureValue(HKEY,const wchar_t* k,const wchar_t* name,DWORD,DWORD*,void* data,DWORD*){
    if(!wcscmp(name,L"IconGuid")){
        if(mode!=ByGuid||wcscmp(k,L"older"))return ERROR_FILE_NOT_FOUND;
        wcscpy(static_cast<wchar_t*>(data),L"{ED4595D2-B19A-4AB6-87C3-F123F4567890}");
    }else *static_cast<DWORD*>(data)=wcscmp(k,L"older")==0;
    return ERROR_SUCCESS;
}
HWND fixtureWindow(HWND parent,HWND last,const wchar_t*,const wchar_t*){
    if(parent!=HWND_MESSAGE)return nullptr;
    return !last||mode==OverBudget?callback:nullptr;
}
HRESULT fixtureRect(const NOTIFYICONIDENTIFIER* id,RECT* r){
    if(mode==Missing)return E_FAIL;
    if(mode==ByGuid){
        if(id->guidItem.Data1!=0xED4595D2)return E_FAIL;
    }else if(id->hWnd!=callback||(id->uID!=1&&mode!=Duplicate))return E_FAIL;
    *r=target;
    if(++queries>1&&mode==Reordered)OffsetRect(r,32,0);
    return S_OK;
}
#define RegOpenKeyExW fixtureOpen
#define RegCloseKey fixtureClose
#define RegGetValueW fixtureValue
#define FindWindowExW fixtureWindow
#define Shell_NotifyIconGetRect fixtureRect
#endif
