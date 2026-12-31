#pragma once
// Input is premultiplied BGRA. Trace the inside of the alpha boundary and
// strong colour transitions, so opaque tiles retain internal logo details.
namespace dockOutline {
inline Art trace(const Art& src){
    if(!src||!src->w||!src->h||src->w>256||src->h>256||
        src->data.size()!=size_t(src->w)*src->h*4)return {};
    auto out=make_shared<Pixels>();
    out->w=src->w;out->h=src->h;out->data.resize(src->data.size());
    const int w=src->w,h=src->h,r=max(1,(min(w,h)+31)/64);
    const int offsets[][2]={{-r,0},{r,0},{0,-r},{0,r}};
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        const int i=4*(y*w+x);
        const auto* p=src->data.data()+i;
        if(!p[3])continue;
        int edge=0;
        for(auto& offset:offsets){
            int u=x+offset[0],v=y+offset[1];
            if(u<0||v<0||u>=w||v>=h){edge=p[3];break;}
            const auto* q=src->data.data()+4*(v*w+u);
            edge=max(edge,p[3]-q[3]);
            if(min(p[3],q[3])>160){
                int contrast=0;
                for(int k=0;k<3;k++)contrast=max(contrast,abs(p[k]-q[k]));
                edge=max(edge,(contrast-abs(p[3]-q[3])-24)*3);
            }
        }
        auto alpha=BYTE(min(edge,int(p[3])));
        for(int k=0;k<4;k++)out->data[i+k]=alpha;
    }
    return out;
}
// UI-thread only. Limit to 2 MiB of mask pixels and never retain source art.
inline Art mask(const Art& src){
    if(!src)return {};
    struct Entry{weak_ptr<Pixels> source;Art mask;};
    static map<const Pixels*,Entry> cache;
    static size_t bytes=0;
    auto it=cache.find(src.get());
    if(it!=cache.end()){
        if(!it->second.source.expired())return it->second.mask;
        bytes-=it->second.mask->data.size();cache.erase(it);
    }
    auto art=trace(src);
    if(!art)return src;
    while(cache.size()>=96||bytes+art->data.size()>2*1024*1024){
        auto victim=cache.begin();
        bytes-=victim->second.mask->data.size();cache.erase(victim);
    }
    bytes+=art->data.size();cache.emplace(src.get(),Entry{src,art});
    return art;
}
}
