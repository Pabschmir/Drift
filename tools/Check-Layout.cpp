// Compare the production ABI with the C++ fallback over real panel sizes.
#include <algorithm>
#include <cstdio>
#include "../source/LayoutCore.h"

extern "C" layoutCore::Placement drift_place_tile(int,int,int,int,int);
extern "C" int drift_settings_hit(int,int,int,int,int,int,int);
#include <chrono>
#include <cmath>
extern "C" layoutCore::Batch drift_grid(layoutCore::Batch);
extern "C" unsigned drift_module(unsigned,unsigned,unsigned,unsigned,unsigned);
extern "C" unsigned drift_history(unsigned,unsigned);
extern "C" layoutCore::Spring drift_step(float,float,float,float,float,float);
int main(){
    unsigned seed=17,state=0;
    auto random=[&](){seed=seed*1664525+1013904223;return seed;};
    for(int n=0;n<10000;n++){
        layoutCore::Batch batch{};
        unsigned action=random()%3;
        if(drift_history(state,action)!=layoutCore::drift_history(state,action))return 4;
        state=drift_history(state,action);
        for(auto& word:batch.cells){
            unsigned w=random()%6,h=random()%6,k=random()%31,cell=random()%512,flags=random()%4;
            auto m=drift_module(k,w,h,cell,flags);
            if(m!=layoutCore::drift_module(k,w,h,cell,flags))return 5;
            word=((m>>8)&15)|(((m>>12)&15)<<8)|((random()%3)<<16)|((cell+1)<<20);
        }
        auto a=::drift_grid(batch),b=layoutCore::drift_grid(batch);
        bool occupied[524]{};
        for(int i=0;i<32;i++){
            if(!a.cells[i]||a.cells[i]!=b.cells[i])return 6;
            int cell=a.cells[i]-1,w=batch.cells[i]&255,h=(batch.cells[i]>>8)&255;
            if(cell%4+w>4)return 7;
            for(int y=0;y<h;y++)for(int x=0;x<w;x++){
                int index=cell+4*y+x;if(occupied[index])return 8;occupied[index]=true;
            }
        }
        float t=n%61,f=std::exp(-.04f*t);
        auto u=drift_step(n,1,300,.04f,t,f),v=layoutCore::drift_step(n,1,300,.04f,t,f);
        if(std::abs(u.x-v.x)>.002f||std::abs(u.velocity-v.velocity)>.002f)return 9;
    }
    for(auto solve:{&layoutCore::drift_grid,&drift_grid}){
        layoutCore::Batch batch{};for(auto& v:batch.cells)v=(1<<20)|0x202;
        auto start=std::chrono::steady_clock::now();unsigned checksum=0;
        for(int i=0;i<30000;i++){
            batch.cells[i%32]=((i%63+1)<<20)|0x202;
            checksum+=solve(batch).cells[i%32];
        }
        std::printf("32 controls (%s) %.2f us/grid, checksum %u\n",solve==&drift_grid?"Rust":"C++",
            std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/30000,checksum);
    }
    std::puts("10,000 grid, serialization, history and spring comparisons passed");
    long long checked=0;
    for(int col=0;col<=4;col++)for(int y:{0,64,1024})for(int row:{0,36,40,54,65})
    for(int span:{1,2,4})for(int h:{36,38,40,44,46,54,56,65}){
        auto a=layoutCore::drift_place_tile(col,y,row,span,h);
        auto b=drift_place_tile(col,y,row,span,h);
        if(a.x!=b.x||a.y!=b.y||a.width!=b.width||a.rowHeight!=b.rowHeight||a.nextColumn!=b.nextColumn)return 1;
        ++checked;
    }
    for(int width:{658,808,1134,1135,1200,1920,3840})for(int cols:{1,2}){
        int step=(width-213)/cols;
        for(int x=-2;x<=width;x++)for(int y=-1;y<640;y++){
            int a=layoutCore::drift_settings_hit(x,y,step,cols,54,50,10*cols);
            int b=drift_settings_hit(x,y,step,cols,54,50,10*cols);
            if(a!=b){std::fprintf(stderr,"Mismatch at %d x %d, width %d, cols %d\n",x,y,width,cols);return 2;}
            ++checked;
        }
    }
    if(drift_settings_hit(0,0,0,1,54,50,1)!=-1||drift_settings_hit(5,2,451,2,0,50,12)!=-1)return 3;
    std::printf("%lld placement and hit-test comparisons passed\n",checked);
}
