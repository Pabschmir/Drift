// Decode notification artwork once, off the UI thread. Keep pixels independent of the D2D device.
struct Pixels{UINT w=0,h=0;vector<BYTE> data;};
using Art=shared_ptr<Pixels>;
Art fromWic(IWICBitmapSource* raw){
    if(!raw)return {};
    Ptr<IWICBitmapSource> src;auto b=make_shared<Pixels>();
    if(FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA,raw,&src))||
       FAILED(src->GetSize(&b->w,&b->h))||!b->w||!b->h||b->w>1024||b->h>1024)return {};
    b->data.resize(b->w*b->h*4);
    if(FAILED(src->CopyPixels(nullptr,b->w*4,(UINT)b->data.size(),b->data.data())))return {};
    return b;
}
Art fileArt(const Str& path){
    if(path.size()<4||path[1]!=L':'||path[2]!=L'\\')return {};
    SHFILEINFO fi{};Art result;
    if(SHGetFileInfoW(path.c_str(),0,&fi,sizeof(fi),SHGFI_ICON|SHGFI_LARGEICON)&&fi.hIcon){
        Ptr<IWICImagingFactory> factory;Ptr<IWICBitmap> bmp;
        if(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)))&&
           SUCCEEDED(factory->CreateBitmapFromHICON(fi.hIcon,&bmp)))result=fromWic(bmp.Get());
        DestroyIcon(fi.hIcon);
    }
    return result;
}
Art snapshotArt(IWICImagingFactory* factory,HKEY key,const wchar_t* sub){
    DWORD len=0;
    if(RegGetValueW(key,sub,L"IconSnapshot",RRF_RT_REG_BINARY,nullptr,nullptr,&len)||!len||len>262144)return {};
    vector<BYTE> data(len);
    if(RegGetValueW(key,sub,L"IconSnapshot",RRF_RT_REG_BINARY,nullptr,data.data(),&len))return {};
    Ptr<IStream> stream;stream.Attach(SHCreateMemStream(data.data(),len));
    Ptr<IWICBitmapDecoder> d;Ptr<IWICBitmapFrameDecode> frame;
    if(stream&&SUCCEEDED(factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnLoad,&d))&&
       SUCCEEDED(d->GetFrame(0,&frame)))return fromWic(frame.Get());
    return {};
}
// Match the full family (including publisher), independent of the installed package version.
Art registeredLogo(IWICImagingFactory* factory,const Str& source){
    auto bang=source.find(L'!');
    if(bang==Str::npos)return {};
    auto family=source.substr(0,bang);auto div=family.rfind(L'_');
    if(div==Str::npos)return {};
    auto name=L"\\"+family.substr(0,div)+L"_",suffix=L"__"+family.substr(div+1)+L"\\";
    HKEY key=nullptr;Art result;
    if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Control Panel\\NotifyIconSettings",0,KEY_READ,&key)!=ERROR_SUCCESS)return {};
    for(DWORD i=0;i<8192&&!result;i++){
        wchar_t sub[128]{},path[2048]{};DWORD n=size(sub),bytes=sizeof(path);
        if(RegEnumKeyExW(key,i,sub,&n,nullptr,nullptr,nullptr,nullptr)!=ERROR_SUCCESS)break;
        if(RegGetValueW(key,sub,L"ExecutablePath",RRF_RT_REG_SZ,nullptr,path,&bytes)!=0)continue;
        if(StrStrIW(path,name.c_str())&&StrStrIW(path,suffix.c_str()))result=snapshotArt(factory,key,sub);
    }
    RegCloseKey(key);return result;
}
Art logoFor(const winrt::Windows::ApplicationModel::AppDisplayInfo& display,const Str& source,float logoSize=48.f){
    Ptr<IWICImagingFactory> factory;
    if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))))return {};
    try{
        namespace streams=winrt::Windows::Storage::Streams;
        if(display){
            auto logo=display.GetLogo({logoSize,logoSize});
            auto file=logo?logo.OpenReadAsync().get():streams::IRandomAccessStreamWithContentType{nullptr};
            auto count=file?(UINT)min<uint64_t>(file.Size(),1024*1024):0u;
            if(count){
                auto buf=file.ReadAsync(streams::Buffer(count),count,streams::InputStreamOptions::None).get();
                Ptr<IStream> stream;if(buf)stream.Attach(SHCreateMemStream(buf.data(),buf.Length()));
                Ptr<IWICBitmapDecoder> decoder;Ptr<IWICBitmapFrameDecode> frame;
                if(stream&&SUCCEEDED(factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnLoad,&decoder))&&
                    SUCCEEDED(decoder->GetFrame(0,&frame)))if(auto a=fromWic(frame.Get()))return a;
            }
        }
    }catch(...){}
    if(source.empty())return {};
    if(auto file=fileArt(source))return file;
    if(auto logo=registeredLogo(factory.Get(),source))return logo;
    Ptr<IShellItemImageFactory> shell;
    if(FAILED(SHCreateItemFromParsingName((L"shell:AppsFolder\\"+source).c_str(),nullptr,IID_PPV_ARGS(&shell))))return {};
    HBITMAP image=nullptr;Art logo;
    if(SUCCEEDED(shell->GetImage({48,48},SIIGBF_ICONONLY,&image))&&image){
        Ptr<IWICBitmap> bitmap;
        if(SUCCEEDED(factory->CreateBitmapFromHBITMAP(image,nullptr,WICBitmapUsePremultipliedAlpha,&bitmap)))logo=fromWic(bitmap.Get());
        DeleteObject(image);
    }
    return logo;
}
// All Drift surfaces share a Direct2D device. Cache small textures on the UI thread.
ID2D1Bitmap* iconBitmap(Paint& p,const Art& logo){
    if(!logo)return nullptr;
    struct Cached{weak_ptr<Pixels> owner;Ptr<ID2D1Bitmap> bitmap;};
    static map<const Pixels*,Cached> cache;
    const size_t limit=health::guard.saving?96:192;
    if(cache.size()>=limit&&!cache.contains(logo.get())){
        erase_if(cache,[](auto& entry){return entry.second.owner.expired();});
        while(cache.size()>=limit)cache.erase(cache.begin());
    }
    auto& entry=cache[logo.get()];
    if(entry.owner.expired()){
        entry.bitmap.Reset();
        auto prop=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
        if(FAILED(p.dc->CreateBitmap(D2D1::SizeU(logo->w,logo->h),logo->data.data(),logo->w*4,&prop,&entry.bitmap)))return nullptr;
        entry.owner=logo;
    }
    return entry.bitmap.Get();
}
#include "DockOutline.h"
bool paintLogo(Paint& p,const Art& logo,float x,float y,float s){
    const int style=p.monochrome?appearance::mono:0;
    auto bmp=style>=4?iconBitmap(p,dockOutline::mask(logo)):iconBitmap(p,logo);
    if(!bmp)return false;
    if(p.monochrome){
        auto old=p.dc->GetAntialiasMode();p.dc->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
        auto rect=D2D1::RectF(x,y,x+s,y+s);
        // Paint::ink uses bit 24 to preserve explicit colors across themes.
        UINT ink=style>=2?(style%2?0x1000000:0x1ffffff):(plusui::isLight(false)?0x282a2e:0xe4e7eb);
        p.dc->FillOpacityMask(bmp,p.ink(ink),&rect,nullptr);
        p.dc->SetAntialiasMode(old);return true;
    }
    p.dc->DrawBitmap(bmp,D2D1::RectF(x,y,x+s,y+s),1,D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC,nullptr,nullptr);return true;
}

constexpr UINT BIN_CHANGED=WM_APP+20;
ULONG binWatch=0;
bool binFull=false;
void binIcon(Paint& p,bool full){
    SHSTOCKICONINFO s{sizeof(s)};
    if(SUCCEEDED(SHGetStockIconInfo(full?SIID_RECYCLERFULL:SIID_RECYCLER,SHGSI_ICON|SHGSI_LARGEICON,&s))&&s.hIcon){
        p.image(s.hIcon,0,0,64);DestroyIcon(s.hIcon);
    }else p.glyph(0xE74D,32,32,52,full?accent:white);
}
void watchBin(){
    PIDLIST_ABSOLUTE pidl=nullptr;
    if(SUCCEEDED(SHGetKnownFolderIDList(FOLDERID_RecycleBinFolder,0,nullptr,&pidl))){
        SHChangeNotifyEntry e{pidl,TRUE};
        binWatch=SHChangeNotifyRegister(bar,SHCNRF_ShellLevel|SHCNRF_InterruptLevel|SHCNRF_NewDelivery,
            SHCNE_UPDATEDIR|SHCNE_CREATE|SHCNE_DELETE|SHCNE_UPDATEITEM|SHCNE_RENAMEITEM|SHCNE_MKDIR|SHCNE_RMDIR,
            BIN_CHANGED,1,&e);
        CoTaskMemFree(pidl);
    }
}
