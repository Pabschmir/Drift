#pragma once
// Fixed-width C ABI. No allocator, callbacks or handles cross the language boundary.
namespace layoutCore {
struct Placement { int x,y,width,rowHeight,nextColumn; };
static_assert(sizeof(int)==4 && sizeof(Placement)==20);
#ifdef DRIFT_RUST_LAYOUT
extern "C" Placement drift_place_tile(int,int,int,int,int);
extern "C" int drift_settings_hit(int,int,int,int,int,int,int);
constexpr auto backend="Rust";
#else
constexpr auto backend="C++";
inline Placement drift_place_tile(int col,int y,int row,int span,int height){
    if(col+span>4){y+=row+8;col=row=0;}
    return {16+col*80,y,80*span-8,std::max(row,height),col+span};
}
inline int drift_settings_hit(int x,int y,int step,int columns,int pitch,int height,int count){
    if(x<0||y<0||step<=10||pitch<=0||columns<1||columns>2)return -1;
    int col=x/step;
    if(col>=columns||x%step>=step-10||y%pitch>=height)return -1;
    long long index=1LL*(y/pitch)*columns+col;
    return index<count?int(index):-1;
}
#endif
}
namespace layoutCore {
struct Batch { unsigned cells[32]; };
struct Spring { float x,velocity; };
#ifdef DRIFT_RUST_LAYOUT
extern "C" unsigned drift_history(unsigned,unsigned);
extern "C" Batch drift_grid(Batch);
extern "C" unsigned drift_module(unsigned,unsigned,unsigned,unsigned,unsigned);
extern "C" Spring drift_step(float,float,float,float,float,float);
#else
inline unsigned drift_history(unsigned state,unsigned action){
    unsigned slot=(state&255)%33,past=std::min(32u,(state>>8)&255),future=std::min(32-past,state>>16);
    if(!action){slot=(slot+1)%33;past=std::min(32u,past+1);future=0;}
    else if(action==1&&past){slot=(slot+32)%33;--past;++future;}
    else if(action==2&&future){slot=(slot+1)%33;++past;--future;}
    return slot|(past<<8)|(future<<16);
}
inline Batch drift_grid(Batch input){
    Batch out{};unsigned busy[132]{};
    for(unsigned priority=0;priority<4;priority++)for(int i=0;i<32;i++){
        unsigned n=input.cells[i];if(!n||((n>>16)&3)!=priority)continue;
        int w=std::clamp(int(n&255),1,4),h=std::clamp(int((n>>8)&255),1,4);
        for(int step=0;step<512;step++){
            int at=(std::max(0,int(n>>20)-1)+step)%512,col=at%4,row=at/4;
            if(col+w>4)continue;
            unsigned mask=((1u<<w)-1)<<col;bool free=true;
            for(int k=0;k<h;k++)if(busy[row+k]&mask)free=false;
            if(!free)continue;
            for(int k=0;k<h;k++)busy[row+k]|=mask;
            out.cells[i]=at+1;break;
        }
    }
    return out;
}
inline unsigned drift_module(unsigned k,unsigned w,unsigned h,unsigned s,unsigned f){
    w=std::clamp(w,1u,4u);h=std::clamp(h,1u,4u);
    if(k==4||k==26){if(w==1)h=std::max(2u,h);else h=1;}
    else if(k==5){w=4;h=1;}
    else if(k<=3||k==27||k==28)w=std::max(2u,w);
    return (k&255)|(w<<8)|(h<<12)|(std::min(511u,s)<<16)|((f&3)<<25);
}
inline Spring drift_step(float x,float v,float target,float omega,float dt,float decay){
    float d=x-target,b=v+omega*d;return {target+(d+b*dt)*decay,(v-omega*b*dt)*decay};
}
#endif
}
