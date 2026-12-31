#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <map>
#include <memory>
#include <vector>
using namespace std;
using BYTE=unsigned char;
struct Pixels{unsigned w=0,h=0;vector<BYTE> data;};
using Art=shared_ptr<Pixels>;
#include "../source/DockOutline.h"

int main(){
    assert(!dockOutline::mask({}));
    auto src=make_shared<Pixels>();
    src->w=src->h=9;
    assert(!dockOutline::trace(src));
    src->data.resize(9*9*4);
    auto index=[](int x,int y){return 4*(y*9+x);};
    for(int y=1;y<8;y++)for(int x=1;x<8;x++)src->data[index(x,y)+3]=255;
    src->data[index(1,1)+3]=128;
    auto before=src->data;
    auto mask=dockOutline::mask(src);
    assert(mask==dockOutline::mask(src)&&before==src->data);
    assert(mask->data[index(0,0)+3]==0&&mask->data[index(1,1)+3]==128);
    assert(mask->data[index(2,1)+3]==255&&mask->data[index(4,4)+3]==0);
    auto tile=make_shared<Pixels>(*src);
    for(int i=3;i<int(tile->data.size());i+=4)tile->data[i]=255;
    tile->data[index(4,4)]=255;
    auto line=dockOutline::mask(tile);
    assert(line->data[index(4,4)+3]==255&&line->data[index(2,2)+3]==0);
    assert(line->data[index(0,0)+3]==255);
    for(int i=0;i<150;i++){
        auto next=make_shared<Pixels>();
        next->w=next->h=128;
        next->data.resize(128*128*4,255);
        auto a=dockOutline::mask(next);
        assert(a->data[3]==255&&a->data[4*64*128+64*4+3]==0);
    }
}
