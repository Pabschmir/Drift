#pragma once
struct PinDrag {
    int index=-1;
    POINT start{},cursor{};
    bool moved=false;
    int from=-1,gap=-1,merge=-1,page=-1;
    bool scrolling=false;
} dragPin;
struct TilePoint {float x,y;};
TilePoint slotPoint(int i){
    int j=i-scroll;
    return {float(16+(j%cols()+cols())%cols()*pitch()+pitch()/2),
            float(gridY()+int(floor(double(j)/cols()))*rowHeight)};
}
int shifted(int i,int from,int gap){
    if(gap<0||from<0)return i;
    if(i==from)return gap;
    return i+(gap<=i&&i<from)-(from<i&&i<=gap);
}
vector<TilePoint> origins;
ULONGLONG motionStart=0;
float pageOffset=0;
motion::Value pinGlows[128];
float remaining(){
    if(!motionStart||!motion::enabled)return 0;
    float t=max(0.f,1-float(GetTickCount64()-motionStart)/motion::scaledDuration(175.f));return t*t*t;
}
TilePoint tilePoint(int i){
    auto end=slotPoint(shifted(i,dragPin.from,dragPin.gap));
    float t=remaining();
    if(t&&i<int(origins.size())){
        end.x+=(origins[i].x-end.x)*t;end.y+=(origins[i].y-end.y)*t;
    }
    end.x+=pageOffset*t;return end;
}
void animatePins(float offset=0){
    pageOffset=offset;motionStart=motion::enabled&&!test?GetTickCount64():0;
    if(motionStart)motion::request();
}
void setGap(int gap){
    if(dragPin.gap==gap)return;
    vector<TilePoint> start;
    for(int i=0;i<int(results.size());++i)start.push_back(tilePoint(i));
    origins=std::move(start);dragPin.gap=gap;animatePins();
}
void selectPage(int page,int incoming=-1){
    int direction=page-category;category=page;pinFolder.clear();filter();
    origins.clear();
    auto it=find(results.begin(),results.end(),incoming);
    if(it!=results.end()){
        int landing=int(it-results.begin());
        scroll=max(0,(landing/cols()+1)*cols()-capacity());
        for(int j=0;j<int(results.size());++j)origins.push_back(slotPoint(j));
        origins[landing].y=gridY()-22;
    }
    animatePins(direction==0?0:direction>0?32:-32);drawPanel();
}
void movePage(int index,int page){
    auto& a=pinned[index];
    if(a.folder)for(auto& child:pinned)
        if(child.parent==a.parent+a.name+L"/")child.parent=rootFor(page)+a.name+L"/";
    a.parent=rootFor(page);
}
void reorder(int from,int gap){
    for(int i=from;i!=gap;){
        int next=i+(gap>i?1:-1);swap(pinned[results[i]],pinned[results[next]]);i=next;
    }
}
void drawTile(Paint& p,const Entry& a,float cx,float y){
    if(!a.folder){
        if(!paintLogo(p,packs::lookup(a.target,a.name,a.image),cx-18,y+9,36))p.glyph(0xECAA,cx,y+27,24,dim);
        return;
    }
    p.box(cx-22,y+5,44,44,12,white,.16f);
    int n=0;
    for(auto& child:listing())if(child.parent==a.parent+a.name+L"/"){
        float u=cx-17+n%2*18,v=y+10+n/2*18;
        if(!paintLogo(p,child.folder?child.image:packs::lookup(child.target,child.name,child.image),u,v,16))p.glyph(child.folder?0xE8B7:0xECAA,u+8,v+8,12,dim);
        if(++n==4)break;
    }
}
