#pragma once
// Positions use Windows ABE_LEFT, TOP, RIGHT, BOTTOM values throughout.
constexpr const wchar_t* edgeLabels[]={L"Left",L"Top",L"Right",L"Bottom"};
bool vertical(int edge){return edge==ABE_LEFT||edge==ABE_RIGHT;}
bool barSide(){return vertical(opt.barEdge);}
bool dockSide(){return vertical(opt.dockEdge);}
RECT desktopArea{};
namespace dockScreen {
struct Monitor {Str id;RECT work;bool primary;};
vector<Monitor> displays;
Str selected,preferredKey;
bool loaded=false;
Str deviceKey(HMONITOR h){
    for(auto& d : ::displays::connected)if(d.handle==h)return d.key;
    return {};
}
RECT other{},physical{};
bool secondary=false;
BOOL CALLBACK list(HMONITOR monitor,HDC,LPRECT,LPARAM){
    MONITORINFOEXW info{};info.cbSize=sizeof(info);
    if(GetMonitorInfoW(monitor,&info)){
        Monitor entry{info.szDevice,info.rcWork,bool(info.dwFlags&MONITORINFOF_PRIMARY)};
        if(entry.primary)displays.insert(displays.begin(),entry);else displays.push_back(entry);
    }
    return TRUE;
}
void refresh(HMONITOR reserved=nullptr,RECT bounds={}){
    if(test)return;
    displays.clear();secondary=false;
    EnumDisplayMonitors(nullptr,nullptr,list,0);
    if(!loaded){
        loaded=true;
        wchar_t key[128]{};
        GetPrivateProfileStringW(L"DockV1",L"MainOutput",L"",key,128,settings.c_str());
        preferredKey=key;
        wchar_t value[64]{};GetPrivateProfileStringW(L"Layout",L"DockDisplay",L"",value,64,settings.c_str());
        selected=value;
        // Upgrade the old GDI name only when it resolves uniquely. An
        // absent preferred device remains absent across temporary fallback.
        if(preferredKey.empty()&&!selected.empty())for(auto& d:displays)if(d.id==selected){
            preferredKey=deviceKey(MonitorFromRect(&d.work,MONITOR_DEFAULTTONULL));
            if(!preferredKey.empty())WritePrivateProfileStringW(L"DockV1",L"MainOutput",preferredKey.c_str(),settings.c_str());
        }
    }
    if(!preferredKey.empty()){
        selected.clear();
        for(auto& d:displays)if(deviceKey(MonitorFromRect(&d.work,MONITOR_DEFAULTTONULL))==preferredKey)selected=d.id;
    }
    for(auto& d:displays)if(d.id==selected&&!d.primary){
        secondary=true;other=d.work;
        auto monitor=MonitorFromRect(&other,MONITOR_DEFAULTTONEAREST);
        MONITORINFO info{sizeof(info)};
        physical=GetMonitorInfoW(monitor,&info)?info.rcMonitor:other;
        // rcWork may already exclude the companion reservation.
        if(reserved&&reserved==monitor&&!IsRectEmpty(&bounds)){
            if(::displays::edge(true)==ABE_TOP)other.top=max(other.top,bounds.bottom);
            if(::displays::edge(true)==ABE_BOTTOM)other.bottom=min(other.bottom,bounds.top);
            if(::displays::edge(true)==ABE_RIGHT)other.right=min(other.right,bounds.left);
            if(::displays::edge(true)==ABE_LEFT)other.left=max(other.left,bounds.right);
        }
    }
}
Str name(const Monitor& m){
    return (m.primary?Str(L"Main"):m.id.substr(min<size_t>(4,m.id.size())))+L" · "+to_wstring(m.work.right-m.work.left)+L" × "+to_wstring(m.work.bottom-m.work.top);
}
Str label(){
    for(auto& m:displays)if(m.id==selected)return name(m);
    return L"Main display";
}
void switchTo(int index){
    if(test||index<0||index>=int(displays.size()))return;
    auto store=[](const Str& id,bool save){
        Str section=L"Dock - "+id;
        auto value=[&](PCWSTR key,int n,int low,int high){
            if(save){WritePrivateProfileStringW(section.c_str(),key,to_wstring(n).c_str(),settings.c_str());return n;}
            return clamp(int(GetPrivateProfileIntW(section.c_str(),key,n,settings.c_str())),low,high);
        };
        opt.dockSize=value(L"Size",opt.dockSize,80,150);opt.iconSize=value(L"Icon",opt.iconSize,80,115);
        opt.dockEdge=value(L"Edge",opt.dockEdge,0,3);autoDock=value(L"Hide",autoDock,0,1);
        appearance::gap=value(L"Gap",appearance::gap,0,24);appearance::padding=value(L"Padding",appearance::padding,12,64);
        appearance::hideDelay=value(L"Delay",appearance::hideDelay,80,1600);
        appearance::sensitivity=value(L"Reveal",appearance::sensitivity,1,12);
    };
    auto id=deviceKey(MonitorFromRect(&displays[index].work,MONITOR_DEFAULTTONULL));
    if(id.empty()&&!displays[index].primary)return;
    preferredKey=id;
    WritePrivateProfileStringW(L"DockV1",L"MainOutput",id.c_str(),settings.c_str());
    store(secondary?selected:displays.front().id,true);
    selected=displays[index].id;store(selected,false);
    WritePrivateProfileStringW(L"Layout",L"DockDisplay",selected.c_str(),settings.c_str());
    refresh();
}
}
// Work area and monitor bounds are desktop pixels, already DPI adjusted.
// Only the explicit native coexistence mode requests the legacy clearance.
LONG nativeDockBottom(LONG monitorBottom,LONG workBottom,bool requested,bool lowered,int clearance){
    return min(workBottom,monitorBottom-((requested||lowered)?0:clearance));
}
RECT dockArea(){return dockScreen::secondary?dockScreen::other:desktopArea;}
int dockSpace(){auto a=dockArea();return dockSide()?a.bottom-a.top:a.right-a.left;}
RECT dockBounds(int span){
    auto a=dockArea();
    int w=dxp(span),h=dxp(78),gap=dxp(6);
    int u=(dockSide()?a.top:a.left)+max(0,dockSpace()-w)*outputs::alignDock/2;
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
    RECT r{};GetWindowRect(dock,&r);
    if(!dockScreen::secondary)return beside(r,opt.dockEdge,along,w,h,px(3));
    auto a=dockArea();int gap=px(3);
    int x=dockSide()?(opt.dockEdge==ABE_LEFT?r.right+gap:r.left-w-gap):r.left+along-w/2;
    int y=dockSide()?r.top+along-h/2:(opt.dockEdge==ABE_TOP?r.bottom+gap:r.top-h-gap);
    return {clamp<LONG>(x,a.left,max(a.left,a.right-w)),clamp<LONG>(y,a.top,max(a.top,a.bottom-h))};
}
void dockSlide(float amount,bool animate){
    bool reverse=opt.dockEdge==ABE_LEFT||opt.dockEdge==ABE_TOP;
    float from=reverse?-amount:amount;
    shelf.visual->SetOffsetX(0.f);shelf.visual->SetOffsetY(0.f);
    if(!amount)return;
    auto anim=tween(animate?from:0,animate?0:from,animate?.073f:.10f);
    if(dockSide())shelf.visual->SetOffsetX(anim.Get());else shelf.visual->SetOffsetY(anim.Get());
}
