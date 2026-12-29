#pragma once
namespace lyrics {
using Lines=vector<pair<double,Str>>;
Lines lines;
Str key,status;
bool expanded=false,detached=false;
int browseAt=-1;
ULONGLONG resumeAt=0;
unsigned generation=0;
Str current(){return track.source+L"\n"+track.artist+L"\n"+track.title;}
Lines parse(Str body){
    if(!body.empty()&&body.front()==0xFEFF)body.erase(0,1);
    wistringstream in(body);Str s;Lines out;double offset=0;
    while(getline(in,s)&&out.size()<4000){
        if(!s.empty()&&s.back()==L'\r')s.pop_back();
        if(s.starts_with(L"[offset:")){offset=_wtoi(s.c_str()+8)*.001;continue;}
        size_t i=0;vector<double> stamps;
        while(i<s.size()&&s[i]=='['&&stamps.size()<32){
            int m=0,n=0;double sec=0;
            if(swscanf(s.c_str()+i,L"[%d:%lf]%n",&m,&sec,&n)!=2||!n||m<0||m>1440||!(sec>=0&&sec<60))break;
            stamps.push_back(m*60.+sec);i+=n;
        }
        for(double stamp:stamps)out.emplace_back(stamp,s.substr(i,400));
    }
    for(auto& row:out)row.first-=offset;
    stable_sort(out.begin(),out.end(),[](auto& a,auto& b){return a.first<b.first;});
    return out;
}
int indexAt(double elapsed){
    return int(upper_bound(lines.begin(),lines.end(),elapsed,[](double t,auto& l){return t<l.first;})-lines.begin())-1;
}
int shift=0;
Str timingKey(){
    uint64_t hash=14695981039346656037ull;
    for(auto c:key)hash=(hash^c)*1099511628211ull;
    return to_wstring(hash);
}
double clockTime(){return track.elapsed()+shift*.25;}
Str tidy(Str s){
    auto a=s.find_first_not_of(L" \t\r\n");
    return a==Str::npos?Str{}:s.substr(a,s.find_last_not_of(L" \t\r\n")-a+1);
}
Str primary(Str s){
    s=lower(s);
    for(auto sep:{L" feat.",L" feat ",L" ft.",L" ft ",L" featuring ",L" & ",L", ",L"; ",L" x ",L" - topic"})
        if(auto i=s.find(sep);i!=Str::npos)s.resize(i);
    return tidy(s);
}
Str cleanTitle(Str s){
    s=lower(s);
    for(auto tag:{L"feat",L"ft.",L"with ",L"official",L"lyrics",L"lyric video",L"audio",L"music video",L"visualizer",L"remaster",L"hd",L"4k"})
        for(auto prefix:{L" (",L" [",L" - ",L" | "})
            if(auto i=s.find(Str(prefix)+tag);i!=Str::npos){
                auto end=s.find_first_of(L")]",i);
                s.erase(i,end==Str::npos?end:end-i+1);
            }
    for(auto sep:{L" feat. ",L" ft. ",L" featuring "})
        if(auto i=s.find(sep);i!=Str::npos)s.resize(i);
    if(auto i=s.rfind(L" - ");i!=Str::npos&&s.find(L"remaster",i)!=Str::npos)s.resize(i);
    return tidy(s);
}
Str norm(Str s){
    s=lower(s);
    erase_if(s,[](auto c){return iswspace(c)||wcschr(L"-.!?,:;/()[]'’\"–—_&",c);});
    return s;
}
struct Query{
    Str title,artist;double duration;
    int score(Str name,Str who,double length)const{
        auto a=norm(primary(artist)),b=norm(cleanTitle(title));
        if(a.empty()||b.empty()||norm(primary(who))!=a||norm(cleanTitle(name))!=b)return -1;
        double diff=duration>0&&length>0?abs(length-duration):5;
        if(diff>12)return -1;
        return 200-int(diff*10)+(norm(title)==norm(name)?8:0)+(norm(artist)==norm(who)?5:0);
    }
};
Query metadata(){
    Query q{track.title,track.artist,track.duration};
    for(auto sep:{L" - ",L" – ",L" — "}){
        auto i=q.title.find(sep);if(i==Str::npos||!i)continue;
        auto artist=tidy(q.title.substr(0,i));
        if(q.artist.empty()||norm(primary(artist))==norm(primary(q.artist))||
           (track.youtube&&lower(q.title).find(L"official")!=Str::npos)){
            q.artist=artist;q.title=tidy(q.title.substr(i+3));
        }
        break;
    }
    auto a=lower(q.artist),t=lower(q.title);
    if(track.youtube&&a.find(L" - topic")==Str::npos&&!a.ends_with(L"vevo")&&
       t.find(L"official")==Str::npos&&t.find(L"lyric")==Str::npos&&q.title==track.title)q.artist.clear();
    if(lower(q.artist).ends_with(L"vevo"))q.artist.resize(q.artist.size()-4);
    return q;
}
void ensure(const Query* manual=nullptr){
    if(!manual&&key==current())return;
    key=current();browseAt=-1;lines.clear();++generation;
    shift=test?0:clamp(int(GetPrivateProfileIntW(L"LyricTiming",timingKey().c_str(),0,settings.c_str())),-120,120);
    status=track.title.empty()?L"Play a track to see lyrics":L"Choose a synced .lrc file";
    if(test||!plusui::onlineLyrics||track.title.empty())return;
    auto q=manual?*manual:metadata();
    if(q.artist.empty()||q.title.empty())return;
    status=L"Looking up synced lyrics…";
    background([to=bar,id=generation,q]{
        Lines found;int best=-1;bool contacted=false;
        auto search=[](Str t,Str a){return L"/api/search?track_name="+encoded(t)+L"&artist_name="+encoded(a);};
        auto t=cleanTitle(q.title),a=primary(q.artist);
        vector<Str> paths{search(q.title,q.artist)};
        if(search(t,a)!=paths.front())paths.push_back(search(t,a));
        paths.push_back(L"/api/search?track_name="+encoded(t));
        for(auto& path:paths){
            try{
                auto results=winrt::Windows::Data::Json::JsonArray::Parse(utf16(getJsonBytes(L"lrclib.net",path,2097152)));
                contacted=true;
                for(auto r:results)try{
                    auto o=r.GetObject();
                    auto rank=q.score(o.GetNamedString(L"trackName").c_str(),o.GetNamedString(L"artistName").c_str(),o.GetNamedNumber(L"duration",0.));
                    if(rank<=best)continue;
                    auto data=parse(o.GetNamedString(L"syncedLyrics").c_str());
                    if(!data.empty()){best=rank;found=std::move(data);}
                }catch(...){continue;} // A null syncedLyrics field is common.
                if(best>=190)break;
            }catch(...){break;}
        }
        post(to,[id,contacted,found=std::move(found)]{
            if(id!=generation)return;
            lines=found;status=contacted?L"No synced version found":L"Couldn’t reach LRCLIB";
            drawPanel();drawBar();
        });
    });
}
void load(){
    auto forTrack=current();
    auto path=chooseFile(L"Open synced lyrics",L"Timed lyrics\0*.lrc\0\0");
    if(path.empty())return;
    if(current()!=forTrack){utility::tell(L"Track changed. Choose lyrics for the new track.");return;}
    auto data=parse(utf16(localBytes(path,1024*1024)));
    if(data.empty()){utility::tell(L"No timed lines found. Use UTF-8 LRC with [mm:ss.xx] timestamps.");return;}
    key=current();browseAt=-1;++generation;lines=std::move(data);
}
Str line(){
    ensure();int i=indexAt(clockTime());
    return i<0||lines[i].second.empty()?track.title:lines[i].second;
}
int centerLine(){
    if(browseAt>=0&&GetTickCount64()<resumeAt)return browseAt;
    browseAt=-1;return indexAt(clockTime());
}
void scroll(int delta){
    if(lines.empty())return;
    browseAt=clamp(centerLine()+delta,0,int(lines.size())-1);
    resumeAt=GetTickCount64()+4500;
}
// Measure the same wrapped lines for painting and hit testing.
int rows(Paint* p,float top,int w,int h,int hit=-1){
    int active=indexAt(clockTime()),focus=max(0,centerLine());
    float size=clamp(w*.054f,18.f,32.f);
    float lo=43,hi=h-50,mid=(hi+lo)/2;
    using Layout=Ptr<IDWriteTextLayout>;
    static map<pair<int,Str>,pair<Layout,float>> cache;
    if(cache.size()>120)cache.clear();
    auto measure=[&](int n){
        Str s=lines[n].second;if(s.empty())s=L"•   •   •";
        auto& row=cache[{w,s}];
        if(!row.first){
            Ptr<IDWriteTextFormat> f;
            check(dw->CreateTextFormat(style13::face(),style13::fonts(),DWRITE_FONT_WEIGHT_BOLD,DWRITE_FONT_STYLE_NORMAL,
                DWRITE_FONT_STRETCH_NORMAL,size,L"en-US",&f));
            check(dw->CreateTextLayout(s.c_str(),UINT32(s.size()),f.Get(),w-58,4096,&row.first));
            DWRITE_TEXT_METRICS m{};row.first->GetMetrics(&m);row.second=m.height+15;
        }
        return row;
    };
    float height=measure(focus).second;
    float y=mid-min(height,hi-lo)/2;
    if(motion::enabled&&track.playing&&focus==active&&active>0&&browseAt<0)
        y+=(height+measure(active-1).second)*.5f*powf(clamp(1.f-float(clockTime()-lines[active].first)/.30f,0.f,1.f),3);
    int first=focus;
    while(first>0&&y>lo)y-=measure(--first).second;
    if(p)p->dc->PushAxisAlignedClip({15,top+lo,w-15.f,top+hi},D2D1_ANTIALIAS_MODE_ALIASED);
    for(int n=first;n<int(lines.size())&&y<hi;n++){
        auto [layout,dy]=measure(n);
        if(!p&&hit>=lo&&hit<hi&&hit>=y&&hit<y+dy)return n;
        if(p){
            float opacity=n==active?1.f:clamp(.77f-abs(y+dy*.5f-mid)/(hi-lo),.24f,.68f);
            if(n==active)p->box(17,top+y+10,3,dy-20,1.5f,accent);
            p->dc->DrawTextLayout({29,top+y+7},layout.Get(),p->ink(white,opacity));
        }
        y+=dy;
    }
    if(p)p->dc->PopAxisAlignedClip();
    return -1;
}
Str askForSong(Str text);
void click(int x,int y,int w,int h){
    if(key!=current())return;
    if(y<42){
        if(x>=w-131&&x<w-49)load();
        else if(plusui::onlineLyrics&&x>=w-172&&x<w-131){key.clear();ensure();}
        return;
    }
    if(lines.empty()){
        if(plusui::onlineLyrics&&!track.title.empty()&&abs(y-h/2-40)<20){
            auto before=current();
            auto q=metadata();
            auto text=askForSong(q.artist+L" - "+q.title);
            auto split=text.find(L" - ");
            if(text.empty()||current()!=before)return;
            if(!split||split==Str::npos||split+3>=text.size()){utility::tell(L"Enter Artist - Song title");return;}
            Query overrideSong{tidy(text.substr(split+3)),tidy(text.substr(0,split)),0};
            ensure(&overrideSong);
        }
        return;
    }
    if(y>=h-50){
        if(x<w-175){browseAt=-1;return;}
        if(x>w-24)return;
        shift=clamp(x<w-132?shift-1:x>=w-65?shift+1:0,-120,120);
        if(!test)WritePrivateProfileStringW(L"LyricTiming",timingKey().c_str(),shift?to_wstring(shift).c_str():nullptr,settings.c_str());
        return;
    }
    if(!track.enabled[7]||track.duration<=0)return;
    int n=rows(nullptr,0,w,h,y);if(n<0)return;
    double t=clamp(lines[n].first-shift*.25,0.,track.duration);
    track.seek(t);browseAt=-1;syncTrack(7,t/track.duration);
}
void paint(Paint& p,float top,bool standalone,int w=344,int h=246){
    ensure();
    if(standalone)p.glass(1,1,w-2,h-2,16,.94f);
    p.box(9,top+4,w-18,h-14,15,track.tint,p.light?.10f:.15f);
    p.glyph(0xE720,30,top+25,14,accent);
    p.text(standalone?track.title:L"Lyrics",47,top+9,w-220,30,13,white,false,true);
    if(plusui::onlineLyrics)p.glyph(0xE72C,w-151,top+25,13,dim);
    p.box(w-131,top+12,80,26,13,white,.09f);
    p.text(L"Open LRC",w-131,top+10,80,30,12,white,true,true);
    if(!standalone)p.glyph(0xE8A7,w-31,top+24,15,white);
    if(lines.empty()){
        p.text(status,12,top+h/2-21,w-24,38,15,white,true,true);
        if(plusui::onlineLyrics&&!track.title.empty()){
            p.box(w/2-84,top+h/2+24,168,32,16,white,.1f);
            p.text(L"Search by artist & title",w/2-84,top+h/2+24,168,32,13,accent,true,true);
        }else if(!plusui::onlineLyrics)p.text(L"Online lookup in Settings → Media",12,top+h/2+18,w-24,28,12,dim,true);
        return;
    }
    rows(&p,top,w,h);
    float y=top+h-32;
    p.text(browseAt>=0?L"Back to live":L"Lyrics timing",27,y-14,w-208,28,12,browseAt>=0?accent:dim,false,true);
    p.box(w-172,y-14,146,28,14,white,.09f);
    p.glyph(0xE738,w-150,y,11,white);
    wchar_t label[32]{};swprintf(label,32,shift?L"%+.2f s":L"0.00 s",shift*.25);
    p.text(label,w-133,y-14,68,28,12,shift?accent:white,true,true);
    p.glyph(0xE710,w-47,y,11,white);
    if(standalone)p.glyph(0xE784,w-13,top+h-14,10,dim);
}
}
