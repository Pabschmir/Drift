#include "DockArt.h"
map<Str,Str> shortcutKeys;
Str pinKey(const Str& path){
    auto found=shortcutKeys.find(path);
    return found==shortcutKeys.end()?dockKey(path):found->second;
}
Str readShortcutKey(const Str& path){
    Ptr<IShellLinkW> link;
    Ptr<IPersistFile> file;
    wchar_t target[4096]{};
    if(SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link)))&&
       SUCCEEDED(link.As(&file))&&SUCCEEDED(file->Load(path.c_str(),STGM_READ))&&
       link->GetPath(target,int(size(target)),nullptr,0)==S_OK&&target[0])return dockKey(target);
    return dockKey(path);
}
// Shell icon handlers can pump messages. Never call them inside a DComp draw transaction.
using IconKey=pair<Str,HWND>;
map<IconKey,Art> iconCache;
IconKey appIconKey(const Item& app){
    return {app.path,packageTarget(app.path)?nullptr:app.hwnd};
}
IconKey folderIconKey(const Str& path){
    if(auto app=runningIconSource(items,path))return appIconKey(*app);
    return {path,nullptr};
}

Art startArt;
Art readStartArt(const Str& file){
    if(file.empty())return {};
    Ptr<IWICImagingFactory> f;Ptr<IWICBitmapDecoder> d;Ptr<IWICBitmapFrameDecode> frame;Ptr<IWICBitmapScaler> scaler;
    UINT w=0,h=0;
    if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&f)))||
       FAILED(f->CreateDecoderFromFilename(file.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&d))||
       FAILED(d->GetFrame(0,&frame))||FAILED(frame->GetSize(&w,&h))||!w||!h||max(w,h)>16384)return {};
    if(FAILED(f->CreateBitmapScaler(&scaler))||FAILED(scaler->Initialize(frame.Get(),max(1u,w*128/max(w,h)),max(1u,h*128/max(w,h)),WICBitmapInterpolationModeFant)))return {};
    return fromWic(scaler.Get());
}
namespace packs {
map<Str,Art> images;
unsigned revision=0;
Str key(Str name){
    name=PathFindFileNameW(name.c_str());
    for(auto& ch:name)ch=towlower(ch);
    if(name.starts_with(L"drift:"))name.erase(0,6);
    for(auto ext:{L".png",L".ico",L".lnk",L".exe",L".url"})if(name.ends_with(ext))name.resize(name.size()-wcslen(ext));
    return name;
}
Art lookup(const Str& path,const Str& name,const Art& fallback={}){
    if(!images.empty())for(auto s:{&path,&name}){
        auto it=images.find(key(*s));if(it!=images.end())return it->second;
    }
    return fallback;
}
void load(Str path,bool save=false);
}
bool iconBusy=false;
void icon(Paint& p,const Str& path,float x,float y,float s,HWND hwnd=nullptr){
    if(!packs::images.empty()&&paintLogo(p,packs::lookup(path,L""),x,y,s))return;
    if(path==L"drift:settings"){
        p.box(x+s*.07f,y+s*.07f,s*.86f,s*.86f,s*.2f,0x28455E);
        p.glyph(0xE713,x+s*.5f,y+s*.5f,s*.53f,0x1F1F8FF);return;
    }
    if(path==L"drift:translate"){
        p.box(x+s*.07f,y+s*.07f,s*.86f,s*.86f,s*.17f,0xA9C7FA,1.f);
        p.glyph(0xE775,x+s*.5f,y+s*.5f,s*.55f,0x203451);
        return;
    }
    if(path==L"drift:notes"){
        p.box(x+s*.07f,y+s*.07f,s*.86f,s*.86f,s*.17f,0xF2CE84,1.f);
        for(int i=0;i<3;i++)p.box(x+s*.24f,y+s*(.32f+i*.16f),s*(i==2?.31f:.52f),s*.058f,s*.028f,0x69492F,.94f);
        return;
    }
    if(int i=widgetIndex(path);i>=0){
        auto& w=widgetPins[i];
        p.box(x,y,s,s,s*.26f,0x242424,.97f);
        p.box(x,y,s,s,s*.26f,white,.09f);
        p.box(x+1,y+1,s-2,s-2,s*.25f,white,.31f,true);
        if(path==L"drift:crosshair")p.aimMark(x+s*.5f,y+s*.5f,s*.59f);
        else p.glyph(w.glyph,x+s*.5f,y+s*.5f,s*.54f,white);
        return;
    }
    if(path==startTarget){
        if(startArt&&paintLogo(p,startArt,x,y,s))return;
        constexpr UINT colors[]{0xFAFAFA,0xDCDCDC,0xDCDCDC,0xBEBEBE};
        for(int i=0;i<4;i++)p.box(x+s*(.05f+.48f*(i%2)),y+s*(.05f+.48f*(i/2)),s*.42f,s*.42f,s*.105f,colors[i]);
        return;
    }
    auto it=iconCache.find({path,hwnd});
    if(it==iconCache.end()||!it->second)it=iconCache.find({path,nullptr});
    if(it!=iconCache.end()&&paintLogo(p,it->second,x,y,s))return;
    p.glyph(StrStrIW(path.c_str(),L"SystemSettings")?0xE713:0xECAA,x+s/2,y+s/2,s*.7f,accent);
}
void paintFolderIcon(Paint& p,const Str& path,float x,float y,float size){
    auto key=folderIconKey(path);
    auto it=iconCache.find(key);
    if(it!=iconCache.end()&&paintLogo(p,it->second,x,y,size))return;
    icon(p,path,x,y,size);
}
Art shellAppIcon(const Str& item){
    if(item.empty())return {};
    Ptr<IShellItemImageFactory> factory;
    if(FAILED(SHCreateItemFromParsingName(item.c_str(),nullptr,IID_PPV_ARGS(&factory))))return {};
    HBITMAP bitmap=nullptr;Art art;
    if(SUCCEEDED(factory->GetImage({96,96},SIIGBF_ICONONLY,&bitmap))&&bitmap){
        Ptr<IWICImagingFactory> f;Ptr<IWICBitmap> bmp;
        if(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&f)))&&
           SUCCEEDED(f->CreateBitmapFromHBITMAP(bitmap,nullptr,WICBitmapUsePremultipliedAlpha,&bmp)))art=fromWic(bmp.Get());
        DeleteObject(bitmap);
    }
    if(art){
        bool visible=false;for(size_t i=3;i<art->data.size();i+=4)if(art->data[i]>32){visible=true;break;}
        if(!visible)return {};
    }
    return art;
}
Art resolveIcon(const Str& path,HWND hwnd){
    if(packageTarget(path)){
        if(auto image=shellAppIcon(path))return image;
        auto id=path.substr(path.find_last_of(L'\\')+1);
        auto app=winrt::Windows::ApplicationModel::AppInfo::GetFromAppUserModelId(id);
        return app?logoFor(app.DisplayInfo(),id,96.f):Art{};
    }
    auto actual=hwnd?windowExe(hwnd):path;
    auto exe=dockKey(actual);
    auto id=packageId(hwnd);
    if(exe.ends_with(L"\\steam.exe")&&!path.empty())if(auto a=shellAppIcon(path))return a;
    if(exe.ends_with(L"\\systemsettings.exe")){
        if(auto a=shellAppIcon(L"shell:AppsFolder\\windows.immersivecontrolpanel_cw5n1h2txyewy!microsoft.windows.immersivecontrolpanel"))return a;
    }
    if(exe.ends_with(L"\\spotify.exe")&&id.empty())if(auto a=shellAppIcon(actual))return a;
    if(!id.empty()){
        if(auto image=shellAppIcon(L"shell:AppsFolder\\"+id))return image;
        try{
            auto app=winrt::Windows::ApplicationModel::AppInfo::GetFromAppUserModelId(id);
            if(app)if(auto logo=logoFor(app.DisplayInfo(),id,96.f))return logo;
        }catch(...){}
    }
    if(hwnd&&IsWindow(hwnd)){
        for(int type:{ICON_BIG,ICON_SMALL2,ICON_SMALL}){
            DWORD_PTR value=0;
            if(SendMessageTimeoutW(hwnd,WM_GETICON,type,0,SMTO_ABORTIFHUNG|SMTO_BLOCK,80,&value)&&value){
                HICON copy=CopyIcon((HICON)value);if(!copy)continue;
                Ptr<IWICImagingFactory> factory;Ptr<IWICBitmap> bmp;Art art;
                if(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)))&&
                   SUCCEEDED(factory->CreateBitmapFromHICON(copy,&bmp)))art=fromWic(bmp.Get());
                DestroyIcon(copy);if(art)return art;
            }
        }
    }
    if(auto a=shellAppIcon(path))return a;
    return fileArt(path);
}
void rebuild(bool force);
void repaintIcons(const vector<IconKey>& changed);
void scanAppIcons(bool poll,bool folderOpen){
    if(test||closing||iconBusy)return;
    static ULONGLONG lastFiles=0;
    auto now=GetTickCount64();
    bool files=poll&&(folderOpen||!lastFiles||now-lastFiles>=30000);
    if(files)lastFiles=now;
    vector<IconKey> missing;
    auto add=[&](const Str& path,HWND h){
        pair<Str,HWND> key{path,h};
        if(!path.empty()&&path!=startTarget&&path!=L"drift:notes"&&path!=L"drift:translate"&&path!=L"drift:settings"&&widgetIndex(path)<0&&find(missing.begin(),missing.end(),key)==missing.end())missing.push_back(key);
    };
    vector<Str> links;
    for(auto& pin:pins)if(dockKey(pin).ends_with(L".lnk")&&(files||!shortcutKeys.contains(pin)))links.push_back(pin);
    for(auto& item:items)add(item.path,appIconKey(item).second);
    for(auto& group:folders)for(auto& path:group.apps)add(path,nullptr);
    outputs::collectArt(missing,links,files);
    erase_if(iconCache,[&](const auto& entry){return find(missing.begin(),missing.end(),entry.first)==missing.end();});
    if(!outputs::hasExtras())erase_if(shortcutKeys,[](const auto& entry){return find(pins.begin(),pins.end(),entry.first)==pins.end();});
    erase_if(missing,[&](const IconKey& key){
        auto it=iconCache.find(key);
        return it!=iconCache.end()&&!files&&!(poll&&(key.second||!it->second));
    });
    if(missing.empty()&&links.empty())return;
    iconBusy=true;
    background([to=bar,missing,links]{
        map<Str,Str> targets;
        for(auto& link:links)try{targets[link]=readShortcutKey(link);}catch(...){}
        map<pair<Str,HWND>,Art> images;
        for(auto& key:missing)try{images[key]=fitAppIcon(resolveIcon(key.first,key.second));}catch(...){images[key]={};}
        post(to,[images,targets]{
            iconBusy=false;
            if(closing)return;
            bool regroup=false;
            for(auto& [path,key]:targets){
                if(pinKey(path)!=key)regroup=true;
                shortcutKeys[path]=key;
            }
            vector<IconKey> changed;
            for(auto& [key,art]:images)if(updateIconArt(iconCache[key],art))changed.push_back(key);
            if(regroup){rebuild(false);outputs::refreshAll();}
            if(!changed.empty()){repaintIcons(changed);outputs::redrawArt(changed);}
            // Pick up items added while loading without retrying failures in a loop.
            if(!movingDock)scanAppIcons(false,false);
        });
    });
}
void refreshIcons(){scanAppIcons(false,false);}
