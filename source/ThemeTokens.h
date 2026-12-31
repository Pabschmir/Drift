#pragma once
namespace themeUI {
enum Role {Base,Sidebar,Card,Raised,Text,Muted,Accent,Border,Input,Secondary,Disabled,Icon,Separator,Hover,Pressed,Selected,Toggle,Track,Fill,Shadow,Glass,Glow,Success,Warning,Error,OnAccent,Count};
struct Style {
    int material=0,mode=0,opacity=-1,blur=-1,angle=90,x=50,y=50,radius=70,intensity=100,n=0;
    D2D1_GRADIENT_STOP stops[12]{};
};
struct Palette {
    Str name;
    UINT rgb[Count]{};
    Style layers[15]{}; // six native areas, sidebar, three notches, center, notifications, menus, accent, global
    bool enabled=false;
} current;
bool preview=false;
bool active(){return current.enabled&&(preview||appearance::theme==appearance::Custom);}
UINT get(Role r){return current.rgb[r];}
// Bypass the legacy symbolic RGB constants for literal palette values.
UINT literal(Role r){return get(r)|0x1000000;}
const Style& layer(int index){return current.layers[index];}
// Resolve properties once per palette. A dock blur override must not discard a global gradient.
void inherit(Palette& palette){
    for(int i=0;i<13;i++){
        if(i==6)continue;
        const auto& parent=palette.layers[i>=7&&i<=9?0:i>=10?3:14];
        auto& l=palette.layers[i];
        int material=l.material?l.material:parent.material;
        int opacity=l.opacity<0?parent.opacity:l.opacity;
        int blur=l.blur<0?parent.blur:l.blur;
        if(!l.mode)l=parent;
        l.material=material;l.opacity=opacity;l.blur=blur;
    }
}
int finish(int area,int target){
    if(active()&&target>=0){int f=layer(target).material;if(f)return f;}
    return personal::finish(area);
}
// Consent is owned by LiveOptions. Themes may rule out a lens but cannot grant one.
bool lensMaterial(int area,int target){
    if(preview||finish(area,target)!=personal::Liquid)return false;
    if(!active())return true;
    auto& l=layer(target);
    if(l.opacity==0)return false;
    if(!l.mode||!l.n||l.intensity<100||(l.opacity>=0&&l.opacity<100))return true;
    for(int i=0;i<l.n;i++)if(l.stops[i].color.a<1)return true;
    return false;
}
int blurFor(int target){int v=active()?layer(target).blur:-1;return v<0?appearance::blur:v;}
struct Gradient {
    Ptr<ID2D1LinearGradientBrush> linear;
    Ptr<ID2D1RadialGradientBrush> radial;
    void clear(){linear.Reset();radial.Reset();}
    void draw(ID2D1DeviceContext* dc,const Style& l,D2D1_ROUNDED_RECT rect,bool grouped){
        if(!l.mode||!l.n)return;
        auto b=rect.rect;
        float w=b.right-b.left,h=b.bottom-b.top;
        if(w<=0||h<=0)return;
        D2D1_POINT_2F center{b.left+w*l.x/100,b.top+h*l.y/100};
        if(!linear&&!radial){
            Ptr<ID2D1GradientStopCollection> stops;
            if(FAILED(dc->CreateGradientStopCollection(l.stops,l.n,&stops)))return;
            if(l.mode==3){
                if(FAILED(dc->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(center,{0,0},1,1),stops.Get(),&radial)))return;
            }else if(FAILED(dc->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({0,0},{1,1}),stops.Get(),&linear)))return;
        }
        if(radial){
            radial->SetCenter(center);
            float r=max(w,h)*l.radius*.01f;radial->SetRadiusX(r);radial->SetRadiusY(r);
            radial->SetOpacity(l.intensity*.01f*(grouped||l.opacity<0?1.f:l.opacity*.01f));dc->FillRoundedRectangle(rect,radial.Get());
        }else{
            float a=l.angle*.0174532925f,dx=sinf(a),dy=-cosf(a),span=(abs(dx)*w+abs(dy)*h)*.5f;
            float x=b.left+w*.5f,y=b.top+h*.5f;
            linear->SetStartPoint({x-span*dx,y-span*dy});linear->SetEndPoint({x+span*dx,y+span*dy});
            linear->SetOpacity(l.intensity*.01f*(grouped||l.opacity<0?1.f:l.opacity*.01f));dc->FillRoundedRectangle(rect,linear.Get());
        }
    }
} brushes[15];
void invalidate(){for(auto& b:brushes)b.clear();}
void draw(ID2D1DeviceContext* dc,int target,D2D1_ROUNDED_RECT rect,bool grouped=false){
    if(active()&&target>=0)brushes[target].draw(dc,layer(target),rect,grouped);
}
struct Overlay {
    ID2D1DeviceContext* dc;int target;D2D1_ROUNDED_RECT rect;
    bool grouped=false;
    ~Overlay(){draw(dc,target,rect,grouped);}
};
void refresh();
void open();
void load();
bool matches(const Str&);
}
