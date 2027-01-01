// Layout stays immutable until the mouse is released. Use the proposed slots
// for both the animation targets and the saved order.
namespace glide {
using Box=ui::Layout::Box;
using Sizes=array<int,ui::WidgetCount>;
motion::Value traySpan[2];
bool sizing[2]{};
motion::Value positions[2][ui::WidgetCount];
map<Str,motion::Value> iconPositions[2];
motion::Value highlights[2][PIN4+1];
int before=-1,grab=-1;
Str heldPin;
vector<Str> proposed;
bool preview(bool second){return dropSide&&second==companion::dragging;}
float glow(bool second,Button id,bool hover){
    if(unsigned(id)>PIN4)return hover?1.f:0.f;
    return highlights[second][id].display(hover?1.f:0.f,true,115);
}
int slot(bool second,const Str& path,int x){
    auto& pos=iconPositions[second];
    if(pos.size()>160)pos.clear();
    if(!preview(second)||!draggingPin){pos[path]={float(x),float(x),GetTickCount64()};return x;}
    return lround(pos[path].display(x,true,145));
}
void previewPins(bool second,int length,bool vertical,Sizes sizes,vector<TrayItem>& pins,vector<TrayItem>& extras){
    if(!preview(second)||!draggingPin)return;
    proposed=trayPins;erase(proposed,heldPin);
    if(proposed.size()>=12)return;
    auto item=find_if(tray.begin(),tray.end(),[](auto& app){return app.path==heldPin;});
    if(item==tray.end())return;
    erase_if(pins,[](auto& p){return p.path==heldPin;});
    erase_if(extras,[](auto& p){return p.path==heldPin;});
    sizes[ui::Tray]=29*(2+int(pins.size()));
    if(vertical){
        for(int i=0;i<ui::WidgetCount;i++)if(sizes[i]&&i!=ui::Tray&&i!=ui::Badges)sizes[i]=32;
        sizes[ui::Clock]=(displays::seconds(second))?63:45;
        if(sizes[ui::Music])sizes[ui::Music]=116;
    }
    int index=int(pins.size());
    for(auto b:(displays::layout(second)).fit(length,sizes,false,(recorder::active?34:0)+(captureUI::extra()?34:0)))
        if(b.id==ui::Tray)index=clamp((dropAt-b.x-29)/29,0,index);
    auto it=index==int(pins.size())?proposed.end():find(proposed.begin(),proposed.end(),pins[index].path);
    proposed.insert(it,heldPin);pins.insert(pins.begin()+index,*item);
}
vector<Box> arrange(Paint& p,ui::Layout layout,int length,Sizes sizes,bool second,bool vertical,bool expanded){
    int moving=preview(second)&&!draggingPin?draggingWidget:-1;
    auto rect=[&](int x,int w,UINT color,float opacity,bool border=false){
        if(vertical)p.box(2,x+1,26,w-2,7,color,opacity,border);
        else p.box(x+1,2,w-2,26,7,color,opacity,border);
    };
    if(moving>=0){
        layout.zone[moving]=0;before=-1;
        for(auto box:layout.fit(length,sizes,expanded,(recorder::active?34:0)+(captureUI::extra()?34:0))){
            if(layout.zone[box.id]==dropSide&&box.x+box.w/2>dropAt){before=box.id;break;}
        }
        layout.move(moving,dropSide,before);
        int seg=length/3;
        rect((dropSide-1)*seg,seg,white,.055f);
    }
    // Animate one shared span. Fit the surrounding widgets to each frame,
    // so the chevron, pins and hit targets never travel independently.
    int reserve=recorder::active?34:0;
    auto boxes=layout.fit(length,sizes,expanded,reserve);
    if(captureUI::active()&&none_of(boxes.begin(),boxes.end(),[](auto b){return b.id==ui::CaptureWidget;})){
        reserve+=34;
        boxes=layout.fit(length,sizes,expanded,reserve);
    }
    auto tray=find_if(boxes.begin(),boxes.end(),[](auto b){return b.id==ui::Tray;});
    auto& span=traySpan[second];
    bool wasSizing=sizing[second];sizing[second]=false;
    if(tray!=boxes.end()&&!test){
        int end=tray->w;
        if(preview(second)||!motion::enabled)span={float(end),float(end),GetTickCount64()};
        int now=lround(span.display(end,true,205));
        if(now!=end){
            sizing[second]=true;sizes[ui::Tray]=max(29,now);
            boxes=layout.fit(length,sizes,expanded,reserve);
            if(captureUI::active()&&reserve==(recorder::active?34:0)&&none_of(boxes.begin(),boxes.end(),[](auto b){return b.id==ui::CaptureWidget;})){
                reserve+=34;boxes=layout.fit(length,sizes,expanded,reserve);
            }
        }
    }
    for(auto& b:boxes){
        auto& pos=positions[second][b.id];
        if(b.id==moving){
            rect(b.x,b.w,0x85CAFF,.21f);
            rect(b.x,b.w,0xA8DBFF,.7f,true);
            b.x=clamp(dropAt-(grab<0?b.w/2:grab),0,max(0,length-b.w));
            pos={float(b.x),float(b.x),GetTickCount64()};
        }else if(sizing[second]||wasSizing)pos={float(b.x),float(b.x),GetTickCount64()};
        else b.x=lround(pos.display(b.x,true,185));
        if(reserve&&b.id!=moving)b.x=max(38+reserve,b.x);
    }
    auto held=find_if(boxes.begin(),boxes.end(),[&](auto b){return b.id==moving;});
    if(held!=boxes.end())rotate(held,held+1,boxes.end());
    return boxes;
}
void lifted(Paint& p,bool second,bool vertical,int id,int x,int w){
    if(!preview(second)||draggingPin||id!=draggingWidget)return;
    if(vertical)p.box(1,x,28,w,8,0x474747,.98f);
    else p.box(x,1,w,28,8,0x474747,.98f);
}
void pinTarget(Paint& p,bool second,bool vertical){
    if(!preview(second)||!draggingPin)return;
    auto& slots=second?companion::icons : ::slots;
    auto& buttons=second?companion::hits : ::buttons;
    for(auto b:buttons)if(b.id>=PIN0&&int(b.id)-PIN0<int(slots.size())&&slots[int(b.id)-PIN0].path==heldPin){
        float x=vertical?1:b.x+1,y=vertical?b.x+1:1;
        p.box(x,y,27,27,7,0x92CDFF,.28f);p.box(x,y,27,27,7,0x92CDFF,.8f,true);
        float c=dropAt;
        if(abs(c-b.x-14)>22){
            float xx=vertical?15:c,yy=vertical?c:15;
            p.box(xx-13,yy-13,26,26,7,0x494949);
            p.glyph(0xE718,xx,yy,14);
        }
        break;
    }
}
}
