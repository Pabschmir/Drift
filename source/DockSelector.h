#pragma once
namespace dockUI {
using namespace outputs;
enum Id {Display=5700,Enabled,Content,Filter,Match,Position,Alignment,Automatic,Full,Reveal,Copy,Reset,Material,Glass,Tint,Gradient,
    Size,Icon,Mag,Gap,Pad,Radius,Opacity,End};
Str selection;
bool active(){return page==2&&prefQuery.empty()&&personal::wizard<0;}
int index(){
    for(int i=0;i<int(displays::connected.size());++i)
        if(!selection.empty()&&selection==displays::connected[i].key)return i;
    for(int i=0;i<int(displays::connected.size());++i)if(displays::connected[i].handle==mainMonitor)return i;
    return 0;
}
bool secondary(){
    return !selection.empty()&&!displays::connected.empty()&&displays::connected[index()].key==selection&&profiles.contains(selection)&&displays::connected[index()].handle!=mainMonitor;
}
Profile& selected(){return secondary()?profiles.at(displays::connected[index()].key):mainProfile;}
const vector<Str> titles={L"Mirror primary",L"This display",L"Independent"};
const vector<Str> details={L"Share edits",L"Open windows",L"Separate pins"};
const vector<Str> filters={L"All displays",L"This display",L"Pinned only"};
const vector<Str> alignments={L"Start",L"Centre",L"End"};
const vector<Str> gradients={L"Solid tint",L"Ocean",L"Sunset",L"Forest"};
const vector<Str> glasses={L"Follow theme",L"Original",L"Soft",L"Liquid",L"Crystal"};
bool cards(){return secondary()&&selected().enabled&&prefsHeight()>=465;}
int height(){return (displays::connected.size()>1?74:0)+(cards()?102:0);}
int count(){return int(displays::connected.size());}
Str label(int i){
    const auto& d=displays::connected[i];
    return (d.primary?Str(L"Primary"):L"Display "+to_wstring(i+1))+(d.handle==mainMonitor?L" · Main dock":L"");
}
template<class Row,class Toggle>
void build(Row row,Toggle toggle){
    auto& p=selected();
    if(writeError)row(4501,L"Dock settings could not be saved",L"View log");
    if(count()>3)row(Display,L"Displays",label(index()));
    toggle(Enabled,L"Enable dock on this display",p.enabled);
    if(!p.enabled)return;
    if(secondary()){
        row(Content,L"Dock content",titles[p.mode]);
        if(p.mode==Independent)row(Filter,L"Running apps",filters[p.running]);
        toggle(Match,L"Match primary appearance",p.match);
        row(Position,L"Dock position",edgeLabels[p.edge]);
    }
    row(Alignment,L"Alignment",alignments[p.alignment]);
    if(secondary())toggle(Automatic,L"Automatically hide",p.automatic);
    toggle(Full,L"Hide during fullscreen",p.hide);
    toggle(Reveal,L"Reveal with Start",p.reveal);
    if(!secondary())return;
    if(!p.match){
        auto& a=p.look;
        auto pct=[](int n){return to_wstring(n)+L"%";};
        row(Material,L"Dock material",personal::names[a.material]);row(Glass,L"Glass treatment",glasses[a.glass+1]);
        row(Opacity,L"Opacity",pct(a.opacity));row(Tint,L"Background tint",L"Choose colour…");
        row(Gradient,L"Gradient",gradients[a.gradient]);row(Radius,L"Roundness",pct(a.radius));
        row(Size,L"Dock size",pct(a.size));row(Icon,L"Icon size",pct(a.icon));row(Mag,L"Magnification",pct(a.mag));
        row(Gap,L"Icon spacing",to_wstring(a.gap)+L" px");row(Pad,L"End padding",to_wstring(a.pad)+L" px");
    }
    if(p.mode==Independent)row(Copy,L"Copy primary layout",L"Copy…");
    row(Reset,L"Reset this display",L"Reset…");
}
int first(){return clamp(index()-1,0,max(0,count()-3));}
int width(){return 435+prefsExtra();}
int slotWidth(){return width()/clamp(count(),1,3);}
void paint(Paint& p,UINT ink,UINT muted,UINT mark){
    if(count()<2)return;
    auto tile=[&](int x,int y,int w,int h,bool on){
        p.box(x,y,w,h,12,on?mark:ink,on?.14f:.054f);
        if(on)p.box(x+1,y+1,w-2,h-2,11,mark,.88f,true);
    };
    for(int n=0;n<min(3,count());++n){
        int i=n+first(),w=slotWidth()-5,x=201+n*slotWidth();
        auto& d=displays::connected[i];
        tile(x,rowTop,w,63,index()==i);
        auto labelText=count()>2?(d.primary?Str(L"Primary"):L"Display "+to_wstring(i+1)):label(i);
        p.text(labelText,x+5,rowTop+5,w-10,26,13,ink,true,true);
        auto size=to_wstring(d.rect.right-d.rect.left)+L" × "+to_wstring(d.rect.bottom-d.rect.top);
        p.text(size,x+4,rowTop+29,w-8,25,12,muted,true);
    }
    if(!cards())return;
    for(int i=0;i<3;++i){
        int w=width()/3-5,x=201+i*(width()/3),y=rowTop+74,c=x+w/2;
        tile(x,y,w,91,selected().mode==i);
        int n=i==Local?2:4;
        p.box(c-12*n,y+10,24*n,28,9,ink,.095f);
        constexpr wchar_t symbols[]={0xE774,0xE8B7,0xE8D6,0xE715};
        for(int j=0;j<n;++j)p.glyph(symbols[(j+(i==Independent?2:0))%4],c+(j-(n-1)*.5f)*22,y+24,14,selected().mode==i?mark:ink);
        p.text(titles[i],x+3,y+40,w-6,23,13,ink,true,true);
        p.text(details[i],x+3,y+62,w-6,21,12,muted,true);
    }
}
void select(int i);
bool click(int x,int y);
void apply(int id);
}
