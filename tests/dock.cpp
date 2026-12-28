#include <algorithm>
#include <memory>
#include <cwctype>
#include <string>
#include <vector>
#include <cassert>
#include <iostream>
using namespace std;
using HWND=void*;
using Str=wstring;
Str label(Str path){
    auto at=path.find_last_of(L"\\/");
    auto result=path.substr(at==Str::npos?0:at+1);
    auto ext=result.rfind(L'.');
    return result.substr(0,ext);
}
struct Pixels {unsigned w,h;vector<unsigned char> data;};
using Art=shared_ptr<Pixels>;
#include "../source/DockGroups.h"
#include "../source/DockArt.h"
#include "../source/DockUX.h"
#include "../source/JumpModel.h"
int main(){
    int a,b,c;
    assert(shelfui::volumeGesture(true,false,false)&&!shelfui::volumeGesture(true,false,true));
    assert(!shelfui::volumeGesture(false,false,false)&&shelfui::volumeGesture(false,true,false));
    vector<Item> tiles{{L"explorer.exe",L"File Explorer",&a},{L"closed.exe",L"Closed"},{L"drift:weather",L"Weather"}};
    shelfui::layoutLabels(tiles,500);
    assert(tiles[0].labelWidth>90&&tiles[1].labelWidth==0&&tiles[2].labelWidth==0);
    assert(shelfui::pivot(tiles[0])*2+4==shelfui::span(tiles[0]));
    shelfui::layoutLabels(tiles,180);
    assert(!tiles[0].labelWidth);
    Str spotify=LR"(C:\Program Files\WindowsApps\SpotifyAB.SpotifyMusic_1.314.3042.0_x64__zpdnekdrzrea0\Spotify.exe)";
    assert(dockTarget(spotify)==spotifyTarget&&dockKey(spotifyTarget)==spotifyTarget&&dockName(spotifyTarget)==L"Spotify");
    Str notes=LR"(C:\Program Files\WindowsApps\Microsoft.MicrosoftStickyNotes_6.1.4.0_x64__8wekyb3d8bbwe\Microsoft.Notes.exe)";
    assert(dockTarget(notes)==stickyNotesTarget&&dockKey(stickyNotesTarget)==stickyNotesTarget);
    assert(dockName(notes)==L"Sticky Notes"&&dockName(L"drift:notes")==L"Quick Notes");
    assert(dockTarget(L"Microsoft.Notes.exe")==L"Microsoft.Notes.exe");
    assert(dockTarget(L"Spotify.exe")==L"Spotify.exe");
    vector<Item> whatsapp;
    Str root=LR"(C:\Program Files\WindowsApps\5319275A.WhatsAppDesktop_2.2649.103.0_x64__cv1g1gvanyjgm\WhatsApp.Root.exe)";
    Str updated=LR"(C:\Program Files\WindowsApps\5319275A.WhatsAppDesktop_2.2650.0.0_x64__cv1g1gvanyjgm\WhatsApp.exe)";
    assert(dockTarget(root)==whatsAppTarget&&dockTarget(updated)==whatsAppTarget);
    assert(dockTarget(L"WhatsApp.Root.exe")!=whatsAppTarget);
    addDockApp(whatsapp,root,dockKey(root),nullptr);
    assert(whatsapp[0].path==whatsAppTarget&&whatsapp[0].name==L"WhatsApp"&&!whatsapp[0].hwnd);
    addDockApp(whatsapp,updated,dockKey(updated),&a);
    assert(whatsapp.size()==1&&whatsapp[0].pinned&&whatsapp[0].owns(&a));
    assert(whatsapp[0].key==dockKey(whatsAppTarget));
    vector<Item> apps;
    Str first=L"C:\\Windows\\explorer.exe", second=L"c:/windows/Explorer.EXE";
    addDockApp(apps,first,dockKey(first),nullptr);
    addDockApp(apps,second,dockKey(second),&a);
    addDockApp(apps,second,dockKey(second),&b);
    addDockApp(apps,second,dockKey(second),&a);
    assert(apps.size()==1&&apps.front().pinned&&apps.front().windows.size()==2);
    assert(apps.front().owns(&a)&&apps.front().owns(&b)&&!apps.front().owns(nullptr));
    assert(runningIconSource(apps,second)==&apps.front());
    assert(!runningIconSource(apps,L"Custom.lnk"));
    Art cached;
    auto currentIcon=make_shared<Pixels>(Pixels{1,1,{1,2,3,255}});
    assert(updateIconArt(cached,currentIcon));
    auto fresh=make_shared<Pixels>(*currentIcon);
    assert(!updateIconArt(cached,fresh)&&cached==currentIcon);
    assert(!updateIconArt(cached,{})&&cached==currentIcon);
    fresh->data[1]=9;
    assert(updateIconArt(cached,fresh)&&cached==fresh);
    assert(apps.front().name==L"File Explorer");
    addDockApp(apps,L"D:\\Tool\\explorer.exe",dockKey(L"D:\\Tool\\explorer.exe"),&c);
    assert(apps.size()==2&&!apps.back().pinned);
    vector<Item> next;
    addDockApp(next,second,dockKey(second),&b);
    assert(dockOrder(apps,next.front())==0&&!next.front().owns(&a));
    auto one=dockKey(L"C:\\Program Files\\WindowsApps\\OpenAI.ChatGPT_1.2.3.4_x64__publisher\\app\\ChatGPT.exe");
    auto two=dockKey(L"c:\\Program Files\\WindowsApps\\OpenAI.ChatGPT_1.2.3.5_x64__publisher\\app\\chatgpt.exe");
    assert(one==two);
    addDockApp(next,L"C:\\ChatGPT.lnk",one,nullptr);
    addDockApp(next,L"C:\\Other.lnk",one,nullptr);
    addDockApp(next,L"C:\\ChatGPT.exe",two,&a);
    addDockApp(next,L"C:\\ChatGPT.exe",two,&c);
    assert(next.size()==2&&next.back().windows.size()==2&&next.back().name==L"ChatGPT");
    assert(dockKey(L"C:\\Windows\\System32\\notepad.exe")==dockKey(L"C:\\WindowsApps\\Microsoft.WindowsNotepad_2.0_x64__a\\notepad.exe"));
    for(int pad=0;pad<34;++pad){
        auto img=make_shared<Pixels>();img->w=32+2*pad;img->h=24+2*pad;
        img->data.resize(4*img->w*img->h);
        assert(fitAppIcon(img)==img);
        for(int y=pad;y<pad+24;y++)for(int x=pad;x<pad+32;x++)img->data[(y*img->w+x)*4+3]=255;
        auto fit=fitAppIcon(img);
        assert(fit->w==32&&fit->h==32);
        for(int y=0;y<32;y++)for(int x=0;x<32;x++)
            assert(fit->data[(y*32+x)*4+3]==(y>=4&&y<28?255:0));
    }
    assert(!fitAppIcon({}));
    using namespace shelfui;
    Order sequence;
    sequence.reconcile(3,2);
    assert(sequence.ids==vector<int>({0,1,2,100,101}));
    sequence.place(101,1);
    assert(sequence.separate(2)&&sequence.separate(4));
    assert(sequence.ids==vector<int>({0,101,200,1,201,2,100}));
    sequence.remove(1);sequence.remove(100);
    assert(sequence.ids==vector<int>({0,100,200,201,1}));
    sequence.remove(200);sequence.place(201,1);sequence.reconcile(2,2);
    assert(sequence.ids==vector<int>({0,201,100,1,101}));
    vector<Item> row(3);
    row[0].token=0;row[1].kind=DIVIDER;row[1].token=200;row[2].kind=FOLDER;row[2].token=100;
    divideRunning(row,3);assert(row.size()==3);
    assert(insertion(row,0,42)==0&&insertion(row,0,102)==2);
    assert(insertion(row,1,70)==1&&insertion(row,2,22)==0);
    row.push_back({L"BCU.exe",L"BCU"});divideRunning(row,3);
    assert(row.size()==5&&row[3].kind==DIVIDER&&row[3].token==-1&&row[4].name==L"BCU");
    assert(dockKey(L"C:\\Steam\\bin\\cef\\cef.win64\\steamwebhelper.exe")==dockKey(L"c:\\steam\\steam.exe"));
    assert(mediaToken(L"SpotifyAB.SpotifyMusic_zpdnekdrzrea0!Spotify")==mediaToken(L"C:\\Programs\\Spotify.exe"));
    assert(mediaToken(L"Google.Chrome.123")==mediaToken(L"chrome.exe"));
    assert(mediaToken(L"firefox.exe")!=mediaToken(L"msedge.exe"));
    vector<Str> pins{L"a",L"b",L"c"};
    assert(movePin(pins,L"a",2)&&pins==vector<Str>({L"b",L"c",L"a"}));
    assert(movePin(pins,L"d",-1)&&pins.front()==L"d");
    for(int i=0;i<8;i++)assert(movePin(pins,to_wstring(i),900));
    assert(movePin(pins,L"thirteenth",4)&&pins.size()==13);
    for(int i=13;i<maxPins;++i)assert(movePin(pins,to_wstring(i),i));
    assert(!movePin(pins,L"full",4)&&movePin(pins,L"a",0)&&pins.size()==maxPins);
    assert(fitDock(1.f,2000,1500,1.5f)==.5f&&fitDock(.9f,500,1920,1.f)==.9f);
    assert(dropFile(L"new.LNK")&&dropFile(L"widget.EXE")&&!dropFile(L"icon.bat")&&!dropFile(L"test.exe.png"));
    for(int n:{1,2,3,4,5,8,9,15,64,65,126}){
        for(int width=240;width<4080;width+=13){
            int seen=0;
            for(int page=0;seen<n;++page){
                auto g=Grid::layout(n,width,page,true);
                assert(g.w<=width&&g.count>0&&g.count<=8&&g.first()==seen);
                assert(!g.hit(-1,8)&&!g.hit(g.w,g.h)&&g.hit(g.mediaX()+42,g.mediaY())==112);
                for(int i=0;i<g.count;++i){
                    assert(g.hit(g.x(i)+8,100)==i+1);
                    assert(g.hit(g.x(i)+g.card-12,24)==-i-1);
                }
                vector<double> shapes(g.count,1859./1202);
                if(g.count>1)shapes[1]=.23;
                g.fitImages(shapes,width,600);
                assert(g.w<=width && g.h<=600 && g.picture>0);
                if(g.count>1)assert(g.cell(1)<g.cell(0));
                for(int i=0;i<g.count;++i){
                    assert(g.hit(g.x(i)+g.cell(i)-12,24)==-i-1);
                    assert(g.hit(g.x(i)+8,g.picture+32)==i+1);
                    assert(g.x(i)+g.cell(i)<=g.w-8);
                }
                assert(g.hit(g.mediaX()+42,g.mediaY())==112);
                seen+=g.count;
                if(g.footer){
                    assert(g.hit(18,g.h-12)==(page?101:0));
                    assert(g.hit(g.w-19,g.h-12)==(seen<n?102:0));
                }
            }
            assert(seen==n);
        }
    }
    Str exe=L"C:\\Program Files\\Zen\\zen.exe";
    assert(appLink(exe,L"c:\\program files\\Zen\\ZEN.EXE",L"-private-window"));
    assert(!appLink(exe,exe+L"1",L"task")&&!appLink(exe,L"c:\\other\\zen.exe",L"task"));
    assert(!appLink(exe,exe,L"")&&!appLink(exe,exe,L"text\nx")&&!appLink(exe,exe,Str(2049,L' ')));
    assert(!appLink(L"C:\\cmd.exe",L"C:\\cmd.exe",L"anything"));
    assert(!safeDocument(L"\\\\remote\\doc.pdf")&&!safeDocument(L"C:\\link.lnk"));
    assert(safeDocument(L"C:\\notes.PDF")&&!safeDocument(L"C:\\notes.pdf:stream.txt"));
    unsigned char header[]={0x4c,0,0,0,1,0x14,2,0,0,0,0,0,0xc0,0,0,0,0,0,0,0x46};
    string record((const char*)header,sizeof(header));record.resize(76);
    assert(linkOffsets(record.substr(0,75)).empty());
    assert(linkOffsets("abc"+record+"xx"+record)==vector<size_t>({3,81}));
    string many;
    for(int i=0;i<100;i++)many+=record;
    assert(linkOffsets(many).size()==64);
    many.resize(2*1024*1024+1);
    assert(linkOffsets(many).empty());
    cout<<"PASS grouping, icon sizing, preview grid, pin moves, media matching, task filtering and malformed links\n";
}
