#pragma once
#include "CapturePipe.h"
extern int page;
namespace preferencesWindow {bool visible();void paint();}
namespace bindings {Str label(int);bool assigned(int);}
namespace widgets {void refreshCapture();}
namespace captureUI {
enum Setting { Save=6000,Replay,Detect,Screen,Cursor,Indicator,Size,Rate,Quality,Bitrate,Encoder,
               Duration,Seconds,Disk,Sound,Speaker,Voice,Input,Gain,Level,Separate,Folder,Usage,
               Quota,Open,Organize,Show,Startup,StopAll,OpenWidget,Limit };
constexpr PCWSTR tabs[]={L"Controls",L"Video",L"Advanced",L"Audio",L"Storage",L"Shortcuts"};
const vector<Str> sizes={L"Native",L"720p",L"1080p",L"1440p",L"2160p"},
 rates={L"30 FPS",L"60 FPS"}, qualities={L"Compact",L"Balanced",L"High",L"Custom"},
 vendors={L"Automatic",L"AMD",L"NVIDIA",L"Intel"}, modes={L"Off",L"System audio",L"Game only"},
 lengths={L"15 seconds",L"30 seconds",L"60 seconds",L"120 seconds",L"Custom"};
constexpr int heights[]={0,720,1080,1440,2160},durations[]={15,30,60,120},qualityMbps[]={6,12,24};
int section=0,res=2,fps=0,quality=1,bitrate=12,vendor=0,duration=1,seconds=45,mode=0,gain=100,level=100,quota=50;
int detect=0,cursor=1,indicator=1,disk=0,apart=0,organize=0;
bool voice=false;
int atLogin=0;
Str screen,devices[2],directory,usage=L"Check usage";
void profile(const Str& file,bool write){
    auto field=[&](PCWSTR key,int& v,int hi,int lo=0){
        if(write)WritePrivateProfileStringW(L"Capture",key,to_wstring(v).c_str(),file.c_str());
        else v=clamp(int(GetPrivateProfileIntW(L"Capture",key,v,file.c_str())),lo,hi);
    };
    field(L"PromptAtSignIn",atLogin,1);
    field(L"Resolution",res,4);field(L"Rate",fps,1);field(L"Preset",quality,3);
    field(L"Mbps",bitrate,80,2);field(L"Hardware",vendor,3);field(L"Duration",duration,4);
    field(L"Seconds",seconds,300,5);field(L"Audio",mode,2);field(L"PlaybackLevel",gain,150);
    field(L"MicLevel",level,150);field(L"LimitGiB",quota,2048,1);field(L"Detect",detect,1);
    field(L"Cursor",cursor,1);field(L"Indicator",indicator,1);field(L"Disk",disk,1);
    field(L"Tracks",apart,1);field(L"Organize",organize,1);
    auto text=[&](PCWSTR key,Str& value){
        wchar_t buf[1024]{};
        if(write)WritePrivateProfileStringW(L"Capture",key,value.c_str(),file.c_str());
        else{GetPrivateProfileStringW(L"Capture",key,L"",buf,size(buf),file.c_str());value=buf;}
    };
    text(L"Display",screen);text(L"Output",devices[0]);text(L"Input",devices[1]);text(L"Directory",directory);
}
void prefs(bool write){if(!test)profile(settings,write);}
int mbps(){return quality==3?bitrate:qualityMbps[quality];}
int depth(){return duration==4?seconds:durations[duration];}
Str root(){return directory.empty()?expandPath(L"%USERPROFILE%\\Videos\\Drift"):directory;}
Str port(int k){
    if(devices[k].empty())return L"Windows default";
    for(auto& a:ports[k])if(devices[k]==a.id)return a.name;
    return L"Disconnected";
}
Str monitor(){
    if(screen.empty())return L"Primary display";
    for(auto& d:displays::connected)if(d.key==screen)return d.name;
    return L"Disconnected";
}
void redraw(){
    if(closing)return;
    outputs::Scope primary(static_cast<outputs::Surface*>(nullptr));
    widgets::refreshCapture();
    drawBar();
    if(panel==CAPTURE_VIEW||panel==CENTER||preferencesWindow::visible()){outputs::Scope owner(pop);drawPanel();}
}
void notice(const Str& title,const Str& body){
    if(!closing&&!test)banner({0,0,L"Capture",L"drift.capture",title,body});
}
struct State {
    shared_ptr<capturePipe::Session> job;
    bool pending=false,ready=false,record=false,ring=false,consent=false,mic=false;
    int saves=0,frames=0,span=0,audio=0,requested=0;
    bool saveQueued=false,recordPending=false,ringPending=false;
    Str output;
    Str error;
} state;
deque<Str> clips;
int keyboardFocus=-1;
bool active(){return bool(state.job);}
bool stopping(){return active()&&state.job->stop;}
bool armed(){return active()&&!stopping()&&state.ring&&!state.ringPending&&state.ready&&state.frames>0;}
bool canSave(){return armed()&&!state.saves&&!state.saveQueued;}
Str available(){
    if(!armed())return L"";
    return state.span<1000?L"<1 s":to_wstring(state.span/1000)+L" s";
}
Str status(){
    if(stopping())return L"Stopping";
    if(!state.error.empty())return L"Error";
    if(!active())return L"Off";
    if(!state.ready)return L"Starting";
    if(state.ringPending)return state.ring?L"Stopping replay":L"Starting replay";
    if(state.recordPending)return state.record?L"Stopping recording":L"Starting recording";
    if(state.saves||state.saveQueued)return state.record?L"Recording · Saving clip":L"Saving clip";
    if(state.record)return L"Recording";
    if(armed())return L"Ready";
    return L"Buffering";
}
Str replayStatus(){
    if(stopping())return L"Stopping";
    if(!active())return state.error.empty()?L"Off":L"Error";
    if(state.ringPending)return state.ring?L"Stopping":L"Starting";
    if(!state.ring)return L"Off";
    if(!state.ready)return L"Starting";
    if(!armed())return L"Buffering";
    return L"Ready · "+available();
}
Str hint(){
    if(!state.error.empty())return state.error;
    if(!active())return L"Turn on Instant Replay or start recording.";
    if(stopping())return L"Finishing your files…";
    if(!state.ready)return L"Preparing the display and encoder…";
    if(!state.ring)return L"Instant Replay is off";
    if(!armed())return L"Buffering the first seconds…";
    return L"Replay · "+available()+L" available";
}
Str shortcut(){return bindings::label(16);}
Str clipLabel(){return bindings::assigned(16)?L"Save clip    ·    "+shortcut():L"Save clip";}
Str failure(const string& code){
    if(code=="ERROR FOLDER")return L"Choose a writable local recording folder.";
    if(code=="ERROR QUOTA"||code=="LIMIT")return L"Free space or raise the storage limit.";
    if(code=="ERROR BUDGET")return L"Reduce replay duration or video quality.";
    if(code=="ERROR SOURCE")return L"Check the display and audio devices.";
    if(code=="ERROR ENCODER")return L"Try 1080p, 30 FPS and Auto encoder.";
    return L"Check the display or try 1080p at 30 FPS.";
}
void stop(){state.pending=false;if(active())state.job->stop=true;}
void fail(Str message){state.error=message;notice(L"Capture stopped",message);redraw();}
void update(const string& event){
    if(event=="READY")state.ready=true;
    else if(event=="RECORDING"){state.record=true;state.recordPending=false;}
    else if(event.starts_with("SPAN ")){state.span=clamp(atoi(event.c_str()+5),0,360000);return;}
    else if(event.starts_with("ERROR")||event=="LIMIT"){state.error=failure(event);return;}
    else if(event=="SAVING"){state.saveQueued=false;++state.saves;}
    else if(event=="FINALIZING"){state.record=false;state.recordPending=false;++state.saves;}
    else if(event=="WRITTEN")state.saves=max(0,state.saves-1);
    else if(event.starts_with("RING ")){state.ring=event=="RING 1";state.ringPending=false;state.frames=state.span=0;}
    else if(event.starts_with("MIC "))state.mic=event=="MIC 1";
    else if(event.starts_with("STAT ")){
        unsigned long long ms,ram,drive;int count;
        if(sscanf(event.c_str(),"STAT %llu %llu %llu %d",&ms,&ram,&drive,&count)!=4)return;
        bool previous=armed();state.frames=count;
        if(armed()==previous){
            if(armed()&&panel==CAPTURE_VIEW&&!state.pending)drawPanel();
            else if(armed()&&page==18&&section==0&&preferencesWindow::visible())preferencesWindow::paint();
            return;
        }
    }else if(event.starts_with("CLIP\t")){
        auto file=fs::path(utf16(event.substr(5)));
        if(file.extension()!=L".mp4"||file.lexically_normal()!=file)return;
        clips.push_front(file.wstring());if(clips.size()>2)clips.pop_back();
        notice(L"Saved to recordings",file.filename().wstring());
    }else if(event=="NOT_READY"||event=="BUSY"){
        state.saveQueued=false;notice(L"Replay unavailable",L"Wait a moment and try again.");
    }
    else return;
    redraw();
}
struct Proposal {
    displays::Screen display;
    DWORD pid=0;
    Str app;
    bool record=false;
} proposal;
void propose(bool record){
    if(active()||closing)return;
    auto found=find_if(displays::connected.begin(),displays::connected.end(),[](auto& d){return screen.empty()?d.primary:d.key==screen;});
    if(found==displays::connected.end()){fail(L"Choose a connected display.");return;}
    proposal={*found,0,L"",record};
    if(detect&&!test){
        navigation::sample();
        auto it=navigation::games.find(found->handle);
        if(it!=navigation::games.end()&&navigation::eligible(it->second,found->rect)){
            proposal.pid=it->second.pid;
            proposal.app=fs::path(processPath(proposal.pid)).filename().wstring();
        }
    }
    if(mode==2&&(!proposal.pid||proposal.app.empty())){fail(L"Enable game detection and open a full-screen game.");return;}
    state.error.clear();state.pending=true;keyboardFocus=-1;
    if(!test&&panel!=CAPTURE_VIEW)showPanel(CAPTURE_VIEW);
    drawPanel();
}
void launch(bool allowMic){
    if(test||!state.pending||active()||closing)return;
    state.pending=false;
    auto s=make_shared<capturePipe::Session>();
    const auto& d=proposal.display;
    auto current=find_if(displays::connected.begin(),displays::connected.end(),[&](auto& a){return a.key==d.key&&a.handle==d.handle&&EqualRect(&a.rect,&d.rect);});
    if(displays::dirty||current==displays::connected.end()){fail(L"Display changed. Choose it again.");return;}
    if(mode==2){
        s->game.h=OpenProcess(SYNCHRONIZE,FALSE,proposal.pid);
        auto it=navigation::games.find(d.handle);
        if(!s->game.h||it==navigation::games.end()||it->second.pid!=proposal.pid||
           fs::path(processPath(proposal.pid)).filename().wstring()!=proposal.app||
           !navigation::eligible(it->second,d.rect)){fail(L"Game is no longer available.");return;}
    }
    int h=d.rect.bottom-d.rect.top,w=d.rect.right-d.rect.left;
    if(h<=0||w<=0){fail(L"Choose a connected display.");return;}
    int outH=(res?min(h,heights[res]):h)&~1;
    int outW=int(lround(double(w)*outH/h/2))*2;
    if(outW>8192||outH>4320){fail(L"Choose a smaller video size.");return;}
    bool mic=voice&&allowMic;
    Str group;
    if(organize&&!proposal.app.empty()){
        group=L"App-";
        for(auto c:proposal.app.substr(0,72))group+=iswalnum(c)&&c<128?c:L'_';
    }
    wostringstream body;
    body<<L"START\tDISPLAY\t"<<uintptr_t(d.handle)<<L'\t'<<outW<<L'\t'<<outH<<L'\t'<<(fps?60:30)
        <<L'\t'<<(vendor?lower(vendors[vendor]):L"auto")<<L'\t'<<mbps()<<L'\t'<<depth()<<L'\t'<<disk
        <<L'\t'<<proposal.record<<L'\t'<<cursor<<L'\t'<<mode<<L'\t'<<(mode==2?proposal.pid:0)
        <<L'\t'<<mic<<L'\t'<<apart<<L'\t'<<gain<<L'\t'<<level<<L'\t'<<quota<<L'\t'<<root()
        <<L"\t0\t0\nOUTPUT "<<(mode==1?devices[0]:L"")<<L"\nMIC "<<(mic?devices[1]:L"")
        <<L"\nGROUP "<<group<<L"\nCONSENT @NONCE@ "<<(mic?L"MIC":L"NO_MIC")<<L"\n";
    for(auto& field:{root(),devices[0],devices[1]})if(field.find_first_of(L"\n\r\t")!=Str::npos||field.find(L"@NONCE@")!=Str::npos){fail(L"Choose the folder and audio devices again.");return;}
    error_code fileError;
    if(!fs::is_regular_file(fs::path(appPath()).parent_path()/L"DriftCapture.exe",fileError)){
        fail(L"Restore DriftCapture.exe beside Drift.");return;
    }
    string request=winrt::to_string(body.str());
    state={};state.job=s;state.ring=!proposal.record;state.mic=state.consent=mic;
    state.requested=depth();state.audio=mode;state.output=root();
    auto owner=bar;
    try{
        thread([s,owner,request]{
            bool ok=false;
            try{
                capturePipe::Child child;
                ok=child.run(*s,request,[&](string line){
                    post(owner,[s,line]{if(!closing&&s==state.job)update(line);});
                });
            }catch(...){}
            post(owner,[s,ok]{
                if(closing||state.job!=s)return;
                bool canceled=stopping()&&!state.ready;
                auto error=state.error;state={};
                if(!error.empty())fail(error);
                else if(!ok&&!canceled)fail(failure("ERROR"));
                else redraw();
            });
        }).detach();
    }catch(...){state={};fail(L"Could not start the recorder.");}
    redraw();
}
void openFolder(){
    if(test)return;
    auto path=active()&&!state.output.empty()?state.output:root();
    background([path]{
        error_code ec;
        if(path.size()<3||path[1]!=L':'||path[2]!=L'\\'||GetDriveTypeW(path.substr(0,3).c_str())!=DRIVE_FIXED)return;
        fs::create_directories(path,ec);
        if(!ec)ShellExecuteW(nullptr,L"open",path.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
    });
}
void command(int i){
    if(state.pending||stopping())return;
    if(!active()){
        if(i==0)notice(L"Replay is off",L"Turn on Instant Replay to save clips.");
        if(i==1||i==2)propose(i==1);
        if(i==3)voice=!voice;
    }else if(!state.ready){
        if(i==1&&!state.ring||i==2&&state.ring)stop();
    }else if(i==0){
        if(canSave()){state.saveQueued=true;state.job->enqueue("SAVE");}
        else notice(L"Save clip",state.ring?L"Wait for replay to be ready.":L"Turn on Instant Replay first.");
    }else if(i==1&&!state.recordPending&&!state.ringPending){
        if(state.record&&!state.ring)stop();
        else {state.recordPending=true;state.job->enqueue(state.record?"END":"RECORD");}
    }else if(i==2&&!state.recordPending&&!state.ringPending){
        if(!state.record&&state.ring)stop();
        else {state.ringPending=true;state.job->enqueue(state.ring?"NO_REPLAY":"REPLAY");}
    }else if(i==3){
        if(state.consent)state.job->enqueue(state.mic?"MUTE":"UNMUTE");
        else notice(L"Microphone access is off",L"Stop Capture and ask for the microphone at the next start.");
    }
    redraw();
}
void action(int i){
    if(closing)return;
    if(i==4){openFolder();return;}
    command(i);
}
void scan(){
    if(test)return;
    auto path=root();usage=L"Checking…";
    HWND owner=bar;
    background([path,owner]{
        error_code ec;uint64_t bytes=0;int count=0;
        Str result=L"Unavailable";
        if(path.size()>=3&&path[1]==L':'&&path[2]==L'\\'&&GetDriveTypeW(path.substr(0,3).c_str())==DRIVE_FIXED){
            auto it=fs::recursive_directory_iterator(path,ec);
            for(;!ec&&it!=fs::recursive_directory_iterator{}&&++count<=20000;it.increment(ec)){
                if(GetFileAttributesW(it->path().c_str())&FILE_ATTRIBUTE_REPARSE_POINT){it.disable_recursion_pending();continue;}
                if(it->is_regular_file(ec))bytes+=it->file_size(ec);
            }
            if(!ec&&count<=20000)result=to_wstring(bytes>>20)+L" MiB";
            if(ec==errc::no_such_file_or_directory)result=L"0 MiB";
        }
        post(owner,[result,path]{if(!closing&&root()==path){usage=result;drawPanel();}});
    });
}
void pickFolder(){
    Ptr<IFileOpenDialog> dialog;Ptr<IShellItem> chosen;
    if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dialog))))return;
    dialog->SetOptions(FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST);
    PWSTR path=nullptr;
    if(SUCCEEDED(dialog->Show(pop))&&SUCCEEDED(dialog->GetResult(&chosen))&&SUCCEEDED(chosen->GetDisplayName(SIGDN_FILESYSPATH,&path))){
        Str p=path;CoTaskMemFree(path);
        if(p.size()<4||p[1]!=L':'||GetDriveTypeW(p.substr(0,3).c_str())!=DRIVE_FIXED){utility::tell(L"Choose a folder on a local drive.");return;}
        directory=p;scan();
    }
}
void change(int id){
    if(test&&id!=Replay&&id!=Show&&id!=Save)return;
    if(state.pending&&id!=OpenWidget){utility::tell(L"Finish or cancel the capture request first.");return;}
    auto select=[](const vector<Str>& options,int& v){int n=choose(options,options[v]);if(n>=0)v=n;};
    switch(id){
    case Save:if(!canSave()&&!active()){showPanel(CAPTURE_VIEW);return;}action(0);return;
    case StopAll:stop();redraw();return;
    case OpenWidget:showPanel(CAPTURE_VIEW);return;
    case Startup:atLogin=!atLogin;break;
    case Replay:action(2);return;
    case Show:action(1);return;
    case Detect:detect=!detect;break;
    case Cursor:cursor=!cursor;break;
    case Indicator:indicator=!indicator;break;
    case Screen:{
        vector<Str> labels={L"Primary display"},ids={L""};
        for(auto& d:displays::connected)if(!d.key.empty()){labels.push_back(to_wstring(labels.size())+L" · "+d.name);ids.push_back(d.key);}
        int n=choose(labels,monitor());if(n>=0)screen=ids[n];break;
    }
    case Size:select(sizes,res);break;
    case Rate:select(rates,fps);break;
    case Quality:select(qualities,quality);break;
    case Encoder:select(vendors,vendor);break;
    case Duration:select(lengths,duration);break;
    case Disk:disk=!disk;break;
    case Sound:select(modes,mode);if(mode==2)detect=1;break;
    case Speaker:case Input:{
        int k=id==Input;
        vector<Str> labels={L"Windows default"},ids={L""};
        for(auto& d:ports[k]){labels.push_back(d.name);ids.push_back(d.id);}
        int n=choose(labels,port(k));if(n>=0)devices[k]=ids[n];break;
    }
    case Voice:action(3);return;
    case Separate:apart=!apart;break;
    case Folder:pickFolder();break;
    case Usage:scan();break;
    case Open:openFolder();return;
    case Organize:organize=!organize;if(organize)detect=1;break;
    }
    prefs(true);redraw();
}
template<class Row,class Toggle> void settingsRows(Row row,Toggle toggle,bool searching){
    if(section==0||searching){
        toggle(Replay,L"Instant Replay",active()&&state.ring&&!stopping());
        row(Save,L"Save clip",bindings::assigned(16)?shortcut():canSave()?L"Save now":L"Replay required");
        if(active())row(OpenWidget,L"Replay status",replayStatus());
        row(Show,L"Manual recording",state.record||(active()&&!state.ready&&!state.ring)?L"Stop recording":L"Start recording");
        if(active())row(StopAll,L"Stop all capture",status());
        else if(!state.error.empty())row(OpenWidget,L"Capture error",L"View details");
        row(Duration,L"Replay duration",duration==4?to_wstring(seconds)+L" seconds":lengths[duration]);
        if(duration==4||searching)row(Seconds,L"Custom duration",to_wstring(seconds)+L" s");
        row(Quality,L"Video quality",qualities[quality]);row(Screen,L"Recording display",monitor());
        row(Sound,L"Computer audio",modes[mode]);
        toggle(Voice,active()?L"Microphone":L"Ask for microphone",active()?state.mic:voice);
        row(Folder,L"Recordings folder",directory.empty()?L"Videos\\Drift":fs::path(directory).filename().wstring());
        row(OpenWidget,L"Capture widget",L"Open controls");
        toggle(Startup,L"Ask to start replay at sign-in",atLogin);
        if(atLogin)row(0,L"Requires Drift at sign-in",L"Consent every time");
    }
    if(section==1||searching){
        row(Size,L"Resolution",sizes[res]);row(Rate,L"Frame rate",rates[fps]);
        toggle(Cursor,L"Capture cursor",cursor);
        row(0,L"Video format",L"H.264 · MP4");
    }
    if(section==2||searching){
        row(Encoder,L"Hardware encoder",vendors[vendor]);
        row(quality==3?Bitrate:0,L"Video bitrate",quality==3?to_wstring(mbps())+L" Mbps":L"Use Custom quality");
        toggle(Disk,L"Buffer video on disk",disk);
        toggle(Detect,L"Detect full-screen games",detect);
        toggle(Indicator,L"Highlight replay icon",indicator);
        row(0,L"Estimated buffer",L"≈ "+to_wstring((depth()*(mbps()*125000LL+192000*(1+apart)) + 1048575)>>20)+L" MiB");
    }
    if(section==3||searching){
        if(!searching)row(Sound,L"Computer audio",modes[mode]);
        if(mode!=2||searching)row(Speaker,L"Output device",port(0));
        row(Gain,L"Computer volume",to_wstring(gain)+L"%");
        if(!searching)toggle(Voice,active()?L"Microphone":L"Ask for microphone",active()?state.mic:voice);
        row(Input,L"Input device",port(1));
        row(Level,L"Microphone volume",to_wstring(level)+L"%");
        toggle(Separate,L"Separate audio tracks",apart);
    }
    if(section==4||searching){
        if(!searching)row(Folder,L"Recordings folder",directory.empty()?L"Videos\\Drift":fs::path(directory).filename().wstring());
        row(Usage,L"Storage used",usage);row(Quota,L"Storage limit",to_wstring(quota)+L" GiB");
        row(0,L"At the limit",L"Stop · Keep all files");
        toggle(Organize,L"Group by detected app",organize);
        row(Open,L"Open recordings",L"Open folder");
    }
    if(active()&&section<5&&!searching)row(0,L"Source and quality changes",L"Next session");
}
}
