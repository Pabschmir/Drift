#include "../source/MediaCadence.h"
#include "../source/ReticleBounds.h"
#include "../source/Layout.h"
#include "../source/CenterLayout.h"
#include "../source/Units.h"
#include <cmath>
#include <cassert>
#include <random>
#include <iostream>
using namespace std;
int main(){
    using namespace layout;
    assert(cadence::interval(true,false,false,false,false,false,false)==0);
    assert(cadence::interval(true,false,false,false,true,true,true)==0);
    assert(cadence::interval(true,false,false,false,false,true,false)==500);
    assert(cadence::interval(true,true,false,false,false,false,false)==24);
    assert(cadence::interval(true,false,false,false,true,false,false)==45);
    assert(cadence::interval(true,false,false,true,true,false,false)==45);
    assert(cadence::interval(true,false,false,true,true,false,true)==200);
    cout<<"PASS idle, game, lyrics and active media scheduling\n";
    {
        mt19937 rng(928);
        for(int n=25;n<=151;n+=2){
            vector<unsigned char> image(n*n*4);
            assert(!reticle::bounds(image.data(),n,n).w);
            for(int k=0;k<24;k++){
                int x=rng()%n,y=rng()%n;
                image[4*(y*n+x)+3]=1;
                auto b=reticle::bounds(image.data(),n,n);
                assert(b.w>=1&&b.h>=1&&b.x>=0&&b.y>=0&&b.x+b.w<=n&&b.y+b.h<=n);
                for(int j=0;j<n;j++)for(int i=0;i<n;i++)if(image[4*(j*n+i)+3]){
                    assert(i>=b.x&&i<b.x+b.w&&j>=b.y&&j<b.y+b.h);
                    int origin=960-n/2;
                    assert((origin+b.x)+(i-b.x)==origin+i);
                }
            }
        }
        unsigned char dot[41*41*4]={};dot[4*(20*41+20)+3]=255;
        auto b=reticle::bounds(dot,41,41);assert(b.w==1&&b.h==1&&b.x==20&&b.y==20);
        cout<<"PASS transparent reticle bounds and alignment\n";
    }
    assert(Layout{}.zone[Desktops]==0);
    auto& length=units::groups[0];auto& temp=units::groups[2];
    assert(abs(units::convert(1,length[0],length[1])-.621371192)<1e-8);
    assert(abs(units::convert(1,length[2],length[3])-3.280839895)<1e-8);
    assert(abs(units::convert(32,temp[1],temp[0]))<1e-8);
    for(auto& group:units::groups)for(auto a:group)for(auto b:group)
        assert(abs(units::convert(units::convert(45,a,b),b,a)-45)<1e-7);
    cout<<"PASS conversion factors and reverse conversions\n";
    {
        tiles::Config config;
        mt19937 rng(364);
        for(int trial=0;trial<10000;trial++){
            int id=rng()%tiles::Count;
            config.move(id,rng()%(config.order.size()+1));
            config.resize(id,rng()%6);
            if(trial%5==1&&config.order.size()>1)erase(config.order,id);
            assert(config.span[tiles::Mode]==4&&config.span[tiles::Brightness]==4);
            assert(config.span[tiles::Blue]>=2);
            config.pinned[id]=rng()%2;config.sortPins();
            tiles::Grid g(config,trial%2,true);
            tiles::Grid menu(config,false,false,true);
            assert(!config.has(tiles::Retired19)&&menu.cells.size()+config.order.size()==tiles::Count-1);
            for(auto cell:menu.cells)assert(!config.has(cell.id)&&menu.hit(cell.x+1,cell.y+1)==cell.id);
            for(auto b:g.cells)assert(config.pinned[b.id]?(b.y+b.h<=g.fixed):(b.y>=g.fixed));
            assert(g.cells.size()==config.order.size());
            for(auto b:g.cells){
                assert(b.x>=16&&b.x+b.w<=328&&b.y>=0&&b.y+b.h<=g.total);
                assert(g.hit(b.x,b.y)==b.id&&g.hit(b.x+b.w-1,b.y+b.h-1)==b.id);
                assert(g.hit(b.x+b.w,b.y)==-1);
                assert(count(config.order.begin(),config.order.end(),b.id)==1);
                for(auto a:g.cells)if(a.id!=b.id)
                    assert(a.x+a.w<=b.x||b.x+b.w<=a.x||a.y+a.h<=b.y||b.y+b.h<=a.y);
            }
        }
        cout<<"PASS 10,000 Control Center arrangements, widths and hit targets\n";
    }
    assert(!trayCandidate(L"C:\\Windows\\EXPLORER.EXE")&&trayCandidate(L"BatteryHub.exe"));
    assert(sameTray(L"playit",L"",L"playit.gg"));
    assert(sameTray(L"BatteryHub",L"",L"Wireless Battery 90%"));
    assert(sameTray(L"ChatGPT",L"",L"OpenAI ChatGPT"));
    assert(!sameTray(L"WARP",L"",L"Warped"));
    assert(Layout{}.zone[Foreground]==1&&Layout{}.zone[Music]==3);
    vector<wstring> pins;
    assert(pinDrop(pins,L"App.exe",true));
    assert(!pinDrop(pins,L"app.exe",true));
    assert(pinDrop(pins,L"App.exe",false)&&pins.empty());
    assert(sameTray(L"Cloudflare WARP",L"",L"WARP: Connected"));
    assert(sameTray(L"ChatGPT",L"",L"ChatGPT — Open"));
    assert(!sameTray(L"Chat",L"",L"ChatGPT"));
    assert(!sameTray(L"Warp",L"",L"Warped"));
    assert(warpIcon(L"Cloudflare One Client\nConnected")==L"connected");
    assert(warpIcon(L"WARP: Disconnected")==L"disconnected_dark");
    assert(warpIcon(L"WARP: Not connected")==L"disconnected_dark");
    assert(warpIcon(L"WARP: Connecting")==L"attention");
    assert(warpIcon(L"WARP").empty());
    assert(ejectButton(L"Safely Remove Hardware and Eject Media"));
    assert(!ejectButton(L"ShareX"));
    assert(!sameTray(L"ChatGPT",L"",L"Spotify"));
    vector<vector<wstring>> folders(1);
    for(int k=1;k<8;k++){
        folders.emplace_back();
        for(int i=0;i<12;i++)assert(putShortcut(folders[k],L"Test "+to_wstring(i)+L".lnk"));
        assert(!putShortcut(folders[k],L"extra.exe"));
        assert(folders[k][0]==L"Test 0.lnk");
    }
    auto e=events(L"BEGIN:VCALENDAR\r\nBEGIN:VEVENT\r\nDTSTART:20261226T102300Z\r\nSUMMARY:Venue\\, test\r\n more\r\nBEGIN:VALARM\r\nSUMMARY:Ignore\r\nEND:VALARM\r\nEND:VEVENT\r\nBEGIN:VEVENT\nDTSTART;VALUE=DATE:20240229\nSUMMARY:Leap\nEND:VEVENT\nBEGIN:VEVENT\nDTSTART:20260229\nSUMMARY:Invalid\nEND:VEVENT\nBEGIN:VEVENT\nDTSTART:20260120\nSUMMARY:Hidden\nSTATUS:CANCELLED\nEND:VEVENT\nEND:VCALENDAR");
    assert(e.size()==2&&e.front().title==L"Leap"&&e[1].utc&&e[1].start==L"202612261023"&&e[1].title==L"Venue, testmore");
    assert(decode(L"7 3 2 1 1 -1 2 0",4,true)==vector<int>({3,2,1,0}));
    mt19937 rng(82);
    Layout w;
    for(int test=0;test<50000;test++){
        int width=320+rng()%4800;int i=rng()%WidgetCount;
        w.move(i,rng()%4,rng()%(WidgetCount+1)-1);
        auto decoded=decode(encode(w.order),WidgetCount,true);erase(decoded,int(Retired28));
        assert(w.order.size()==WidgetCount-1&&w.order==decoded&&!w.zone[Retired28]);
        array<int,WidgetCount> sizes{268,116,142,96,106,195,48,116,int(rng()%20+1)*29,34,34,65,136,34,int(rng()%133+36),34,34,110};
        for(int j=ToolCpu;j<WidgetCount;j++)sizes[j]=j>ToolGpu?33:134;
        auto boxes=w.fit(width,sizes);
        sort(boxes.begin(),boxes.end(),[](auto& a,auto& b){return a.x<b.x;});
        int last=38;
        for(auto b:boxes){
            assert(b.x>=last&&b.w>0&&w.zone[b.id]);
            last=b.x+b.w;assert(last<=width-8);
        }
    }
    cout<<"PASS 50,000 widget arrangements and widths, ordering, pins, shortcuts, tray aliases and calendar fixtures\n";
}
