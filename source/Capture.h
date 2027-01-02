#pragma once
#include "CapturePipe.h"
namespace settingControl {extern int focus,pressed;}
extern int page,pageScroll,settingsHover,highlightRow;
extern Str prefQuery;
namespace preferencesWindow {extern HWND window;bool visible();void paint();}
namespace bindings {Str label(int);bool assigned(int);}
namespace widgets {void refreshCapture();}
namespace captureUI {
enum Setting { Save=6000,Replay,Detect,Screen,Cursor,Indicator,Size,Rate,Quality,Bitrate,Encoder,
               Duration,Seconds,Disk,Sound,Speaker,Voice,Input,Gain,Level,Separate,Folder,Usage,
               Quota,Open,Organize,Show,Startup,StopAll,OpenWidget,
    Include,Exclude,Delay,Source,Border,Position,ResetPos,RatePreset,RateNumber,Gate,Threshold,
    Permit,MicState,MicMeter,PCMeter,Listen,MicTest,External,Obs,ClipSound,AutoGames,ManageGames,ShowReady,GameBack,RefreshGames,Limit };
constexpr PCWSTR tabs[]={L"Controls",L"Video",L"Advanced",L"Audio",L"Storage",L"Shortcuts"};
const vector<Str> sizes={L"Native",L"720p",L"1080p",L"1440p",L"2160p"},
 rates={L"30 FPS",L"60 FPS"}, qualities={L"Compact",L"Balanced",L"High",L"Custom"},
 vendors={L"Automatic",L"AMD",L"NVIDIA",L"Intel"}, modes={L"Off",L"System audio",L"Game only"},
 lengths={L"15 seconds",L"30 seconds",L"60 seconds",L"120 seconds",L"Custom"};
constexpr int heights[]={0,720,1080,1440,2160},durations[]={15,30,60,120},qualityMbps[]={6,12,24};
int section=0,res=2,fps=0,quality=1,bitrate=12,vendor=0,duration=1,seconds=45,mode=0,gain=100,level=100,quota=50;
int detect=0,cursor=1,indicator=1,showReady=1,disk=0,apart=0,organize=0;
bool voice=false;
int atLogin=0,clipTone=studioPrefs::firstGlass;
Str screen,devices[2],directory,usage=L"Check usage";
#include "CapturePolicy.h"
void profile(const Str& file,bool write){
    auto field=[&](PCWSTR key,int& v,int hi,int lo=0){
        if(write)WritePrivateProfileStringW(L"Capture",key,to_wstring(v).c_str(),file.c_str());
        else v=clamp(int(GetPrivateProfileIntW(L"Capture",key,v,file.c_str())),lo,hi);
    };
    field(L"PromptAtSignIn",atLogin,1);
    int want=voice;field(L"IncludeMic",want,1);voice=want!=0;
    field(L"Trigger",activation,2);field(L"GameWindow",gameVideo,1);field(L"StopDelay",delay,120);
    field(L"ClipTone",clipTone,studioPrefs::lastGlass);
    field(L"NoiseGate",gate,1);
    int magnitude=-sensitivity;field(L"GateDb",magnitude,60,1);sensitivity=-magnitude;
    field(L"Borderless",borderless,1);field(L"PreferOBS",external,1);
    if(write)fps=rate>=60;
    field(L"Resolution",res,4);field(L"Rate",fps,1);field(L"Preset",quality,3);
    if(!write)rate=fps?60:30;
    field(L"FramesPerSecond",rate,120,15);
    field(L"Mbps",bitrate,120,2);field(L"Hardware",vendor,3);field(L"Duration",duration,4);
    field(L"Seconds",seconds,300,5);field(L"Audio",mode,2);field(L"PlaybackLevel",gain,150);
    field(L"MicLevel",level,150);field(L"LimitGiB",quota,2048,1);field(L"Detect",detect,1);
    field(L"Cursor",cursor,1);field(L"Indicator",indicator,1);field(L"ShowReady",showReady,1);field(L"Disk",disk,1);
    field(L"Tracks",apart,1);field(L"Organize",organize,1);
    auto text=[&](PCWSTR key,Str& value){
        wchar_t buf[1024]{};
        if(write)WritePrivateProfileStringW(L"Capture",key,value.c_str(),file.c_str());
        else{GetPrivateProfileStringW(L"Capture",key,L"",buf,size(buf),file.c_str());value=buf;}
    };
    auto names=[&](PCWSTR key,vector<Str>& list){
        int count=int(list.size());field(key,count,32);
        if(!write)list.clear();
        for(int i=0;i<count;++i){
            Str path=write?list[i]:L"";text((Str(key)+to_wstring(i)).c_str(),path);
            if(!write&&!path.empty())list.push_back(lower(path));
        }
    };
    names(L"Allowed",included);names(L"Excluded",excluded);
    text(L"Display",screen);text(L"Output",devices[0]);text(L"Input",devices[1]);text(L"Directory",directory);
}
void prefs(bool write){
    if(test||health::safe)return;
    profile(settings,write);
    if(!write){if(quality!=3)bitrate=qualityMbps[quality];remembered=voice&&granted(true);automatic=activation&&granted(false)&&(!voice||remembered);}
}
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
    syncBadge();
    widgets::refreshCapture();
    drawBar();
    if(panel==CAPTURE_VIEW||panel==CENTER||preferencesWindow::visible()){outputs::Scope owner(pop);drawPanel();}
}
void notice(const Str& title,const Str& body){
    if(!closing&&!test)banner({0,0,L"Capture",L"drift.capture",title,body},false,false);
}
// Only the helper's CLIP event confirms a finalized, non-overwriting move.
void savedClip(const Str&){
    if(closing||(test&&!appearance::auditChimes))return;
    if(studioPrefs::appSound(L"drift.capture")!=studioPrefs::silent)
        appearance::chime(clipTone,false,true);

}
struct State {
    shared_ptr<capturePipe::Session> job;
    bool pending=false,ready=false,record=false,ring=false,consent=false,mic=false;
    int saves=0,frames=0,span=0,audio=0,requested=0;
    bool saveQueued=false,recordPending=false,ringPending=false;
    Str output;
    Str micStatus=L"Off",pcStatus,source,input;
    bool automatic=false,tail=false,meters=false,window=false;
    int remaining=0,actual=0;
    Str borderStatus=L"Windows default";
    bool limited=false,ending=false,resized=false;
    DWORD gamePid=0;
    HMONITOR display=nullptr;
    Str error;
} state;
enum class Flash { None, Saved, Error };
Flash flash=Flash::None;
ULONGLONG flashUntil=0;
HMONITOR flashMonitor=nullptr;
void signalBadge(Flash value){
    flash=value;flashMonitor=state.display;
    flashUntil=GetTickCount64()+(value==Flash::Error?4200:2600);
}
Game retryGame;
ULONGLONG retryAt=0;
Str borderInfo(){
    if(state.job)return state.borderStatus;
    if(!borderless)return L"Windows default";
    return borderAllowed()?L"Allowed by Windows":L"Permission needed";
}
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
    if(!active())return gameAuto()?L"Waiting for game":activation==1?L"Review permission":L"Off";
    if(state.tail)return L"Replay · "+to_wstring(state.remaining)+L" s left";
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
    if(!active())return state.error.empty()?(gameAuto()?L"Waiting for game":L"Off"):L"Error";
    if(state.ringPending)return state.ring?L"Stopping":L"Starting";
    if(!state.ring)return L"Off";
    if(!state.ready)return L"Starting";
    if(!armed())return L"Buffering";
    return L"Ready · "+available();
}
Str hint(){
    if(!state.error.empty())return state.error;
    if(!active())return gameAuto()?L"Replay starts on an eligible game window.":activation==1?L"Confirm automatic replay in Capture settings.":L"Turn on Instant Replay or start recording.";
    if(stopping())return L"Finishing your files…";
    if(state.tail)return L"Game closed · Save your clip now.";
    if(!state.ready)return L"Preparing the source and encoder…";
    if(state.limited)return L"Frames missed · Try a lower frame rate.";
    if(state.micStatus==L"Denied")return L"Mic denied · Check Windows privacy settings.";
    if(state.micStatus==L"Unavailable")return L"Mic disconnected · Waiting for your input.";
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
void blockCurrent();
void stop(bool user=true){
    state.pending=false;stopPreview();
    if(active()){if(user)blockCurrent();state.job->stop=true;}
}
void fail(Str message){state.error=message;signalBadge(Flash::Error);notice(L"Capture stopped",message);redraw();}
#include "CaptureAudio.h"
void update(const string& event){
    if(audioEvent(event,false))return;
    if(event.starts_with("ENDED ")||event.starts_with("TAIL ")){
        state.tail=true;state.ending=false;state.remaining=max(0,atoi(event.c_str()+(event.starts_with("TAIL ")?5:6)));
        state.mic=state.consent=false;state.micStatus=state.pcStatus=L"Off";redraw();return;
    }
    if(event=="RESIZED"){state.resized=true;return;}
    if(event.starts_with("BORDER ")){
        state.borderStatus=event=="BORDER REQUESTED"||event=="BORDER HIDDEN"?L"Requested":
            event=="BORDER DENIED"?L"Permission needed":event=="BORDER UNAVAILABLE"?L"Unsupported":L"Windows default";
        redraw();return;
    }
    if(event.starts_with("RATE ")){
        state.actual=clamp(atoi(event.c_str()+5),0,10000);
        if(page==18&&section==1&&preferencesWindow::visible())preferencesWindow::paint();
        return;
    }
    if(event=="READY")state.ready=true;
    else if(event=="RECORDING"){state.record=true;state.recordPending=false;}
    else if(event.starts_with("SPAN ")){state.span=clamp(atoi(event.c_str()+5),0,360000);return;}
    else if(event.starts_with("ERROR")||event=="LIMIT"){state.error=failure(event);return;}
    else if(event=="SAVING"){state.saveQueued=false;++state.saves;}
    else if(event=="FINALIZING"){state.record=false;state.recordPending=false;++state.saves;}
    else if(event=="WRITTEN")state.saves=max(0,state.saves-1);
    else if(event.starts_with("RING ")){state.ring=event=="RING 1";state.ringPending=false;state.frames=state.span=0;}
    else if(event.starts_with("STAT ")){
        unsigned long long ms,ram,drive;int count;
        if(sscanf(event.c_str(),"STAT %llu %llu %llu %d",&ms,&ram,&drive,&count)!=4)return;
        unsigned long long skipped=0,refused=0;
        if(sscanf(event.c_str(),"STAT %llu %llu %llu %d %llu %llu",&ms,&ram,&drive,&count,&skipped,&refused)==6&&ms>1500){
            state.limited=(skipped+refused)*100000>ms*state.requested*3ULL;
        }
        bool previous=armed();state.frames=count;
        if(armed()==previous){
            if(panel==CAPTURE_VIEW&&!state.pending)drawPanel();
            else if(armed()&&page==18&&section==0&&preferencesWindow::visible())preferencesWindow::paint();
            return;
        }
    }else if(event.starts_with("CLIP\t")){
        auto file=fs::path(utf16(event.substr(5)));
        if(file.extension()!=L".mp4"||file.lexically_normal()!=file)return;
        clips.push_front(file.wstring());if(clips.size()>2)clips.pop_back();
        signalBadge(Flash::Saved);savedClip(file.filename().wstring());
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
    bool window=false,automatic=false;
    Game game;
} proposal;
void blockCurrent(){if(state.automatic&&state.window)blockedGame=proposal.game;}
void launch(bool allowMic);
void propose(bool record,Game game={},bool unattended=false){
    if(active()||state.pending||closing||health::safe)return;
    if(preview){stopPreview();notice(L"Audio check ending",L"Start Capture again in a moment.");return;}
    bool isolated=unattended?activation==1:gameVideo!=0;
    if(unattended&&(!automatic||!activation||(isolated&&!game.valid())))return;
    if(!unattended&&isolated&&!game.window)game=runningGame();
    if(isolated&&!game.window){fail(L"Open a game added under Capture → Advanced.");return;}
    auto target=game.window?MonitorFromWindow(game.window,MONITOR_DEFAULTTONULL):nullptr;
    auto found=find_if(displays::connected.begin(),displays::connected.end(),[&](auto& d){
        return isolated?d.handle==target:(screen.empty()?d.primary:d.key==screen);
    });
    if(found==displays::connected.end()){fail(L"Choose a connected display.");return;}
    if(!game.window&&(mode==2||organize))game=runningGame(found->handle);
    proposal={*found,game.pid,game.path.empty()?Str{}:fs::path(game.path).filename().wstring(),record,isolated,unattended,game};
    if(mode==2&&!game.window){fail(L"Open an approved game or change computer audio.");return;}
    state.error.clear();state.pending=true;keyboardFocus=-1;
    if(unattended){
        if(!activation||!granted(false)||(voice&&!granted(true))){state.pending=false;automatic=false;notice(L"Replay needs permission",L"Review automatic replay and microphone access.");return;}
        launch(voice);return;
    }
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
    if(mode==2||proposal.window){
        if(!proposal.game.valid()){fail(L"Game window changed. Choose it again.");return;}
        if(!proposal.window){
            s->game.h=OpenProcess(SYNCHRONIZE,FALSE,proposal.pid);
            if(!s->game.h){fail(L"Game is no longer available.");return;}
        }
    }
    RECT source=d.rect;
    if(proposal.window&&!GetWindowRect(proposal.game.window,&source)){fail(L"Game closed.");return;}
    int h=source.bottom-source.top,w=source.right-source.left;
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
    body<<L"START\tDISPLAY\t"<<uintptr_t(d.handle)<<L'\t'<<outW<<L'\t'<<outH<<L'\t'<<rate
        <<L'\t'<<(vendor?lower(vendors[vendor]):L"auto")<<L'\t'<<mbps()<<L'\t'<<depth()<<L'\t'<<disk
        <<L'\t'<<proposal.record<<L'\t'<<cursor<<L'\t'<<mode<<L'\t'<<(mode==2?proposal.pid:0)
        <<L'\t'<<mic<<L'\t'<<apart<<L'\t'<<gain<<L'\t'<<level<<L'\t'<<quota<<L'\t'<<root()
        <<L"\t0\t0\nOUTPUT "<<(mode==1?devices[0]:L"")<<L"\nMIC "<<devices[1]
        <<L"\nGROUP "<<group<<L"\nOPTIONS "<<(proposal.window?uintptr_t(proposal.game.window):0)
        <<L" "<<(proposal.window?proposal.pid:0)<<L" "<<int(borderless&&borderAllowed())<<L" "<<(gate?-sensitivity:0)<<L" 0 "
        <<(proposal.window&&proposal.automatic?delay:0)<<L"\nCONSENT @NONCE@ "<<(mic?L"MIC":L"NO_MIC")<<L"\n";
    for(auto& field:{root(),devices[0],devices[1]})if(field.find_first_of(L"\n\r\t")!=Str::npos||field.find(L"@NONCE@")!=Str::npos){fail(L"Choose the folder and audio devices again.");return;}
    error_code fileError;
    if(!fs::is_regular_file(fs::path(appPath()).parent_path()/L"DriftCapture.exe",fileError)){
        fail(L"Restore DriftCapture.exe beside Drift.");return;
    }
    string request=winrt::to_string(body.str());
    flash=Flash::None;
    state={};state.job=s;state.ring=!proposal.record;state.consent=mic;
    state.micStatus=mic?L"Starting":L"Off";state.input=devices[1];
    state.source=proposal.window?proposal.app:d.name;state.window=proposal.window;state.automatic=proposal.automatic;
    state.display=d.handle;state.gamePid=proposal.pid;
    if(borderless)state.borderStatus=borderAllowed()?L"Requesting…":L"Permission needed";
    state.requested=rate;state.pcStatus=mode?L"Starting":L"Off";state.audio=mode;state.output=root();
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
                auto error=state.error;
                if(state.automatic&&state.window){
                    retryGame=proposal.game;
                    retryAt=GetTickCount64()+((!ok||!error.empty())&&!canceled?15000:state.resized?900:0);
                }
                if(flash!=Flash::None)flashMonitor=state.display;
                state={};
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
    if(state.pending||stopping()||(state.tail&&i!=0&&i!=2))return;
    if(i==2&&activation==1&&!active()&&!automatic){
        notice(L"Automatic replay paused",L"Review game access under Capture controls.");return;
    }
    if(i==2&&gameAuto()&&(!active()||(state.automatic&&state.ring))){
        disableAutomatic();prefs(true);redraw();return;
    }
    if(!active()){
        if(i==0&&gameAuto())notice(L"Waiting for game",L"Open an eligible game to start buffering.");
        else if(i==0)notice(L"Replay is off",L"Turn on Instant Replay to save clips.");
        if(i==1||i==2)propose(i==1);
        if(i==3){configureMic();checkScope();}
    }else if(!state.ready){
        if((i==1&&!state.ring)||(i==2&&state.ring))stop();
    }else if(i==0){
        if(canSave()){state.saveQueued=true;state.job->enqueue("SAVE");}
        else notice(L"Save clip",state.ring?L"Wait for replay to be ready.":L"Turn on Instant Replay first.");
    }else if(i==1&&!state.recordPending&&!state.ringPending){
        if(!state.record&&state.saves){notice(L"Saving",L"Wait for the file to finish before recording.");return;}
        if(state.record&&!state.ring)stop();
        else {state.recordPending=true;state.job->enqueue(state.record?"END":"RECORD");}
    }else if(i==2&&!state.recordPending&&!state.ringPending){
        if(!state.record&&state.ring)stop();
        else {state.ringPending=true;state.job->enqueue(state.ring?"NO_REPLAY":"REPLAY");}
    }else if(i==3){
        liveMic();checkScope();
    }
    redraw();
}
void action(int i){
    if(closing)return;
    if(i==4){openFolder();return;}
    if(i==5||i==6){
        if(state.pending||stopping()||state.recordPending)return;
        bool recording=state.record||(active()&&!state.ready&&!state.ring);
        if(recording==(i==5))return;
        i=1;
    }
    command(i);
}
#include "CaptureTrigger.h"
#include "CaptureGames.h"
#include "CaptureDetails.h"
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
    case Startup:configureTrigger();break;
    case AutoGames:if(gameAuto())disableAutomatic();else configureTrigger(1);break;
    case ShowReady:showReady=!showReady;break;
    case ManageGames:games::show(true);return;
    case GameBack:games::show(false);return;
    case RefreshGames:games::rescan();return;
    case Source:select(sources,gameVideo);break;
    case Include:games::browse(false);break;
    case Exclude:games::browse(true);break;
    case Border:setBorder(!borderless);return;
    case Position:positionMenu();break;
    case ResetPos:placeBadge(2);break;
    case Gate:gate=!gate;updateMix();break;
    case Permit:requestAccess();break;
    case MicState:liveMic();break;
    case Listen:case MicTest:previewAudio(id==MicTest);return;
    case ClipSound:{
        int n=choose(studioPrefs::tones,studioPrefs::tones[clipTone]);
        if(n>=0){
            clipTone=n;
            if(!plusui::quiet()&&studioPrefs::appSound(L"drift.capture")!=studioPrefs::silent)
                appearance::chime(n,true);
        }
        break;
    }
    case External:external=!external;break;
    case Obs:showPanel(RECORDING);return;
    case Replay:action(2);return;
    case Show:action(1);return;
    case Detect:{
        bool narrow=detect&&gameAuto()&&granted(false);
        detect=!detect;
        if(narrow)permit(false,true);
        if(games::expanded)games::refresh();
        break;
    }
    case Cursor:cursor=!cursor;break;
    case Indicator:indicator=!indicator;break;
    case Screen:{
        vector<Str> labels={L"Primary display"},ids={L""};
        for(auto& d:displays::connected)if(!d.key.empty()){labels.push_back(to_wstring(labels.size())+L" · "+d.name);ids.push_back(d.key);}
        int n=captureChoice(labels,monitor());if(n>=0)screen=ids[n];break;
    }
    case Size:select(sizes,res);break;
    case RateNumber:changeRate();break;
    case RatePreset:{
        constexpr int list[]={24,30,48,60,90,120};
        int i=choose({L"24 FPS",L"30 FPS",L"48 FPS",L"60 FPS",L"90 FPS · experimental",L"120 FPS · experimental"},L"");
        if(i>=0)rate=list[i];break;
    }
    case Quality:select(qualities,quality);if(quality!=3)bitrate=mbps();break;
    case Encoder:select(vendors,vendor);break;
    case Duration:select(lengths,duration);break;
    case Disk:disk=!disk;break;
    case Sound:if(preview)stopPreview();select(modes,mode);break;
    case Speaker:case Input:{
        int k=id==Input;
        if(active()){notice(L"Device in use",L"Stop and save before changing audio devices.");return;}
        if(preview)stopPreview();
        vector<Str> labels={L"Windows default"},ids={L""};
        for(auto& d:ports[k]){labels.push_back(d.name);ids.push_back(d.id);}
        int n=captureChoice(labels,port(k));if(n>=0&&ids[n]!=devices[k]){
            if(k){permit(true,false);remembered=false;}
            devices[k]=ids[n];
        }break;
    }
    case Voice:
        if(active()){if(state.consent)revokeMic();else liveMic();}
        else configureMic();
        break;
    case Separate:apart=!apart;break;
    case Folder:pickFolder();break;
    case Usage:scan();break;
    case Open:openFolder();return;
    case Organize:organize=!organize;break;
    }
    checkScope();prefs(true);redraw();
}
template<class Row,class Toggle> void settingsRows(Row row,Toggle toggle,bool searching){
    if(section==2&&games::expanded&&!searching){games::rows(row,toggle);return;}
    if(section==0||searching){
        toggle(Replay,L"Instant Replay",!stopping()&&(active()?state.ring:gameAuto()));
        row(Save,L"Save clip",bindings::assigned(16)?shortcut():canSave()?L"Save now":L"Replay required");
        if(active())row(OpenWidget,L"Replay status",replayStatus());
        row(Show,L"Manual recording",state.record||(active()&&!state.ready&&!state.ring)?L"Stop recording":L"Start recording");
        if(active())row(StopAll,L"Stop all capture",status());
        else if(!state.error.empty())row(OpenWidget,L"Capture error",L"View details");
        toggle(AutoGames,L"Automatic game replay",gameAuto());
        row(ManageGames,L"Manage games",gameAuto()&&!active()?L"Waiting for game":L"Open list");
        toggle(Border,L"Hide Windows border",borderless);
        row(0,L"Border request",borderInfo());
        toggle(ShowReady,L"Show replay ready",showReady);
        row(Duration,L"Replay duration",duration==4?to_wstring(seconds)+L" seconds":lengths[duration]);
        if(duration==4||searching)row(Seconds,L"Custom duration",to_wstring(seconds)+L" s");
        row(Quality,L"Video quality",qualities[quality]);row(Screen,L"Recording display",monitor());
        row(Sound,L"Computer audio",modes[mode]);
        toggle(Voice,L"Include microphone",active()?state.consent:voice);
        if(active()&&state.consent)row(MicState,L"Microphone",state.micStatus);
        row(Folder,L"Recordings folder",directory.empty()?L"Videos\\Drift":fs::path(directory).filename().wstring());
        row(OpenWidget,L"Capture widget",L"Open controls");
        row(Startup,L"Start Instant Replay",activation&&!automatic?L"Review permission":triggers[activation]);
        if(atLogin&&!activation)row(0,L"Legacy sign-in prompt",L"Confirm each time");
        row(Source,L"Manual video source",sources[gameVideo]);
        if(activation==1)row(0,L"Automatic video",L"Game window only");
    }
    if(section==1||searching){
        row(Size,L"Resolution",sizes[res]);row(Rate,L"Frame rate",to_wstring(rate)+L" FPS");
        if(active())row(0,L"Encoder output",state.actual?to_wstring(state.actual/10)+L"."+to_wstring(state.actual%10)+L" FPS":L"Measuring…");
        row(RatePreset,L"Frame rate presets",rate>60?L"Experimental":L"Choose FPS");
        row(RateNumber,L"Exact frame rate",to_wstring(rate)+L" FPS");
        row(Bitrate,L"Video bitrate",to_wstring(mbps())+L" Mbps");
        toggle(Cursor,L"Capture cursor",cursor);
        if(!searching){toggle(Border,L"Hide Windows border",borderless);row(0,L"Border request",borderInfo());}
        row(Position,L"Status indicator",badgeLabel());row(ResetPos,L"Reset indicator",L"Bottom left");
        long long bytes=mbps()*125000LL;
        int tracks=(voice&&apart)?2:1;
        row(0,L"Replay buffer estimate",L"≈ "+to_wstring((depth()*(bytes+192000*tracks)+1048575)>>20)+L" MiB");
        row(0,L"Recording per minute",L"≈ "+to_wstring(((bytes+24000*tracks)*60+1048575)>>20)+L" MiB");
        row(0,L"Video format",L"H.264 · MP4");
    }
    if(section==2||searching){
        row(Encoder,L"Hardware encoder",vendors[vendor]);
        toggle(Disk,L"Buffer video on disk",disk);
        if(!searching)row(ManageGames,L"Manage games",to_wstring(included.size())+L" added · "+to_wstring(excluded.size())+L" excluded");
        toggle(Detect,L"Recognize installed games",detect);
        row(Delay,L"After game exit",to_wstring(delay)+L" s");
        toggle(Indicator,L"Highlight replay icon",indicator);
        toggle(External,L"Prefer OBS for Record",external);
        row(Obs,L"OBS Studio",L"Open controls");
    }
    if(section==3||searching){
        if(!searching)toggle(Voice,L"Include microphone",active()?state.consent:voice);
        row(Input,L"Input device",port(1));
        row(Permit,L"Microphone access",remembered?L"Remembered":state.consent?L"This session":L"Choose…");
        if(active()&&state.consent)row(MicState,L"Microphone",state.micStatus);
        row(Level,L"Microphone volume",to_wstring(level)+L"%");
        row(MicMeter,L"Mic · "+(active()?state.micStatus:preview?previewMic:Str(L"Idle")),L"");
        if(!active())row(MicTest,L"Test microphone",preview?L"Stop test":L"Speak & play back");
        toggle(Gate,L"Noise gate",gate);
        if(gate||searching)row(Threshold,L"Input threshold",L"−"+to_wstring(-sensitivity)+L" dB");
        if(!searching)row(Sound,L"Computer audio",modes[mode]);
        if(mode!=2||searching)row(Speaker,L"Output device",port(0));
        row(Gain,L"Computer volume",to_wstring(gain)+L"%");
        row(PCMeter,L"Audio · "+(active()?state.pcStatus:preview?previewPC:Str(L"Idle")),L"");
        if(!active())row(Listen,L"Live meters",preview?L"Stop monitoring":L"Monitor 30 s");
        if(!checking.empty()&&!active())row(0,L"Audio check",checking);
        toggle(Separate,L"Separate audio tracks",apart);
        row(ClipSound,L"Clip saved sound",studioPrefs::tones[clipTone]);
    }
    if(section==4||searching){
        if(!searching)row(Folder,L"Recordings folder",directory.empty()?L"Videos\\Drift":fs::path(directory).filename().wstring());
        row(Usage,L"Storage used",usage);row(Quota,L"Storage limit",to_wstring(quota)+L" GiB");
        row(0,L"At the limit",L"Stop · Keep all files");
        toggle(Organize,L"Organize recordings by game",organize);
        row(Open,L"Open recordings",L"Open folder");
    }
    if(active()&&section<5&&!searching)row(0,L"Source and quality changes",L"Next session");
}
}
