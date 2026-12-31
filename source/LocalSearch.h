#pragma once
struct LocalMatch{Str name,path;bool folder;Art preview;bool requested=false;int rank=0;};
vector<LocalMatch> files;
std::atomic<unsigned> revision{0};
bool looking=false;
int workers=0;
void clearCard();
void cancelFiles(){clearCard();++revision;if(!test)KillTimer(pop,88);looking=false;workers=0;files.clear();}
#include "FileQuery.h"
bool localIntent(){
    FileQuery f(term());return f.filtered||filesOnly()||!f.drive.empty()||!f.extension.empty();
}
void scheduleFiles(bool intent){
    cancelFiles();
    if(!unified::wantsIndex()||test||panel!=START_APPS||online()||!answer.empty()||!destination.empty()||term().size()<(filesOnly()?1:2))return;
    looking=true;SetTimer(pop,88,intent?65:170,nullptr);
}
bool previewable(const Str& path){
    static const set<Str> types={L".jpg",L".jpeg",L".png",L".bmp",L".gif",L".webp",L".avif",L".heic",L".tiff",L".tif",L".mp4",L".m4v",L".mov",L".wmv",L".avi",L".mpg",L".mpeg",L".ogv",L".mkv",L".webm"};
    return types.contains(lower(PathFindExtensionW(path.c_str())));
}
Art thumbnail(const Str& path,int size=96){
    auto attr=GetFileAttributesW(path.c_str());
    if(attr==INVALID_FILE_ATTRIBUTES||(attr&(FILE_ATTRIBUTE_OFFLINE|FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS)))return {};
    Ptr<IShellItemImageFactory> source;
    if(FAILED(SHCreateItemFromParsingName(path.c_str(),nullptr,IID_PPV_ARGS(&source))))return {};
    HBITMAP bitmap=nullptr;
    if(FAILED(source->GetImage({size,size},SIIGBF_THUMBNAILONLY,&bitmap))||!bitmap)return {};
    Ptr<IWICImagingFactory> f;Ptr<IWICBitmap> bmp;Art result;
    if(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&f)))&&
       SUCCEEDED(f->CreateBitmapFromHBITMAP(bitmap,nullptr,WICBitmapIgnoreAlpha,&bmp)))result=fromWic(bmp.Get());
    DeleteObject(bitmap);return result;
}
bool paintThumbnail(Paint& p,Art art,float x,float y,float size){
    if(!art)return false;
    float scale=size/max(art->w,art->h);
    float w=art->w*scale,h=art->h*scale;
    auto bitmap=iconBitmap(p,art);if(!bitmap)return false;
    p.dc->DrawBitmap(bitmap,D2D1::RectF(x-w/2,y-h/2,x+w/2,y+h/2),1,D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC,nullptr,nullptr);return true;
}
bool batchQueued=false;
void queueSearchDraw(){
    if(!batchQueued&&!test)batchQueued=SetTimer(pop,92,45,nullptr)!=0;
}
#include "VolumeIndex.h"
void findFiles(){
    KillTimer(pop,88);
    if(!looking)return;
    partial=false;
    hiddenPaths.clear();
    vector<wchar_t> keys(32768);
    GetPrivateProfileStringW(L"StartHidden",nullptr,L"",keys.data(),DWORD(keys.size()),settings.c_str());
    for(auto key=keys.data();*key;key+=wcslen(key)+1)hiddenPaths.insert(key);
    FileQuery q(term());
    if(unified::active){
        if(!unified::wantsIndex()){looking=false;return;}
        if(!unified::filesEnabled())q.type=1;
        if(!unified::foldersEnabled())q.type=2;
    }
    DWORD drives=GetLogicalDrives();
    for(int n=0;n<26;n++)if(drives&(1u<<n)){
        Str root=Str(1,wchar_t(L'A'+n))+L":";
        if(!q.drive.empty()&&lower(root)!=q.drive)continue;
        ++workers;
        background([root,q,token=revision.load(),to=bar]{scanVolume(root,q,token,to);});
    }
    if(!workers){looking=false;drawPanel();}
}
