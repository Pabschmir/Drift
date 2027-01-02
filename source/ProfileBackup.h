#pragma once
#include <string_view>

namespace profileBackup {
// Inspect only the structure. Preserve the original bytes, including unknown
// sections and keys. A plausible prefix alone cannot prove a complete file.
template<class C> bool complete(std::basic_string_view<C> text){
    if(text.empty()||text.back()!='\n'||text.find(C(0))!=text.npos)return false;
    bool inSection=false,known=false,found=false;
    while(!text.empty()){
        auto end=text.find(C('\n'));
        auto line=text.substr(0,end);
        text.remove_prefix(end+1);
        auto space=[](C c){return c==' '||c=='\t'||c=='\r';};
        while(!line.empty()&&space(line.front()))line.remove_prefix(1);
        while(!line.empty()&&space(line.back()))line.remove_suffix(1);
        if(line.empty()||line.front()==';'||line.front()=='#')continue;
        if(line.front()=='['){
            if(line.size()<3||line.back()!=']')return false;
            auto matches=[&](std::string_view name){
                if(line.size()!=name.size()+2)return false;
                for(size_t i=0;i<name.size();++i){
                    auto ch=line[i+1];
                    if(ch>='A'&&ch<='Z')ch+=32;
                    if(ch!=name[i])return false;
                }
                return true;
            };
            known=matches("layout")||matches("personal")||matches("pins");
            inSection=true;
        }else{
            auto eq=line.find(C('='));
            if(!inSection||eq==line.npos||eq==0)return false;
            found|=known;
        }
    }
    return found;
}
inline bool valid(const std::string& bytes){
    if(bytes.starts_with("\xff\xfe")){
        if(bytes.size()%2)return false;
        std::wstring wide((bytes.size()-2)/2,0);
        memcpy(wide.data(),bytes.data()+2,bytes.size()-2);
        return complete(std::wstring_view(wide));
    }
    std::string_view text(bytes);
    if(text.starts_with("\xef\xbb\xbf"))text.remove_prefix(3);
    return complete(text);
}
enum class Result{saved,missing,invalid,failed};
struct File {
    HANDLE handle;
    ~File(){if(handle!=INVALID_HANDLE_VALUE)CloseHandle(handle);}
};
inline Result snapshot(const std::wstring& path){
    File input{CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                           FILE_FLAG_OPEN_REPARSE_POINT,nullptr)};
    if(input.handle==INVALID_HANDLE_VALUE)
        return GetLastError()==ERROR_FILE_NOT_FOUND?Result::missing:Result::failed;
    BY_HANDLE_FILE_INFORMATION info{};
    if(GetFileType(input.handle)!=FILE_TYPE_DISK||!GetFileInformationByHandle(input.handle,&info)||
       (info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))return Result::failed;
    // Bound startup memory even on malformed input. Never change the live file.
    if(info.nFileSizeHigh||!info.nFileSizeLow||info.nFileSizeLow>16*1024*1024)return Result::invalid;
    std::string bytes(info.nFileSizeLow,0);
    DWORD read=0;
    if(!ReadFile(input.handle,bytes.data(),info.nFileSizeLow,&read,nullptr)||read!=info.nFileSizeLow)return Result::failed;
    if(!valid(bytes))return Result::invalid;

    // Only clean up the sibling we created. A stale .backup.tmp may belong
    // to an older build and must never block future snapshots.
    auto backup=path+L".bak";
    auto temp=path+L".backup-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L".tmp";
    bool ready=false;
    {
        File output{CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr)};
        if(output.handle==INVALID_HANDLE_VALUE)return Result::failed;
        DWORD written=0;
        ready=WriteFile(output.handle,bytes.data(),read,&written,nullptr)&&written==read&&FlushFileBuffers(output.handle);
    }
    if(ready&&MoveFileExW(temp.c_str(),backup.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        return Result::saved;
    DeleteFileW(temp.c_str());
    return Result::failed;
}
}
