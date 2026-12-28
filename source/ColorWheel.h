#pragma once
// RGB throughout, except the BGRA texture consumed by Direct2D.
namespace wheel {
struct HSV{
    float hue=0,saturation=0,value=1;
    explicit HSV(UINT c){
        float r=((c>>16)&255)/255.f,g=((c>>8)&255)/255.f,b=(c&255)/255.f;
        value=max({r,g,b});float d=value-min({r,g,b});
        if(d>0){
            saturation=d/value;
            hue=(value==r?(g-b)/d:value==g?2+(b-r)/d:4+(r-g)/d)/6;
            if(hue<0)hue+=1;
        }
    }
    UINT rgb()const{
        auto channel=[&](float offset){
            float k=fmodf(offset+hue*6,6);
            return UINT(lround(255*value*(1-saturation*clamp(min(k,4-k),0.f,1.f))));
        };
        return channel(5)<<16|channel(3)<<8|channel(1);
    }
    void pick(float x,float y){
        hue=atan2f(y,x)/6.2831853f;if(hue<0)hue+=1;
        saturation=min(1.f,hypotf(x,y)/90);
    }
};
Art disk(){
    static Art cached;
    if(cached)return cached;
    cached=make_shared<Pixels>();cached->w=cached->h=360;cached->data.resize(360*360*4);
    HSV c(0xffffff);
    for(int y=0;y<360;y++)for(int x=0;x<360;x++){
        float a=(x-179.5f)*.5f,b=(y-179.5f)*.5f;
        if(a*a+b*b>8100)continue;
        c.pick(a,b);UINT color=c.rgb();
        BYTE* pixel=cached->data.data()+(y*360+x)*4;
        pixel[0]=BYTE(color);pixel[1]=BYTE(color>>8);pixel[2]=BYTE(color>>16);pixel[3]=255;
    }
    return cached;
}
void swatch(Paint& p,float x,float y,float r,UINT rgb){
    p.brush->SetColor(D2D1::ColorF(rgb));
    p.dc->FillEllipse(D2D1::Ellipse({x,y},r,r),p.brush.Get());
}
void draw(Paint& p,HSV color){
    p.glass(1,1,280,298,17,.98f);
    p.text(L"Custom color",18,7,200,32,15,white,false,true);
    paintLogo(p,disk(),20,46,180);
    p.box(20,46,180,180,90,0,1-color.value);
    float angle=color.hue*6.2831853f,rad=color.saturation*90;
    int x=lround(110+rad*cosf(angle)),y=lround(136+rad*sinf(angle));
    swatch(p,x,y,7,0x111111);swatch(p,x,y,6,0xffffff);swatch(p,x,y,4,color.rgb());
    for(int i=0;i<180;i++){
        auto c=color;c.value=1-i/179.f;
        p.brush->SetColor(D2D1::ColorF(c.rgb()));
        p.dc->FillRectangle({226,46.f+i,248,47.f+i},p.brush.Get());
    }
    float row=46+(1-color.value)*179;
    p.box(221,row-3,32,6,3,0);p.box(222,row-2,30,4,2,0xffffff);
    swatch(p,31,263,12,color.rgb());
    wchar_t hex[12];swprintf_s(hex,L"#%06X",color.rgb());
    p.text(hex,52,246,86,34,13,white,false,true);
    p.text(L"Cancel",133,246,63,34,12,dim,true);
    p.box(201,247,64,32,10,accent);p.text(L"Apply",201,246,64,34,12,night,true,true);
}
int chooseColor(UINT initial){
    if(test||inMenu)return -1;
    POINT pt{};GetCursorPos(&pt);
    MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&mi);
    auto r=mi.rcWork;
    int left=clamp(int(pt.x)-px(141),int(r.left),max(int(r.left),int(r.right)-px(282)));
    int top=clamp(int(pt.y)-px(136),int(r.top),max(int(r.top),int(r.bottom)-px(300)));
    HWND w=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOACTIVATE|WS_EX_NOREDIRECTIONBITMAP,
        L"STATIC",L"Custom color",WS_POPUP,left,top,px(282),px(300),nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!w)return -1;
    inMenu=true;int answer=-1,drag=0;auto owner=GetForegroundWindow();
    try{
        Panel surface;surface.attach(w);HSV c(initial);
        auto paint=[&]{
            surface.draw(282,300,[&](Paint& p){p.light=plusui::isLight(!(mi.dwFlags&MONITORINFOF_PRIMARY));draw(p,c);});
            check(comp->Commit());
        };
        paint();ShowWindow(w,SW_SHOWNOACTIVATE);SetCapture(w);
        MSG msg{};
        while(!closing&&GetCapture()==w){
            if(GetMessageW(&msg,nullptr,0,0)<=0){PostQuitMessage(int(msg.wParam));break;}
            int x=int((msg.pt.x-left)/dpi),y=int((msg.pt.y-top)/dpi);
            if(msg.message==WM_KEYDOWN){
                if(msg.wParam==VK_ESCAPE)break;
                if(msg.wParam==VK_RETURN){answer=int(c.rgb());break;}
                continue;
            }
            if(msg.message==WM_RBUTTONDOWN)break;
            if(msg.message==WM_LBUTTONUP){drag=0;continue;}
            if(msg.message==WM_LBUTTONDOWN){
                if(x<0||x>=282||y<0||y>=300)break;
                if(y>=246&&y<=280&&x>=133){if(x>=201&&x<=265)answer=int(c.rgb());break;}
                if(hypotf(x-110,y-136)<=92)drag=1;
                if(x>=215&&x<=260&&y>=39&&y<=233)drag=2;
            }
            if(msg.message==WM_LBUTTONDOWN||msg.message==WM_MOUSEMOVE){
                if(drag==1)c.pick(x-110,y-136);
                if(drag==2)c.value=clamp(1-(y-46)/179.f,0.f,1.f);
                if(drag)paint();
                continue;
            }
            TranslateMessage(&msg);DispatchMessageW(&msg);
            if(GetForegroundWindow()!=owner)break;
        }
    }catch(...){answer=-1;}
    if(GetCapture()==w)ReleaseCapture();
    DestroyWindow(w);inMenu=false;return answer;
}
}
