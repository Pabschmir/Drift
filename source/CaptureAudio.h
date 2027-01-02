#pragma once
// UI thread. An audio-only child is bounded to 30 s, or one 3 s test and playback.
shared_ptr<capturePipe::Session> preview;
Str checking,previewMic,previewPC;
int pcDb=-60,micDb=-60;
ULONGLONG clipping[2]{};
bool audioPage(){return page==18&&section==3&&prefQuery.empty()&&preferencesWindow::visible()&&!IsIconic(preferencesWindow::window);}
void clearMeters(){pcDb=micDb=-60;clipping[0]=clipping[1]=0;}
void stopPreview(){if(preview)preview->stop=true;clearMeters();}
void reconcileAudio(){
    bool show=audioPage()&&!closing;
    if(!show&&preview)stopPreview();
    if(active()&&!stopping()&&state.meters!=show){
        state.meters=show;
        state.job->enqueue(show?"METERS":"QUIET");
        clearMeters();
    }
}
void updateMix(){
    auto job=active()?state.job:preview;
    if(job&&!job->stop)job->enqueue("MIX "+to_string(gain)+" "+to_string(level)+" "+to_string(gate?-sensitivity:0));
}
bool audioEvent(const string& event,bool listening){
    if(event.starts_with("LEVEL ")){
        if(!audioPage()){reconcileAudio();return true;}
        int a,b,c,d;
        if(sscanf(event.c_str(),"LEVEL %d %d %d %d",&a,&b,&c,&d)==4){
            pcDb=clamp(a,-60,0);micDb=clamp(b,-60,0);
            if(c)clipping[0]=GetTickCount64()+1200;
            if(d)clipping[1]=GetTickCount64()+1200;
            preferencesWindow::paint();
        }
        return true;
    }
    if(event=="PLAYBACK"){checking=L"Playing back…";previewMic=L"Off";clearMeters();redraw();return true;}
    bool mic=event.starts_with("MIC ");
    if(!mic&&!event.starts_with("OUTPUT "))return false;
    auto code=event.substr(mic?4:7);
    Str label=code=="1"?L"Active":code=="0"?L"Muted":code=="OFF"?L"Off":code=="DENIED"?L"Denied":L"Unavailable";
    if(listening){
        (mic?previewMic:previewPC)=label;
    }else{
        (mic?state.micStatus:state.pcStatus)=label;
        if(mic&&!state.consent)state.micStatus=L"Off";
        if(mic)state.mic=state.consent&&label==L"Active";
    }
    if(label==L"Denied"||label==L"Unavailable"){
        auto msg=label==L"Denied"?L"Check Windows privacy permissions.":L"Reconnect the selected audio device.";
        notice(mic?L"Microphone":L"Computer audio",msg);
        if(listening)checking=label;
    }
    redraw();return true;
}
void previewAudio(bool playback){
    if(test||health::safe||closing||active()||state.pending)return;
    if(preview){stopPreview();return;}
    bool mic=playback||voice;
    int audio=playback?0:mode;
    if(!audio&&!mic){utility::tell(L"Choose computer audio or include the microphone first.");return;}
    auto game=audio==2?runningGame():Game{};
    if(audio==2&&!game.window){utility::tell(L"Open an approved game first.");return;}
    if(captureChoice({L"Cancel",playback?L"Use mic for 3 s and play back locally":mic?(audio?L"Monitor mic and computer audio for 30 s":L"Monitor microphone for 30 s"):L"Monitor computer audio for 30 s"},L"")!=1)return;
    if(!audioPage()||closing||active()||preview||state.pending)return;
    for(auto& id:devices)if(id.find_first_of(L"\t\r\n")!=Str::npos||id.find(L"@NONCE@")!=Str::npos)return;
    auto s=make_shared<capturePipe::Session>();
    if(audio==2){
        if(!game.valid())return;
        s->game.h=OpenProcess(SYNCHRONIZE,FALSE,game.pid);
        if(!s->game.h)return;
    }
    wostringstream body;
    // AUDIO never enters the video, storage or replay paths.
    body<<L"START\tAUDIO\t0\t64\t64\t30\tauto\t2\t1\t0\t0\t0\t"<<audio<<L"\t"<<game.pid
        <<L"\t"<<mic<<L"\t0\t"<<gain<<L"\t"<<level<<L"\t1\tC:\\Unused\t0\t0\nOUTPUT "
        <<(audio==1?devices[0]:L"")<<L"\nMIC "<<(mic?devices[1]:L"")<<L"\nGROUP \nOPTIONS 0 0 0 "
        <<(gate?-sensitivity:0)<<L" "<<(playback?2:1)<<L" 0\nCONSENT @NONCE@ "<<(mic?L"MIC":L"NO_MIC")<<L"\n";
    auto request=winrt::to_string(body.str());auto owner=bar;
    preview=s;checking=playback?L"Speak now · 3 s":L"Monitoring · 30 s";clearMeters();
    previewMic=mic?L"Starting":L"Off";previewPC=audio?L"Starting":L"Off";
    try{
        thread([s,owner,request]{
            bool ok=false;
            try{capturePipe::Child child;
                ok=child.run(*s,request,[&](string line){
                    post(owner,[s,line]{if(!closing&&preview==s&&!s->stop)audioEvent(line,true);});
                });
            }catch(...){}
            post(owner,[s,ok]{
                if(preview!=s)return;
                preview.reset();clearMeters();
                if(!ok&&!s->stop)checking=L"Audio check failed";
                else if(checking!=L"Denied"&&checking!=L"Unavailable")checking.clear();
                if(!closing)redraw();
            });
        }).detach();
    }catch(...){preview.reset();checking=L"Audio check failed";}
    redraw();
}
void revokeMic(){
    if(!permit(true,false))notice(L"Microphone",L"Could not clear the Windows credential.");
    stopPreview();voice=remembered=false;
    if(active()){state.consent=false;state.mic=false;state.micStatus=L"Off";state.job->enqueue("REVOKE_MIC");}
    prefs(true);
}
bool allowMicChoice(){
    int n=captureChoice({L"Cancel",L"Allow for this session",L"Allow and remember this input"},L"");
    if(n<=0)return false;
    voice=true;
    remembered=n==2&&permit(true,true);
    if(n==1)permit(true,false);
    if(n==2&&!remembered)notice(L"Microphone",L"Allowed once. Could not remember this input.");
    prefs(true);return true;
}
void configureMic(){
    if(voice){revokeMic();return;}
    voice=true;prefs(true);
}
void liveMic(){
    if(!active()||stopping()||state.tail)return;
    if(state.consent){
        if(state.micStatus==L"Denied"){
            state.job->enqueue("MUTE");state.job->enqueue("UNMUTE");return;
        }
        state.job->enqueue(state.micStatus==L"Muted"?"UNMUTE":"MUTE");
    }else{
        auto session=state.job;
        if(state.input!=devices[1]){notice(L"Input changed",L"Stop and save first. The next session will use the new input.");return;}
        if(!allowMicChoice()||state.job!=session||stopping())return;
        state.consent=true;state.micStatus=L"Starting";
        state.job->enqueue("ALLOW_MIC");
        if(apart)notice(L"Microphone added",L"Mixed for this file. Separate tracks start next session.");
    }
}
void drawMeter(Paint& p,bool mic,int y,UINT ink,UINT sub){
    int db=mic?micDb:pcDb;
    bool clip=clipping[mic]>GetTickCount64();
    UINT warn=themeUI::active()?themeUI::literal(themeUI::Error):0xff645b;
    float width=151;
    p.box(405,y+10,width,6,3,sub,.24f);
    if(db>-60)p.box(405,y+10,width*(db+60)/60,6,3,clip?warn:accent);
    if(mic&&gate)p.box(405+width*(60+sensitivity)/60,y+5,2,16,1,ink);
    for(int i=0;i<=3;i++)p.text(to_wstring(i*20-60),390+i*50,y+19,30,17,11,sub,true);
    p.text(clip?L"CLIP":db<=-60?L"– dB":to_wstring(db)+L" dB",562,y,70,40,12,clip?warn:ink,true,true);
}
