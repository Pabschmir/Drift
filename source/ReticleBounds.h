#pragma once
namespace reticle {
struct Bounds {int x,y,w,h;};
inline Bounds bounds(const unsigned char* bgra,int w,int h){
    int left=w,top=h,right=-1,bottom=-1;
    for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(bgra[(y*w+x)*4+3]){
        if(x<left)left=x;
        if(x>right)right=x;
        if(y<top)top=y;
        bottom=y;
    }
    if(right<0)return {};
    return {left,top,right-left+1,bottom-top+1};
}
}
