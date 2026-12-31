#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <vector>
#include <deque>
#include <queue>
#include <mutex>
#include <atomic>
#include <array>
#include <string>
#include <map>
#include <set>
#include <algorithm>
#include <cassert>
using namespace std;
using Str=wstring;
Str lower(Str s){for(auto& c:s)c=towlower(c);return s;}
#include "../source/FileQuery.h"
struct LocalMatch{Str name,path;bool folder;int art;bool requested;int rank;};
vector<LocalMatch> files;
vector<int> picks;
int firstApps(){return 0;}
int capacity(){return 10;}
int panel=0,START_APPS=0,selected=0,scroll=0,workers=1;
bool keyboardFocus=false,looking=true;
atomic<unsigned> revision{1};
map<Str,int> launchCounts;
Str fileKey(const Str& s){return s;}
Str hiddenKey(Str s){return s;}
void queueSearchDraw(){}
#include <functional>
namespace plusui {atomic_bool deferIndex=false;}
namespace unified {bool active=false;Str anchor(){return {};} void compose(Str){}}
bool hold=false;
vector<function<void()>> delivery;
template<class F> void post(HWND,F f){if(hold)delivery.emplace_back(std::move(f));else f();}
#include "../source/VolumeIndex.h"
int wmain(){
    wchar_t path[MAX_PATH]{};
    GetFullPathNameW(L"source",MAX_PATH,path,nullptr);
    Str root=Str(path,2);
    DWORD serial=0;
    assert(GetVolumeInformationW((root+L"\\").c_str(),nullptr,0,&serial,nullptr,nullptr,nullptr,0));
    auto& v=volumes[root[0]-L'A'];
    v.serial=serial;v.checked=v.touched=GetTickCount64();v.pending.push_back(path);
    scanVolume(root,FileQuery(L"*.h !bar"),1,nullptr);
    assert(!looking&&files.size()>12&&v.pending.empty());
    // The QR library also exercises cached lookup in nested source directories.
    assert(count_if(v.catalog.begin(),v.catalog.end(),[&](auto& d){return d.path==path;})==1);
    assert(any_of(files.begin(),files.end(),[](auto& file){return file.name==L"quirc.h";}));
    auto count=files.size();
    files.clear();
    scanVolume(root,FileQuery(L"query ext:h"),1,nullptr);
    assert(files.size()==1&&files[0].name==L"FileQuery.h");
    printf("%zu matches on initial scan, cached query passed\n",count);
    for(int j=0;j<100000;++j){
        auto name=L"test document "+to_wstring(j)+L".pdf";
        auto& words=v.catalog[0].names;
        words.push_back(0);words.insert(words.end(),name.c_str(),name.c_str()+name.size()+1);
    }
    files.clear();LARGE_INTEGER start,end,freq;QueryPerformanceFrequency(&freq);QueryPerformanceCounter(&start);for(int j=0;j<20;j++)
    scanVolume(root,FileQuery(L"unlikelyfilename"),1,nullptr);
    QueryPerformanceCounter(&end);printf("100k cached names in %.2f ms avg\n",50.*(end.QuadPart-start.QuadPart)/freq.QuadPart);
    hold=true;workers=1;looking=true;files.clear();
    scanVolume(root,FileQuery(L"query ext:h"),1,nullptr);
    assert(!delivery.empty()&&files.empty());
    ++revision;
    for(auto& f:delivery)f();
    assert(files.empty()&&workers==1&&looking);
    delivery.clear();hold=false;
    scanVolume(root,FileQuery(L"query ext:h"),2,nullptr);
    assert(files.size()==1&&files.front().name==L"FileQuery.h"&&!looking);
    files.clear();workers=1;
    scanVolume(root,FileQuery(L"folder:qr"),2,nullptr);
    assert(files.size()==1&&files.front().folder);
    puts("Stale batch rejected. Current batch and folder filter passed.");
    expireVolumes(true);assert(v.catalog.empty());
}
