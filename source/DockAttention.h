#pragma once
void reveal();
namespace attention {
ULONGLONG holdUntil=0;
void bounce(Sprite& sprite){
    if(!motion::enabled)return;
    Ptr<IDCompositionAnimation> jump;
    check(comp->CreateAnimation(&jump));
    float unit=dpi*dockFactor(),base=3*unit;
    double t=0;
    // Two parabolic arcs, each landing at the baseline before the next hop.
    for(float height:{12.f,5.f}){
        float span=motion::scaledDuration(height>6?.34f:.23f);
        float velocity=4*height*unit/span;
        check(jump->AddCubic(t,base,-velocity,velocity/span,0));
        t+=span;
    }
    check(jump->End(t,base));
    check(sprite.visual->SetOffsetY(jump.Get()));
}
void notify(Sprite& sprite){
    if(plusui::revealAlerts&&autoDock){
        holdUntil=GetTickCount64()+3200;
        if(!test)reveal();
    }
    bounce(sprite);
}
}
