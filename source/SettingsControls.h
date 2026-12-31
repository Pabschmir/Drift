#pragma once
// Shared Settings controls. Coordinates are local, hover is evaluated by each layout.
namespace appearancePage {UINT readable(UINT fg,UINT bg,float ratio);}
namespace settingControl {
int focus=-1,pressed=-1;
struct State{bool hot=false,down=false;};
UINT fill(bool light,themeUI::Role role){
    return themeUI::active()?themeUI::literal(role):0x1000000|appearance::shade(light,appearance::color);
}
void toggle(Paint& p,float x,float y,bool on,int key,State s){
    float t=motion::toggles[key].display(on?1.f:0.f,false,108);
    auto active=fill(p.light,themeUI::Toggle);
    p.box(x,y,38,22,11,white,s.hot?.30f:.22f);
    if(t>0)p.box(x,y,38,22,11,active,t);
    const float w=s.down?21.f:17.f,left=x+2.5f+(33-w)*t;
    UINT knob=t>.5f?appearancePage::readable(0xffffff,active,3.f):0x1ffffff;
    p.box(left,y+3.5f,w,17,8.5f,0,.18f);
    p.box(left,y+2.5f,w,17,8.5f,knob);
    if(s.hot)p.box(x,y,38,22,11,white,.3f,true);
}
void slider(Paint& p,int x,int y,float ratio,State s){
    float extent=151*clamp(ratio,0.f,1.f),cx=x+extent;
    auto color=fill(p.light,themeUI::Fill);
    p.box(x,y-2.5f,151,5,2.5f,themeUI::active()?themeUI::literal(themeUI::Track):white,themeUI::active()?1.f:.2f);
    if(extent>0)p.box(x,y-2.5f,extent,5,min(2.5f,extent/2),color);
    if(s.hot||s.down)p.box(cx-13,y-13,26,26,13,color,s.down?.28f:.14f);
    float r=s.down?9.f:s.hot?8.5f:8.f;
    p.box(cx-r,y-r+1,2*r,2*r,r,0,.22f);
    p.box(cx-r,y-r,2*r,2*r,r,0x1ffffff);
    p.box(cx-r,y-r,2*r,2*r,r,0,.14f,true);
}
void ring(Paint& p,int x,int y,int w,int h,UINT mark){
    p.box(x+.5f,y+.5f,w-1,h-1,8,mark,1,true);
    p.box(x+1.5f,y+1.5f,w-3,h-3,7,mark,.32f,true);
}
}
