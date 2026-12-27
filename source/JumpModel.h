#pragma once
namespace shelfui {
// A Shell Link starts with its header size and CLSID. Read only bounded candidate
// streams. IPersistStream handles the serialized Windows properties.
inline vector<size_t> linkOffsets(const string& blob){
    static constexpr unsigned char header[]={0x4c,0,0,0,1,0x14,2,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
    vector<size_t> starts;
    if(blob.size()>2*1024*1024)return starts;
    size_t pos=0;
    while(starts.size()<64){
        pos=blob.find(reinterpret_cast<const char*>(header),pos,sizeof(header));
        if(pos==string::npos||blob.size()-pos<76)break;
        starts.push_back(pos);pos+=76;
    }
    return starts;
}
inline bool localPath(const Str& path){
    return path.size()>3&&((path[0]>=L'A'&&path[0]<=L'Z')||(path[0]>=L'a'&&path[0]<=L'z'))&&path[1]==L':'&&path[2]==L'\\'&&
        path.find_first_of(L":\r\n\"",2)==Str::npos;
}
inline bool safeDocument(const Str& path){
    if(!localPath(path))return false;
    auto at=path.rfind(L'.');if(at==Str::npos)return false;
    auto ext=dockKey(path.substr(at));
    for(auto s:{L".txt",L".md",L".pdf",L".docx",L".xlsx",L".pptx",L".odt",L".csv",
        L".jpg",L".jpeg",L".png",L".webp",L".gif",L".mp4",L".mkv",L".mov",L".mp3",L".flac",L".wav",L".cpp",L".h"})
        if(s==ext)return true;
    return false;
}
inline bool appLink(const Str& exe,const Str& target,const Str& args){
    if(!localPath(exe)||!localPath(target)||args.empty()||args.size()>2048||args.find_first_of(L"\r\n")!=Str::npos)return false;
    auto root=exe.find_last_of(L'\\');
    auto app=dockKey(exe.substr(root+1));
    if(!app.ends_with(L".exe")||!equal(exe.begin(),exe.end(),target.begin(),target.end(),[](auto a,auto b){return towlower(a)==towlower(b);}))return false;
    // Do not derive task commands for shell hosts and script interpreters.
    for(auto deny:{L"cmd.exe",L"powershell.exe",L"pwsh.exe",L"wscript.exe",L"cscript.exe",L"python.exe",
                   L"wt.exe",L"windowsterminal.exe",L"rundll32.exe",L"mshta.exe",L"explorer.exe",L"applicationframehost.exe"})
        if(app==deny)return false;
    return true;
}
}
