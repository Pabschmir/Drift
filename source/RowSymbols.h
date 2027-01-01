// Resolve semantic row artwork once per distinct label, independently of sidebar artwork.
namespace rowSymbols {
enum Shape { Key=1,Resize,Radius,Space,Blur,Opacity,ReticleMark,Ram,Lens,Terminal,Hide,Scale };
int resolve(int id,const Str& title){
    if(page==19&&id==widgetLibrary::Preview&&unsigned(widgetLibrary::selected)<widgets::count)return widgetPins[widgetLibrary::selected].glyph;
    if(widgetLibrary::entry(id)||id>=captureUI::Save&&id<captureUI::Limit)return settingSymbol(id);
    static map<pair<int,Str>,int> cache;
    auto key=make_pair(id+page*100000,title);
    if(auto it=cache.find(key);it!=cache.end())return it->second;
    if(cache.size()>=512)cache.clear();
    auto s=lower(title);
    static constexpr pair<PCWSTR,int> rules[]={
        {L"rendering",0xE81E},{L"symbols",0xE8D2},{L"themes",0xE771},{L"finish",0xE8A9},{L"wallpaper",0xE91B},
        {L"reset",0xE72C},{L"restore",0xE777},{L"double-click",0xE962},{L"exceptions",0xE8F7},
        {L"health",0xE9D9},{L"keycap",Key},{L"top edge",0xE74A},{L"keyboard",0xE765},{L"hotkey",Key},{L"keybind",Key},{L"shortcut key",Key},
        {L"crosshair",ReticleMark},{L"terminal",Terminal},{L"powershell",Terminal},
        {L"auto-hide",Hide},{L"hide automatically",Hide},{L"startup",0xE7E8},{L"start with",0xE7E8},
        {L"corner",Radius},{L"radius",Radius},{L"curvature",Radius},{L"spacing",Space},{L"padding",Space},
        {L"opacity",Opacity},{L"transparen",Opacity},{L"blur",Blur},{L"distortion",Lens},{L"refraction",Lens},
        {L"memory",Ram},{L" ram",Ram},{L"gpu",0xE9D9},{L"cpu",0xE9D9},{L"performance",0xE9D9},
        {L"speed",0xEC4A},{L"animation",0xE916},{L"motion",0xE916},{L"scale",Scale},{L"zoom",Scale},
        {L"size",Resize},{L"height",Resize},{L"width",Resize},{L"position",0xE81D},{L"alignment",0xE8E3},
        {L"monitor",0xE7F4},{L"display",0xE7F4},{L"brightness",0xE706},{L"shadow",0xE708},
        {L"font",0xE8D2},{L"colour",0xE790},{L"color",0xE790},{L"tint",0xE790},
        {L"volume",0xE767},{L"sound",0xE767},{L"microphone",0xE720},{L"audio",0xE7F5},
        {L"music",0xE8D6},{L"lyrics",0xE8FD},{L"video",0xE714},{L"capture",0xE722},
        {L"gaming",0xE7FC},{L"game",0xE7FC},{L"clock",0xE823},{L"calendar",0xE787},
        {L"weather",0xE753},{L"location",0xE81D},{L"bluetooth",0xE702},{L"wi-fi",0xE701},
        {L"battery",0xE83F},{L"power",0xE7E8},{L"notification",0xEA8F},{L"banner",0xE8F2},
        {L"folder",0xE8B7},{L"language",0xE774},{L"search",0xE721},{L"clipboard",0xE77F},
        {L"notes",0xE70B},{L"update",0xE895},{L"restore",0xE7A7},{L"reset",0xE7A7},
        {L"delay",0xE916},{L"mouse",0xE962},{L"scroll",0xE74B},{L"icon",0xE74A}};
    int art=settingSymbol(id);
    if(page==16&&id&&prefQuery.empty()&&s.find(L"keyboard")==Str::npos)art=Key;
    else for(auto [word,symbol]:rules)if(s.find(word)!=Str::npos){art=symbol;break;}
    return cache.emplace(std::move(key),art).first->second;
}
void draw(Paint& p,int id,const Str& label,int x,int y,UINT color){
    int art=resolve(id,label);
    auto box=[&](float l,float t,float w,float h,float r=1,bool outline=false,float alpha=1){
        p.box(x+l,y+t,w,h,r,color,alpha,outline);
    };
    switch(art){
        case Key:box(-8,-7,16,14,3,true);box(-5,3,10,1.5);box(-2,-4,4,4);break;
        case Resize:case Scale:
            box(-8,2,1.6,6);box(-8,6.4,6,1.6);box(6.4,-8,1.6,6);box(2,-8,6,1.6);
            if(art==Scale)box(-3,-3,6,6,1,true);
            else for(int j=-6;j<=6;j++)box(j-1,-j-1,2,2);break;
        case Radius:box(-8,-8,16,16,6,true);box(-7,-1,2,6);box(-4,6,8,2);break;
        case Space:box(-9,-6,2,12);box(7,-6,2,12);box(-5,-1,10,2);
            for(int i=0;i<4;i++)for(int a:{-1,1})for(int b:{-1,1})box(a*(5-i)-1,b*i-1,2,2);break;
        case Blur:case Opacity:box(-8,-6,12,12,art==Blur?3:6,false,.55f);box(-4,-6,12,12,art==Blur?3:6,true);break;
        case ReticleMark:p.aimMark(x,y,19,color);break;
        case Ram:box(-9,-5,18,9,1,true);for(int i=-6;i<=6;i+=4){box(i-1,-3,2,5);box(i-1,5,2,2);}break;
        case Lens:box(-8,-8,16,16,8,true);box(-6,-6,10,10,5,false,.45f);box(-4,-4,3,3);break;
        case Terminal:box(-9,-7,18,14,2,true);box(0,3,6,1.5);
            for(int i=-3;i<=3;i++)box(-3-abs(i),i-1,2,2);break;
        case Hide:box(-8,-7,16,14,2,true);box(-6,-5,12,3);p.glyph(0xE70E,x,y+2,9,color);break;
        default:p.glyph(wchar_t(art),x,y,18,color);
    }
}
}
