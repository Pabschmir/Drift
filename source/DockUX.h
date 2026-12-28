#pragma once
// Pure layout and selection rules, also used by the host-independent tests.
namespace shelfui {
inline constexpr int maxPins=48;
inline float fitDock(float requested,int width,int pixels,float scale){
    return pixels>0&&width>0?min(requested,float(pixels)/(width*scale)):requested;
}
// Keep old pin and folder sections intact. Only their presentation order is mixed.
struct Order{
    static constexpr int folder=100,divider=200,limit=220;
    vector<int> ids;
    void reconcile(int pins,int groups){
        vector<int> result;
        auto add=[&](int id){
            if(find(result.begin(),result.end(),id)==result.end())result.push_back(id);
        };
        for(int id:ids)if((id>=0&&id<pins)||(id>=folder&&id<folder+groups)||(id>=divider&&id<limit))add(id);
        for(int i=0;i<pins;i++)add(i);
        for(int i=0;i<groups;i++)add(folder+i);
        ids=std::move(result);
    }
    void remove(int id){
        erase(ids,id);
        if(id<divider)for(int& other:ids)if(other>id&&other<(id<folder?folder:divider))--other;
    }
    int index(int id)const{return int(find(ids.begin(),ids.end(),id)-ids.begin());}
    void place(int id,int at){
        erase(ids,id);
        ids.insert(ids.begin()+clamp(at,0,int(ids.size())),id);
    }
    bool separate(int at){
        for(int id=divider;id<limit;++id)if(index(id)==int(ids.size())){place(id,at);return true;}
        return false;
    }
};
inline bool mediaTile(const Item& item){return item.path==L"drift:music";}
inline bool weatherTile(const Item& item){return item.path==L"drift:weather";}
inline bool wideTile(const Item& item){return item.labelWidth||mediaTile(item)||weatherTile(item);}
inline float pivot(const Item& item){return item.labelWidth?item.labelWidth*.5f:mediaTile(item)?72.f:weatherTile(item)?48.f:32.f;}
inline int span(const Item& item,int gap=0){return gap+(item.labelWidth?item.labelWidth+4:mediaTile(item)?148:weatherTile(item)?100:item.kind==DIVIDER?17:item.kind==BIN?52:40);}
inline void layoutLabels(vector<Item>& list,int available){
    int count=0;
    auto eligible=[](const Item& a){return a.kind==APP&&a.hwnd&&!a.name.empty()&&!a.path.starts_with(L"drift:");};
    for(auto& a:list){
        a.labelWidth=0;available-=span(a);if(eligible(a))++count;
    }
    if(!count)return;
    // Compress text first. Preserve icon sizes on a crowded dock.
    int width=min(164,36+available/count);
    if(width<84)return;
    for(auto& a:list)if(eligible(a))a.labelWidth=min(width,clamp(57+int(a.name.size())*8,96,164));
}
inline bool volumeGesture(bool enabled,bool ctrl,bool shift){return ctrl||(enabled&&!shift);}
inline int insertion(const vector<Item>& list,int moving,float cursor,int pad=22,int gap=0){
    float left=float(pad);int at=0;
    cursor-=span(list[moving],gap)*.5f;
    for(int i=0;i<int(list.size())&&list[i].token>=0;i++){
        if(i==moving)continue;
        auto width=span(list[i],gap);
        if(cursor<left+width*.5f)break;
        left+=width;++at;
    }
    return at;
}
inline void divideRunning(vector<Item>& list,size_t first){
    if(first&&first<list.size()&&list[first-1].kind!=DIVIDER)
        list.insert(list.begin()+first,Item{L"",L"Running apps",nullptr,DIVIDER});
}
struct Grid {
    int count,cap,page,pages,card,w,h,footer,media;
    int widths[8]{};
    int picture=117;
    int first()const{return page*cap;}
    int cell(int i)const{return widths[i]?widths[i]:card;}
    int contentWidth()const{int n=10;for(int i=0;i<count;++i)n+=cell(i)+6;return n;}
    int x(int i)const{int left=(w-contentWidth())/2+8;for(int k=0;k<i;++k)left+=cell(k)+6;return left;}
    void fitImages(const vector<double>& ratios,int available,int maxHeight){
        if(count<=0||ratios.size()!=size_t(count))return;
        // One shared height, independent widths. Keep the small header and
        // close button usable even for a narrow chat window.
        int preferred=148;
        for(auto ratio:ratios)if(ratio>0&&ratio<.8)preferred=204;
        int height=max(1,min(preferred,maxHeight-49-footer-(media?37:0)));
        for(;height>1;--height){
            int total=10;
            for(auto ratio:ratios)total+=max(70,int(height*ratio+.5)+12)+6;
            if(total<=available&&height*(*max_element(ratios.begin(),ratios.end()))<=420)break;
        }
        picture=height;
        int total=10;
        for(int i=0;i<count;++i){
            widths[i]=max(70,int(height*ratios[i]+.5)+12);
            total+=widths[i]+6;
        }
        w=max(total,media?150:footer?138:0);
        h=49+picture+footer+(media?37:0);
    }
    int mediaX()const{return w/2-63;}
    int mediaY()const{return picture+49;}
    static Grid layout(int total,int width,int requested,bool media){
        int cap=clamp((width-24)/232,1,8),pages=max(1,(total+cap-1)/cap);
        int page=clamp(requested,0,pages-1),count=min(total-page*cap,cap);
        int card=clamp((width-24)/max(count,1)-6,120,256);
        int footer=pages>1?30:0;
        return {count,cap,page,pages,card,10+count*(card+6),166+footer+(media?37:0),footer,int(media)};
    }
    // Positive: 1-based card, negative: its close button. 100+ are controls.
    int hit(int a,int b)const{
        if(a<0||a>=w||b<0||b>=h)return 0;
        if(footer&&b>=h-footer){
            if(a<52&&page>0)return 101;
            if(a>=w-52&&page+1<pages)return 102;
            return 0;
        }
        if(media&&b>=mediaY()&&b<mediaY()+34&&a>=mediaX()&&a<mediaX()+126)
            return 111+(a-mediaX())/42;
        for(int i=0;i<count;i++)if(a>=x(i)&&a<x(i)+cell(i)&&b>=6&&b<picture+43)
            return (a>=x(i)+cell(i)-30&&b<37)?-(i+1):i+1;
        return 0;
    }
};
inline void remember(vector<HWND>& order,HWND w){
    if(!w)return;
    erase(order,w);order.insert(order.begin(),w);
    if(order.size()>128)order.resize(128);
}
template<class Validator>
HWND primary(const Item& item,const vector<HWND>& recent,Validator valid){
    for(HWND w:recent)if(item.owns(w)&&valid(w))return w;
    for(HWND w:item.windows)if(valid(w))return w;
    return nullptr;
}
inline bool movePin(vector<Str>& pins,const Str& path,int at){
    if(path.empty())return false;
    auto it=find(pins.begin(),pins.end(),path);
    if(it!=pins.end())pins.erase(it);else if(pins.size()>=maxPins)return false;
    pins.insert(pins.begin()+clamp(at,0,int(pins.size())),path);
    return true;
}
inline bool dropFile(const Str& path){
    auto name=dockKey(path);
    return name.ends_with(L".exe")||name.ends_with(L".lnk");
}
inline Str mediaToken(Str s){
    for(auto& c:s)c=wchar_t(towlower(c));
    if(auto i=s.find_last_of(L"\\/");i!=Str::npos)s=s.substr(i+1);
    if(s.ends_with(L".exe"))s.resize(s.size()-4);
    if(s.find(L"amazonmusic")!=Str::npos||s.find(L"amazon music")!=Str::npos||
        s.find(L"amazon.music")!=Str::npos||s.find(L"amazonmp3")!=Str::npos)return L"amazonmusic";
    if(s.starts_with(L"spotifyab.spotifymusic_")||s==L"spotifyab.spotifymusic"||s.starts_with(L"spotify."))return L"spotify";
    if(s==L"microsoft.microsoftedge"||s.starts_with(L"microsoft.microsoftedge_")||s.starts_with(L"msedge."))return L"msedge";
    if(s.starts_with(L"microsoft.zunemusic_")||s.starts_with(L"microsoft.windowsmediaplayer_"))return L"music.ui";
    if(s==L"f0dc299d809b9700"||s==L"zen browser")return L"zen";
    if(s==L"mozilla firefox")return L"firefox";
    if(s.starts_with(L"google.chrome")||s.starts_with(L"chrome."))return L"chrome";
    return s;
}
}
