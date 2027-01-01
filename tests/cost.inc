// Same driver on both builds. Simulated Explorer calls, real process counters.
int costs(string mode){
    using namespace shellGuard;
    resetSession();Journal s{};
    s.launch=appbars::probe();sim.actual.hide=true;
    require(initialize(s,parentHandle,doneHandle),"bench startup");
    auto scan=[&]{return settle(s,s.launch,parentHandle,doneHandle);};
    sim.log.setstate(ios::badbit);
    if(mode=="--idle"){
        for(int i=0;i<12;++i){
            this_thread::sleep_for(chrono::milliseconds(1250));
            require(scan(),"idle scan");
        }
    }else{
        auto measure=[&](int n,auto fn){
            auto begin=chrono::steady_clock::now();
            for(int i=0;i<n;++i)fn();
            return chrono::duration<double,nano>(chrono::steady_clock::now()-begin).count()/n;
        };
        auto passive=measure(200000,[&]{require(scan(),"idle");});
        auto burst=measure(50000,[&]{
            s.others[0]={};sim.actual.second=true;require(scan(),"normal reshow");
        });
        sim.stallSecond=true;sim.actual.second=true;
        auto t=sim.now;
        bool alive=scan();
        auto transition=sim.now-t;
        double pending=alive?measure(200000,[&]{require(scan(),"pending");}):-1;
        cout<<"idle_ns "<<passive<<" reshow_ns "<<burst<<" pending_ns "<<pending<<" virtual_wait_ms "<<transition<<" alive "<<alive<<" journal_bytes "<<sizeof(s)<<"\n";
        sim.stallSecond=false;sim.actual.second=false;
    }
    require(restore(s),"bench shutdown");
    return 0;
}
