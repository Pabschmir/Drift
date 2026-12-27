#pragma once
// Positions use Windows ABE_LEFT, TOP, RIGHT, BOTTOM values throughout.
constexpr const wchar_t* edgeLabels[]={L"Left",L"Top",L"Right",L"Bottom"};
bool vertical(int edge){return edge==ABE_LEFT||edge==ABE_RIGHT;}
bool barSide(){return vertical(opt.barEdge);}
bool dockSide(){return vertical(opt.dockEdge);}
RECT desktopArea{};
int dockSpace(){return dockSide()?desktopArea.bottom-desktopArea.top:desktopArea.right-desktopArea.left;}
RECT dockBounds(int span){
    auto a=desktopArea;
    int w=dxp(span),h=dxp(78),gap=dxp(6);
    int u=(dockSide()?a.top:a.left)+(dockSpace()-w)/2;
    if(dockSide()){
        int x=opt.dockEdge==ABE_LEFT?a.left+gap:a.right-gap-h;
        return {x,u,x+h,u+w};
    }
    int y=opt.dockEdge==ABE_TOP?a.top+gap:a.bottom-gap-h;
    return {u,y,u+w,y+h};
}
POINT logicalDock(POINT pt){
    if(dockSide())swap(pt.x,pt.y);
    if(opt.dockEdge==ABE_TOP||opt.dockEdge==ABE_LEFT)pt.y=dxp(78)-1-pt.y;
    return pt;
}
D2D1::Matrix3x2F dockMatrix(float h){
    switch(opt.dockEdge){
    case ABE_LEFT:return {0,1,-1,0,h,0};
    case ABE_RIGHT:return {0,1,1,0,0,0};
    case ABE_TOP:return {1,0,0,-1,0,h};
    default:return D2D1::Matrix3x2F::Identity();
    }
}
POINT beside(RECT r,int edge,int along,int w,int h,int gap){
    int x=vertical(edge)?(edge==ABE_LEFT?r.right+gap:r.left-w-gap):r.left+along-w/2;
    int y=vertical(edge)?r.top+along-h/2:(edge==ABE_TOP?r.bottom+gap:r.top-h-gap);
    return {clamp(x,2,max(2,screenW-w-2)),clamp(y,2,max(2,screenH-h-2))};
}
POINT byBar(int along,int w,int h){
    RECT r{};GetWindowRect(bar,&r);return beside(r,opt.barEdge,along,w,h,px(6));
}
POINT byDock(int along,int w,int h){
    RECT r{};GetWindowRect(dock,&r);return beside(r,opt.dockEdge,along,w,h,px(3));
}
void dockSlide(float amount,bool animate){
    bool reverse=opt.dockEdge==ABE_LEFT||opt.dockEdge==ABE_TOP;
    float from=reverse?-amount:amount;
    shelf.visual->SetOffsetX(0.f);shelf.visual->SetOffsetY(0.f);
    if(!amount)return;
    auto anim=tween(animate?from:0,animate?0:from,animate?.073f:.10f);
    if(dockSide())shelf.visual->SetOffsetX(anim.Get());else shelf.visual->SetOffsetY(anim.Get());
}
