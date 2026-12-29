#pragma once
void position();
namespace extras {
using QR=qrcodegen::QrCode;
unique_ptr<QR> code;
void makeQR(Str text){
    try{
        auto s=winrt::to_string(winrt::hstring(text));
        auto next=make_unique<QR>(QR::encodeText(s.c_str(),QR::Ecc::MEDIUM));
        if(next->getSize()>135){utility::tell(L"Shorten the text for a readable code.");return;}
        code=std::move(next);
    }catch(...){utility::tell(L"Could not encode this text.");return;}
    floating::open(QRVIEW);
}
void drawQR(Paint& p){
    if(!code)return;
    int n=code->getSize(),step=300/(n+8),left=(344-n*step)/2,top=left-12;
    p.box(20,8,304,304,14,0xffffff);
    for(int y=0;y<n;y++)for(int x=0;x<n;x++)if(code->getModule(x,y))
        p.box(left+x*step,top+y*step,step,step,0,0);
}
void copyQR(HWND owner){
    if(!code)return;
    int n=code->getSize()+8,side=n*8;
    auto h=GlobalAlloc(GMEM_MOVEABLE,sizeof(BITMAPINFOHEADER)+size_t(side)*side*4);
    if(!h)return;
    auto hdr=(BITMAPINFOHEADER*)GlobalLock(h);if(!hdr){GlobalFree(h);return;}
    *hdr={sizeof(BITMAPINFOHEADER),side,side,1,32,BI_RGB};
    auto bits=(UINT*)(hdr+1);
    for(int y=0;y<side;y++)for(int x=0;x<side;x++)
        *bits++=code->getModule(x/8-4,(side-y-1)/8-4)?0xff000000:0xffffffff;
    GlobalUnlock(h);
    if(OpenClipboard(owner)){
        if(EmptyClipboard()&&SetClipboardData(CF_DIB,h))h=nullptr;
        CloseClipboard();
    }
    if(h){GlobalFree(h);utility::tell(L"Could not copy the image.");}
}
Str speedStatus=L"Cloudflare  ·  Uses 10 MB",rate=L"—";
bool testing=false;
atomic<int> progress=0;
void speed(){
    if(health::blockLookups){speedStatus=L"Online lookups blocked";return;}
    if(testing||(test&&!GetEnvironmentVariableW(L"DRIFT_CHECK_SPEED",nullptr,0)))return;
    testing=true;progress=0;rate=L"—";speedStatus=L"Connecting…";
    background([to=bar]{
        Str result=L"—",status=L"Test failed  ·  Check your connection";
        try{
            InternetHandle session{WinHttpOpen(L"Drift",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};
            if(!session.h)throw 1;
            WinHttpSetTimeouts(session.h,4000,5000,6000,10000);
            InternetHandle conn{WinHttpConnect(session.h,L"speed.cloudflare.com",443,0)};
            if(!conn.h)throw 1;
            auto download=[&](int bytes){
                auto path=L"/__down?bytes="+to_wstring(bytes);
                InternetHandle req{WinHttpOpenRequest(conn.h,L"GET",path.c_str(),nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_REFRESH)};
                auto start=chrono::steady_clock::now();
                if(!req.h||!WinHttpSendRequest(req.h,nullptr,0,nullptr,0,0,0)||!WinHttpReceiveResponse(req.h,nullptr))throw 1;
                DWORD code=0,len=sizeof(code);
                if(!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&code,&len,nullptr)||code!=200)throw 1;
                char buf[32768];DWORD n;int total=0;
                while(WinHttpReadData(req.h,buf,sizeof(buf),&n)&&n){
                    total+=n;if(total>bytes||chrono::steady_clock::now()-start>chrono::seconds(35))throw 1;
                    if(bytes>1)progress=total/100000;
                }
                if(total!=bytes)throw 1;
                return chrono::duration<double>(chrono::steady_clock::now()-start).count();
            };
            download(1);
            int ms=lround(download(1)*1000);
            post(to,[ms]{speedStatus=to_wstring(ms)+L" ms HTTP  ·  Downloading…";});
            double secs=download(10000000);
            wchar_t buf[64];swprintf_s(buf,L"%.1f",80/max(.00001,secs));result=buf;
            status=to_wstring(ms)+L" ms HTTP  ·  Cloudflare";
        }catch(...){}
        post(to,[result,status]{rate=result;speedStatus=status;testing=false;progress=result==L"—"?0:100;});
    });
}
void button(Paint& p,Str title,float y){
    p.box(24,y,296,32,10,accent,.13f);
    p.text(title,24,y,296,32,13,accent,true,true);
}
void paint(Paint& p,PanelType type,int height){
    p.glass(1,1,342,height-2,16,.97f);
    if(type==QRVIEW){drawQR(p);button(p,L"Copy QR image",320);return;}
    if(type==SPEEDVIEW){
        p.text(L"DOWNLOAD  /  Mbps",12,15,320,22,11,dim,true,true);
        p.text(rate,12,36,320,65,46,white,true,true);
        p.text(speedStatus,12,103,320,24,13,dim,true);
        p.box(24,139,296,5,2.5,white,.13f);
        if(progress>0)p.box(24,139,2.96f*progress,5,2.5,accent);
        button(p,testing?L"Testing…":L"Start test",166);return;
    }
    auto now=GetTickCount64(),left=plusui::due>now?plusui::due-now:0;
    int sec=int((left+999)/1000);
    wchar_t time[32];swprintf_s(time,L"%02d:%02d",sec/60,sec%60);
    p.dc->DrawEllipse(D2D1::Ellipse({172,98},75,75),p.ink(white,.1f),5);
    int end=int(240.*left/max(1ull,plusui::timerLength));
    for(int i=0;i<end&&i<240;i++){
        float a=i*.02617994f;
        p.box(169+75*sinf(a),95-75*cosf(a),6,6,3,accent);
    }
    p.text(time,98,64,148,55,33,white,true,true);
    p.text(L"REMAINING",102,114,140,18,10,dim,true);
    button(p,L"Cancel timer",194);
}
}
#include "Lyrics.h"
