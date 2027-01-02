// Included inside dockReview by tools/Check-Runtime.ps1 in an isolated working directory.
void lab_measure(int mode){
    DOCK_CHECK(test&&settings.empty());
    ofstream report("runtime-check.txt");
    using R=profileBackup::Result;
    auto path=(filesystem::current_path()/L"fixture.ini").wstring();
    auto put=[](const Str& file,const string& data){
        ofstream f(filesystem::path(file),ios::binary);
        f.write(data.data(),data.size());f.close();DOCK_CHECK(f.good());
    };
    auto read=[](const Str& file){return localBytes(file,1024*1024);};
    auto backup=path+L".bak",orphan=path+L".backup.tmp";
    DOCK_CHECK(profileBackup::snapshot(path)==R::missing);
    put(orphan,"old temp");put(backup,"prior");
    for(string s:{"","[Personal]\n","[Personal\nk=v\n","[Other]\nkey=value\n",
                  "[Pins]\r\nCount=2\r\n0=half","[Layout]\nZoom=110\nbroken\n",
                  "[Layout]\nZoom=110\n[Personal\n"}){
        put(path,s);DOCK_CHECK(profileBackup::snapshot(path)==R::invalid);
        DOCK_CHECK(read(backup)=="prior"&&read(path)==s);
    }
    string ansi=";legacy\r\n[LAYOUT]\r\nZoom=110\r\n[Future]\r\nUnknown=x=y\r\n";
    put(path,ansi);
    DOCK_CHECK(profileBackup::snapshot(path)==R::saved&&read(backup)==ansi&&read(orphan)=="old temp");
    Str w=L"\ufeff[Personal]\r\nBarSize=110\r\n[Future]\r\nKey=\u65e5\u672c\r\n";
    string wide(reinterpret_cast<const char*>(w.data()),w.size()*sizeof(wchar_t));
    put(path,wide.substr(0,wide.size()-1));
    DOCK_CHECK(profileBackup::snapshot(path)==R::invalid&&read(backup)==ansi);
    put(path,wide);
    {
        profileBackup::File lock{CreateFileW(backup.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr)};
        DOCK_CHECK(lock.handle!=INVALID_HANDLE_VALUE);
        DOCK_CHECK(profileBackup::snapshot(path)==R::failed&&read(backup)==ansi);
    }
    for(auto& e:filesystem::directory_iterator(filesystem::current_path()))
        DOCK_CHECK(!e.path().filename().wstring().starts_with(L"fixture.ini.backup-"));
    DOCK_CHECK(profileBackup::snapshot(path)==R::saved&&read(backup)==wide&&read(path)==wide);
    DOCK_CHECK(profileBackup::valid("\xef\xbb\xbf[Pins]\nCount=0\n"));
    DOCK_CHECK(!profileBackup::valid(string("[Pins]\nCount=0\n")+'\0'+"\n"));
    report<<"PASS backup rotation, malformed input, lost staging, lock failure, retry and byte fidelity\n"<<flush;

    struct Views{
        array<bool,ui::WidgetCount> primary{},secondary{};
        bool visible(int i)const{return primary[i]||secondary[i];}
    } v;
    using runtimePolicy::demand;
    DOCK_CHECK(!demand(v,false).metrics()&&!demand(v,false).privacy);
    v.primary[ui::Privacy]=true;
    DOCK_CHECK(!demand(v,false).metrics()&&demand(v,false).privacy);
    v.secondary[ui::ToolCpu]=true;
    auto cpuOnly=demand(v,false);
    DOCK_CHECK(cpuOnly.cpu&&!cpuOnly.ram&&!cpuOnly.disk&&!cpuOnly.network&&!cpuOnly.gpu);
    auto header=demand(v,false,true);
    DOCK_CHECK(header.cpu&&header.ram&&!header.gpu&&!header.network&&!header.disk);
    auto full=demand(v,true);
    DOCK_CHECK(full.cpu&&full.ram&&full.disk&&full.network&&full.gpu);
    Stats a,b;
    b.gpuLoad=45;DOCK_CHECK(!cpuOnly.changed(a,b));
    v.secondary[ui::ToolGpu]=true;DOCK_CHECK(demand(v,false).changed(a,b));
    b=a;b.mic=true;DOCK_CHECK(cpuOnly.changed(a,b));
    a=b;DOCK_CHECK(!full.changed(a,b));
    b.networkLoad=4;DOCK_CHECK(full.changed(a,b));
    b=a;b.memory=L"10 GB";DOCK_CHECK(full.changed(a,b)&&!cpuOnly.changed(a,b));
    Counters actual;
    actual.read(a,cpuOnly);DOCK_CHECK(!actual.query&&!actual.gpuCounter&&!actual.tick);
    actual.read(a,full);DOCK_CHECK(actual.query&&actual.gpuCounter);
    actual.read(a,cpuOnly);DOCK_CHECK(!actual.query&&!actual.gpuCounter&&!actual.tick);
    actual.read(a,full);DOCK_CHECK(actual.query&&actual.gpuCounter);
    report<<"PASS primary and companion demand, header, privacy, changed metrics, GPU open/release/reopen\n"<<flush;
    bool active=false;int calls=0;
    auto poll=[&]{calls++;active=!active;};
    using runtimePolicy::recorderPeriod;
    DOCK_CHECK(recorderPeriod(true,active,false,poll)==2000&&calls==0);
    DOCK_CHECK(recorderPeriod(false,active,false,poll)==350&&calls==1);
    DOCK_CHECK(recorderPeriod(true,active,false,poll)==2000&&calls==2);
    DOCK_CHECK(recorderPeriod(true,active,true,poll)==350&&calls==3);
    DOCK_CHECK(recorderPeriod(false,active,true,poll)==350&&calls==4);
    report<<"PASS idle conservation, active OBS event, stop, controls\n"<<flush;

    // Force a short, known logical-read burst through the actual worker wrapper.
    // Reuse a 32 KiB fixture. Never touch user files or device inputs.
    auto fixture=path+L".pattern";
    put(fixture,string(32768,'x'));
    auto finished=make_shared<atomic<int>>(0);
    background([fixture,finished]{
        ifstream f(filesystem::path(fixture),ios::binary);
        char block[32768];
        for(int i=0;i<600;i++){
            f.seekg(0);
            if(!f.read(block,sizeof block)){*finished=-1;return;}
        }
        *finished=1;
    });
    for(int i=0;i<200&&!*finished;i++)pump(10);
    DOCK_CHECK(*finished==1);
    auto trace=filesystem::path(appPath()).parent_path()/L"Drift.shell.trace";
    bool traced=false;
    for(int i=0;i<100&&!traced;i++){
        pump(10);
        traced=read(trace.wstring()).find("rt RuntimeChecks.h ")!=string::npos;
    }
    DOCK_CHECK(traced);
    report<<"PASS worker attribution from a synthetic 19200 KiB read, mode "<<mode<<endl;
}
