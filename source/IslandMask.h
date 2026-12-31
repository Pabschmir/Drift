// One logical silhouette drives D2D, compositor backdrops, hit regions and the lens.
namespace islands {
struct Shape {
    int left,width,height,top,kind,curve;
    bool bottom;
    bool operator==(const Shape&)const=default;
    float progress()const{return (height-4)/26.f;}
    float radius()const{return kind==1?min(14.f,14.f*curve/100):height==4?2.f:0.f;}
    float shoulder()const{return 14.f*curve/100*progress();}
    float inset(float t)const{
        if(kind==1||height==4){
            float r=radius(),d=max(0.f,r-height*min(t,1-t));
            return r-sqrtf(max(0.f,r*r-d*d));
        }
        return (width-min(74,width))*.5f*(1-progress())+notch::inset(t)*shoulder()/14;
    }
};
struct Set {
    array<Shape,3> part{};
    bool operator==(const Set&)const=default;
};
Set current(){
    Set s;int i=0;
    for(auto [x,w]:islandParts()){
        bool pill=plusui::island==1,bottom=opt.barEdge==ABE_BOTTOM;
        int h=pill?28:notch::depth(i);
        if(h==4){x+=(w-74)/2;w=74;}
        s.part[i++]={x,w,h,pill?1:bottom?30-h:0,plusui::island,appearance::radius,bottom};
    }
    return s;
}
struct Cache {
    Ptr<ID2D1PathGeometry> path;
    Set last{};
    float scale=0;
    ID2D1PathGeometry* get(const Set& shapes,float factor){
        if(path&&last==shapes&&factor==scale)return path.Get();
        Ptr<ID2D1Factory> factory;d2->GetFactory(&factory);
        Ptr<ID2D1PathGeometry> next;check(factory->CreatePathGeometry(&next));
        Ptr<ID2D1GeometrySink> sink;check(next->Open(&sink));
        for(auto s:shapes.part)if(s.height){
            for(int n=0;n<=121;++n){
                float t=(n<=60?n:121-n)/60.f;
                auto m=s.inset(t);
                D2D1_POINT_2F pt{(s.left+(n<=60?m:s.width-m))*factor,(s.top+(s.bottom?1-t:t)*s.height)*factor};
                if(!n)sink->BeginFigure(pt,D2D1_FIGURE_BEGIN_FILLED);else sink->AddLine(pt);
            }
            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        }
        check(sink->Close());last=shapes;scale=factor;path=next;return path.Get();
    }
} logical,physical;
}
void islandShape(Paint& p,int left,int span,int index){
    const auto s=islands::current().part[index];if(!s.height)return;
    if(s.height==4){p.box(s.left,s.top,s.width,4,2,accent,.91f);return;}
    p.component=7+index;p.glass(left,s.top,span,s.height,0,tint());p.component=-1;
}
