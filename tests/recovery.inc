// Candidate-only safety assertions. No real HWNDs or desktop operations.
void recoveryChecks(){
    using namespace shellGuard;
    Journal s{};
    auto start=[&](bool stall){
        resetSession();s={};sim.stallSecond=stall;
        sim.actual.hide=sim.expected.hide=true;
        s.launch=appbars::probe();guardLink={&s,doneHandle};guardProcess=guardHandle;
        require(initialize(s,parentHandle,doneHandle),"initialization");
        require(!sim.actual.primary&&s.secondaryPending==int(stall)&&sim.hideWrites==2,"primary or secondary status");
        require(SetEvent(readyHandle)&&sim.errors.empty(),"invalid partial readiness");
    };
    auto scan=[&]{return settle(s,appbars::probe(),parentHandle,doneHandle);};
    start(true);
    secondaryBars::ledger=&s;
    auto note=[&](DWORD ev,DWORD tid,DWORD tick){
        secondaryBars::shown(nullptr,ev,secondary,OBJID_WINDOW,CHILDID_SELF,tid,tick);
    };
    auto tid=sim.secondaryThread;
    auto pendingOnly=[&]{
        require(scan()&&s.secondaryPending&&sim.hideWrites==2&&s.others[0].stage==hiding,"unsafe re-hide");
    };
    note(EVENT_OBJECT_HIDE,tid,DWORD(-100));note(EVENT_OBJECT_SHOW,tid,32);pendingOnly();
    note(EVENT_OBJECT_HIDE,tid+1,40);note(EVENT_OBJECT_SHOW,tid+1,41);pendingOnly();
    note(EVENT_OBJECT_SHOW,tid,50);pendingOnly();
    note(EVENT_OBJECT_HIDE,tid,90);note(EVENT_OBJECT_SHOW,tid,80);pendingOnly();
    note(EVENT_OBJECT_SHOW,tid,DWORD(sim.now+100));pendingOnly();
    note(EVENT_OBJECT_SHOW,tid,110);
    sim.stallSecond=false;
    require(scan()&&!sim.actual.second&&sim.hideWrites==3&&!s.secondaryPending,"pair not recovered");
    require(restore(s)&&sim.actual.second,"paired recovery release");
    secondaryBars::ledger=nullptr;
    puts("PASS stale, foreign-thread, single, reversed and future visibility events rejected");
    for(int n=0;n<64;++n){
        start(true);
        secondaryBars::dirty=false;
        secondaryBars::shown(nullptr,EVENT_OBJECT_HIDE,secondary,OBJID_WINDOW,CHILDID_SELF,0,0);
        require(secondaryBars::dirty&&s.others[0].stage==hiding,"hide signal used as proof");
        s.secondaryRetry=1;
        sim.now+=11000;
        auto t=sim.now;
        for(int i=0;i<128;++i)require(scan(),"duplicate event");
        require(!s.secondaryRetry&&sim.now==t&&sim.hideWrites==2&&s.others[0].stage==hiding,"pending work repeated");
        sim.stallSecond=false;
        if(n%4==0){sim.actual.second=false;}
        if(n%4==1){sim.attached=false;require(scan(),"detach");sim.attached=true;}
        if(n%4==2){++sim.secondaryThread;}
        if(n%4==3){++sim.birth;sim.actual.primary=true;}
        require(scan()&&!s.secondaryPending&&!sim.actual.second&&!sim.actual.primary,"secondary recovery");
        sim.task=ids+13;sim.actual.primary=true;
        require(scan()&&!sim.actual.primary,"primary recreation");
        sim.actual.second=true;require(scan()&&!sim.actual.second,"later activation");
        require(restore(s)&&sim.actual.primary&&sim.actual.second&&sim.actual.hide,"shutdown");
    }
    puts("PASS startup partial readiness, 64 recoveries, 8192 duplicate events, late hide, detach, thread/PID turnover and primary recreation");
    start(true);
    require(!restore(s,true)&&s.others[0].stage==hiding&&sim.actual.primary,"unobserved hide accepted");
    sim.dead=true;s.finished=-1;restoreShell();
    require(recoveryBlocked&&releasePending&&!replaceBar&&!trayUpdates::receiver&&
            sim.timers.count(releaseTimer)&&wantTaskbar,"failed release");
    for(unsigned delay:{350,700,1400,2800,5600,10000}){
        require(sim.timers[releaseTimer]==delay,"release delay");
        sim.now+=delay;require(!checkRelease(),"visible accepted as proof");
        scheduleRelease();
    }
    require(!sim.timers.count(releaseTimer)&&!sim.timers.count(taskbarRetry),"release budget");
    for(int i=0;i<4;i++){
        releaseHint();require(sim.timers.contains(releaseTimer)==(i<2),"hint budget");KillTimer(bar,releaseTimer);
    }
    sim.actual.second=false;
    require(!checkRelease()&&sim.actual.second&&s.others[0].stage==showing,"missing late compensation");
    require(checkRelease()&&!guardLink.state&&!releasePending&&!recoveryBlocked&&wantTaskbar,"late handoff");
    start(true);require(!restore(s,true),"pending hide");
    sim.dead=true;s.finished=-1;restoreShell();
    sim.foreign=true;
    require(checkRelease()&&sim.errors.empty()&&sim.hideWrites==2,"foreign window touched");
    start(false);sim.delayShow=2000;
    require(!restore(s,true)&&!sim.actual.primary,"permanent show accepted");
    sim.dead=true;s.finished=-1;restoreShell();
    require(!checkRelease(),"primary still absent");
    sim.pendingShow=false;sim.actual.primary=true;
    require(checkRelease(),"late primary visibility");
    start(false);sim.stallSecond=true;sim.delayHide=10000;
    sim.actual.primary=sim.actual.second=true;
    require(!scan()&&stages.back()=="guard.visibility.timeout","mixed failure accepted");
    puts("PASS permanent pending, exhaustion, late compensation, foreign window, primary failure and mixed timeout");
    for(int i=0;i<24;++i){
        start(true);position();KillTimer(bar,taskbarRetry);
        require(!restore(s,true),"unconfirmed secondary on sleep");
        sim.dead=true;s.finished=-1;restoreShell();
        displays::dirty=false;
        activateTray({L"old",traySession::capture()},true);
        powerNotice(bar,WM_POWERBROADCAST,4); // PBT_APMSUSPEND
        require(!displays::dirty,"suspend changed placement");
        powerNotice(bar,WM_POWERBROADCAST,PBT_APMRESUMEAUTOMATIC);
        workOnce();finishOnce();
        require(sim.actions.empty()&&displays::dirty&&sim.timers[4]==350&&sim.timers[53]==450,"resume invalidation");
        sim.attached=false;
        require(!releaseTick(bar,releaseTimer)&&!releasePending&&!recoveryBlocked&&
            sim.timers.contains(taskbarRetry)&&!sim.timers.contains(releaseTimer),"resume retry admission");
    }
    puts("PASS 24 simulated suspend/resume, cancelled gesture, monitor removal and automatic recovery timer");
    start(false);
    for(int n=0;n<100;++n){sim.actual.second=true;require(scan(),"secondary churn");}
    require(s.secondaryPending==1&&sim.hideWrites==17&&!sim.actual.primary,"secondary write cap");
    sim.now+=10000;
    require(scan()&&!s.secondaryPending&&sim.hideWrites==18,"confirmed re-show retry");
    for(int n=0;n<40;++n){sim.actual.second=true;require(scan(),"persistent re-show");}
    sim.now+=10000;
    require(scan()&&s.secondaryPending&&sim.hideWrites==33,"unbounded re-hide loop");
    s.secondaryRetry=1;
    require(scan()&&!s.secondaryPending&&sim.hideWrites==34,"manual secondary retry");
    require(restore(s),"confirmed re-show restore");
    start(false);
    for(int n=0;n<15;++n){sim.actual.primary=true;require(scan(),"primary cap early");}
    sim.actual.primary=true;
    require(!scan()&&restore(s),"sustained primary churn accepted");
    start(false);
    activateTray({L"native",traySession::capture()},true);
    sim.dead=true;restoreShell();workOnce();finishOnce();
    require(!trayUpdates::receiver&&sim.actions.empty(),"stale right click across release");
    activateTray({L"native",traySession::capture()},false);workOnce();finishOnce();
    require(sim.actions==vector<Str>{L"nativeL"},"native interaction after release");
    puts("PASS cross-event write budgets, cancelled stale gesture and fresh left click after release");
}
