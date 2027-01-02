#pragma once
// Only the worker owns process and pipe handles. No blocking I/O on the shell thread.
namespace capturePipe {
struct Handle {
    HANDLE h=nullptr;
    Handle()=default;
    Handle(const Handle&)=delete;
    ~Handle(){reset();}
    void reset(){if(h&&h!=INVALID_HANDLE_VALUE)CloseHandle(h);h=nullptr;}
};
struct Session {
    mutex guard;
    deque<string> todo;
    atomic<bool> stop=false;
    Handle game;
    void enqueue(string command){
        lock_guard lock(guard);
        if(command.starts_with("MIX ")&&!todo.empty()&&todo.back().starts_with("MIX ")){todo.back()=command;return;}
        if(todo.size()<12)todo.push_back(command);
        else stop=true;
    }
    string take(){
        lock_guard lock(guard);
        if(todo.empty())return {};
        auto next=todo.front();todo.pop_front();return next;
    }
};
struct Child {
    Handle send,read,process;
    ~Child(){
        if(process.h&&WaitForSingleObject(process.h,0)==WAIT_TIMEOUT)TerminateProcess(process.h,7);
    }
    bool launch(){
        wchar_t exe[32768];
        DWORD n=GetModuleFileNameW(nullptr,exe,size(exe));
        if(!n||n>=size(exe))return false;
        auto path=filesystem::path(exe).parent_path()/L"DriftCapture.exe";
        SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
        Handle in,out,err;
        if(!CreatePipe(&in.h,&send.h,&sa,16384)||!CreatePipe(&read.h,&out.h,&sa,16384)||
           !SetHandleInformation(send.h,HANDLE_FLAG_INHERIT,0)||!SetHandleInformation(read.h,HANDLE_FLAG_INHERIT,0))return false;
        err.h=CreateFileW(L"NUL",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,nullptr);
        if(err.h==INVALID_HANDLE_VALUE)return false;
        HANDLE inherited[]={in.h,out.h,err.h};
        SIZE_T bytes=0;
        InitializeProcThreadAttributeList(nullptr,1,0,&bytes);
        vector<BYTE> storage(bytes);
        STARTUPINFOEXW info{};
        info.lpAttributeList=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
        info.StartupInfo.cb=sizeof(info);info.StartupInfo.dwFlags=STARTF_USESTDHANDLES;
        info.StartupInfo.hStdInput=in.h;info.StartupInfo.hStdOutput=out.h;info.StartupInfo.hStdError=err.h;
        if(!InitializeProcThreadAttributeList(info.lpAttributeList,1,0,&bytes))return false;
        PROCESS_INFORMATION pi{};
        bool ok=UpdateProcThreadAttribute(info.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                    inherited,sizeof(inherited),nullptr,nullptr)&&
            CreateProcessW(path.c_str(),nullptr,nullptr,nullptr,TRUE,EXTENDED_STARTUPINFO_PRESENT|CREATE_NO_WINDOW,
                           nullptr,path.parent_path().c_str(),&info.StartupInfo,&pi);
        DeleteProcThreadAttributeList(info.lpAttributeList);
        if(!ok)return false;
        process.h=pi.hProcess;CloseHandle(pi.hThread);return true;
    }
    bool write(const string& text){
        DWORD count=0;
        return text.size()<8192&&WriteFile(send.h,text.data(),DWORD(text.size()),&count,nullptr)&&count==text.size();
    }
    bool run(Session& s,const string& request,function<void(string)> event){
        GUID g{};if(FAILED(CoCreateGuid(&g)))return false;
        char token[33]{};
        for(int i=0;i<16;i++)snprintf(token+2*i,3,"%02x",reinterpret_cast<unsigned char*>(&g)[i]);
        if(s.stop||!launch()||!write(string("DRIFT1 ")+token+"\n"))return false;
        string partial;
        bool hello=false,done=false,ending=false;
        auto deadline=GetTickCount64()+15000;
        for(;;){
            DWORD ready=0;
            while(PeekNamedPipe(read.h,nullptr,0,nullptr,&ready,nullptr)&&ready){
                char chunk[4096]{};DWORD got=0;
                if(!ReadFile(read.h,chunk,min<DWORD>(ready,sizeof(chunk)),&got,nullptr)||!got)return false;
                partial.append(chunk,got);
                for(;;){
                    auto end=partial.find('\n');
                    if(end==string::npos)break;
                    auto line=partial.substr(0,end);partial.erase(0,end+1);
                    if(!line.empty()&&line.back()=='\r')line.pop_back();
                    if(!hello){
                        if(s.stop||line!=string("HELLO ")+token)return false;
                        auto body=request;
                        auto pos=body.rfind("@NONCE@");
                        if(pos!=string::npos)body.replace(pos,7,token);
                        if(!write(body))return false;
                        hello=true;
                    }else{
                        if(!ending)deadline=GetTickCount64()+12000;
                        if(line.starts_with("DONE "))done=true;
                        event(line);
                    }
                }
                if(partial.size()>8192)return false;
            }
            DWORD code=0;
            if(WaitForSingleObject(process.h,0)==WAIT_OBJECT_0){
                if(PeekNamedPipe(read.h,nullptr,0,nullptr,&ready,nullptr)&&ready)continue;
                return done&&GetExitCodeProcess(process.h,&code)&&code==0;
            }
            if(GetTickCount64()>deadline)return false;
            if(s.game.h&&WaitForSingleObject(s.game.h,0)!=WAIT_TIMEOUT)s.stop=true;
            if(hello&&!ending){
                if(s.stop){
                    ending=true;deadline=GetTickCount64()+10000;
                    if(!write("STOP\n"))return false;
                }else if(auto command=s.take();!command.empty()&&!write(command+"\n"))return false;
            }
            WaitForSingleObject(process.h,50);
        }
    }
};
}
