#pragma once
// Capture policy runs on the shell's existing one-second pulse. Never infer
// consent from the presence of a game, a fullscreen window or an imported INI.
namespace games {extern bool expanded;void poll();void show(bool);void refresh();}
bool leaving=false;
bool finishBeforeExit(){
    if(test||!active())return false;
    static ULONGLONG until=0;
    if(!leaving){
        leaving=true;until=GetTickCount64()+11000;
        stop();redraw();
    }
    // Keep dispatching pipe events until finalization, including the last CLIP.
    // Emergency recovery and Windows end-session use the existing immediate path.
    return GetTickCount64()<until;
}
void disableAutomatic(){
    if(!permit(false,false))notice(L"Replay",L"Windows could not remove the saved permission.");
    automatic=false;atLogin=activation=0;blockedGame={};
    if(active()&&state.automatic&&state.ring){
        if(state.record){state.job->enqueue("NO_REPLAY");state.ringPending=true;}
        else stop();
    }
}
void configureTrigger(int n=-1){
    if(active()){
        if(automatic&&captureChoice({L"Cancel",L"Disable automatic replay"},L"")==1)disableAutomatic();
        else if(!automatic)notice(L"Finish Capture first",L"Stop replay and save any recording before changing activation.");
        return;
    }
    if(n<0)n=captureChoice(triggers,triggers[activation]);
    if(n<0)return;
    if(!n){disableAutomatic();return;}
    bool enableDetection=n==1&&included.empty()&&!detect;
    if(n==2&&mode==2){utility::tell(L"Choose Off or System audio before selecting sign-in replay.");return;}
    if(voice&&(!remembered||!granted(true))){
        int input=captureChoice({L"Cancel",L"Continue without microphone",L"Allow and remember · "+port(1)},L"");
        if(input==1)voice=false;
        else if(input==2){
            if(!permit(true,true)){utility::tell(L"Windows could not remember this input.");return;}
            remembered=true;
        }else return;
    }
    auto d=find_if(displays::connected.begin(),displays::connected.end(),[](auto& a){return screen.empty()?a.primary:a.key==screen;});
    if(n==2&&(d==displays::connected.end()||d->key.empty())){utility::tell(L"Choose a connected display with a stable identity.");return;}
    Str identity=n==2?d->key:L"";
    Str audio=modes[mode]+(voice?L" + microphone":L" · No mic");
    if(n==1){
        Str scope=(detect||enableDetection)?L"Detected + added game windows":L"Added game windows";
        auto consent=captureChoice({L"Cancel",L"Allow · "+scope+L" · "+audio,L"Manage games…"},L"");
        if(consent==2){if(!games::expanded)games::show(true);return;}
        if(consent!=1)return;
        if(enableDetection){detect=1;if(games::expanded)games::refresh();}
    }else{
        if(captureChoice({L"Cancel",L"Auto-record full display at sign-in · "+d->name},L"")!=1)return;
        if(captureChoice({L"Cancel",L"Allow replay · "+audio},L"")!=1)return;
    }
    if(n==2)screen=identity;
    activation=n;atLogin=0;blockedGame={};retryGame={};state.error.clear();
    automatic=permit(false,true);
    if(!automatic){activation=0;utility::tell(L"Could not save permission. Replay stays manual.");}
}
void checkScope(){
    if(active()&&state.window&&!eligibleApp(proposal.game.path))stop(false);
    if(automatic&&(!granted(false)||(voice&&!remembered))){
        automatic=false;
        if(active()&&state.automatic&&!state.record)stop(false);
        else if(active()&&state.automatic&&state.ring&&!state.ringPending){
            state.job->enqueue("NO_REPLAY");state.ringPending=true;
        }
        permit(false,false);
        notice(L"Automatic replay paused",L"Confirm the new source and audio choices under Controls.");
    }
}
bool eligibleTrigger(int kind){
    return automatic&&activation==kind&&!leaving&&!active()&&!preview&&!state.pending&&!closing&&!health::safe;
}
enum class Transition{Wait,Start,End,Switch};
Transition decide(const Game& next,bool valid,ULONGLONG now){
    if(active()&&state.window&&!stopping()&&!state.tail&&!state.ending&&!valid)return Transition::End;
    if(!gameAuto()||!next.window||next.same(blockedGame))return Transition::Wait;
    if(next.same(retryGame)&&next.window==retryGame.window&&now<retryAt)return Transition::Wait;
    if(!active())return eligibleTrigger(1)?Transition::Start:Transition::Wait;
    if(state.automatic&&state.window&&!stopping()&&state.ring&&!state.record&&!state.recordPending&&
       !state.saves&&!state.saveQueued&&!state.ending&&
       (!next.same(proposal.game)||next.window!=proposal.game.window))
        return Transition::Switch;
    return Transition::Wait;
}
void autoTick(){
    if(test||closing||health::safe||leaving)return;
    games::poll();
    auto now=GetTickCount64();
    if(flash!=Flash::None&&now>=flashUntil){flash=Flash::None;syncBadge();}
    reconcileAudio();
    if(active()&&(!state.window||stopping()))return;
    bool valid=!active()||state.tail||proposal.game.valid();
    if(active()&&!state.tail&&valid){
        auto monitor=MonitorFromWindow(proposal.game.window,MONITOR_DEFAULTTONULL);
        if(monitor&&monitor!=state.display){state.display=monitor;syncBadge();}
    }
    if(active()&&!eligibleApp(proposal.game.path)){stop(false);return;}
    Game game;
    if(gameAuto()&&!inMenu&&!displays::dirty&&!state.pending&&!preview){
        game=inspectGame(GetForegroundWindow());
        if(!game.window&&(!active()||state.tail)){
            static ULONGLONG nextScan=0;
            if(state.tail||now>=nextScan){nextScan=now+3000;game=runningGame(nullptr,true);}
        }
    }
    switch(decide(game,valid,now)){
        case Transition::End:state.ending=true;state.job->enqueue("SOURCE_END");break;
        case Transition::Switch:stop(false);break;
        case Transition::Start:
            retryGame=game;retryAt=now+15000;
            propose(false,game,true);break;
        case Transition::Wait:break;
    }
}
void atSignIn(){
    if(test||closing||health::safe||active()||state.pending)return;
    if(eligibleTrigger(2))propose(false,{},true);
    else if(atLogin&&!activation)propose(false);
}
void positionMenu(){
    int n=captureChoice({L"Top left",L"Top right",L"Bottom left",L"Bottom right",L"Custom · drag the indicator"},badgeLabel());
    if(n>=0)placeBadge(n);
}
void requestAccess(){
    auto session=state.job;
    vector<Str> choices={L"Cancel",L"Allow and remember this input",L"Revoke microphone access",L"Windows microphone privacy…"};
    switch(captureChoice(choices,L"")){
        case 1:
            if(session!=state.job)return;
            if(active()&&state.input!=devices[1])return;
            if(!permit(true,true)){utility::tell(L"Windows could not remember this choice.");return;}
            remembered=voice=true;
            if(active()&&!state.consent&&!stopping()&&!state.tail){
                state.job->enqueue("ALLOW_MIC");state.consent=true;state.micStatus=L"Starting";
            }
            break;
        case 2:revokeMic();break;
        case 3:ShellExecuteW(nullptr,L"open",L"ms-settings:privacy-microphone",nullptr,nullptr,SW_SHOWNORMAL);break;
    }
}
void changeRate(){
    NameDialog input{to_wstring(rate),true,L"Frame rate · 15 to 120 FPS"};
    if(!inputName(input))return;
    auto text=input.text;
    if(text.empty()||text.size()>3||text.find_first_not_of(L"0123456789")!=Str::npos||_wtoi(text.c_str())<15||_wtoi(text.c_str())>120){
        utility::tell(L"Enter a whole number from 15 to 120.");return;
    }
    rate=_wtoi(text.c_str());
}
