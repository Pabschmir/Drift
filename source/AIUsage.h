namespace ai {
Art logo(int id,bool light){
    static Art cache[4][2];
    auto& image=cache[id][light];
    if(!image){
        auto res=FindResourceW(nullptr,MAKEINTRESOURCEW(126+id),RT_RCDATA);
        if(!res)return {};
        Ptr<IStream> stream;
        stream.Attach(SHCreateMemStream((BYTE*)LockResource(LoadResource(nullptr,res)),SizeofResource(nullptr,res)));
        Ptr<IWICBitmapDecoder> decoder;Ptr<IWICBitmapFrameDecode> frame;
        if(stream&&SUCCEEDED(wic->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&decoder))&&SUCCEEDED(decoder->GetFrame(0,&frame))){
            image=fromWic(frame.Get());
            if(light&&image)for(size_t i=0;i<image->data.size();i+=4)for(int k=0;k<3;k++)image->data[i+k]/=6;
        }
    }
    return image;
}
void mark(Paint& p,float x,float y){
    int n=current.left[0]<0?current.left[1]:current.left[1]<0?current.left[0]:min(current.left[0],current.left[1]);
    p.dc->DrawEllipse(D2D1::Ellipse({x,y},11.6f,11.6f),p.ink(white,.20f),2);
    auto point=[=](int i){float a=.062831853f*i;return D2D1::Point2F(x+11.6f*sinf(a),y-11.6f*cosf(a));};
    for(int i=0;i<max(n,n==0?2:0);i++)p.dc->DrawLine(point(i),point(i+1),p.ink(color(n)),2);
    if(auto art=logo(studioPrefs::provider,p.light))paintLogo(p,art,x-7,y-7,14);
}
Str resetLabel(int i){
    time_t stamp=current.reset[i];if(!stamp)return L"Reset unavailable";
    tm local{};if(localtime_s(&local,&stamp))return L"";
    wchar_t buf[48]{};wcsftime(buf,48,L"Resets %a %H:%M",&local);return buf;
}
void paint(Paint& p,bool full){
    auto k=studioPrefs::provider;
    p.glass(1,1,342,full?292:181,19,clamp(tint(),.83f,.96f));
    mark(p,31,28);p.text(studioPrefs::providers[k],53,12,120,32,16,white,false,true);
    if(full)p.glyph(0xE713,312,28,16);
    p.text(age(),157,12,full?134:167,32,11,dim,false,false,false,true);
    for(int i=0;i<2;i++){
        float y=51+i*(full?76:49);int pct=current.left[i];UINT ink=color(pct);
        p.glyph(i?0xE787:0xE823,27,y+11,13,dim);
        p.text(i?L"Week":L"Session",42,y,115,22,13);
        p.text(value(i),170,y,152,22,13,ink,false,true,false,true);
        p.box(21,y+28,302,6,3,white,.14f);
        if(pct>0)p.box(21,y+28,max(5.f,3.02f*pct),6,3,ink,.92f);
        if(full)p.text(resetLabel(i),21,y+38,300,22,11,dim);
    }
    p.text(current.source.empty()?L"No data · Link usage in AI settings":current.source,21,full?203:149,305,25,12,dim);
    if(full)for(int i=0;i<2;i++){
        p.box(18+i*158,244,149,34,12,i?accent:white,i?.22f:.08f);
        p.text(i?L"Open "+studioPrefs::providers[k]:Str(L"Sync now"),18+i*158,244,149,34,13,white,true,true);
    }
}
void hint(){
    for(auto& b:buttons)if(b.id==USAGE_BUTTON){
        tooltip.draw(344,183,[](Paint& p){paint(p,false);});check(comp->Commit());
        auto pt=byBar(bx(b.x+b.w/2),px(344),px(183));
        SetWindowPos(tip,HWND_TOPMOST,pt.x,pt.y,px(344),px(183),SWP_NOACTIVATE|SWP_SHOWWINDOW);return;
    }
}
}