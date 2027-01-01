#pragma once
HWND explorerTaskbar(){return appbars::probe().task;}
void mergeBatteries();
void cancelTrayWork();
namespace trayUpdates {
using traySession::Owner;
struct Tip{Owner owner;Str text;};
map<pair<DWORD,DWORD>,Tip> batteryTips;
struct Picture{
    Owner owner;DWORD id{};Art pixels;
    shared_ptr<atomic<bool>> retired;
    void retire()const{if(retired)*retired=true;}
};
map<Str,Picture> latest;
HWND receiver=nullptr;
traySession::Scope bound{};
unsigned revision=0,receiverAttempts=0;
weak_ptr<int> pending;
void overlay(vector<TrayItem>& list){
    for(auto& app:list){
        // No inferred artwork or callback for a rejected provider name.
        if(!app.rejectedName.empty())continue;
        if(app.path.starts_with(L"uia:")){
            // The registry can lag a new registration. Match artwork only.
            // Never infer an action owner or menu target from a label.
            const Picture* art=nullptr;
            for(auto& [path,picture]:latest){
                if(!ui::sameTray(label(path),L"",app.liveName)||!picture.owner.valid())continue;
                if(art){art=nullptr;break;}
                art=&picture;
            }
            app.snapshot=art?art->pixels:Art{};
            continue;
        }
        auto it=latest.find(dockKey(app.path));
        if(it!=latest.end()&&!it->second.owner.valid()){it->second.retire();latest.erase(it);continue;}
        if(it!=latest.end()&&(!app.process.pid||app.process==it->second.owner.app)){
            // Several processes can share one executable. The validated sender
            // can supply artwork for its own path, never an ambiguous menu owner.
            app.snapshot=it->second.pixels;
            if(app.process.pid&&!app.liveName.empty()){
                app.callback=it->second.owner;
                app.retired=it->second.retired;
            }
        }
    }
}
void queuePaint(){
    if(!pending.expired())return;
    auto token=make_shared<int>(0);pending=token;
    post(bar,[serial=revision,token]{
        if(serial!=revision)return;
        pending.reset();
        if(!receiver||!bound.current())return;
        overlay(tray);mergeBatteries();
        if(!plusui::conserve())drawBar();redrawTrayPanel();
    });
}
Owner packetOwner(const COPYDATASTRUCT& msg){
    DWORD words[8]{};
    if(msg.dwData!=1||!msg.lpData||msg.cbData<sizeof(words))return {};
    memcpy(words,msg.lpData,sizeof(words));
    if(words[0]!=0x34753423||words[2]<24||words[2]>msg.cbData-8)return {};
    return traySession::ownerOf((HWND)LongToHandle((LONG)words[3]));
}
void update(const COPYDATASTRUCT& msg,const Owner& sender){
    // The Shell wire layout uses 32-bit fields for handles on both architectures.
    DWORD words[8]{};
    memcpy(words,msg.lpData,sizeof(words));
    DWORD pid=sender.app.pid;
    if(words[1]!=NIM_ADD&&words[1]!=NIM_MODIFY&&words[1]!=NIM_DELETE)return;
    if(words[1]!=NIM_DELETE&&!(words[5]&(NIF_ICON|NIF_TIP)))return;
    auto path=processPath(pid);
    if(path.empty())return;
    auto key=dockKey(path);
    if(key.ends_with(L"wirelessbattery.exe")){
        auto id=make_pair(pid,words[4]);
        if(words[1]==NIM_DELETE){
            auto it=batteryTips.find(id);
            if(it!=batteryTips.end()&&it->second.owner==sender)batteryTips.erase(it);
        }
        else if((words[5]&NIF_TIP)&&words[2]>=26&&(batteryTips.contains(id)||batteryTips.size()<64)){
            wchar_t tip[129]{};
            memcpy(tip,(BYTE*)msg.lpData+sizeof(words),min<DWORD>(256,words[2]-24));
            batteryTips[id]={sender,tip};
        }
        queuePaint();
    }
    if(words[1]!=NIM_DELETE&&!(words[5]&NIF_ICON))return;
    if(words[1]==NIM_DELETE||!words[7]){
        auto it=latest.find(key);
        if(it!=latest.end()&&it->second.owner==sender&&it->second.id==words[4]){
            it->second.retire();latest.erase(it);SetTimer(bar,53,100,nullptr);
        }
        return;
    }
    if(!latest.contains(key)&&latest.size()>=128){
        erase_if(latest,[](auto& entry){
            if(entry.second.owner.valid())return false;
            entry.second.retire();return true;
        });
        if(latest.size()>=128)return;
    }
    Ptr<IWICBitmap> bmp;
    if(FAILED(wic->CreateBitmapFromHICON((HICON)LongToHandle((LONG)words[7]),&bmp)))return;
    auto icon=fromWic(bmp.Get());if(!icon)return;
    auto& item=latest[key];
    bool changed=words[1]==NIM_ADD||item.owner!=sender||item.id!=words[4];
    if(changed){item.retire();item.retired=make_shared<atomic<bool>>(false);}
    item.owner=sender;item.id=words[4];
    if(updateIconArt(item.pixels,icon)||changed)queuePaint();
    if(changed)SetTimer(bar,53,150,nullptr); // also discover newly registered buttons
}
LRESULT CALLBACK receive(HWND w,UINT m,WPARAM a,LPARAM b){
    if(m!=WM_COPYDATA)return DefWindowProcW(w,m,a,b);
    auto session=bound;
    auto task=session.shell.task;
    auto serial=revision;
    if(!b||w!=receiver||task==w||!session.current()){
        shellTrace(L"Drift: stale tray receiver\n");return 0;
    }
    auto& packet=*reinterpret_cast<const COPYDATASTRUCT*>(b);
    auto sender=packetOwner(packet);
    // Let Explorer process the original registration, menus and coordinates.
    DWORD_PTR result=0;
    if(!SendMessageTimeoutW(task,m,a,b,SMTO_ABORTIFHUNG,1200,&result)){
        shellTrace(L"Drift: tray forwarding failed\n");return 0;
    }
    // Borrowed bytes and icon handle never escape this synchronous handler.
    if(result&&receiver==w&&serial==revision&&session.current()&&sender.valid())
        try{update(packet,sender);}catch(...){}
    return LRESULT(result);
}
void stop(){
    auto old=receiver;receiver=nullptr;++revision;pending.reset();bound={};
    if(old)DestroyWindow(old);
    for(auto& [key,picture]:latest)picture.retire();
    latest.clear();batteryTips.clear();receiverAttempts=0;
}
void start(){
    if(test||closing||!replaceBar)return;
    auto session=traySession::capture();
    if(receiver&&session==bound)return;
    if(receiver)stop();
    ++receiverAttempts;
    if(!session.shell.task){shellStage("tray.no.host");return;}
    bound=session;
    WNDCLASSW wc{};wc.lpfnWndProc=receive;wc.hInstance=GetModuleHandleW(nullptr);
    wc.lpszClassName=L"Shell_TrayWnd";
    if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS){
        shellStage("tray.class.failed",GetLastError());return;
    }
    receiver=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOACTIVATE,wc.lpszClassName,
        L"Drift tray",WS_POPUP,0,0,0,0,nullptr,nullptr,wc.hInstance,nullptr);
    if(receiver)receiverAttempts=0;
    shellStage(receiver?"tray.active":"tray.create.failed",receiver?0:GetLastError());
}
}
