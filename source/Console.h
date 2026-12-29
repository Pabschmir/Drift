#pragma once
namespace desk {
using sticky::put;using sticky::text;using sticky::Val;
Str readRules(){
    auto path=fs::path(settings).parent_path()/L"Commands.txt";
    error_code ec;if(fs::exists(path,ec))return utf16(localBytes(path.wstring(),131072));
    return L"; gaming = profile Gaming | dnd on | hide Weather | open steam://open/main\n; work = open https://example.com | show Weather\n; home = terminal cd ~\n; music = output Speakers | open spotify:\n";
}
bool validateRules(Str);
// Keep a blocked shell or a large paste off the desktop message loop.
struct Writer {
    mutex lock;
    condition_variable changed;
    string queue;
    bool closed=false;
    void pump(HANDLE pipe){
        for(;;){
            unique_lock guard(lock);changed.wait(guard,[this]{return closed||!queue.empty();});
            if(closed)break;
            string bytes;bytes.swap(queue);guard.unlock();
            DWORD n=0;
            if(!WriteFile(pipe,bytes.data(),DWORD(bytes.size()),&n,nullptr)||n!=bytes.size()){
                guard.lock();closed=true;break;
            }
        }
        CloseHandle(pipe);
    }
};
Str commandArgument(const Str& value){
    Str out=L"\"";int slashes=0;
    for(wchar_t c:value){
        if(c==L'\\'){slashes++;continue;}
        out.append(c==L'"'?2*slashes+1:slashes,L'\\');slashes=0;out+=c;
    }
    return out+Str(2*slashes,L'\\')+L"\"";
}
bool linuxReady(){
    DWORD bytes=0;
    return RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Lxss",L"DefaultDistribution",RRF_RT_REG_SZ,nullptr,nullptr,&bytes)==ERROR_SUCCESS&&bytes>2;
}
struct Console final:sticky::Page{
    Str initial,cwd;
    bool editing=false,verified=false;Str checkOutput;
    int shell=studioPrefs::shell;
    HPCON console=nullptr;
    HANDLE input=nullptr,process=nullptr;
    int generation=0;
    shared_ptr<Writer> writer;
    Console():Page(-2){}
    void prepare(Str& html)override{
        for(int i:{123,124}){
            auto r=FindResourceW(nullptr,MAKEINTRESOURCEW(i),RT_RCDATA);
            if(!r)continue;
            Str tag=i==123?L"/*JS*/":L"/*XTERM*/";
            html.replace(html.find(tag),tag.size(),utf16(string((char*)LockResource(LoadResource(nullptr,r)),SizeofResource(nullptr,r))));
        }
    }
    void info(Str s){JObject o;put(o,L"info",s);send(o);}
    void finish()override{
        ++generation;
        if(auto old=exchange(writer,{})){lock_guard guard(old->lock);old->closed=true;old->changed.notify_one();}
        if(input){CloseHandle(input);input=nullptr;}
        if(process){CloseHandle(process);process=nullptr;}
        if(console){auto h=console;console=nullptr;thread([h]{ClosePseudoConsole(h);}).detach();}
    }
    ~Console(){finish();}
    Str exe(){
        wchar_t dir[MAX_PATH]{};GetSystemDirectoryW(dir,MAX_PATH);
        return Str(dir)+(shell==1?L"\\cmd.exe":shell==2?L"\\wsl.exe":L"\\WindowsPowerShell\\v1.0\\powershell.exe");
    }
    void write(Str value){
        if(!writer||value.size()>65536)return;
        auto s=winrt::to_string(winrt::hstring(value));
        unique_lock guard(writer->lock);
        if(writer->closed||writer->queue.size()+s.size()>262144){guard.unlock();info(L"Shell unavailable or input queue full");return;}
        writer->queue+=s;writer->changed.notify_one();
    }
    void launch(){
        finish();
        if(shell==2&&!linuxReady()){
            info(L"Linux needs WSL and a default distribution. Install a distro or select another shell.");return;
        }
        HANDLE rd=nullptr,wr=nullptr,out=nullptr;
        if(!CreatePipe(&rd,&input,nullptr,0)||!CreatePipe(&out,&wr,nullptr,0)||
           FAILED(CreatePseudoConsole({78,16},rd,wr,0,&console))){
            for(auto h:{rd,wr,out})if(h)CloseHandle(h);
            finish();info(L"Windows pseudoconsole unavailable");return;
        }
        CloseHandle(rd);CloseHandle(wr);
        STARTUPINFOEXW si{};si.StartupInfo.cb=sizeof(si);
        SIZE_T len=0;InitializeProcThreadAttributeList(nullptr,1,0,&len);
        vector<BYTE> storage(len);
        si.lpAttributeList=(LPPROC_THREAD_ATTRIBUTE_LIST)storage.data();
        PROCESS_INFORMATION pi{};
        Str app=exe(),args=L"\""+app+L"\""+(shell==0?(test?L" -NoLogo -NoProfile":L" -NoLogo"):shell==1?L" /D":L"");
        // PSReadLine can discard keystrokes while loading a profile.
        if(shell==0&&!initial.empty()){
            args+=L" -NoExit -Command "+commandArgument(initial);
            initial.clear();
        }
        bool ok=false;
        if(InitializeProcThreadAttributeList(si.lpAttributeList,1,0,&len)){
            if(UpdateProcThreadAttribute(si.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_PSEUDOCONSOLE,console,sizeof(console),nullptr,nullptr))
                ok=CreateProcessW(app.c_str(),args.data(),nullptr,nullptr,FALSE,EXTENDED_STARTUPINFO_PRESENT,nullptr,cwd.c_str(),&si.StartupInfo,&pi);
            DeleteProcThreadAttributeList(si.lpAttributeList);
        }
        if(!ok){CloseHandle(out);finish();info(shell==2?L"Install WSL and a Linux distribution to use this shell.":L"Could not start shell");return;}
        process=pi.hProcess;CloseHandle(pi.hThread);
        writer=make_shared<Writer>();
        thread([state=writer,h=exchange(input,nullptr)]{state->pump(h);}).detach();
        auto weak=weak_ptr<Console>(static_pointer_cast<Console>(shared_from_this()));
        thread([weak,out,to=bar,g=generation]{
            BYTE buf[16384];DWORD n;
            while(ReadFile(out,buf,sizeof(buf),&n,nullptr)&&n){
                DWORD size=0;CryptBinaryToStringW(buf,n,CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF,nullptr,&size);
                Str value(size,0);CryptBinaryToStringW(buf,n,CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF,value.data(),&size);value.resize(size);
                if(!weak.expired())post(to,[weak,g,value]{if(auto p=weak.lock();p&&p->generation==g&&p->window){
                    JObject o;put(o,L"bytes",value);p->send(o);
                }});
            }
            CloseHandle(out);
            if(!weak.expired())post(to,[weak,g]{if(auto p=weak.lock();p&&p->generation==g&&p->window)
                p->info(p->shell==2?L"Linux exited · Check WSL and your installed distro":L"Session finished · Switch shells or reopen");});
        }).detach();
        if(!initial.empty()){write(initial+L"\r");initial.clear();}
    }
    void render()override{
        JObject o;
        bool light=plusui::isLight(false);
        auto hex=[](UINT color){wchar_t buf[10]{};swprintf_s(buf,L"#%06X",color&0xffffff);return Str(buf);};
        o.SetNamedValue(L"light",Val::CreateBooleanValue(light));o.SetNamedValue(L"motion",Val::CreateBooleanValue(motion::enabled));
        auto base=appearance::surface(light);
        put(o,L"base",hex(base));put(o,L"accent",hex(appearance::shade(light,appearance::color)));
        put(o,L"paper",hex(appearance::blend(base,light?0xffffff:0x0b0c0e,55)));
        if(editing){put(o,L"rules",readRules());send(o);return;}
        o.SetNamedValue(L"inline",Val::CreateBooleanValue(embedded));
        o.SetNamedValue(L"shell",Val::CreateNumberValue(shell));o.SetNamedValue(L"preferred",Val::CreateBooleanValue(shell==studioPrefs::shell));send(o);
    }
    void expand(){
        if(!embedded)return;
        embedded=false;
        RECT rect{};GetWindowRect(window,&rect);
        SetParent(window,nullptr);SetWindowLongPtrW(window,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN|(test?0:WS_VISIBLE));
        SetWindowLongPtrW(window,GWL_EXSTYLE,WS_EX_APPWINDOW);
        if(!test)hidePanel();SetWindowPos(window,HWND_TOP,rect.left,rect.top,px(860),px(510),SWP_FRAMECHANGED|(test?SWP_HIDEWINDOW|SWP_NOACTIVATE:SWP_SHOWWINDOW));
        if(!test)SetForegroundWindow(window);host->NotifyParentWindowPositionChanged();
        JObject o;o.SetNamedValue(L"expanded",Val::CreateBooleanValue(true));send(o);
    }
    void message(Str raw)override{
        if(!window||closing)return;
        auto data=JObject::Parse(raw);auto op=text(data,L"op");
        if(op==L"ready"&&!ready){ready=true;render();if(!test&&host)host->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);if(!editing)launch();return;}
        if(!ready)return;
        if(test&&op==L"report"){checkOutput=text(data,L"value");return;}
        if(test&&op==L"verified"){verified=true;return;}
        if(op==L"close"){bool back=embedded;sticky::closePage(id);if(back){SetFocus(pop);drawPanel();}return;}
        if(editing){
            if(op==L"save"){
                auto rules=text(data,L"rules");
                if(rules.size()>32000||!validateRules(rules)){info(L"Check the names and steps. Each command needs a unique name and valid steps.");return;}
                resetIndex();
                if(!test)info(recorder::saveFile((fs::path(settings).parent_path()/L"Commands.txt").wstring(),winrt::to_string(rules),true)?L"Saved · Type : in Start":L"Save failed");
            }
            return;
        }
        if(op==L"input")write(text(data,L"value"));
        if(op==L"resize"&&console)ResizePseudoConsole(console,{SHORT(clamp(data.GetNamedNumber(L"cols"),15.,500.)),SHORT(clamp(data.GetNamedNumber(L"rows"),2.,180.))});
        if(op==L"expand")expand();
        if(op==L"default"&&!test){
            studioPrefs::shell=shell;studioPrefs::io(true);info(studioPrefs::shells[shell]+L" is now your default shell");
        }
        if(op==L"switch"){
            int next=clamp(int(data.GetNamedNumber(L"shell")),0,2);
            bool previous=exchange(inMenu,true);
            bool accept=!process||MessageBoxW(window,L"End this session and switch shells?",L"Drift terminal",MB_YESNO|MB_DEFBUTTON2)==IDYES;
            inMenu=previous;
            if(!window)return;
            if(accept){shell=next;initial.clear();render();launch();}
            else{JObject o;o.SetNamedValue(L"selected",Val::CreateNumberValue(shell));send(o);}
        }
        if(op==L"admin"&&!test){
            if(shell==2&&!linuxReady()){info(L"Set up a Linux distribution in WSL first.");return;}
            expand();
            if(MessageBoxW(window,L"Open a separate administrator shell? Windows will ask for permission.",L"Drift terminal",MB_YESNO|MB_DEFBUTTON2)==IDYES)
                ShellExecuteW(window,L"runas",exe().c_str(),nullptr,cwd.c_str(),SW_SHOWNORMAL);
        }
    }
};
void endInline(){
    if(sticky::windows.contains(-2)&&sticky::windows.at(-2)->embedded)sticky::closePage(-2);
}
void consolePage(bool edit,Str command,Str cwd){
    if(test)return;
    if(!edit&&!command.empty()&&!health::confirm(L"Run this command in "+studioPrefs::shells[studioPrefs::shell]+L"?\n\n"+command))return;
    if(sticky::windows.contains(-2)){
        auto old=sticky::windows.at(-2);
        bool prior=exchange(inMenu,true);
        int answer=MessageBoxW(old->window,L"Close the previous terminal or editor?",L"Drift",MB_YESNO|MB_DEFBUTTON2);
        inMenu=prior;if(answer!=IDYES)return;
        sticky::closePage(-2);
    }
    auto p=make_shared<Console>();p->editing=edit;
    p->cwd=cwd.empty()?expandPath(L"%USERPROFILE%"):cwd;p->initial=command;
    p->embedded=!edit&&panel==START_APPS;
    if(!p->embedded)hidePanel();
    sticky::windows[-2]=p;p->start();
    if(edit&&p->window)SetWindowTextW(p->window,L"Drift commands");
}
void terminal(Str command,Str cwd){consolePage(false,command,cwd);}
void manage(){consolePage(true,{},{});}
}