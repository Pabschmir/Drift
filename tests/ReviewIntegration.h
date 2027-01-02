// Test-only renders and protocol checks. Neither entry point accepts user media.
#include "CaptureRefinement.h"
void reviewIntegration(){
    namespace cap=captureUI;
    DOCK_CHECK(test&&settings.empty()&&!cap::active()&&!cap::voice);
    DOCK_CHECK(bindings::actions.size()==23&&ui::CaptureWidget==38&&ui::Layout{}.zone[ui::CaptureWidget]==0);
    bindings::shortcuts[0].chord=(MOD_CONTROL<<8)|'K';
    DOCK_CHECK(!bindings::assign(16,bindings::shortcuts[0].chord));
    bindings::shortcuts[0]={};
    bindings::shortcuts[16]={((MOD_CONTROL|MOD_ALT)<<8)|VK_F10,true};
    // Every indexed control must remain reachable through exactly one tab.
    for(int dest:{0,4,5,11,12}){
        page=dest;personal::wizard=-1;prefQuery.clear();buildRows(true);
        vector<int> expected,actual;
        for(auto& row:rows)expected.push_back(row.id);
        prefQuery.clear();
        for(int tab=0;tab<sectionsUI::tabs(dest).count;tab++){
            sectionsUI::selected[dest]=tab;buildRows();
            DOCK_CHECK(!rows.empty());
            for(auto& row:rows){
                DOCK_CHECK(sectionsUI::index(dest,row.id)==tab);
                actual.push_back(row.id);
            }
            if(dest!=11)renderReview(L"section-"+to_wstring(dest)+L"-"+to_wstring(tab)+L".png",898,762,[&](Paint& p,auto& dc){
                prefsW=866;prefsH=730;pageScroll=navScroll=0;revealNav();
                motion::enabled=false;motion::reset();p.light=tab==1;
                appearance::theme=p.light?appearance::Light:appearance::Dark;
                p.area=personal::Settings;
                dc->SetTransform(D2D1::Matrix3x2F::Translation(16,16));settingsUI(p);
            });
        }
        sort(expected.begin(),expected.end());sort(actual.begin(),actual.end());
        DOCK_CHECK(actual==expected);sectionsUI::selected[dest]=0;
    }
    for(auto [dest,id]:{pair{0,7},pair{12,201},pair{5,525},pair{11,searchPrefs::customize},pair{4,int(OnlineLyrics)}}){
        page=dest;sectionsUI::selected[page]=sectionsUI::index(page,id);
        buildRows();DOCK_CHECK(any_of(rows.begin(),rows.end(),[&](auto& r){return r.id==id;}));
        sectionsUI::selected[page]=0;
    }
    for(int height:{380,580,730,860}){
        settingsRail::Layout base(0,height);
        for(int dest:navOrder){
            settingsRail::Layout check(dest,height);
            DOCK_CHECK(base.length==pageCount&&check.length==pageCount);
            for(int j=0;j<pageCount;j++)DOCK_CHECK(base.items[j].id==check.items[j].id&&base.items[j].top==check.items[j].top);
        }
    }
    for(int tab=0;tab<searchPrefs::ViewCount;tab++){
        renderReview(L"search-"+to_wstring(tab)+L".png",956,842,[&](Paint& p,auto& dc){
            page=11;prefsW=924;prefsH=810;pageScroll=navScroll=0;personal::wizard=-1;
            motion::enabled=false;motion::reset();p.light=tab==1||tab==4;
            appearance::theme=p.light?appearance::Light:appearance::Dark;
            sectionsUI::selected[11]=tab;p.area=personal::Settings;
            dc->SetTransform(D2D1::Matrix3x2F::Translation(16,16));settingsUI(p);
            DOCK_CHECK(!rows.empty());
            for(auto& r:rows)DOCK_CHECK(searchPrefs::viewOf(r.id)==tab);
        });
    }
    sectionsUI::selected[11]=0;
    for(int mode=0;mode<21;++mode){
        float factor=mode==9?1.5f:1.f;
        bool pair=(mode>=6&&mode<=8)||mode==10;
        UINT w=UINT((pair?764:mode==12?1252:mode>=13?952:860)*factor);
        UINT h=UINT((pair?458:mode==11?308:mode>=13?820:638)*factor);
        renderReview(to_wstring(mode)+L".png",w,h,[&](Paint& p,auto& dc){
        page=18;prefsW=808;prefsH=586;pageScroll=0;navScroll=navLimit();personal::wizard=-1;
            motion::enabled=false;motion::reset();
            p.light=mode==1||mode==3||mode==5||mode==7||mode==9||mode==14||mode==16;
            appearance::theme=p.light?appearance::Light:appearance::Dark;
            treatment::selected=treatment::Kind(mode%4);
            namespace cap=captureUI;
            cap::section=mode>=6?0:mode;
            cap::voice=true;cap::detect=1;cap::mode=1;cap::apart=1;
            cap::quality=3;cap::bitrate=18;cap::duration=4;cap::seconds=45;cap::usage=L"1,280 MiB";
            if(mode>=17){
                cap::state={};cap::voice=false;cap::mode=0;cap::duration=1;cap::quality=1;
                p.light=mode==18||mode==20;appearance::theme=p.light?appearance::Light:appearance::Dark;
                prefsW=900;prefsH=768;navScroll=navLimit();page=mode==20?18:19;
                int idx=widgets::indexBar(ui::CaptureWidget);
                widgetLibrary::selected=mode==17?-1:idx;
                center::loaded=true;center::book={};
                center::add(center::book,widgetPins[idx].kind);
                center::add(center::book,tiles::Blue);center::resolve(center::book.current());
                opt.widgets.zone[ui::CaptureWidget]=2;
                if(mode==17)pageScroll=idx-3;
                if(mode==18)pins.push_back(L"drift:capture");
                if(mode!=19){
                    p.area=personal::Settings;
                    dc->SetTransform(D2D1::Matrix3x2F::Translation(26,26));settingsUI(p);
                }else{
                    barWidth=862;plusui::island=0;cap::indicator=0;
                    for(int j=0;j<3;j++){
                        cap::state={};auto& t=cap::state;
                        if(j){t.job=make_shared<capturePipe::Session>();t.ring=t.ready=true;t.frames=391;t.span=13000;t.record=j==2;}
                        dc->SetTransform(D2D1::Matrix3x2F::Translation(45,26+255*j));
                        p.text(j==0?L"Off":j==1?L"Replay ready":L"Recording with replay",0,0,846,32,20,white,false,true);
                        dc->SetTransform(D2D1::Matrix3x2F::Translation(45,71+255*j));renderBar(p,false);
                        dc->SetTransform(D2D1::Matrix3x2F::Translation(45,118+255*j));p.area=personal::Panels;
                        p.glass(0,0,397,104,20,.87f);
                        center::module(p,{widgetPins[idx].kind,16,16,181,72});
                        center::module(p,{tiles::Blue,205,16,176,72});
                        dc->SetTransform(D2D1::Matrix3x2F::Translation(473,118+255*j));p.area=personal::Dock;
                        p.glass(0,0,434,104,20,.87f);
                        int x=23;
                        for(auto id:{ui::Clock,ui::Volume,ui::CaptureWidget,ui::Controls,ui::Tray}){
                            icon(p,widgetPins[widgets::indexBar(id)].path,x,20,64,nullptr);x+=81;
                        }
                    }
                    cap::state={};
                }
            }else if(mode>=13){
                prefsW=900;prefsH=768;page=mode<15?15:5;navScroll=page==15?90:0;
                if(mode<15){
                    iconManager::expanded=true;
                    iconManager::account=iconAccount::Result::valid;
                    iconManager::enabled=mode==14;
                    iconManager::pendingApproval=mode==13;
                    iconManager::status=mode==13?L"Review app names":L"Connected";
                    iconManager::results=L"3 matched · 1 missing";
                    iconManager::list.names={L"Player",L"Editor",L"Notes",L"Studio"};
                    appearanceSection=3;appearancePage::open[3]=true;
                    buildRows();appearancePage::reveal=appearancePage::indexOf(iconManager::Names);
                }else{
                    pageScroll=2;appearance::alertVolume=mode==15?30:0;
                    for(int i=0;i<4;i++)studioPrefs::voices[i]=mode==15?studioPrefs::glassDefaults[i]:i?12:6;
                }
                p.area=personal::Settings;
                dc->SetTransform(D2D1::Matrix3x2F::Translation(26,26));settingsUI(p);
            }else if(mode==11){
                barWidth=808;plusui::island=0;
                fill(begin(opt.widgets.zone),end(opt.widgets.zone),0);
                opt.widgets.zone[ui::Clock]=3;opt.widgets.zone[ui::Volume]=3;
                for(int j=0;j<3;++j){
                    cap::state={};cap::indicator=0;
                    opt.widgets.zone[ui::CaptureWidget]=j+1;
                    if(j)cap::state.job=make_shared<capturePipe::Session>();
                    cap::state.record=j==2;
                    dc->SetTransform(D2D1::Matrix3x2F::Translation(26,18+96*j));
                    p.text(j==0?L"Left · Idle":j==1?L"Center · Replay":L"Right · Recording with activity indicator",0,0,782,28,14,0x1ffffff,false,true);
                    dc->SetTransform(D2D1::Matrix3x2F::Translation(26,55+96*j));
                    renderBar(p,false);
                    DOCK_CHECK(any_of(buttons.begin(),buttons.end(),[](auto b){return b.id==CAPTUREBUTTON;}));
                }
                cap::state={};cap::indicator=1;
            }else if(mode<6||mode==9||mode==12){
                if(mode==12)prefsW=1200;
                p.area=personal::Settings;
                dc->SetTransform(D2D1::Matrix3x2F(factor,0,0,factor,26*factor,26*factor));settingsUI(p);
            }else{
                p.area=personal::Panels;popHeight=405;
                for(int j=0;j<2;j++){
                    int k=(mode-6)*2+j;
                    cap::state={};cap::clips.clear();
                    auto& t=cap::state;
                    if(k>=1&&k<=4)t.job=make_shared<capturePipe::Session>();
                    t.ready=k>=2&&k<=4;t.ring=k>=1&&k<=4;t.record=k==3;t.frames=t.ready?120:0;t.span=t.ready?17230:0;t.audio=1;
                    t.consent=t.mic=k==3;t.saves=k==4;
                    if(k==5)t.error=L"Check the encoder, sources and free space.";
                    if(mode==10){
                        t.pending=true;cap::proposal.display=displays::connected.front();
                        cap::proposal.record=j;cap::voice=j;cap::mode=j;
                    }
                    if(t.ready)cap::clips={L"Replay 2027-01-01 19-42-11.mp4",L"Recording 2027-01-01 19-36-02.mp4"};
                    dc->SetTransform(D2D1::Matrix3x2F::Translation(26+j*368.f,26));
                    p.glass(1,1,342,403,19,.93f);cap::paint(p);
                }
                cap::state={};
            }
        });
        if(mode<6){
            int expected[]={cap::Replay,cap::Size,cap::Encoder,cap::Voice,cap::Quota,bindings::first+20};
            DOCK_CHECK(any_of(rows.begin(),rows.end(),[&](const auto& r){return r.id==expected[mode];}));
        }
    }
    reviewCaptureGallery();
    cap::voice=false;cap::state={};
    DOCK_CHECK(!cap::active()&&!cap::extra());
    ofstream("gallery-check.txt")<<"PASS disabled, 6 sections, key conflict, consent, 3 zones and 29 native renders";
}
void reviewPipe(){
    namespace cap=captureUI;
    DOCK_CHECK(test&&settings.empty()&&!cap::active());
    barWidth=screenW;
    drawBar();
    ofstream audit("capture-check.txt");
    auto file=(fs::current_path()/L"capture-fixture.ini").wstring();
    DOCK_CHECK(!cap::atLogin&&!cap::voice&&cap::status()==L"Off"&&!cap::canSave());
    page=18;cap::section=0;buildRows();
    DOCK_CHECK(rows[0].id==cap::Replay&&rows[1].id==cap::Save&&rows[2].id==cap::Show);
    cap::change(cap::Replay);
    DOCK_CHECK(cap::state.pending&&!cap::proposal.record&&!cap::active()&&!cap::allowed(1));
    cap::click(100,364);DOCK_CHECK(!cap::state.pending&&!cap::active());
    cap::change(cap::Show);DOCK_CHECK(cap::state.pending&&cap::proposal.record);
    cap::click(100,364);cap::click(100,154);
    DOCK_CHECK(cap::state.pending&&!cap::proposal.record&&!cap::active());
    cap::click(100,267);DOCK_CHECK(!cap::active()); // live launch blocked in test mode
    cap::state={};
    audit<<"PASS fresh settings, flyout, consent, no microphone or silent startup"<<endl;
    cap::voice=true;
    cap::duration=4;cap::seconds=90;cap::disk=1;cap::quota=8;cap::directory=fs::current_path().wstring();
    cap::profile(file,true);
    cap::voice=false;
    cap::duration=0;cap::seconds=5;cap::disk=0;cap::quota=1;cap::directory.clear();
    cap::profile(file,false);
    DOCK_CHECK(cap::voice&&!cap::remembered&&!cap::state.consent&&!cap::active()&&cap::depth()==90&&cap::disk&&cap::quota==8&&cap::root()==fs::current_path().wstring());
    cap::state.pending=true;
    DOCK_CHECK(cap::key(VK_DOWN,0)&&cap::keyboardFocus==2);
    DOCK_CHECK(cap::key(VK_RETURN,0)&&!cap::state.pending&&!cap::active());
    audit<<"PASS settings roundtrip without grants, keyboard cancel, no helper"<<endl;
    reviewCapturePolicy(audit,file);
    bool verified=false;
    {
        capturePipe::Session s;
        capturePipe::Child probe;
        DOCK_CHECK(probe.run(s,"PROBE @NONCE@\n",[&](const string& line){verified=line=="DONE PROBE";}));
    }
    DOCK_CHECK(verified);
    audit<<"PASS authenticated sibling"<<endl;
    auto path=fs::current_path()/(L"Generated-"+to_wstring(GetCurrentProcessId()));
    auto request=string("START\tPATTERN\t0\t1280\t720\t30\tauto\t10\t3\t0\t0\t0\t0\t0\t0\t0\t100\t100\t4\t")+
        winrt::to_string(path.wstring())+"\t14\t0\nOUTPUT \nMIC \n";

    for(bool fault:{true,false}){
        cap::state={};cap::state.ring=true;
        auto s=cap::state.job=make_shared<capturePipe::Session>();
        capturePipe::Child child;
        int stage=0;bool terminated=false,recording=false,unarmed=false;
        bool ok=child.run(*s,request,[&](string line){
            audit<<line<<endl;
            cap::update(line);
            DOCK_CHECK(!cap::state.mic&&!cap::state.consent);
            if(fault&&line=="READY"){
                terminated=TerminateProcess(child.process.h,42)!=FALSE;
                return;
            }
            if(fault||!line.starts_with("STAT "))return;
            switch(stage++){
                case 1:DOCK_CHECK(cap::canSave()&&cap::state.span>0&&cap::status()==L"Ready");cap::click(70,197);DOCK_CHECK(!cap::canSave());break;
                case 2:cap::click(70,245);break;
                case 3:recording=cap::state.record;cap::command(2);break;
                case 4:unarmed=!cap::state.ring&&cap::state.record;cap::command(2);break;
                case 5:cap::command(1);break;
                case 6:cap::stop();break;
            }
        });
        if(fault){
            DOCK_CHECK(terminated&&!ok&&IsWindow(bar)&&IsWindow(dock)&&!closing);
            audit<<"PASS synthetic helper terminated, host survived"<<endl;
        }else{
            DOCK_CHECK(ok&&recording&&unarmed&&cap::clips.size()==2);
            for(auto& clip:cap::clips)DOCK_CHECK(fs::file_size(clip)>1000);
            audit<<"PASS restart, recording, replay, history, disarm, re-arm and graceful shutdown"<<endl;
        }
        cap::state={};
    }

    DOCK_CHECK(!cap::active()&&!cap::extra());
}
