namespace motion {
float scaledDuration(float duration){return duration*(studioPrefs::effect==1?1.45f:studioPrefs::effect==3?1.3f:1.f)*100.f/plusui::speed;}
bool enabled=true,barFrame=false,panelFrame=false;
void preferences(){
    BOOL on=TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&on,0);
    enabled=on&&!test&&!plusui::reduced&&studioPrefs::effect!=5;
}
void request(bool strip=false){
    auto& pending=strip?barFrame:panelFrame;
    if(!test&&!pending){
        if(!barFrame&&!panelFrame)SetTimer(bar,60,15,nullptr);
        pending=true;
    }
}
struct Value {
    float from=0,target=0;ULONGLONG stamp=0;
    float display(float next,bool strip=false,float duration=145){
        if(test||!enabled){from=target=next;stamp=0;return next;}
        duration=scaledDuration(duration);
        auto now=GetTickCount64();
        if(!stamp){stamp=now;from=target=next;}
        float t=max(0.f,1-(now-stamp)/duration);
        float current=target+(from-target)*t*t*(studioPrefs::effect==1?3-2*t:t);
        if(target!=next){from=current;target=next;stamp=now;}
        if(abs(current-target)>.001f){request(strip);return current;}
        return from=target;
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
ULONGLONG touched=0;
void touch(int x,int y){
    if(test||!enabled)return;
    touchX=x;touchY=y;touched=GetTickCount64();request();
}
void ripple(Paint& p){
    if(!enabled||!touched)return;
    float t=(GetTickCount64()-touched)/scaledDuration(235.f);
    if(t>=1){touched=0;return;}
    float r=6+16*(1-(1-t)*(1-t));
    p.box(touchX-r,touchY-r,2*r,2*r,r,white,.15f*(1-t));request();
}
void reset(){
    pointer={-1,-1};for(auto& item:tile)item={};toggles.clear();playerVolume={};volumes.clear();brightnessValue={};powerMode={};dropHeight={};touched=0;
}
}
