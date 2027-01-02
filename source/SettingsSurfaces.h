#pragma once
// Logical pixels. Keep hit geometry in the layout, shared paint here.
namespace settingsSurface {
constexpr int corner=14, control=9, icon=15, inset=design::space::pad;
constexpr float selectMs=105,hoverMs=116,disabled=.5f;
using Palette=appearancePage::Colors;
void backing(Paint& p,const Palette& c){
    // One uninterrupted material, including the title and drag region.
    // Only strengthen the underlying tint where transparency can wash out type.
    const float opacity=treatment::alpha(personal::Settings);
    const float amount=c.hc||treatment::opaqueOnly?1.f:clamp((.94f-opacity)/max(.01f,1.f-opacity),0.f,.94f);
    if(amount>0)p.box(1,1,prefsWidth()-2,prefsHeight()-2,appearance::curve(20),c.bg,amount);
}
void group(Paint& p,const Palette& c,int x,int y,int w,int h){
    p.box(x,y,w,h,appearance::curve(corner),c.card,c.hc||treatment::opaqueOnly?1.f:.97f);
    if(c.hc)p.box(x,y,w,h,corner,c.ink,1,true);
}
void rowsBehind(Paint& p,const Palette& c,int count,int top,int pitch,int height){
    for(int col=0;col<columns()&&col<count;++col){
        int x=201+columnStep()*col,width=435+columnExtra();
        int n=1+(count-col-1)/columns();
        group(p,c,x,top,width,(n-1)*pitch+height);
        for(int i=1;i<n;i++)p.box(x+inset,top+i*pitch-(pitch-height)/2,width-inset*2,1,0,c.line);
    }
}
void widget(Paint& p,int id,int y,UINT ink){
    if(id==ui::ToolReticle){
        p.box(241,y-6,12,12,6,ink,1,true);
        p.box(246.25f,y-8,1.5f,16,.75f,ink);p.box(239,y-.75f,16,1.5f,.75f,ink);
    }else p.glyph(widgetSymbols[id],247,y,icon,ink);
}
}
