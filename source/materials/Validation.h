// Only linked to the synthetic validation path. Never map a live frame.
void save(PCWSTR path,bool measure=false){
    if(interactive||monitor.session||chain)throw E_ACCESSDENIED;
    D3D11_TEXTURE2D_DESC desc{};target->GetDesc(&desc);
    desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;desc.BindFlags=0;
    Ptr<ID3D11Texture2D> staging;check(gpu->CreateTexture2D(&desc,nullptr,&staging));
    renderer.ctx->CopyResource(staging.Get(),target.Get());
    D3D11_MAPPED_SUBRESOURCE pixels{};
    check(renderer.ctx->Map(staging.Get(),0,D3D11_MAP_READ,0,&pixels));
    if(measure){
        auto channel=[&](int x,int y){return ((BYTE*)pixels.pData)[y*pixels.RowPitch+x*4+1];};
        int center=0,moved=0,total=0;
        auto peak=[&](int y,int side){
            int k=121;
            for(int x=122;x<151;++x)if(channel(x+side,y)>channel(k+side,y))k=x;
            return k;
        };
        int off=peak(110,0),on=peak(110,560);
        fprintf(stdout,"Grid x at row 110: %d off, %d on. Row 158: %d off, %d on.\n",off,on,peak(158,0),peak(158,560));
        if(abs(on-off)<3||abs(peak(158,0)-peak(158,560))>1)throw E_FAIL;
        for(int y=108;y<352;y++)for(int x=73;x<487;x++){
            int diff=abs(channel(x,y)-channel(x+560,y));
            if(x>138&&x<419&&y>195&&y<262){
                BYTE* rgb=(BYTE*)pixels.pData+y*pixels.RowPitch+x*4;
                for(int c=0;c<3;c++)center=max(center,abs(rgb[c]-rgb[c+560*4]));
            }
            if(x>144&&x<415&&y>108&&y<140){total++;moved+=diff>15;}
        }
        fprintf(stdout,"Foreground region peak RGB delta %d / 255. Top edge changed %d of %d pixels.\n",center,moved,total);
        if(center>2||moved<100)throw E_FAIL;
    }
    Ptr<IWICStream> stream;check(wic->CreateStream(&stream));
    check(stream->InitializeFromFilename(path,GENERIC_WRITE));
    Ptr<IWICBitmapEncoder> encoder;
    check(wic->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder));
    check(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache));
    Ptr<IWICBitmapFrameEncode> frame;check(encoder->CreateNewFrame(&frame,nullptr));
    check(frame->Initialize(nullptr));check(frame->SetSize(W,desc.Height));
    auto fmt=GUID_WICPixelFormat32bppBGRA;
    check(frame->SetPixelFormat(&fmt));
    check(frame->WritePixels(desc.Height,pixels.RowPitch,pixels.RowPitch*desc.Height,(BYTE*)pixels.pData));
    check(frame->Commit());check(encoder->Commit());
    renderer.ctx->Unmap(staging.Get(),0);
}
void benchmark(int level){
    quality=level;material=0;pattern=5;
    auto context=renderer.ctx.Get();
    for(int i=0;i<6;i++)render(i*.03f);
    auto query=[](D3D11_QUERY kind){
        Ptr<ID3D11Query> q;D3D11_QUERY_DESC desc{kind,0};
        check(gpu->CreateQuery(&desc,&q));return q;
    };
    auto freq=query(D3D11_QUERY_TIMESTAMP_DISJOINT),a=query(D3D11_QUERY_TIMESTAMP),b=query(D3D11_QUERY_TIMESTAMP);
    auto wait=[&](ID3D11Query* q,void* dst,UINT n){
        HRESULT hr;auto start=GetTickCount64();
        while((hr=context->GetData(q,dst,n,0))==S_FALSE){if(GetTickCount64()-start>15000)throw E_FAIL;Sleep(1);}
        check(hr);
    };
    constexpr int frames=180;
    context->Begin(freq.Get());context->End(a.Get());
    auto t=chrono::steady_clock::now();
    for(int i=0;i<frames;++i)render(i/30.f);
    context->End(b.Get());context->End(freq.Get());context->Flush();
    D3D11_QUERY_DATA_TIMESTAMP_DISJOINT data{};UINT64 first,last;
    wait(freq.Get(),&data,sizeof(data));wait(a.Get(),&first,sizeof(first));wait(b.Get(),&last,sizeof(last));
    double ms=chrono::duration<double,milli>(chrono::steady_clock::now()-t).count()/frames;
    fprintf(stdout,"Quality %d, %d frames, 1120x448, GPU timeline %.3f ms/frame, wall %.3f ms/frame\n",
        level,frames,data.Disjoint||!data.Frequency?-1.:1000.*(last-first)/data.Frequency/frames,ms);
}
void testControls(){
    if(interactive||chain||monitor.session)throw E_ACCESSDENIED;
    pattern=0;material=0;quality=2;
    D3D11_TEXTURE2D_DESC desc{};target->GetDesc(&desc);
    desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;desc.BindFlags=0;
    Ptr<ID3D11Texture2D> staging;check(gpu->CreateTexture2D(&desc,nullptr,&staging));
    auto sample=[&](){
        render(0,pattern!=1);
        renderer.ctx->CopyResource(staging.Get(),target.Get());
        D3D11_MAPPED_SUBRESOURCE data{};
        check(renderer.ctx->Map(staging.Get(),0,D3D11_MAP_READ,0,&data));
        vector<UINT> rgb;
        rgb.reserve(W*H/2);
        for(int y=0;y<H;y++){
            auto row=(UINT*)((BYTE*)data.pData+data.RowPitch*y);
            rgb.insert(rgb.end(),row+W/2,row+W);
        }
        renderer.ctx->Unmap(staging.Get(),0);
        return rgb;
    };
    pattern=1;
    auto neutral=sample();int error=0;
    for(auto px:neutral)error=max({error,abs(int(px&255)-int((px>>8)&255)),abs(int(px&255)-int((px>>16)&255))});
    fprintf(stdout,"Neutral checker maximum channel difference %d / 255\n",error);
    if(error>1)throw E_FAIL;
    save(L"Neutral.png");
    pattern=0;
    auto baseline=sample();
    for(int i=0;i<=16;i++){
        if(i==16)presets[0].tint=0xaf6622;
        else presets[0].v[i]=i==15?135:maximum[i];
        auto pixels=sample();size_t count=0;
        for(size_t j=0;j<baseline.size();j++)if(pixels[j]!=baseline[j])++count;
        fprintf(stdout,"Control %02d: %zu changed pixels\n",i,count);
        if(!count)throw E_FAIL;
        presets[0]=optics::defaults[0];
    }
}
void validate(){
    testControls();
    const wchar_t* files[]={L"Grid.png",L"Checker.png",L"Wallpaper.png",L"Light.png",L"Dark.png",L"Moving.png"};
    for(pattern=0;pattern<6;pattern++){
        if(pattern<2)presets[0].v[1]=0;
        else presets[0]=optics::defaults[0];
        render(0);save(files[pattern],pattern==0);
    }
    pattern=2;
    for(material=1;material<6;material++){render(0);save((Str(materials[material])+L".png").c_str());}
    material=0;pattern=5;
    for(int i=0;i<32;i++){render(i/36.f);save((L"Motion-"+to_wstring(i)+L".png").c_str());}
    for(int q=0;q<=2;q++)benchmark(q);
    pattern=2;resize(W,F);render(0);save(L"Controls.png");
}
