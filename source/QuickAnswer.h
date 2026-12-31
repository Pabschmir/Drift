#pragma once
struct WebAnswer{Str title,body,url;};
WebAnswer card;
bool previewPending=false;
atomic_bool lookupBusy=false;
bool question(Str s){
    if(s.size()<4||s.size()>144||s.find_first_of(L"\\/.:@#=%*|\"<>")!=Str::npos)return false;
    s=lower(s);
    if(s.find(L' ')==Str::npos||s.starts_with(L"what is my ")||s.find(L"password")!=Str::npos||
        s.find(L"secret")!=Str::npos||s.find(L"api key")!=Str::npos)return false;
    for(auto prefix:{L"who ",L"what ",L"when ",L"why ",L"where ",L"how ",L"which ",L"define ",L"tell me about "})
        if(s.starts_with(prefix))return true;
    for(auto suffix:{L" actors",L" cast",L" meaning",L" definition",L" population",L" director",L" author",L" release date",L" capital",L"?"})
        if(s.ends_with(suffix))return true;
    return false;
}
WebAnswer lookup(Str s){
    auto data=JObject::Parse(utf16(getJsonBytes(L"en.wikipedia.org",
        L"/w/api.php?action=query&format=json&generator=search&gsrsearch="+::encoded(s)+
        L"&gsrlimit=1&prop=extracts&explaintext=1&exchars=2400&formatversion=2")));
    auto page=data.GetNamedObject(L"query").GetNamedArray(L"pages").GetObjectAt(0);
    Str title=page.GetNamedString(L"title").c_str(),body=page.GetNamedString(L"extract").c_str();
    if(title.empty()||body.empty())return {};
    auto key=lower(s);
    if(key.ends_with(L" actors")||key.ends_with(L" cast")){
        auto folded=lower(body);
        for(auto marker:{L" played ",L" stars ",L" starring ",L" portrays ",L" as "}){
            auto mark=folded.find(marker);
            if(mark==Str::npos)continue;
            auto start=body.rfind(L". ",mark),line=body.rfind(L'\n',mark);
            size_t offset=max(start==Str::npos?0:start+2,line==Str::npos?0:line+1);
            body.erase(0,offset);break;
        }
    }
    auto end=body.find(L"\n==");if(end!=Str::npos)body.resize(end);
    return {title,compact(body,490),L"https://en.wikipedia.org/?curid="+to_wstring(int(page.GetNamedNumber(L"pageid")))};
}
map<Str,pair<ULONGLONG,WebAnswer>> cache;
void previewSearch(){
    if(health::blockLookups||(!online()&&!unified::maySuggest())||test||!opt.webPreview||filesOnly()||!answer.empty()||!destination.empty()||term().size()<3||term().size()>144)return;
    if(!online()&&(localIntent()||!question(term())))return;

    Str key=lower(term());
    if(auto it=cache.find(key);it!=cache.end()&&it->second.first>GetTickCount64()){
        card=it->second.second;return;
    }
    previewPending=true;
    SetTimer(pop,97,550,nullptr);
}
void fetchPreview(){
    KillTimer(pop,97);
    if(health::blockLookups||!opt.webPreview||(!online()&&!unified::maySuggest())){clearCard();return;}
    if(!previewPending||panel!=START_APPS||resultsView::active)return;
    if(lookupBusy.exchange(true)){SetTimer(pop,97,300,nullptr);return;}
    background([s=term(),to=bar,token=revision.load()]{
        WebAnswer value;
        try{if(token==revision)value=lookup(s);}catch(...){}
        lookupBusy=false;
        post(to,[token,s,value]{
            if(token!=revision||panel!=START_APPS)return;
            previewPending=false;card=value;
            if(!value.url.empty()){
                if(cache.size()>=24)cache.erase(cache.begin());
                cache[lower(s)]={GetTickCount64()+300000,value};
            }
            drawPanel();
        });
    });
}
bool hasCard(){return previewPending||!card.url.empty();}
void paintCard(Paint& p,int y){
    if(!hasCard())return;
    int w=width();
    p.box(16,y,w-32,115,12,white,.065f);
    p.glyph(0xE774,38,y+20,14,dim);
    p.text(L"Wikipedia",54,y+6,105,27,12,dim);
    if(previewPending){p.text(L"Looking up a preview…",30,y+37,w-60,38,14,dim);return;}
    p.glyph(0xE8A7,w-39,y+20,13,dim);
    p.text(compact(card.title,(w-62)/9),30,y+31,w-60,23,15,white,false,true);
    Str rest=card.body;
    for(int line=0;line<3&&!rest.empty();line++){
        int n=min(int(rest.size()),(w-62)/6);
        while(n>4&&textWidth(rest.substr(0,n),13)>w-62)n-=3;
        if(n<int(rest.size())){
            auto space=rest.rfind(L' ',n);
            if(space!=Str::npos&&space>size_t(n/2))n=int(space);
        }
        p.text(line==2?compact(rest,n):rest.substr(0,n),30,y+54+18*line,w-60,18,13,white);
        rest.erase(0,n);rest.erase(0,rest.find_first_not_of(L' '));
    }
}
