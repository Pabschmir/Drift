#pragma once
// Test builds only. No hardware or saved Windows permissions.
void reviewCapturePolicy(ofstream& audit,const Str& file){
    namespace c=captureUI;
    c::state={};
    c::rate=59;c::quality=3;c::bitrate=24;c::gate=1;c::sensitivity=-36;c::clipTone=19;
    c::devices[1]=L"synthetic-endpoint";
    c::included={L"d:\\games\\windowed.exe"};c::excluded={L"c:\\steam\\steamapps\\common\\demo\\play.exe"};
    c::activation=1;c::delay=32;c::showReady=0;c::profile(file,true);c::showReady=1;
    c::devices[1].clear();c::gate=0;c::clipTone=12;c::activation=0;c::rate=15;c::included.clear();c::excluded.clear();
    c::profile(file,false);
    DOCK_CHECK(!c::showReady);c::showReady=1;
    DOCK_CHECK(c::rate==59&&c::mbps()==24&&c::activation==1&&c::delay==32&&c::gate&&c::sensitivity==-36&&c::clipTone==19);
    auto threshold=sliderFor(c::Threshold);
    DOCK_CHECK(threshold.at(405)==-60&&threshold.at(556)==-1&&threshold.at(455)==-40);
    DOCK_CHECK(c::voice&&c::devices[1]==L"synthetic-endpoint"&&!c::granted(true)&&!c::granted(false));
    array<BYTE,32> oldDigest{},changed{};
    DOCK_CHECK(c::grantDigest(false,oldDigest));
    auto scope=c::grantValue(false),input=c::grantValue(true);
    c::devices[1]=L"another-device";DOCK_CHECK(c::grantValue(true)!=input&&c::grantValue(false)!=scope);
    DOCK_CHECK(c::grantDigest(false,changed)&&changed!=oldDigest);
    c::voice=false;DOCK_CHECK(scope!=c::grantValue(false));c::devices[1].clear();
    DOCK_CHECK(WritePrivateProfileStringW(L"Capture",L"FramesPerSecond",nullptr,file.c_str()));
    DOCK_CHECK(WritePrivateProfileStringW(L"Capture",L"Rate",L"1",file.c_str()));
    c::profile(file,false);DOCK_CHECK(c::rate==60);
    DOCK_CHECK(!c::eligibleTrigger(1)&&!c::eligibleTrigger(2));
    c::automatic=true;
    DOCK_CHECK(c::eligibleTrigger(1)&&!c::eligibleTrigger(2));
    using Step=c::Transition;
    c::Game a{HWND(1),11,L"d:\\games\\windowed.exe",100},b{HWND(2),12,L"d:\\other.exe",101},restart=a;
    restart.birth++;
    DOCK_CHECK(c::decide(a,true,1)==Step::Start&&c::decide({},true,1)==Step::Wait);
    c::blockedGame=a;
    DOCK_CHECK(c::decide(a,true,1)==Step::Wait&&c::decide(restart,true,1)==Step::Start);
    c::blockedGame={};c::retryGame=a;c::retryAt=501;
    DOCK_CHECK(c::decide(a,true,500)==Step::Wait&&c::decide(a,true,501)==Step::Start);
    c::retryGame={};c::proposal.game=a;
    c::state.job=make_shared<capturePipe::Session>();
    c::state.automatic=c::state.window=c::state.ring=true;
    DOCK_CHECK(c::decide({},true,1)==Step::Wait&&c::decide({},false,1)==Step::End);
    DOCK_CHECK(c::decide(b,true,1)==Step::Switch&&c::decide(a,true,1)==Step::Wait);
    c::state.record=true;DOCK_CHECK(c::decide(b,true,1)==Step::Wait);
    c::state.record=false;c::state.tail=true;c::state.saveQueued=true;
    DOCK_CHECK(c::decide(b,false,1)==Step::Wait);
    c::state.saveQueued=false;DOCK_CHECK(c::decide(restart,false,1)==Step::Switch);
    c::state.ready=true;c::state.frames=120;c::state.tail=false;c::showReady=0;
    DOCK_CHECK(c::badge::label().empty());
    c::state.mic=true;DOCK_CHECK(c::badge::label()==L"Mic active");
    c::state.record=true;DOCK_CHECK(c::badge::label()==L"Recording");
    c::signalBadge(c::Flash::Saved);DOCK_CHECK(c::badge::label()==L"Rec · saved");
    c::state={};DOCK_CHECK(c::badge::label()==L"Clip saved");
    c::flash=c::Flash::None;c::showReady=1;
    c::update("BORDER REQUESTED");DOCK_CHECK(c::state.borderStatus==L"Requested");
    c::update("BORDER DENIED");DOCK_CHECK(c::state.borderStatus==L"Permission needed");
    c::state={};c::proposal={};
    audit<<"PASS automatic launch, Alt+Tab, stop, PID reuse, retry, transition, saving, mic awareness, hidden-ready and border events"<<endl;
    c::activation=2;
    DOCK_CHECK(!c::eligibleTrigger(1)&&c::eligibleTrigger(2));
    c::state.pending=true;DOCK_CHECK(!c::eligibleTrigger(2));c::state.pending=false;
    c::activation=0;DOCK_CHECK(!c::eligibleTrigger(1)&&!c::eligibleTrigger(2));c::automatic=false;
    c::detect=1;
    DOCK_CHECK(c::eligibleApp(L"D:\\Games\\Windowed.exe")&&!c::eligibleApp(L"E:\\Games\\Windowed.exe"));
    DOCK_CHECK(!c::eligibleApp(L"C:\\Browser\\fullscreen.exe")&&!c::eligibleApp(L"C:\\Steam\\steamapps\\common\\Demo\\play.exe"));
    c::games::expanded=true;
    c::games::populate({{c::included.front(),L""},{c::excluded.front(),L""},{L"d:\\xboxgames\\example.exe",L""}});
    DOCK_CHECK(c::games::items.size()==3&&c::games::items[1].action==L"Exclude"&&c::games::items[2].action==L"Remove");
    DOCK_CHECK(!c::games::addPath(false,c::excluded.front())&&!c::games::addPath(false,c::included.front()));
    c::games::close();
    c::section=0;c::games::show(true);buildRows();
    DOCK_CHECK(c::games::expanded&&c::section==2&&rows[0].id==c::GameBack);
    DOCK_CHECK(any_of(rows.begin(),rows.end(),[](auto& r){return r.id==captureUI::Exclude;}));
    c::games::show(false);DOCK_CHECK(!c::games::expanded&&c::section==0&&c::games::items.empty());
    audit<<"PASS game management navigation, duplicate and excluded applications and list release"<<endl;
    c::excluded.clear();DOCK_CHECK(c::eligibleApp(L"C:\\Steam\\steamapps\\common\\Demo\\play.exe"));
    c::detect=0;c::included.clear();c::voice=false;c::gate=0;c::activation=0;
    c::devices[1].clear();c::rate=30;
    audit<<"PASS device and quality roundtrip, legacy FPS migration, scoped consent, game paths and exclusion priority"<<endl;
    for(RECT bounds: {RECT{-3440,-100,0,1340},RECT{0,0,1920,1080},RECT{1920,-700,3000,1220}}){
        for(SIZE size:{SIZE{136,30},SIZE{204,45},SIZE{272,60}}){
            for(int i=0;i<5;i++){
                auto point=c::badge::anchor(bounds,size,i,10000,0);
                DOCK_CHECK(point.x>=bounds.left&&point.y>=bounds.top&&point.x+size.cx<=bounds.right&&point.y+size.cy<=bounds.bottom);
                if(i==4)DOCK_CHECK(point.x+size.cx==bounds.right&&point.y==bounds.top);
                else{
                    DOCK_CHECK((point.x>(bounds.left+bounds.right)/2)==bool(i&1));
                    DOCK_CHECK((point.y>(bounds.top+bounds.bottom)/2)==bool(i&2));
                }
            }
        }
    }
    int corner=4,u=0,v=0;
    c::badge::dragTo({-2560,-160,0,1280},{204,45},{10,8},{-1372,127},u,v);
    auto before=c::badge::anchor({-2560,-160,0,1280},{204,45},4,u,v);
    DOCK_CHECK(abs(before.x+1382)<=1&&abs(before.y-119)<=1);
    c::badge::placement(file,L"monitor-1",true,corner,u,v);
    c::badge::placement(file,L"monitor-2",false,corner,u,v);
    DOCK_CHECK(corner==2&&u==500&&v==9500);
    c::badge::dragTo({0,0,1920,1040},{136,30},{0,0},{5000,-900},u,v);
    DOCK_CHECK(u==10000&&v==0);
    c::badge::placement(file,L"monitor-2",true,corner,u,v);
    c::badge::placement(file,L"monitor-1",false,corner,u,v);
    auto after=c::badge::anchor({-2560,-160,0,1280},{204,45},corner,u,v);
    DOCK_CHECK(corner==4&&before.x==after.x&&before.y==after.y);
    audit<<"PASS mixed-DPI drag, bounds clamp, per-display default, saved placement and reconnect"<<endl;
    audit<<"PASS 45 indicator placements, negative coordinates, portrait and ultrawide, 100/150/200 percent"<<endl;
    c::preview=make_shared<capturePipe::Session>();c::reconcileAudio();DOCK_CHECK(c::preview->stop);c::preview.reset();
    auto job=c::state.job=make_shared<capturePipe::Session>();
    c::state.consent=c::state.ring=c::state.ready=true;
    c::update("MIC 1");DOCK_CHECK(c::state.mic);
    c::liveMic();DOCK_CHECK(job->take()=="MUTE");
    c::update("MIC 0");DOCK_CHECK(!c::state.mic&&c::state.consent);
    c::liveMic();DOCK_CHECK(job->take()=="UNMUTE");
    c::update("MIC DENIED");DOCK_CHECK(!c::state.mic&&c::state.micStatus==L"Denied");
    c::update("MIC LOST");DOCK_CHECK(c::state.micStatus==L"Unavailable");
    c::update("MIC 1");c::update("OUTPUT 1");DOCK_CHECK(c::state.mic&&c::state.pcStatus==L"Active");
    c::action(5);c::action(5);DOCK_CHECK(job->take()=="RECORD"&&job->take().empty());
    c::update("RECORDING");c::revokeMic();
    DOCK_CHECK(job->take()=="REVOKE_MIC"&&!c::state.consent&&!c::state.mic&&c::state.record);
    c::update("MIC 1");DOCK_CHECK(!c::state.mic&&c::state.micStatus==L"Off");
    c::action(6);c::action(6);DOCK_CHECK(job->take()=="END"&&job->take().empty());
    c::update("FINALIZING");c::action(5);DOCK_CHECK(!c::state.recordPending&&job->take().empty());
    c::update("WRITTEN");c::update("RATE 599");DOCK_CHECK(c::state.actual==599);
    c::state.frames=1;c::update("ENDED 9");DOCK_CHECK(c::state.tail&&c::state.remaining==9&&c::canSave());
    c::action(0);DOCK_CHECK(job->take()=="SAVE");c::stop();DOCK_CHECK(job->stop);c::state={};
    audit<<"PASS simulated mic state changes, privacy revocation while recording, hidden preview stop, native actions and saving after game exit"<<endl;
}
void reviewCaptureGallery(){
    namespace c=captureUI;
    for(int i=21;i<=28;i++){
        c::state={};page=18;pageScroll=0;prefsW=930;prefsH=940;navScroll=navLimit();
        c::section=i==22?1:i==23?2:i==26?0:3;
        c::voice=true;c::gate=1;c::mode=1;c::rate=60;c::quality=3;c::bitrate=24;
        c::detect=1;c::activation=1;c::automatic=true;
        c::gameVideo=i==26;
        studioPrefs::voices[studioPrefs::Apps]=13;
        auto& s=c::state;
        if(i<23){
            s.job=make_shared<capturePipe::Session>();s.ready=s.ring=s.record=s.consent=s.mic=true;s.actual=599;
            s.micStatus=s.pcStatus=L"Active";s.display=displays::connected.front().handle;
            c::micDb=-24;c::pcDb=-12;
        }
        if(i>=27){
            c::games::expanded=true;c::section=2;
            c::included={L"d:\\games\\sandstone.exe",L"c:\\games\\orbit.exe"};
            c::excluded={L"e:\\tools\\launcher.exe"};
            map<Str,Str> games;
            for(auto title:{L"Alpine",L"Coastline",L"Forge",L"Seafarer",L"Summit",L"Wander",L"Wildwood"}){
                Str path=Str(L"D:\\XboxGames\\")+title+L".exe";games[lower(path)]=path;
            }
            c::games::populate(games);
            if(!c::games::items.empty())c::games::items.back().art=fileArt(appPath());
            if(i==28){prefsH=670;pageScroll=7;settingControl::focus=9;}
        }
        renderReview(to_wstring(i)+L".png",i==24?688:982,i==24?182:i==28?722:992,[&](Paint& p,auto& dc){
            p.light=i==22||i==25||i==28;appearance::theme=p.light?appearance::Light:appearance::Dark;
            if(i==24){
                p.area=personal::Panels;
                const Str labels[]={L"Buffering",L"Replay ready",L"Recording",L"Saving",L"Clip saved",L"Game ended",L"Mic active",L"Capture error"};
                for(int k=0;k<8;k++){
                    dc->SetTransform(D2D1::Matrix3x2F::Translation(27+166*(k%4),35+(k/4)*80));
                    p.light=k>=4;
                    c::badge::render(p,labels[k],k==2||k==6?L"Active":L"Off",k==2,k==3);
                }
            }else{
                p.area=personal::Settings;
                dc->SetTransform(D2D1::Matrix3x2F::Translation(26,26));settingsUI(p);
            }
        });
        c::clearMeters();
    }
    c::games::close();c::included.clear();c::excluded.clear();settingControl::focus=-1;
    c::activation=0;c::automatic=false;c::gate=0;
}
