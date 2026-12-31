// Draw just the title to a small child surface. Windows animates overflowing
// text between commits. Changing the clock, hover or volume won't restart it.
struct SongStrip{
    Ptr<IDCompositionVisual2> crop;
    Layer label;
    int start=0,width=0,lastWidth=0;
    float lastScale=0;
    bool playing=false;
    Str line,lastFont;
    void update(bool dragging,Layer& parent=strip,float factor=barFactor(),bool player=false){
        int height=player?28:30,font=player?17:12;
        if(test)return;
        if(width<=0||dragging||(fullscreen && &parent==&strip)){
            if(crop){parent.visual->RemoveVisual(crop.Get());crop.Reset();label={};line.clear();}
            return;
        }
        if(!crop){
            check(comp->CreateVisual(&crop));
            label.init();
            check(crop->AddVisual(label.visual.Get(),TRUE,nullptr));
            check(parent.visual->AddVisual(crop.Get(),TRUE,nullptr));
        }
        float scale=dpi*factor;
        check(crop->SetOffsetX(roundf(start*scale)));
        check(crop->SetOffsetY(player?44*scale:0.f));
        check(crop->SetClip(D2D1::RectF(0,0,width*scale,height*scale)));
        Str title=track.title;
        if(&parent==&strip&&!track.artist.empty())title+=L"  ·  "+track.artist;
        title=compact(title,200);
        if(lastFont==style13::family&&line==title&&playing==track.playing&&lastWidth==width&&scale==lastScale)return;
        lastFont=style13::family;line=title;playing=track.playing;lastWidth=width;lastScale=scale;
        Ptr<IDWriteTextFormat> format;Ptr<IDWriteTextLayout> layout;
        check(dw->CreateTextFormat(style13::face(),style13::fonts(),player?DWRITE_FONT_WEIGHT_SEMI_BOLD:DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,float(font),L"en-US",&format));
        format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        check(dw->CreateTextLayout(line.c_str(),UINT(line.size()),format.Get(),4096,30,&layout));
        DWRITE_TEXT_METRICS metrics{};check(layout->GetMetrics(&metrics));
        float length=ceil(metrics.width)+5;
        bool move=motion::enabled&&length>width&&(length+width+30)*scale<16000;
        float travel=length+30;
        label.draw(move?travel+width:width,height,[&](Paint& p){
            p.text(line,0,0,max(float(width),length),height,font,playing?white:dim,false,player);
            if(move)p.text(line,travel,0,length,height,font,playing?white:dim,false,player);
        },factor);
        label.visual->SetOffsetX(0.f);
        if(!move)return;
        Ptr<IDCompositionAnimation> anim;
        double cycle=1.65+travel/30.;
        if(SUCCEEDED(comp->CreateAnimation(&anim))&&SUCCEEDED(anim->AddCubic(0,0,0,0,0))&&
           SUCCEEDED(anim->AddCubic(1.65,0,-30*scale,0,0))&&SUCCEEDED(anim->AddRepeat(cycle,cycle)))
            label.visual->SetOffsetX(anim.Get());
    }
} songStrip,secondSong,playerSong;
void songBackdrop(Paint& p,int x,int width){
    if(!opt.cover||!track.cover||width<32)return;
    auto& cover=*track.cover;
    Ptr<ID2D1Bitmap> bmp;
    auto prop=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
    if(FAILED(p.dc->CreateBitmap(D2D1::SizeU(cover.w,cover.h),cover.data.data(),cover.w*4,&prop,&bmp)))return;
    float half=min(.5f*cover.h,14.f*cover.w/width);
    auto src=D2D1::RectF(0,cover.h*.5f-half,float(cover.w),cover.h*.5f+half);
    p.dc->DrawBitmap(bmp.Get(),D2D1::RectF(x,1,x+width,29),.43f,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,src);
}
HWND titleWindow=nullptr;
Str foregroundTitle;
int foregroundIndex(){
    for(int i=0;i<int(items.size());i++)if(items[i].owns(titleWindow))return i;
    return -1;
}
void refreshTitle(){
    HWND w=GetForegroundWindow();
    if(w==pop||w==bar||w==dock||w==preview||w==tip)return;
    Str name;
    if(w&&w!=GetShellWindow()&&w!=GetDesktopWindow()&&IsWindowVisible(w)){
        wchar_t text[384]{};GetWindowTextW(w,text,int(size(text)));name=compact(text,120);
    }
    titleWindow=w;
    if(name!=foregroundTitle){foregroundTitle=name;drawBar();}
}
void titleActions(){
    int i=foregroundIndex();
    if(i>=0&&matchesDockWindow(items[i],titleWindow))menu(i,-1,MenuOrigin::DesktopBar);
}
