#pragma once
Art readStartArt(const Str& file,UINT edge=128){
    if(file.empty())return {};
    Ptr<IWICImagingFactory> f;Ptr<IWICBitmapDecoder> d;Ptr<IWICBitmapFrameDecode> frame;Ptr<IWICBitmapScaler> scaler;
    UINT w=0,h=0;
    if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&f)))||
       FAILED(f->CreateDecoderFromFilename(file.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&d))||
       FAILED(d->GetFrame(0,&frame))||FAILED(frame->GetSize(&w,&h))||!w||!h||max(w,h)>16384)return {};
    UINT frames=0;
    if(edge>128&&SUCCEEDED(d->GetFrameCount(&frames))){
        for(UINT i=1;i<min(frames,32u);i++){
            Ptr<IWICBitmapFrameDecode> next;UINT nx=0,ny=0;
            if(SUCCEEDED(d->GetFrame(i,&next))&&SUCCEEDED(next->GetSize(&nx,&ny))&&nx&&ny&&max(nx,ny)<=4096&&
               max(nx,ny)>max(w,h)){frame=next;w=nx;h=ny;}
        }
    }
    edge=min(edge,max(w,h));
    if(FAILED(f->CreateBitmapScaler(&scaler))||FAILED(scaler->Initialize(frame.Get(),max(1u,w*edge/max(w,h)),max(1u,h*edge/max(w,h)),WICBitmapInterpolationModeFant)))return {};
    return fromWic(scaler.Get());
}
