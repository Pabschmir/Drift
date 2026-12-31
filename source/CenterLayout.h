#pragma once
#include "LayoutCore.h"
namespace tiles {
enum Id {Net,Blue,Night,Quiet,Brightness,Mode,Picker,Eject,Record,Cpu,Ram,Memory,Disk,Traffic,Gpu,Shot,Ocr,Notes,Translate,Retired19,Awake,Topmost,Clip,Microphone,Convert,Reticle,Count};
constexpr const wchar_t* names[]={L"Network connection",L"Bluetooth",L"Night light",L"Do not disturb",L"Brightness",L"Power modes",L"Color picker",L"Eject devices",L"Record desktop",L"CPU",L"RAM",L"Memory",L"System disk",L"Network speed",L"GPU",L"Screenshot",L"Screen OCR",L"Quick notes",L"Translate",L"",L"Caffeine",L"Always on top",L"Clipboard",L"Mic mute",L"Converter",L"Crosshair"};
static_assert(Retired19==19&&std::size(names)==Count);
struct Config {
    std::vector<int> order{Net,Blue,Night,Quiet,Brightness,Mode,Picker,Eject,Record};
    std::array<int,Count> span{2,2,2,2,4,4,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
    std::array<bool,Count> pinned{true,true,true,true,true};
    void sortPins(){
        pinned[Brightness]=true;
        std::stable_partition(order.begin(),order.end(),[&](int i){return pinned[i];});
    }
    bool has(int id)const{return std::find(order.begin(),order.end(),id)!=order.end();}
    void move(int id,int index){
        if(id==Retired19||id<0||id>=Count)return;
        std::erase(order,id);
        order.insert(order.begin()+std::clamp(index,0,int(order.size())),id);
    }
    void resize(int id,int width){
        if(id<0||id>=Count||id==Mode||id==Brightness)return;
        if(width==2||width==4||(width==1&&id>=Picker))span[id]=width;
    }
};
struct Box{
    int id,x,y,w,h;
    bool contains(int a,int b)const{return x<=a&&a<x+w&&y<=b&&b<y+h;}
};
struct Grid {
    std::vector<Box> cells;
    int total=0,fixed=0;
    Grid(const Config& cfg,bool compact,bool divide=false,bool gallery=false,bool vertical=false){
        if(gallery){
            int count=0;
            for(int id=0;id<Count;id++)if(id!=Retired19&&!cfg.has(id)){
                int y=count/3*80;
                cells.push_back({id,16+count%3*107,y,98,72});
                total=y+72;++count;
            }
            return;
        }
        bool lower=false;
        int col=0,y=0,rh=0;
        for(int id:cfg.order){
            if(id==Retired19)continue;
            if(vertical&&id==Brightness)continue;
            if(divide&&!lower&&!cfg.pinned[id]){
                if(col)y+=rh+8;
                col=rh=0;lower=true;fixed=y;
            }
            int span=cfg.span[id];
            int h=id==Mode?65:id==Brightness?36:id==Night||id==Quiet?40:
                id==Net||id==Blue?(compact?46:54):id>=Cpu&&id<=Gpu?54:compact?38:span==1?56:44;
            auto tile=layoutCore::drift_place_tile(col,y,rh,span,h);
            cells.push_back({id,tile.x,tile.y,tile.width,h});
            col=tile.nextColumn;y=tile.y;rh=tile.rowHeight;
        }
        total=y+rh;
        if(divide&&!lower)fixed=total;
    }
    int hit(int x,int y)const{
        for(auto b:cells)if(b.contains(x,y))return b.id;
        return -1;
    }
    int top(int id)const{for(auto b:cells)if(b.id==id)return b.y;return -1000;}
};
}
