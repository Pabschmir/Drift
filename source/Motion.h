namespace motion {
float scaledDuration(float duration){return duration*(studioPrefs::effect==1?1.6f:studioPrefs::effect==3?1.4f:1.22f)*100.f/plusui::speed;}
bool enabled=true,barFrame=false,panelFrame=false,paintingPrefs=false,prefsFramePending=false;
void preferences(){
    BOOL on=TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&on,0);
    enabled=on&&!test&&!plusui::reduced&&studioPrefs::effect!=5;
}
double nowMs(){return chrono::duration<double,milli>(chrono::steady_clock::now().time_since_epoch()).count();}
// Wait off the UI thread and coalesce all animation requests for the next display refresh.
struct Frames {
    mutex lock;condition_variable changed;bool pending=false,quit=false;
    thread worker;
    void schedule(HWND target){
        lock_guard guard(lock);if(quit)return;
        if(!worker.joinable())worker=thread([this,target]{
            unique_lock guard(lock);
            for(;;){
                changed.wait(guard,[this]{return pending||quit;});
                if(quit)return;
                pending=false;guard.unlock();
                double start=nowMs();
                if(FAILED(DwmFlush())||nowMs()-start<.5)Sleep(4);
                PostMessageW(target,WM_APP+195,0,0);
                guard.lock();
            }
        });
        pending=true;changed.notify_one();
    }
    void stop(){
        {lock_guard guard(lock);quit=true;changed.notify_one();}
        if(worker.joinable())worker.join();
    }
    ~Frames(){stop();}
} frames;
void request(bool strip=false){
    if(paintingPrefs&&!strip)prefsFramePending=true;
    auto& pending=strip?barFrame:panelFrame;
    if(!test&&!pending){
        if(!barFrame&&!panelFrame)frames.schedule(bar);
        pending=true;
    }
}
double fixtureTime=0;
struct Value {
    float from=0,target=0,velocity=0;double stamp=0;
    void advance(float dt,float omega){
        auto state=layoutCore::drift_step(from,velocity,target,omega,dt,expf(-omega*dt));
        from=state.x;velocity=state.velocity;
    }
    float display(float next,bool strip=false,float duration=145){
        double now=fixtureTime?fixtureTime:nowMs();
        if((test&&!fixtureTime)||!enabled||!design::intensity||!stamp){
            from=target=next;velocity=0;stamp=now;return next;
        }
        // Exact critically damped response. Retain velocity when a target changes mid-flight.
        float dt=float(now-stamp);stamp=now;
        float omega=8.f/max(1.f,scaledDuration(duration)*(.3f+.01f*design::intensity));
        if(dt>1000.f){from=target;velocity=0;}
        else advance(max(0.f,dt),omega);
        target=next;
        if(abs(from-target)>.001f||abs(velocity)>.0001f){request(strip);return from;}
        velocity=0;return from=target;
    }
};
Value brightnessValue,powerMode,dropHeight,radioSwitch[2],tile[tiles::Count],playerVolume;
map<int,Value> toggles;
POINT pointer{-1,-1};
float hover(int i,int x,int y,int w,int h){
    bool inside=pointer.x>=x&&pointer.x<x+w&&pointer.y>=y&&pointer.y<y+h;
    return tile[i].display(inside?1.f:0.f,false,110);
}
map<Str,Value> volumes;
int touchX=0,touchY=0;
double touched=0;
void touch(int x,int y){
    if(test||!enabled)return;
    touchX=x;touchY=y;touched=nowMs();request();
}
void ripple(Paint& p){
    if(!enabled||!touched)return;
    float t=(nowMs()-touched)/scaledDuration(235.f);
    if(t>=1){touched=0;return;}
    float r=6+16*(1-(1-t)*(1-t));
    p.box(touchX-r,touchY-r,2*r,2*r,r,white,.15f*(1-t));request();
}
void reset(){
    pointer={-1,-1};for(auto& item:tile)item={};toggles.clear();playerVolume={};volumes.clear();brightnessValue={};powerMode={};dropHeight={};touched=0;
}
}
