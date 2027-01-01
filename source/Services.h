// Windows integrations. Keep WinRT waits, tray queries and icon lookup off the UI thread.
namespace media=winrt::Windows::Media::Control;
namespace radio=winrt::Windows::Devices::Radios;
namespace notice=winrt::Windows::UI::Notifications;
using Listener=notice::Management::UserNotificationListener;
using Access=notice::Management::UserNotificationListenerAccessStatus;
using Sessions=media::GlobalSystemMediaTransportControlsSessionManager;
using Session=media::GlobalSystemMediaTransportControlsSession;
using Playback=media::GlobalSystemMediaTransportControlsSessionPlaybackStatus;
using Action=std::function<void()>;
constexpr UINT FINISHED=WM_APP+12, SONG=WM_APP+13, NEWS=WM_APP+14;
void drawBar();void drawPanel();void sendKey(WORD,bool);
struct Pending{std::mutex lock;deque<Action> jobs;};
Pending& pending(){static auto* state=new Pending;return *state;}
void post(HWND to,Action action){
    auto& state=pending();lock_guard guard(state.lock);
    state.jobs.push_back(std::move(action));
    if(!PostMessage(to,FINISHED,0,0))state.jobs.pop_back();
}
void finishOne(){
    Action fn;
    {auto& state=pending();lock_guard guard(state.lock);
        if(state.jobs.empty())return;
        fn=std::move(state.jobs.front());state.jobs.pop_front();
    }
    fn();
}
void background(Action action){
    std::thread([a=std::move(action)]{
        try{winrt::init_apartment();{auto work=a;work();}winrt::uninit_apartment();}catch(...){}
    }).detach();
}
void downloads::poll(){
    static ULONGLONG next=0;
    if(pending||GetTickCount64()<next)return;
    // Skip directory scans and worker creation when Downloads has not changed.
    // Still sample growing files because a browser can hold the same handle open.
    static HANDLE watch=INVALID_HANDLE_VALUE;
    static ULONGLONG renew=0;
    auto now=GetTickCount64();
    next=now+2500;
    if(watch!=INVALID_HANDLE_VALUE){
        DWORD state=WaitForSingleObject(watch,0);
        if(now>=renew||state==WAIT_FAILED||(state==WAIT_OBJECT_0&&!FindNextChangeNotification(watch))){
            FindCloseChangeNotification(watch);watch=INVALID_HANDLE_VALUE;
        }else if(state==WAIT_TIMEOUT&&!prior[0].count&&!prior[1].count)return;
    }
    pending=true;
    background([to=bar,subscribe=watch==INVALID_HANDLE_VALUE]{
        HANDLE listener=INVALID_HANDLE_VALUE;
        array<Sample,2> sample{};
        PWSTR raw=nullptr;
        if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Downloads,KF_FLAG_DONT_VERIFY,nullptr,&raw))){
            Str dir=raw;CoTaskMemFree(raw);
            if(!PathIsUNCW(dir.c_str())&&dir.size()>3&&GetDriveTypeW(dir.substr(0,3).c_str())==DRIVE_FIXED){
                if(subscribe)listener=FindFirstChangeNotificationW(dir.c_str(),FALSE,FILE_NOTIFY_CHANGE_FILE_NAME|FILE_NOTIFY_CHANGE_SIZE);
                for(int i=0;i<2;i++){
                    WIN32_FIND_DATAW data{};
                    auto query=dir+(i?L"\\*.crdownload":L"\\*.part");
                    HANDLE h=FindFirstFileW(query.c_str(),&data);
                    if(h==INVALID_HANDLE_VALUE)continue;
                    do{
                        if(data.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))continue;
                        sample[i].bytes+=(uint64_t(data.nFileSizeHigh)<<32)+data.nFileSizeLow;sample[i].count++;
                    }while(FindNextFileW(h,&data));
                    FindClose(h);
                }
            }
        }
        post(to,[sample,listener]{
            if(listener!=INVALID_HANDLE_VALUE){watch=listener;renew=GetTickCount64()+60000;}
            for(int i=0;i<2;i++){
                if(!sample[i].count)until[i]=0;
                else if(prior[i].count&&sample[i].bytes>prior[i].bytes)until[i]=GetTickCount64()+6000;
            }
            prior=sample;pending=false;
        });
    });
}
Str lower(Str s){for(auto& ch:s)ch=towlower(ch);return s;}
Str compact(Str s,int count){
    for(auto& ch:s)if(ch<32)ch=L' ';
    if((int)s.size()>count)s=s.substr(0,count-1)+L"…";return s;
}
HWND spotifyWindow=nullptr;
BOOL CALLBACK spotifyCandidate(HWND w,LPARAM output){
    if(!GetWindowTextLengthW(w)||GetWindow(w,GW_OWNER))return TRUE;
    DWORD pid=0;GetWindowThreadProcessId(w,&pid);auto path=processPath(pid);
    if(_wcsicmp(PathFindFileNameW(path.c_str()),L"Spotify.exe"))return TRUE;
    *reinterpret_cast<HWND*>(output)=w;return !IsWindowVisible(w);
}
using RepeatMode=winrt::Windows::Media::MediaPlaybackAutoRepeatMode;
struct Track{
    Str title,artist,source;bool playing=false;Art cover;
    Art album;
    UINT tint=0xA7B8D8;
    bool shuffle=false,enabled[8]{};
    RepeatMode repeat=RepeatMode::None;
    double start=0,duration=0,position=0,rate=1;
    ULONGLONG stamp=0;
    double raw=0;
    int64_t updated=0;
    ULONGLONG seekingUntil=0;
    void seek(double t){
        position=t;stamp=GetTickCount64();seekingUntil=stamp+1400;
    }
    Str sourceName;
    bool youtube=false;
    double elapsed()const{
        auto t=playing&&stamp?double(GetTickCount64()-stamp)*.001*rate:0.;
        return duration>0?clamp(position+t,0.,duration):max(0.,position+t);
    }
};
bool youtubeCaption(const Track& t){
    auto browser=shelfui::mediaToken(t.source);
    if(t.title.empty()||(browser!=L"zen"&&browser!=L"chrome"&&browser!=L"msedge"&&browser!=L"firefox"))return false;
    auto title=lower(t.title);
    for(auto& item:items)if(shelfui::mediaToken(item.path)==browser){
        for(HWND w:item.windows){
            wchar_t buf[1024]{};
            if(!GetWindowTextW(w,buf,1024))continue;
            auto caption=lower(buf);
            if(caption.find(L" - youtube")!=Str::npos&&caption.find(title)!=Str::npos)return true;
        }
    }
    return false;
}
double secondsOf(winrt::Windows::Foundation::TimeSpan t){return t.count()/10000000.;}
// Session snapshots can lag a seek, and some players refresh the timestamp
// without advancing Position. Keep the monotonic clock between real samples.
void reconcile(Track& sample,const Track& old){
    if(!old.stamp||sample.source!=old.source||sample.title!=old.title||sample.artist!=old.artist)return;
    auto now=GetTickCount64();
    bool pending=now<old.seekingUntil;
    bool stale=!sample.stamp||sample.updated<old.updated||
        (sample.raw==old.raw&&(sample.updated==old.updated||old.playing||!sample.playing));
    if((pending&&abs(sample.position-old.elapsed())>.8)||(stale&&!old.seekingUntil)){
        sample.position=old.elapsed();sample.stamp=now;sample.raw=old.raw;sample.updated=old.updated;
        sample.seekingUntil=old.seekingUntil;
        if(!sample.duration)sample.duration=old.duration;
    }else sample.seekingUntil=0;
}
void timeline(Track& now,const Session& player){
    try{
        auto t=player.GetTimelineProperties();
        now.start=secondsOf(t.StartTime());
        now.duration=max(0.,secondsOf(t.EndTime())-now.start);
        now.raw=now.position=secondsOf(t.Position())-now.start;
        now.updated=t.LastUpdatedTime().time_since_epoch().count();
        double age=secondsOf(winrt::clock::now()-t.LastUpdatedTime());
        if(now.playing&&age>=0&&age<86400&&(!now.duration||age*now.rate+now.raw<=now.duration+1))now.position+=age*now.rate;
        now.stamp=GetTickCount64();
    }catch(...){}
}
UINT albumColor(const Art& art){
    struct Bin{int r=0,g=0,b=0,n=0;};
    Bin bins[512]{};
    if(!art)return 0xA7B8D8;
    for(size_t i=0;i+3<art->data.size();i+=16){
        const auto* px=art->data.data()+i;
        if(px[3]<200)continue;
        int r=px[2],g=px[1],b=px[0];
        auto& bin=bins[(r>>5)*64+(g>>5)*8+(b>>5)];
        bin.r+=r;bin.g+=g;bin.b+=b;bin.n++;
    }
    float best=0;UINT result=0xA7B8D8;
    for(auto& bin:bins)if(bin.n){
        int r=bin.r/bin.n,g=bin.g/bin.n,b=bin.b/bin.n;
        int hi=max({r,g,b}),chroma=hi-min({r,g,b});
        float score=sqrtf(float(bin.n))*(chroma+12)*min(1.f,hi/72.f);
        if(score<=best)continue;
        best=score;
        auto lift=[hi](int c){return 81+c*168/max(1,hi);};
        result=RGB(lift(b),lift(g),lift(r));
    }
    return result;
}

vector<Str> players;
map<Str,bool> playbackById;
void refreshPreviewPlayback();
template<class T> Art mediaCover(const T& thumb,Track& now){
    if(!thumb)return {};
    namespace streams=winrt::Windows::Storage::Streams;
    auto stream=thumb.OpenReadAsync().get();auto bytes=stream.Size();if(!bytes||bytes>16*1024*1024)return {};
    auto file=stream.GetInputStreamAt(0);
    auto data=file.ReadAsync(streams::Buffer((UINT)bytes),(UINT)bytes,streams::InputStreamOptions::None).get();
    Ptr<IStream> mem;mem.Attach(SHCreateMemStream(data.data(),data.Length()));
    Ptr<IWICImagingFactory> f;Ptr<IWICBitmapDecoder> d;Ptr<IWICBitmapFrameDecode> frame;Ptr<IWICBitmapScaler> scaler;
    if(mem&&SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&f)))&&
        SUCCEEDED(f->CreateDecoderFromStream(mem.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&d))&&SUCCEEDED(d->GetFrame(0,&frame))&&
        SUCCEEDED(f->CreateBitmapScaler(&scaler))&&SUCCEEDED(scaler->Initialize(frame.Get(),160,160,WICBitmapInterpolationModeLinear))){
        auto art=fromWic(scaler.Get());
        if(art){
            now.tint=albumColor(art);
            now.album=make_shared<Pixels>(*art);
            for(int y=0;y<160;y++)for(int x=0;x<160;x++){
                int dx=max(0,15-min(x,159-x)),dy=max(0,15-min(y,159-y));
                float a=clamp(15.5f-sqrtf(float(dx*dx+dy*dy)),0.f,1.f);
                if(a<1)for(int c=0;c<4;c++)now.album->data[4*(160*y+x)+c]*=a;
            }
        }
        if(art)for(UINT x=0;x<art->w;++x){
            float alpha=min(1.f,min(x,art->w-1-x)/38.f);
            for(UINT y=0;y<art->h;++y)for(UINT k=0;k<4;++k){
                auto& sample=art->data[(y*art->w+x)*4+k];sample=BYTE(lroundf(sample*alpha));
            }
        }
        return art;
    }
    return {};
}
Track track;
namespace mini {extern float levels[24];}
void paintDockMusic(Paint& p){
    p.box(1,28,142,43,12,0x101010,.88f);
    D2D1_GRADIENT_STOP stops[]={{0,D2D1::ColorF(track.tint,.74f)},{.43f,D2D1::ColorF(track.tint,.26f)},{1,D2D1::ColorF(track.tint,.09f)}};
    Ptr<ID2D1GradientStopCollection> colors;Ptr<ID2D1LinearGradientBrush> brush;
    if(SUCCEEDED(p.dc->CreateGradientStopCollection(stops,3,&colors))&&
       SUCCEEDED(p.dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({15,34},{143,63}),colors.Get(),&brush)))
        p.dc->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(1,28,143,71),12,12),brush.Get());
    auto upright=[&](float x,auto paint){
        D2D1::Matrix3x2F original;p.dc->GetTransform(&original);
        auto inv=dockMatrix(0);inv.Invert();
        p.dc->SetTransform(D2D1::Matrix3x2F::Translation(-x,-49.5f)*inv*D2D1::Matrix3x2F::Translation(x,49.5f)*original);
        paint();p.dc->SetTransform(original);
    };
    upright(23,[&]{if(!paintLogo(p,track.album,4,30.5f,38))p.glyph(0xE8D6,23,49,20,white);});
    for(int i=0;i<24;i++){
        int distance=i<12?11-i:i-12;
        float fade=1.f-distance/12.f;
        float h=1.4f+(track.playing?mini::levels[23-distance]*11.f*(.34f+.66f*fade):0);
        p.box(51+i*3.65f,37-h/2,2.25f,h,1.12f,track.tint,.10f+.90f*fade);
    }
    for(int job=1;job<=3;job++){
        float x=31+32*job;
        upright(x,[&]{
            float y=dockSide()?49.5f:58.f;
            if(job!=2){
                p.glyph(job==1?0xE892:0xE893,x,y,14,track.enabled[job]?white:0x909094);
                return;
            }
            float opacity=track.enabled[2]?1.f:.55f;
            if(track.playing){
                p.box(x-5.5f,y-7,4,14,1,0xFFFFFF,opacity,true);
                p.box(x+1.5f,y-7,4,14,1,0xFFFFFF,opacity,true);
            }else{
                Ptr<ID2D1Factory> factory; p.dc->GetFactory(&factory);
                Ptr<ID2D1PathGeometry> triangle;Ptr<ID2D1GeometrySink> path;
                if(SUCCEEDED(factory->CreatePathGeometry(&triangle))&&SUCCEEDED(triangle->Open(&path))){
                    path->BeginFigure({x-5.5f,y-7},D2D1_FIGURE_BEGIN_HOLLOW);
                    path->AddLine({x+7,y});path->AddLine({x-5.5f,y+7});
                    path->EndFigure(D2D1_FIGURE_END_CLOSED);
                    if(SUCCEEDED(path->Close()))p.dc->DrawGeometry(triangle.Get(),p.ink(0xFFFFFF,opacity),1.25f);
                }
            }
        });
    }
}
void refreshDockMusic(){
    outputs::eachVisible(refreshDockMusic);
    if(dockFullscreen||(!test&&tucked))return;
    for(size_t i=0;i<items.size()&&i<sprites.size();++i)if(shelfui::mediaTile(items[i])){
        sprites[i].draw(144,70,paintDockMusic,dockFactor());check(comp->Commit());
    }
}
bool mediaBusy=false,again=false;
struct MediaRequest{int command;double fraction;Str source;};
deque<MediaRequest> mediaJobs;
ULONGLONG mediaErrorUntil=0;
Sessions sessions{nullptr};Session selected{nullptr};
winrt::event_token mediaList{},currentSong{},changedSong{},changedPlay{},changedNotice{};
Listener listener{nullptr};
void detachSong(){
    if(selected){selected.MediaPropertiesChanged(changedSong);selected.PlaybackInfoChanged(changedPlay);selected=nullptr;}
}
void stopNotices(){
    if(listener&&changedNotice.value)listener.NotificationChanged(changedNotice);
    changedNotice={};listener=nullptr;
}
void stopServices(){
    detachSong();
    if(sessions){sessions.SessionsChanged(mediaList);sessions.CurrentSessionChanged(currentSong);sessions=nullptr;}
    stopNotices();
}
namespace mini{void updateMeter();}
void syncTrack(int command=0,double fraction=0){
    if(test||closing)return;
    if(command)mediaJobs.push_back({command,fraction,track.source});
    if(mediaBusy){again=true;return;}
    mediaBusy=true;again=false;
    MediaRequest request{};if(!mediaJobs.empty()){request=mediaJobs.front();mediaJobs.pop_front();}
    int job=request.command;
    background([to=bar,m=sessions,job,request,wanted=opt.player,filter=opt.mediaFilter,art=opt.cover||find(pins.begin(),pins.end(),L"drift:music")!=pins.end()]()mutable{
        vector<Str> available;map<Str,bool> playback;
        Track next;Session target{nullptr};bool sent=false;
        try{
            if(!m)m=Sessions::RequestAsync().get();
            Session current=m.GetCurrentSession();
            Str active=current?current.SourceAppUserModelId().c_str():L"";

            int best=-1;
            for(auto s:m.GetSessions()){
                Str id=s.SourceAppUserModelId().c_str();
                if(find(available.begin(),available.end(),id)==available.end())available.push_back(id);
                if(!filter.accepts(id))continue;
                bool playing=false;
                try{playing=s.GetPlaybackInfo().PlaybackStatus()==Playback::Playing;}catch(...){}
                playback[id]|=playing;
                int score=filter.score(id,wanted,request.source,job!=0,playing,id==active,s==current);
                if(score>best){target=s;best=score;}
            }
            if(target){
                next.source=target.SourceAppUserModelId().c_str();
                if(!next.source.empty()&&next.source.find_first_of(L"\\/:")==Str::npos){
                    Ptr<IShellItem> app;PWSTR display=nullptr;
                    if(SUCCEEDED(SHCreateItemFromParsingName((L"shell:AppsFolder\\"+next.source).c_str(),nullptr,IID_PPV_ARGS(&app)))&&
                        SUCCEEDED(app->GetDisplayName(SIGDN_NORMALDISPLAY,&display))&&display){
                        next.sourceName=display;CoTaskMemFree(display);
                    }
                }
                auto info=target.GetPlaybackInfo();
                auto controls=info.Controls();
                bool playing=info.PlaybackStatus()==Playback::Playing;
                if(job&&(request.source.empty()||next.source==request.source))try{
                    if(job==1)sent=target.TrySkipPreviousAsync().get();
                    if(job==2)sent=controls.IsPlayPauseToggleEnabled()?target.TryTogglePlayPauseAsync().get():
                        playing?target.TryPauseAsync().get():target.TryPlayAsync().get();
                    if(job==3)sent=target.TrySkipNextAsync().get();
                    if(job==4){
                        auto active=info.IsShuffleActive();
                        sent=target.TryChangeShuffleActiveAsync(!active||!active.Value()).get();
                    }
                    if(job==5){
                        auto mode=info.AutoRepeatMode();auto old=mode?mode.Value():RepeatMode::None;
                        sent=target.TryChangeAutoRepeatModeAsync(old==RepeatMode::None?RepeatMode::List:
                            old==RepeatMode::List?RepeatMode::Track:RepeatMode::None).get();
                    }
                    if(job==6){
                        if(controls.IsStopEnabled())sent=target.TryStopAsync().get();
                        else if(controls.IsPlaybackPositionEnabled()&&(!playing||controls.IsPauseEnabled())){
                            auto first=target.GetTimelineProperties().StartTime().count();
                            if(!playing||target.TryPauseAsync().get())
                                sent=target.TryChangePlaybackPositionAsync(first).get();
                        }
                    }
                    if(job==7){
                        auto t=target.GetTimelineProperties();
                        auto first=t.StartTime().count(),last=t.EndTime().count();
                        if(last>first)sent=target.TryChangePlaybackPositionAsync(first+int64_t((last-first)*clamp(request.fraction,0.,1.))).get();
                    }
                    info=target.GetPlaybackInfo();controls=info.Controls();
                }catch(...){}
                next.playing=info.PlaybackStatus()==Playback::Playing;
                next.enabled[1]=controls.IsPreviousEnabled();
                next.enabled[2]=controls.IsPlayPauseToggleEnabled()||(next.playing?controls.IsPauseEnabled():controls.IsPlayEnabled());
                next.enabled[3]=controls.IsNextEnabled();
                next.enabled[4]=controls.IsShuffleEnabled();
                next.enabled[5]=controls.IsRepeatEnabled();
                next.enabled[6]=controls.IsStopEnabled()||(controls.IsPlaybackPositionEnabled()&&(!next.playing||controls.IsPauseEnabled()));
                next.enabled[7]=controls.IsPlaybackPositionEnabled();
                if(auto v=info.IsShuffleActive())next.shuffle=v.Value();
                if(auto v=info.AutoRepeatMode())next.repeat=v.Value();
                if(auto v=info.PlaybackRate())next.rate=v.Value();
                timeline(next,target);
                auto meta=target.TryGetMediaPropertiesAsync().get();
                next.title=meta.Title().c_str();next.artist=meta.Artist().c_str();
                bool amazon=shelfui::mediaToken(next.source)==L"amazonmusic";
                if(amazon){
                    next.sourceName=L"Amazon Music";
                    if(next.artist.empty())next.artist=meta.AlbumArtist().c_str();
                    for(Str suffix:{L" - Amazon Music",L" | Amazon Music"})if(next.title.ends_with(suffix))next.title.resize(next.title.size()-suffix.size());
                }
                if(art)for(int attempt=0;attempt<(amazon?2:1)&&!next.cover;attempt++)try{
                    if(attempt){
                        Sleep(160);auto retry=target.TryGetMediaPropertiesAsync().get();
                        if(retry.Title()!=meta.Title())break;
                        meta=retry;
                    }
                    next.cover=mediaCover(meta.Thumbnail(),next);
                }catch(...){}
            }
        }catch(...){}
        HWND fallback=nullptr;
        if(wanted==L"Spotify"&&filter.accepts(L"Spotify")&&(!target||next.title.empty()||(job&&job<=3&&!sent))){
            EnumWindows(spotifyCandidate,reinterpret_cast<LPARAM>(&fallback));
            if(fallback&&(!target||lower(next.source).find(L"spotify")!=Str::npos)){
                wchar_t title[512]{};GetWindowTextW(fallback,title,512);
                if(next.title.empty()&&Str(title).find(L" - ")!=Str::npos){next.title=title;next.playing=true;}
                if(!target)next.enabled[1]=next.enabled[2]=next.enabled[3]=true;
                if(job&&job<=3&&!sent&&(request.source.empty()||request.source==next.source)){
                    int cmd=job==1?APPCOMMAND_MEDIA_PREVIOUSTRACK:job==2?APPCOMMAND_MEDIA_PLAY_PAUSE:APPCOMMAND_MEDIA_NEXTTRACK;
                    DWORD_PTR result=0;
                    sent=SendMessageTimeoutW(fallback,WM_APPCOMMAND,(WPARAM)fallback,MAKELPARAM(0,cmd),SMTO_ABORTIFHUNG,300,&result)&&result;
                }
            }
        }
        post(to,[=]{
            mediaBusy=false;
            // Never publish results captured before a preference change.
            if(filter!=opt.mediaFilter||wanted!=opt.player){syncTrack();return;}
            spotifyWindow=fallback;
            auto invalidate=[to](auto const&,auto const&){PostMessage(to,SONG,0,0);};
            try{
                if(!sessions&&m){sessions=m;mediaList=sessions.SessionsChanged(invalidate);currentSong=sessions.CurrentSessionChanged(invalidate);}
                if(selected!=target){
                    detachSong();selected=target;
                    if(selected){changedSong=selected.MediaPropertiesChanged(invalidate);changedPlay=selected.PlaybackInfoChanged(invalidate);}
                }
            }catch(...){}
            players=available;playbackById=playback;auto fresh=next;
            if(!fresh.cover&&art&&fresh.title==track.title&&fresh.artist==track.artist&&fresh.source==track.source){
                fresh.cover=track.cover;fresh.album=track.album;fresh.tint=track.tint;
            }
            reconcile(fresh,track);track=fresh;track.youtube=youtubeCaption(track);refreshDockMusic();mini::updateMeter();refreshPreviewPlayback();
            if(track.title.empty()&&track.playing)track.title=track.artist.empty()?L"Playing":track.artist;
            if(job&&!sent){
                if(filter.browsers&&filter.excluded.empty()&&job<=3&&request.source.empty()&&!target&&(wanted==L"Automatic"||wanted==L"Spotify"))sendKey(job==1?VK_MEDIA_PREV_TRACK:job==2?VK_MEDIA_PLAY_PAUSE:VK_MEDIA_NEXT_TRACK,false);
                else mediaErrorUntil=GetTickCount64()+2200;
            }
            drawBar();drawPanel();
            if(again||!mediaJobs.empty())syncTrack();
            else if(job)SetTimer(bar,14,350,nullptr);
        });
    });
}
struct Alert{
    UINT id;long long stamp;Str app,source,title,body;Art logo;
};
vector<Alert> alerts;
int scrollNotices=0;long long seenThrough=0;
bool noticeBusy=false,noticeOpen=false;
Str noticeStatus;
map<Str,long long> readApp;
bool pendingAlert(const Alert& a){
    auto it=readApp.find(a.source);
    return a.stamp>seenThrough&&(it==readApp.end()||a.stamp>it->second);
}
Str badgeKey(const Str& s){
    Str key;for(auto c:s)if(iswalnum(c))key+=towlower(c);
    if(key==L"whatsapproot"||key==L"whatsappdesktop")return L"whatsapp";
    if(key==L"msedge"||key==L"microsoftedge")return L"edge";
    if(key==L"googledrivefs")return L"googledrive";
    if(key==L"cloudflareoneclient")return L"cloudflarewarp";
    if(key==L"googlechrome")return L"chrome";
    if(key==L"discordptb"||key==L"discordcanary")return L"discord";
    return key;
}
int badgeCount(const Str& path,const Str& name,const Str& package={},long long* newest=nullptr){
    if(alerts.empty())return 0;
    auto exe=badgeKey(label(path)),display=badgeKey(name),normalized=lower(path);
    auto same=[&](const Str& s){
        auto key=badgeKey(s);
        return !key.empty()&&key!=L"notification"&&(key==exe||key==display);
    };
    auto matches=[&](const Alert& a){
        if(!pendingAlert(a))return false;
        if(same(a.app))return true;
        if(a.source.empty())return false;
        auto id=lower(a.source);
        if(id==normalized||(!package.empty()&&id==package))return true;
        auto family=id.substr(0,id.find(L'!'));
        if(id.find(L'!')!=Str::npos){
            auto separator=family.rfind(L'_');
            auto app=family.substr(0,separator);
            if(separator!=Str::npos&&normalized.find(L"\\windowsapps\\"+app+L"_")!=Str::npos&&
               normalized.find(family.substr(separator)+L"\\")!=Str::npos)return true;
            if(app==L"openai.codex"&&exe==L"chatgpt")return true;
            if(same(app.substr(app.rfind(L'.')+1)))return true;
        }
        if(exe.size()<3)return false;
        return same(id)||same(id.substr(id.rfind(L'.')+1))||
               (id.ends_with(L".exe")&&same(label(id)));
    };
    return count_if(alerts.begin(),alerts.end(),[&](const Alert& a){
        if(!matches(a))return false;
        if(newest)*newest=max(*newest,a.stamp);
        return true;
    });
}
int dockBadge(const Item& it,long long* newest){
    if(it.kind!=APP||alerts.empty())return 0;
    auto count=badgeCount(it.key.empty()?it.path:it.key,it.name,{},newest);
    if(count||!it.hwnd)return count;
    auto id=lower(packageId(it.hwnd));
    return id.empty()?0:badgeCount(it.path,it.name,id,newest);
}
void paintBadge(Paint& p,float cx,float cy,float d){
    float r=d/2,border=d*.14f;
    p.box(cx-r-border,cy-r-border,d+2*border,d+2*border,r+border,0x19191C,.94f);
    p.box(cx-r,cy-r,d,d,r,0xFF384D);
}
// Only a successful live notification update supplies a previous arrival time.
// Initial loads, reconnects, reads and dismissals only redraw the badges.
int syncDockBadges(long long previousArrival=-1){
    outputs::eachVisible([]{syncDockBadges();});
    int bounced=0;
    bool changed=false;
    bool animate=previousArrival>=0&&plusui::dockAlerts&&motion::enabled&&!plusui::quiet()&&
                 !dockFullscreen&&!movingDock&&!noticeOpen&&!closing;
    for(size_t i=0;i<items.size()&&i<sprites.size();++i){
        auto& it=items[i];if(it.kind!=APP)continue;
        auto& s=sprites[i];
        long long newest=0;
        int n=dockBadge(it,animate?&newest:nullptr);
        if(animate&&newest>previousArrival&&!shelfui::mediaTile(it)){
            attention::notify(s);
            ++bounced;
        }
        if(s.badge==n)continue;
        s.badge=n;s.draw(tileWidth(it),70,[&](Paint& p){paintItem(p,it,s.progress);},dockFactor());
        changed=true;
    }
    if(changed||bounced)comp->Commit();
    return bounced;
}
void markApp(const Str& source){
    if(source.empty())return;
    for(auto& a:alerts)if(a.source==source)readApp[source]=max(readApp[source],a.stamp);
    syncDockBadges();
    drawBar();
}
int unread(){return count_if(alerts.begin(),alerts.end(),pendingAlert);}
void markSeen(){readApp.clear();if(!alerts.empty())seenThrough=max(seenThrough,alerts.front().stamp);syncDockBadges();}
#include "Notices.h"
unsigned syncFailures=0;
void retryNotificationSync(){
    if(test||closing||notifyPaused||!hasIdentity())return;
    SetTimer(bar,100,min(60000u,2000u<<min(syncFailures++,5u)),nullptr);
}
using DisplayMap=map<Str,winrt::Windows::ApplicationModel::AppDisplayInfo>;
Alert readAlert(const notice::UserNotification& n,DisplayMap& displays){
    Alert a{n.Id(),n.CreationTime().time_since_epoch().count()};
    try{auto info=n.AppInfo();if(info){
        a.source=info.AppUserModelId().c_str();
        try{
            auto display=info.DisplayInfo();
            if(display)a.app=display.DisplayName().c_str();
            auto key=a.source.empty()?a.app:a.source;
            displays.emplace(key,display);
        }catch(...){}
    }
    }catch(...){}
    if(a.app.empty())a.app=L"Notification";
    auto notification=n.Notification();
    auto visual=notification?notification.Visual():notice::NotificationVisual{nullptr};
    if(visual)for(auto binding:visual.Bindings()){
        if(!binding)continue;
        for(auto text:binding.GetTextElements()){
            if(!text)continue;
            if(a.title.empty())a.title=text.Text().c_str();
            else if(a.body.empty())a.body=text.Text().c_str();
        }
        if(!a.title.empty())break;
    }
    return a;
}
void removeDismissed(const set<UINT>&);
void onAlertChange(UINT id,bool added){
    if(closing||notifyPaused||!listener||!syncFailures||!id)return;
    try{
        if(listener.GetAccessStatus()!=Access::Allowed)return;
        if(!added){removeDismissed({id});drawBar();drawPanel();return;}
        auto n=listener.GetNotification(id);
        if(!n)return;
        DisplayMap displays;
        auto item=readAlert(n,displays);
        if(any_of(alerts.begin(),alerts.end(),[&](auto& a){return a.id==id&&a.stamp==item.stamp;}))return;
        erase_if(alerts,[&](auto& a){return a.id==id;});
        alerts.insert(alerts.begin(),item);
        if(alerts.size()>200)alerts.resize(200);
        auto previousArrival=lastArrival;
        lastArrival=max(lastArrival,item.stamp);
        noticeStatus=L"Receiving new alerts";
        WritePrivateProfileStringW(L"Layout",L"SyncStatus",noticeStatus.c_str(),settings.c_str());
        if(noticeOpen)markSeen();
        else{
            syncDockBadges(previousArrival);
            if(!fullscreen&&!plusui::quiet()&&opt.banners)banner(item);
        }
        drawBar();drawPanel();
    }catch(...){}
}
void readAlerts(){
    if(test||closing||!notifyEnabled||noticeBusy)return;
    noticeBusy=true;
    // Start and consume the WinRT operation in the listener's apartment.
    // The completion signal never blocks a frame. Decode logos on a worker.
    try{
    auto request=listener.GetNotificationsAsync(notice::NotificationKinds::Toast);
    request.Completed([to=bar,generation=noticeGeneration](auto const& operation,auto){
    post(to,[to,generation,request=operation]{
        if(closing||generation!=noticeGeneration)return;
        vector<Alert> out;Str status;
        DisplayMap displays;
        Str phase=L"Inbox";
        try{
            {
                auto list=request.GetResults();
                phase=L"Items";
                auto count=list.Size();
                for(unsigned i=0;i<count;i++)try{
                    auto n=list.GetAt(i);
                    if(!n)continue;
                    out.push_back(readAlert(n,displays));
                }catch(...){}
                sort(out.begin(),out.end(),[](auto& a,auto& b){return a.stamp>b.stamp;});
            }
        }catch(const winrt::hresult_error& e){
            wchar_t code[16]{};swprintf_s(code,L"0x%08X",unsigned(e.code().value));
            status=phase+L" "+code;
        }catch(...){status=L"Windows listener unavailable";}
        background([to,generation,status,out=std::move(out),displays=std::move(displays)]()mutable{
        static std::mutex logoLock;
        static map<Str,Art> logos;
        lock_guard guard(logoLock);
        if(logos.size()>64)logos.clear();
        for(auto& a:out){
            auto key=a.source.empty()?a.app:a.source;
            if(!logos.contains(key)&&displays.contains(key))logos[key]=logoFor(displays.at(key),a.source);
            if(logos.contains(key))a.logo=logos.at(key);
        }
        post(to,[=]{
            if(generation!=noticeGeneration)return;
            noticeBusy=false;if(!notifyEnabled)return;
            auto previousArrival=lastArrival;
            if(status.empty()&&!out.empty()){
                if(noticesLoaded&&!noticeOpen&&!fullscreen&&!plusui::quiet()&&opt.banners){
                    for(auto it=out.rbegin();it!=out.rend();++it)if(it->stamp>lastArrival){
                        if(bannerQueue.size()==4)bannerQueue.pop_front();
                        bannerQueue.push_back(*it);
                    }
                    if(toast&&!IsWindowVisible(toast))nextToast();
                }
                lastArrival=max(lastArrival,out.front().stamp);
            }
            if(!status.empty()){
                notifyEnabled=false;permission=NoticeAccess::Error;noticeStatus=status;KillTimer(bar,15);
                WritePrivateProfileStringW(L"Layout",L"SyncStatus",status.c_str(),settings.c_str());
                WritePrivateProfileStringW(L"Layout",L"Notify",L"0",settings.c_str());
                retryNotificationSync();drawPanel();return;
            }
            bool wasLoaded=noticesLoaded&&!syncFailures;noticesLoaded=true;syncFailures=0;
            inbox::archive(out);alerts=out;noticeStatus=status;
            if(noticeOpen)markSeen();else syncDockBadges(wasLoaded?previousArrival:-1);
            if(status.empty()&&!wasLoaded)WritePrivateProfileStringW(L"Layout",L"SyncStatus",L"Connected",settings.c_str());
            drawBar();drawPanel();
        });
        });
    });
    });
    }catch(...){
        noticeBusy=false;notifyEnabled=false;permission=NoticeAccess::Error;
        noticeStatus=L"Could not open Windows inbox";KillTimer(bar,15);
        WritePrivateProfileStringW(L"Layout",L"SyncStatus",noticeStatus.c_str(),settings.c_str());
        retryNotificationSync();
    }
}
void connectNotices(bool prompt){
    if(test||closing)return;
    KillTimer(bar,100);
    notifyEnabled=false;
    if(notifyPaused){permission=NoticeAccess::Paused;noticeStatus=L"Sync paused";}
    else if(!hasIdentity()){permission=NoticeAccess::Portable;noticeStatus=L"Register Drift to read Windows alerts";}
    else try{
        listener=Listener::Current();
        auto access=listener.GetAccessStatus();
        if(access==Access::Allowed){
            notifyEnabled=true;permission=NoticeAccess::Ready;noticeStatus.clear();
            if(!changedNotice.value)try{changedNotice=listener.NotificationChanged([to=bar](auto const&,auto const& args){
                try{
                    auto id=args.UserNotificationId();bool added=args.ChangeKind()==notice::UserNotificationChangedKind::Added;
                    post(to,[id,added]{if(syncFailures)onAlertChange(id,added);else if(notifyEnabled)readAlerts();});
                }catch(...){PostMessage(to,NEWS,0,0);}
            });}catch(...){}
            SetTimer(bar,15,changedNotice.value?6000:2500,nullptr);readAlerts();
        }else if(access==Access::Denied){
            permission=NoticeAccess::Denied;noticeStatus=L"Access is off in Windows privacy settings";
        }else if(prompt){
            permission=NoticeAccess::Pending;noticeStatus=L"Waiting for permission";
            askedBefore=true;persist();
            auto approval=listener.RequestAccessAsync();
            approval.Completed([to=bar](auto const&,auto){PostMessage(to,NEWS,1,0);});
        }else{permission=NoticeAccess::Ask;noticeStatus=L"Choose whether to allow Windows sync";}
    }catch(const winrt::hresult_error& e){
        permission=NoticeAccess::Error;noticeStatus=L"Listener error "+to_wstring((unsigned)e.code().value);
    }catch(...){permission=NoticeAccess::Error;noticeStatus=L"Windows listener unavailable";}
    if(permission==NoticeAccess::Error)retryNotificationSync();
    WritePrivateProfileStringW(L"Layout",L"SyncStatus",notifyEnabled?(noticesLoaded&&!syncFailures?L"Connected":L"Reading"):noticeStatus.c_str(),settings.c_str());
    WritePrivateProfileStringW(L"Layout",L"Notify",notifyEnabled?L"1":L"0",settings.c_str());
    drawPanel();
}
void removeDismissed(const set<UINT>& ids){
    auto remaining=alerts;erase_if(remaining,[&](const Alert& a){return ids.contains(a.id);});
    inbox::archive(remaining);alerts=std::move(remaining);
    erase_if(bannerQueue,[&](const Alert& a){return ids.contains(a.id);});
    if(ids.contains(currentToast.id)&&!currentToast.source.empty())nextToast();
    scrollNotices=0;syncDockBadges();
}
void dismissAll(){
    if(dismissingAll||alerts.empty())return;
    // Only dismiss the alerts present at click time. Any new arrival stays.
    set<UINT> ids;for(const auto& a:alerts)ids.insert(a.id);
    if(test){removeDismissed(ids);return;}
    auto generation=++noticeGeneration;
    noticeBusy=dismissingAll=true;noticeStatus.clear();drawPanel();
    post(bar,[generation,ids]{
        if(generation!=noticeGeneration)return;
        set<UINT> done;
        for(auto id:ids)try{
            if(id)listener.RemoveNotification(id);
            done.insert(id);
        }catch(...){}
        noticeBusy=dismissingAll=false;
        removeDismissed(done);
        if(ids.size()!=done.size())noticeStatus=L"Windows couldn't dismiss some notifications";
        drawBar();drawPanel();readAlerts();
    });
}
void dismiss(UINT id){
    if(test)return;
    try{
        if(id&&listener)listener.RemoveNotification(id);removeDismissed({id});
        drawPanel();drawBar();
    }catch(...){noticeStatus=L"Could not dismiss";drawPanel();}
}
bool openSource(Str id){
    if(id.empty()||test)return false;
    if(id==L"drift.demo"){dismiss(0);return true;}
    auto path=L"shell:AppsFolder\\"+id;
    SHELLEXECUTEINFO si{sizeof(si)};si.fMask=SEE_MASK_FLAG_NO_UI;si.lpFile=path.c_str();si.nShow=SW_SHOWNORMAL;
    if(ShellExecuteEx(&si))return true;
    auto name=lower(id);
    for(auto& item:items)if(item.hwnd&&name.find(lower(item.name))!=Str::npos){launch(item);return true;}
    return false;
}

int wifi=-1,bluetooth=-1;
bool radioBusy=false;
Str controlHint,connectedBluetooth;
bool readingBluetooth=false;
void readBluetoothNames(){
    if(test||readingBluetooth)return;
    readingBluetooth=true;
    background([to=bar]{
        namespace bt=winrt::Windows::Devices::Bluetooth;
        using Device=winrt::Windows::Devices::Enumeration::DeviceInformation;
        set<Str> names;
        for(bool le:{false,true})try{
            auto connected=bt::BluetoothConnectionStatus::Connected;
            auto filter=le?bt::BluetoothLEDevice::GetDeviceSelectorFromConnectionStatus(connected):
                bt::BluetoothDevice::GetDeviceSelectorFromConnectionStatus(connected);
            for(auto device:Device::FindAllAsync(filter).get()){
                Str name=device.Name().c_str();
                if(!name.empty())names.insert(name);
            }
        }catch(...){}
        Str detail=names.empty()?L"":*names.begin();
        if(names.size()>1)detail=compact(detail,11)+L" +"+to_wstring(names.size()-1);
        post(to,[detail]{connectedBluetooth=detail;readingBluetooth=false;drawPanel();});
    });
}
void radios(int change=0){
    if(test||radioBusy)return;
    radioBusy=true;
    background([to=bar,change]{
        int w=-1,b=-1;Str msg;
        try{
            auto all=radio::Radio::GetRadiosAsync().get();
            for(auto r:all){
                int k=r.Kind()==radio::RadioKind::WiFi?1:r.Kind()==radio::RadioKind::Bluetooth?2:0;
                if(!k)continue;
                auto& v=k==1?w:b;if(v>=0)continue;
                if(change==k){
                    auto wanted=r.State()==radio::RadioState::On?radio::RadioState::Off:radio::RadioState::On;
                    if(r.SetStateAsync(wanted).get()!=radio::RadioAccessStatus::Allowed)msg=L"Windows denied radio control";
                }
                v=r.State()==radio::RadioState::On?1:r.State()==radio::RadioState::Off?0:2;
            }
        }catch(...){msg=L"Radio access unavailable";}
        post(to,[=]{bool changed=wifi!=w||bluetooth!=b;wifi=w;bluetooth=b;radioBusy=false;
            if(changed)drawBar();
            if(change||!msg.empty())controlHint=msg;
            if(change==2)readBluetoothNames();
            if(changed||change||!msg.empty())drawPanel();});
    });
}
void toggleRadio(int id){
    if(test||radioBusy)return;
    try{
        auto approval=radio::Radio::RequestAccessAsync();
        approval.Completed([to=bar,id](auto const& op,auto){
            bool ok=false;try{ok=op.GetResults()==radio::RadioAccessStatus::Allowed;}catch(...){}
            post(to,[=]{if(ok)radios(id);else{controlHint=L"Windows denied radio access";drawPanel();}});
        });
    }catch(...){controlHint=L"Radio control unavailable";drawPanel();}
}
struct BatteryInfo{int level=-1,mode=-1;bool plugged=false;Str left;};
BatteryInfo battery;
Str powerStatus;
const GUID modes[]={{0x961cc777,0x2547,0x4f9d,{0x81,0x74,0x7d,0x86,0x18,0x1b,0x8a,0x7a}},
    {},{0xded574b5,0x45a0,0x4f42,{0x87,0x37,0x46,0x34,0x5c,0x09,0xc2,0x38}}};
const wchar_t* modeNames[]={L"Best power efficiency",L"Balanced",L"Best performance"};
Str remaining(DWORD seconds){
    if(seconds==DWORD(-1)||seconds==0)return L"Estimate unavailable";
    int minutes=max(1ul,seconds/60);return (minutes>=60?to_wstring(minutes/60)+L"h ":L"")+to_wstring(minutes%60)+L"m left";
}
void powerInfo(int request=-1){
    SYSTEM_POWER_STATUS s{};
    if(!GetSystemPowerStatus(&s))return;
    battery.level=s.BatteryLifePercent<=100&&!(s.BatteryFlag&128)?s.BatteryLifePercent:-1;
    battery.plugged=s.ACLineStatus==1||battery.level<0;
    battery.left=battery.plugged?(s.BatteryFlag&8?L"Charging":L"Plugged in"):remaining(s.BatteryLifeTime);
    static HMODULE lib=LoadLibraryExW(L"powrprof.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    using Get=DWORD(WINAPI*)(GUID*);using Set=DWORD(WINAPI*)(const GUID*);
    auto get=(Get)GetProcAddress(lib,battery.plugged?"PowerGetUserConfiguredACPowerMode":"PowerGetUserConfiguredDCPowerMode");
    auto set=(Set)GetProcAddress(lib,battery.plugged?"PowerSetUserConfiguredACPowerMode":"PowerSetUserConfiguredDCPowerMode");
    if(request>=0&&request<3&&!test){
        if(!set||set(&modes[request])!=0)powerStatus=L"Windows could not change the mode";
        else powerStatus=L"Power preference saved";
    }
    GUID current{};battery.mode=-1;
    if(get&&get(&current)==0)for(int i=0;i<3;i++)if(current==modes[i])battery.mode=i;
}
bool binBusy=false;
void refreshBin(){
    if(test||binBusy||closing)return;
    binBusy=true;
    background([to=bar]{
        SHQUERYRBINFO data{sizeof(data)};
        bool ok=SUCCEEDED(SHQueryRecycleBinW(nullptr,&data));bool full=data.i64NumItems>0;
        post(to,[=]{
            binBusy=false;
            if(ok&&full!=binFull){
                binFull=full;
                outputs::eachVisible([]{
                    if(!sprites.empty()&&items.back().kind==BIN){sprites.back().draw(64,64,[](Paint& p){paintItem(p,items.back());},dockFactor());comp->Commit();}
                });
                if(!sprites.empty()&&items.back().kind==BIN){sprites.back().draw(64,64,[&](Paint& p){paintItem(p,items.back());},dockFactor());comp->Commit();}
            }
        });
    });
}
#include "Tray.h"
#include "Network.h"
