#pragma once
#include <shlobj.h>
// Static codes only. A registered launch may not inherit the developer's
// environment. A pre-created, local sibling file opts that trial into logging.
namespace shellDiagnostics {
// One bounded local record per user. No command lines, window handles or content.
// Test processes never open the real file. OPEN_ALWAYS never truncates on open.
struct StartupLog {
    HANDLE file=INVALID_HANDLE_VALUE;
    Str path;
    ~StartupLog(){if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);}
    void begin(){
        PWSTR local=nullptr;
        if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&local)))return;
        Str dir=Str(local)+L"\\Drift";CoTaskMemFree(local);
        CreateDirectoryW(dir.c_str(),nullptr);
        auto attrs=GetFileAttributesW(dir.c_str());
        if(attrs==INVALID_FILE_ATTRIBUTES||(attrs&FILE_ATTRIBUTE_REPARSE_POINT))return;
        Str location=dir+L"\\Startup.log";
        HANDLE h=CreateFileW(location.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
                             nullptr,OPEN_ALWAYS,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(h==INVALID_HANDLE_VALUE)return;
        BY_HANDLE_FILE_INFORMATION info{};
        if(GetFileType(h)!=FILE_TYPE_DISK||!GetFileInformationByHandle(h,&info)||info.nNumberOfLinks!=1||
           (info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)){CloseHandle(h);return;}
        file=h;path=location;
    }
    void append(const char* line,DWORD length){
        if(file==INVALID_HANDLE_VALUE)return;
        OVERLAPPED guard{};
        if(!LockFileEx(file,LOCKFILE_EXCLUSIVE_LOCK|LOCKFILE_FAIL_IMMEDIATELY,0,65536,0,&guard))return;
        LARGE_INTEGER bytes{},zero{};
        if(GetFileSizeEx(file,&bytes)&&bytes.QuadPart<=65536){
            bool full=bytes.QuadPart+length>65536;
            DWORD written{};
            if(SetFilePointerEx(file,zero,nullptr,full?FILE_BEGIN:FILE_END)&&(!full||SetEndOfFile(file)))
                WriteFile(file,line,length,&written,nullptr);
        }
        UnlockFileEx(file,0,65536,0,&guard);
    }
};
StartupLog startup;
bool debug(){
    static const bool enabled=[]{
        wchar_t value[2]{};
        return GetEnvironmentVariableW(L"DRIFT_SHELL_DIAGNOSTICS",value,2)==1&&value[0]==L'1';
    }();
    return enabled;
}
struct Output {
    HANDLE file=INVALID_HANDLE_VALUE;
    Output(){
        wchar_t path[4096]{};
        DWORD n=GetModuleFileNameW(nullptr,path,4096);
        if(!n||n>=4096||path[1]!=L':')return;
        auto leaf=wcsrchr(path,L'\\');
        constexpr wchar_t name[]=L"Drift.shell.trace";
        if(!leaf||leaf-path+1+sizeof(name)/sizeof(wchar_t)>4096)return;
        memcpy(leaf+1,name,sizeof(name));
        HANDLE h=CreateFileW(path,FILE_APPEND_DATA|FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE,
                             nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(h==INVALID_HANDLE_VALUE)return;
        BY_HANDLE_FILE_INFORMATION info{};
        if(GetFileType(h)==FILE_TYPE_DISK&&GetFileInformationByHandle(h,&info)&&info.nNumberOfLinks==1&&
           !(info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))file=h;
        else CloseHandle(h);
    }
    ~Output(){if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);}
};
}
void shellTrace(const wchar_t* message){
    if(shellDiagnostics::debug())OutputDebugStringW(message);
}
void shellStage(const char* stage,DWORD detail=0){
    DWORD saved=GetLastError();
    static shellDiagnostics::Output out;
    if(shellDiagnostics::startup.file!=INVALID_HANDLE_VALUE||shellDiagnostics::debug()||out.file!=INVALID_HANDLE_VALUE){
        char line[128];
        int n=snprintf(line,sizeof(line),"%llu %s %lu\r\n",GetTickCount64(),stage,detail);
        if(n>0&&n<int(sizeof(line))){
            shellDiagnostics::startup.append(line,DWORD(n));
            if(shellDiagnostics::debug())OutputDebugStringA(line);
            LARGE_INTEGER bytes{};
            DWORD written{};
            if(out.file!=INVALID_HANDLE_VALUE&&GetFileSizeEx(out.file,&bytes)&&bytes.QuadPart<=65536-n)
                WriteFile(out.file,line,DWORD(n),&written,nullptr);
        }
    }
    SetLastError(saved);
}
bool shellFailure(const char* stage,DWORD detail=0){
    shellStage(stage,detail);
    return false;
}
