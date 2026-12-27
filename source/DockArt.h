#pragma once
// A temporary extraction failure should never blank an existing icon.
bool updateIconArt(Art& current,const Art& next){
    if(!next||next->data.empty())return false;
    if(current&&current->w==next->w&&current->h==next->h&&current->data==next->data)return false;
    current=next;
    return true;
}
// Decode once on the icon worker. Ignore faint outer shadows when finding
// the visible bounds, then center in a square without stretching the artwork.
Art fitAppIcon(const Art& image){
    if(!image||!image->w||!image->h||image->data.size()!=size_t(image->w)*image->h*4)return image;
    int width=int(image->w),height=int(image->h);
    int x0=width,y0=height,x1=0,y1=0;
    for(int y=0;y<height;++y)for(int x=0;x<width;++x){
        if(image->data[(y*width+x)*4+3]<24)continue;
        x0=min(x0,x);y0=min(y0,y);x1=max(x1,x+1);y1=max(y1,y+1);
    }
    int side=max(x1-x0,y1-y0);
    if(side<=0||(side==width&&side==height))return image;
    auto out=make_shared<Pixels>();
    out->w=out->h=side;
    out->data.resize(size_t(side)*side*4);
    int left=(side-(x1-x0))/2,topPad=(side-(y1-y0))/2;
    for(int y=y0;y<y1;y++){
        auto src=image->data.begin()+4*(y*width+x0);
        auto dst=out->data.begin()+4*((topPad+y-y0)*side+left);
        copy_n(src,(x1-x0)*4,dst);
    }
    return out;
}
