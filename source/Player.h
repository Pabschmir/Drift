// Mini player. The bars visualize recent session peaks, never captured audio.
#include "MediaCadence.h"
namespace mini {
constexpr int height=286;
int playerHeight(bool detached){return height+((detached?lyrics::detached:lyrics::expanded)?246:0);}
constexpr int jobs[]={4,1,2,3,5},centers[]={45,106,172,238,299};
int held=0,hovered=-1;
Str volumeSource,meterSource;
vector<Channel> channels;
ULONGLONG nextScan=0;
Str amazonTrack;
set<Str> amazonSessions;
int amazonLevel=-2;
void restoreAmazon(){
    if(test||shelfui::mediaToken(track.source)!=L"amazonmusic")return;
    if(amazonLevel==-2)amazonLevel=int(GetPrivateProfileIntW(L"Media",L"AmazonLevel",1001,settings.c_str()));
    set<Str> active;
    for(auto& a:channels)if(a.ctl&&a.pid&&(shelfui::mediaToken(a.name)==L"amazonmusic"||shelfui::mediaToken(a.exe)==L"amazonmusic"||a.appId==lower(track.source))){
        if(amazonLevel>=0&&amazonLevel<=1000&&!amazonSessions.contains(a.key))a.level(amazonLevel*.001f);
        active.insert(a.key);
    }
    amazonSessions=std::move(active);
}
void refreshChannels(){
    scanAudio(channels,true);
    restoreAmazon();
    nextScan=GetTickCount64()+4000;
}
bool matches(const Channel& a){
    if(!a.pid||!a.ctl||track.source.empty())return false;
    auto token=shelfui::mediaToken(track.source);
    auto actual=shelfui::mediaToken(a.name);
    return !token.empty()&&((token==L"amazonmusic"&&shelfui::mediaToken(a.exe)==token)||actual==token||a.appId==lower(track.source)||
        (!track.sourceName.empty()&&actual==shelfui::mediaToken(track.sourceName)));
}
Channel* playerVolume(){
    Channel* result=nullptr;
    for(auto& a:channels)if(matches(a)){
        if(!result||a.live)result=&a;
        if(a.live)break;
    }
    return result;
}
void setVolume(float value){
    if(track.source!=volumeSource)return;
    for(auto& a:channels)if(matches(a))a.level(value);
    if(!test&&shelfui::mediaToken(track.source)==L"amazonmusic"){
        amazonLevel=int(round(clamp(value,0.f,1.f)*1000));
        WritePrivateProfileStringW(L"Media",L"AmazonLevel",to_wstring(amazonLevel).c_str(),settings.c_str());
    }
}
double draft=0;
Str seekSource,seekTitle;
float levels[24]{},envelope=0;
// Compress the display range around the recent signal. Mastered tracks can
// stay close to one peak level for a long time. Silence always falls to zero.
struct Dynamics{
    float average=0,spread=0;
    float sample(float peak){
        peak=clamp(peak,0.f,1.f);
        if(peak<.0005f){average*=.85f;spread*=.85f;return 0;}
        if(average<.0005f)average=peak;
        float delta=peak-average;
        average+=.065f*delta;
        spread+=.054f*(abs(delta)-spread);
        float scale=max(.003f,max(average*.035f,spread));
        float change=.40f*tanhf(delta/(scale*1.35f));
        return clamp((.43f+change)*min(1.f,peak*48.f)+.14f*sqrtf(peak),0.f,1.f);
    }
} dynamics;
ULONGLONG sampled=0;
bool polling=false,outputMeter=false;
int hit(int x,int y){
    if(y>=286)return 13;
    if(y>=244&&x>=300)return 12;
    if(y<46&&x>=296)return 9;
    if(y<46&&x>=252)return 10;
    if(y>=148&&y<178&&x>=14&&x<=330)return 7;
    if(y>=190&&y<239)for(int n=0;n<5;n++)if(abs(x-centers[n])<=22)return jobs[n];
    if(y>=246&&y<282&&x>=12&&x<50)return 8;
    if(y>=246&&y<282&&x>=50&&x<=255)return 11;
    return -1;
}
Str timeLabel(double seconds){
    int t=int(clamp(seconds,0.,359999.));
    auto part=[](int n){return (n<10?L"0":L"")+to_wstring(n);};
    return (t>=3600?to_wstring(t/3600)+L":"+part(t/60%60):to_wstring(t/60))+L":"+part(t%60);
}
bool dockMeter(){
    return !tucked&&!dockFullscreen&&IsWindowVisible(dock)&&any_of(items.begin(),items.end(),[](auto& it){return shelfui::mediaTile(it);});
}
UINT meterInterval=0;
void scheduleMeter(bool popup){
    if(test||closing)return;
    UINT next=cadence::interval(track.playing,popup,floating::visiblePlayer(),floating::visibleLyrics(),
        track.playing&&dockMeter(),plusui::barLyrics,plusui::conserve());
    if(next==meterInterval)return;
    if(next)SetTimer(bar,56,next,nullptr);else KillTimer(bar,56);
    meterInterval=next;
}
void tick(){
    auto now=GetTickCount64();
    if(track.source!=meterSource){
        meterSource=track.source;outputMeter=false;nextScan=0;dynamics={};envelope=0;
        fill(begin(levels),end(levels),0.f);
    }
    bool dockVisible=dockMeter()&&!plusui::conserve();
    bool peaks=panel==PLAYER||floating::visiblePlayer()||dockVisible;
    if(peaks&&now>=nextScan&&held!=11)refreshChannels();
    if(track.playing&&peaks){
        float peak=0;bool measured=false;
        // A browser stream can resume between scans. Trust a fresh peak even if
        // Windows marked the session inactive when we enumerated it.
        for(auto& a:channels)if(a.meter&&matches(a)){
            float level=0;
            if(SUCCEEDED(a.meter->GetPeakValue(&level))){peak=max(peak,level);measured|=a.live||level>0;}
        }
        // The endpoint meter is display-only. Never route volume changes to it.
        outputMeter=false;
        if(!measured&&!channels.empty()&&channels.front().meter){
            outputMeter=SUCCEEDED(channels.front().meter->GetPeakValue(&peak));
        }
        for(int i=0;i<23;i++)levels[i]=levels[i+1];
        float next=dynamics.sample(peak);
        envelope+=(next-envelope)*(next>envelope?.89f:.30f);
        levels[23]=envelope;
    }
    if(track.playing&&dockVisible)refreshDockMusic();
    if(floating::hasPlayer())floating::updatePlayer();
    if(panel!=PLAYER&&!floating::hasPlayer()&&!plusui::barLyrics)return;
    if(!polling&&now-sampled>=((lyrics::expanded||lyrics::detached||plusui::barLyrics||floating::hasPlayer())?500:2200)){
        sampled=now;
        if(selected){
            polling=true;
            background([s=selected,t=track,to=bar]()mutable{
                timeline(t,s);
                post(to,[s,t]{
                    polling=false;
                    if((panel!=PLAYER&&!floating::hasPlayer()&&!plusui::barLyrics)||selected!=s||track.title!=t.title||track.playing!=t.playing||held==7)return;
                    auto corrected=t;reconcile(corrected,track);
                    track.updated=corrected.updated;track.raw=corrected.raw;track.seekingUntil=corrected.seekingUntil;
                    track.start=t.start;track.duration=corrected.duration;track.position=corrected.position;track.stamp=corrected.stamp;
                    if(!track.playing&&panel==PLAYER)drawPanel();
                });
            });
        }
    }
    if(!track.playing)outputMeter=false;
    if(!track.playing&&!held&&mediaErrorUntil==0&&!lyrics::expanded){if(panel==PLAYER&&now==sampled)drawPanel();return;}
    if(mediaErrorUntil&&now>mediaErrorUntil)mediaErrorUntil=0;
    if(panel==PLAYER)drawPanel();
}
void updateMeter(){
    if(test||closing)return;
    auto song=shelfui::mediaToken(track.source)==L"amazonmusic"?track.title+L"\n"+track.artist:Str{};
    if(amazonTrack!=song){
        amazonTrack=song;amazonSessions.clear();nextScan=0;
    }
    scheduleMeter(panel==PLAYER);
}
void start(){
    hovered=-1;mediaErrorUntil=0;
    refreshChannels();sampled=GetTickCount64();syncTrack();updateMeter();
}
void stop(){
    held=0;hovered=-1;scheduleMeter(false);
}
double seekFraction(int x){return clamp((x-21)/302.,0.,1.);}
void slide(int x){
    if(held==7)draft=seekFraction(x);
    if(held==11)setVolume(clamp((x-56)/197.f,0.f,1.f));
    drawPanel();
}
void release(bool cancel){
    int job=held;held=0;
    if(GetCapture()==pop)ReleaseCapture();
    if(!cancel&&job==7&&track.title==seekTitle&&track.source==seekSource){
        track.seek(draft*track.duration);syncTrack(7,draft);
    }
    drawPanel();
}
void clickAt(int x,int y,HWND owner=pop){
    int id=hit(x,y);
    if(id==12){
        auto& on=owner==pop?lyrics::expanded:lyrics::detached;
        on=!on;if(on)lyrics::ensure();
        if(owner==pop){drawPanel();}
        return;
    }
    if(id==13){
        if(y<326&&x>=295)floating::open(LYRICVIEW);
        else lyrics::click(x,y-286,344,246);
        return;
    }
    if(id==9){if(owner==pop&&centerChild)navigatePanel(CENTER);else hidePanel();return;}
    if(id==10){openPrefs(4);return;}
    auto volume=playerVolume();
    if(id==8&&volume){
        volume->read();BOOL mute=!volume->muted;
        for(auto& a:channels)if(matches(a)){a.ctl->SetMute(mute,nullptr);a.read();}
        drawPanel();return;
    }
    if((id==7&&track.enabled[7]&&track.duration>0)||(id==11&&volume)){
        volumeSource=track.source;seekTitle=track.title;seekSource=track.source;held=id;SetCapture(owner);slide(x);return;
    }
    if(id>=1&&id<=6&&track.enabled[id])syncTrack(id);
}
void paint(Paint& p,bool detached=false){
    UINT color=track.tint;
    int height=playerHeight(detached);
    auto shape=D2D1::RoundedRect(p.frame.right>0?p.frame:D2D1::RectF(1,1,343,height-1),appearance::curve(17),appearance::curve(17));
    p.glass(1,1,342,height-2,17,clamp(tint(),.83f,.93f));
    D2D1_GRADIENT_STOP stops[]={{0,D2D1::ColorF(color,.32f)},{.55f,D2D1::ColorF(color,.16f)},{1,D2D1::ColorF(color,.27f)}};
    Ptr<ID2D1GradientStopCollection> palette;Ptr<ID2D1LinearGradientBrush> blend;
    if(style13::mediaTint&&SUCCEEDED(p.dc->CreateGradientStopCollection(stops,3,&palette))&&
       SUCCEEDED(p.dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({14,0},{320,float(height)}),palette.Get(),&blend)))
        p.dc->FillRoundedRectangle(shape,blend.Get());

    p.box(20,2,304,1,0,white,.22f);
    p.box(15,15,122,122,15,white,.11f,true);
    p.box(13,189,318,50,15,white,.045f);
    p.box(17,17,118,118,13,night,.58f);
    if(!paintLogo(p,track.album,17,17,118))p.glyph(0xE8D6,76,76,39,color);
    p.glyph(0xE713,273,27,15,hovered==10?white:dim);
    if(!detached)p.glyph(0xE711,315,27,13,hovered==9?white:dim);
    auto name=track.youtube?Str(L"YouTube"):sessionName(track.source);
    p.text(track.source.empty()?L"Media":compact(name,15),151,14,103,25,12,color,false,true);
    if(test||detached)p.text(compact(track.title,18),151,44,177,28,17,white,false,true);
    p.text(compact(track.artist.empty()?(track.source.empty()?L"Select a source in Settings":track.playing?L"Playing":L"Paused"):track.artist,25),151,73,177,22,13,dim);
    if(mediaErrorUntil>GetTickCount64())p.text(L"Control unavailable",151,101,177,29,12,dim);
    else for(int i=0;i<35;i++){
        // A stereo-shaped history of the selected application. New peaks move out from the center.
        int d=abs(i-17),n=23-d;
        float amp=track.playing?levels[n]*.67f+levels[n-1]*.20f+envelope*.13f:0;
        float h=3+31*powf(amp,.8f)*(1-.58f*powf(d/17.f,1.7f));
        float x=151+i*5;
        p.box(x-1,115-h*.5f,5,h+4,2.5f,color,.16f*amp);
        p.box(x,117-h*.5f,3,h,1.5f,color,.42f+.56f*(1-d/22.f));
        if(h>9)p.box(x,117-h*.5f,3,3,1.5f,white,.44f*amp);
    }
    bool known=track.duration>0;
    double progress=held==7?draft:known?track.elapsed()/track.duration:0;
    float width=302*progress;
    p.box(21,157,302,5,2.5,white,.17f);
    if(width>0)p.box(21,157,width,5,2.5,color);
    if(track.enabled[7]&&known){
        float r=held==7||hovered==7?6:4;
        p.box(21+width-r,159.5f-r,2*r,2*r,r,white);
    }
    p.text(known?timeLabel(progress*track.duration):L"–:––",20,164,99,22,11,dim);
    p.text(known?timeLabel(track.duration):L"–:––",222,164,102,22,11,dim,false,false,false,true);
    const wchar_t glyphs[]={0,0xE892,track.playing?wchar_t(0xE769):wchar_t(0xE768),0xE893,0xE8B1,
        track.repeat==RepeatMode::Track?wchar_t(0xE8ED):wchar_t(0xE8EE),0xE71A};
    for(int n=0;n<5;n++){
        int id=jobs[n],x=centers[n];bool enabled=track.enabled[id];
        bool on=(id==4&&track.shuffle)||(id==5&&track.repeat!=RepeatMode::None);
        if(id==2)p.box(x-19,195,38,38,19,!enabled?0x66666A:hovered==id?white:color);
        else if(enabled&&hovered==id)p.box(x-19,195,38,38,19,white,.09f);
        p.glyph(glyphs[id],x,214,id==2?20:id==6?14:17,id==2?night:on?color:enabled?white:0x77777A);
        if(on)p.box(x-2,229,4,4,2,color);
    }
    bool show=detached?lyrics::detached:lyrics::expanded;
    if(show)lyrics::paint(p,286,false);
    if(show||hovered==12)p.box(302,246,32,32,10,color,.16f);
    p.glyph(0xE720,318,262,16,show?color:dim);
    auto channel=playerVolume();
    if(outputMeter&&channel)p.text(L"Output",266,133,62,16,10,dim,false,false,false,true);
    if(!channel){p.glyph(0xE767,31,262,16,dim);p.text(outputMeter?L"Output meter · No app volume":L"No audio session",56,249,242,26,12,dim);return;}
    auto& outputLevel=*channel;outputLevel.read();
    float level=motion::playerVolume.display(outputLevel.volume,false,held==11?55:140);
    p.glyph(outputLevel.muted?0xE74F:0xE767,31,262,16,hovered==8?white:dim);
    p.box(56,260,197,4,2,white,.18f);
    if(level>0)p.box(56,260,level*197,4,2,white,outputLevel.muted?.26f:.81f);
    p.box(51+level*197,257,10,10,5,white);
    p.text(to_wstring(lround(level*100)),258,249,36,26,12,dim,true);
}
}
