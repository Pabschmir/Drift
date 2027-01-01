#pragma once
namespace studio {
int height(PanelType t){
    return t==SHELFVIEW?354:t==FOCUSVIEW?244:t==GAMEVIEW?290:t==VISUALVIEW?240:374;
}
struct Session {
    int length=1500,remaining=1500,completed=0;
    ULONGLONG due=0;
    bool rest=false,started=false;
    int left()const{
        auto now=GetTickCount64();
        return !due?remaining:due<=now?0:int((due-now+999)/1000);
    }
} session;
void schedule(){
    session.due=GetTickCount64()+session.remaining*1000ULL;
    session.started=true;plusui::focusing=!session.rest;
    if(!test)SetTimer(bar,117,500,nullptr);
}
void prepare(int seconds){
    if(!test)KillTimer(bar,117);
    plusui::focusing=false;session.due=0;session.started=false;
    session.rest=seconds<0;session.length=session.remaining=abs(seconds);
}
void startFocus(int seconds){prepare(seconds);schedule();}
void finishFocus(){
    if(!session.due||session.left())return;
    if(!session.rest)++session.completed;
    prepare(session.rest?1500:session.length>=3000?-600:-300);
    if((!test||appearance::auditChimes)&&!plusui::quiet()&&!plusui::gaming())appearance::chime(studioPrefs::voices[studioPrefs::Focus]);
    if(!test&&!plusui::gaming())floating::open(FOCUSVIEW);
}

int category=0;
vector<Str> visibleFiles(){
    vector<Str> files;
    for(auto& path:plusui::stash){
        auto ext=lower(PathFindExtensionW(path.c_str()));
        int kind=ext==L".png"||ext==L".jpg"||ext==L".jpeg"||ext==L".webp"||ext==L".bmp"||ext==L".gif"?1:
            !launcher::resultsView::videoMime(path).empty()?2:3;
        if(!category||kind==category)files.push_back(path);
    }
    return files;
}
void collect(Str path){
    auto& list=plusui::stash;
    if(path.empty()||any_of(list.begin(),list.end(),[&](auto& f){return !_wcsicmp(path.c_str(),f.c_str());}))return;
    plusui::toggleStash(path);category=0;
}
void drop(HDROP files){
    UINT n=DragQueryFileW(files,0xffffffff,nullptr,0);
    for(UINT i=0;i<n&&plusui::stash.size()<80;i++){
        Str path(DragQueryFileW(files,i,nullptr,0)+1,0);
        path.resize(DragQueryFileW(files,i,path.data(),UINT(path.size())));
        collect(path);
    }
    DragFinish(files);
}
void fileClick(HWND w,Str path,int x){
    if(x>=293){plusui::toggleStash(path);return;}
    if(x>=250){picker::copy(path);return;}
    POINT pt;GetCursorPos(&pt);ScreenToClient(w,&pt);
    if(!DragDetect(w,pt)){launcher::revealPath(path);return;}
    Ptr<IShellItem> item;Ptr<IDataObject> data;DWORD effect=0;
    if(SUCCEEDED(SHCreateItemFromParsingName(path.c_str(),nullptr,IID_PPV_ARGS(&item)))&&
       SUCCEEDED(item->BindToHandler(nullptr,BHID_DataObject,IID_PPV_ARGS(&data))))
        SHDoDragDrop(w,data.Get(),nullptr,DROPEFFECT_COPY,&effect);
}

Ptr<AudioPeak> meter;
Ptr<IMMDevice> endpoint;
float history[48]{};
bool lines=false;
ULONGLONG refreshed=0;
void releaseMeter(){meter.Reset();endpoint.Reset();fill_n(history,48,0.f);}
void tick(PanelType t,bool initial=false){
    if(t==GAMEVIEW)samplePC(true);
    if(t==DEVICEVIEW&&(initial||GetTickCount64()-refreshed>=15000)){
        refreshed=GetTickCount64();enumeratePorts();localData(true);readBluetoothNames();
    }
    if(t!=VISUALVIEW)return;
    if(initial)syncTrack();
    if(endpoint.Get()!=output.Get()){
        releaseMeter();endpoint=output;
        if(endpoint)endpoint->Activate(peakId,CLSCTX_ALL,nullptr,(void**)meter.GetAddressOf());
    }
    float value=0;
    if(meter&&FAILED(meter->GetPeakValue(&value)))releaseMeter();
    std::move(history+1,history+48,history);
    history[47]=sqrtf(clamp(value,0.f,1.f));
}
void paint(Paint& p,PanelType t,int& scroll){
    p.glass(1,1,342,height(t)-2,17,.94f);
    auto button=[&](Str label,int x,int y,int w,bool active=false){
        p.box(x,y,w,32,10,active?accent:white,active?.21f:.075f);
        p.text(label,x+3,y,w-6,32,12,active?accent:white,true,true);
    };
    auto rail=[&](int x,int y,int w,float value){
        p.box(x,y,w,5,2.5f,white,.13f);
        if(value>0)p.box(x,y,max(4.f,w*value),5,2.5f,accent);
    };
    if(t==SHELFVIEW){
        auto files=visibleFiles();scroll=clamp(scroll,0,max(0,int(files.size())-5));
        PCWSTR names[]={L"All",L"Images",L"Video",L"Other"};
        for(int i=0;i<4;i++)button(names[i],14+i*80,14,76,i==category);
        if(files.empty()){
            p.glyph(0xE8B7,172,135,34,accent);
            p.text(category?L"No matching files":L"Drop files here",15,166,314,28,16,white,true,true);
            p.text(L"Files stay in their original folders",15,195,314,24,12,dim,true);
        }
        for(int i=0;i<5&&i+scroll<int(files.size());i++){
            auto& path=files[i+scroll];int y=53+i*45;
            p.box(14,y,316,42,9,white,.04f);
            p.text(compact(PathFindFileNameW(path.c_str()),31),25,y+2,222,20,13,white,false,true);
            p.text(compact(fs::path(path).parent_path().wstring(),36),25,y+21,222,18,11,dim);
            p.glyph(0xe8c8,272,y+21,14,dim);p.glyph(0xe711,310,y+21,11,dim);
        }
        p.text(to_wstring(files.size())+L"  ·  Drag to copy or click to reveal",16,276,312,26,11,dim,true);
        button(L"+  Add file",14,305,155,true);button(L"Search shelf",175,305,155);
    }else if(t==FOCUSVIEW){
        int n=session.left();
        Str time=to_wstring(n/60)+L":"+(n%60<10?L"0":L"")+to_wstring(n%60);
        p.text((session.rest?Str(L"Break"):Str(L"Focus"))+L"    ·    "+to_wstring(session.completed)+L" completed",12,11,320,24,13,accent,true,true);
        p.text(time,12,33,320,64,46,white,true,true);
        rail(24,105,296,1-float(n)/session.length);
        p.text(plusui::focusing?L"Drift banners and bounces paused":session.rest?L"Take a moment away from the screen":L"Notifications quiet during focus",10,115,324,26,12,dim,true);
        button(L"25 min",14,151,100,!session.rest&&session.length==1500);
        button(L"50 min",122,151,100,!session.rest&&session.length==3000);
        button(L"Break",230,151,100,session.rest);
        button(session.due?L"Pause":session.started?L"Resume":session.rest?L"Start break":L"Start focus",14,195,208,true);
        button(L"Reset",230,195,100);
    }else if(t==GAMEVIEW){
        Str title=plusui::gaming()?L"Gaming mode active":L"Gaming mode idle";
        for(auto& item:items)if(!item.windows.empty()&&gameApp(item.path)){title=item.name;break;}
        p.glyph(0xe7fc,34,30,21,accent);p.text(compact(title,32),56,12,268,36,16,white,false,true);
        int load[]={stats.cpu,stats.gpuLoad,stats.ram,stats.storage};
        PCWSTR labels[]={L"CPU",L"GPU",L"Memory",L"Drive used"};
        for(int i=0;i<4;i++){
            int x=14+i%2*162,y=57+i/2*60;
            p.box(x,y,154,54,11,white,.055f);p.text(labels[i],x+10,y+3,72,30,12,dim);
            p.text(load[i]<0?L"—":to_wstring(load[i])+L"%",x+84,y+3,59,30,15,white,false,true,false,true);
            rail(x+11,y+37,132,clamp(load[i]*.01f,0.f,1.f));
        }
        button(L"Fullscreen mode",14,192,154,plusui::game);button(L"Crosshair",176,192,154,crosshair::active);
        button(L"Volume mixer",14,235,154);button(L"Crosshair settings",176,235,154);
    }else if(t==VISUALVIEW){
        p.text(track.title.empty()?L"System audio":compact(track.title,32),19,12,266,25,15,white,false,true);
        p.text(meter?compact(portName(0),40):L"Waiting for audio output",19,37,277,21,12,dim);
        p.glyph(0xe9d9,309,35,18,accent);
        p.box(14,67,316,101,12,white,.045f);
        for(int i=0;i<48;i++){
            float x=29+i*6.f,h=history[i]*41;
            if(lines){
                if(i)p.dc->DrawLine({x-6,157-history[i-1]*80},{x,157-history[i]*80},p.ink(accent,.9f),2);
            }else p.box(x,116-h,4,3+2*h,2,accent,.36f+.64f*i/47);
        }
        for(int i=1;i<=3;i++){
            int x=172+(i-2)*66;
            if(i==2)p.box(x-23,178,46,46,23,accent,.22f);
            p.glyph(i==1?0xe892:i==3?0xe893:track.playing?0xe769:0xe768,x,201,18,track.enabled[i]?white:dim);
        }
    }else{
        for(int i=0;i<2;i++){
            int y=14+i*58;
            p.box(14,y,316,52,11,white,.06f);p.glyph(i?0xe720:0xe767,37,y+26,17,accent);
            p.text(i?L"Microphone":L"Output",59,y+3,240,19,11,dim);
            p.text(compact(portName(i),34),59,y+21,236,24,13,white,false,true);
            p.glyph(0xe70d,308,y+26,12,dim);
        }
        p.text(L"Batteries",19,132,200,26,13,white,false,true);p.glyph(0xe72c,307,145,14,dim);
        scroll=clamp(scroll,0,max(0,int(accessories.size())-4));
        if(accessories.empty())p.text(L"No battery levels reported",18,204,308,28,13,dim,true);
        for(int i=0;i<4&&i+scroll<int(accessories.size());i++){
            int y=161+39*i;auto& r=accessories[i+scroll];
            p.text(compact(r.name,24),20,y,174,20,13,white,false,true);
            p.text(r.direct?L"Built-in":L"External",20,y+18,174,16,11,dim);
            p.text(r.value,195,y,128,36,12,accent,false,true,false,true);
        }
        button(L"Bluetooth",14,326,154);button(L"Battery settings",176,326,154);
    }
}
void click(HWND w,PanelType t,int& scroll,int x,int y){
    if(x<14||x>=330)return;
    if(t==SHELFVIEW){
        if(y>=14&&y<46){category=(x-14)/80;scroll=0;}
        else if(y>=305&&y<337){
            if(x<170){collect(chooseFile(L"Add to shelf",L"Files\0*.*\0\0"));scroll=0;}
            else plusui::openHub(L">stash ");
        }else if(y>=53&&y<278){
            auto files=visibleFiles();int i=scroll+(y-53)/45;
            if(i<int(files.size()))fileClick(w,files[i],x);
        }
    }else if(t==FOCUSVIEW){
        if(y>=151&&y<183)prepare(x<118?1500:x<226?3000:-300);
        if(y>=195&&y<227){
            if(x>=226)prepare(session.rest?-session.length:session.length);
            else if(session.due){
                session.remaining=session.left();session.due=0;KillTimer(bar,117);plusui::focusing=false;
            }else schedule();
        }
    }else if(t==GAMEVIEW){
        if(y>=192&&y<224){if(x<172)plusui::toggleGame();else crosshair::toggle();}
        if(y>=235&&y<267)showPanel(x<172?MIX:RETICLE);
    }else if(t==VISUALVIEW){
        if((x>283&&y<61)||(y>=67&&y<168))lines=!lines;
        else if(y>=178&&y<=224&&x>=73&&x<271){
            int id=(x-73)/66+1;if(track.enabled[id])syncTrack(id);
        }
    }else if(t==DEVICEVIEW){
        if(y>=14&&y<124){
            int flow=(y-14)/58;enumeratePorts();auto list=ports[flow];vector<Str> names;
            for(auto& port:list)names.push_back(port.name);
            if(names.empty()){showPanel(MIX);return;}
            int i=choose(names,portName(flow));
            if(i>=0&&i<int(list.size())){
                if(setDefaultPort(flow,list[i].id)){if(!flow)bindOutput();enumeratePorts();drawBar();}
                else showPanel(MIX);
            }
        }else if(y>=129&&y<161)tick(t,true);
        else if(y>=326&&y<358){if(x<172)showPanel(BT_LIST);else openPrefs(8);}
    }
}
}
