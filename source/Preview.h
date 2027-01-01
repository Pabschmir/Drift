// A single non-activating host owns all DWM relationships for the visible page.
HWND preview=nullptr;
bool dockTipVisible=false;
struct PreviewPage{
    Item app;
    shelfui::Grid grid{};
    vector<HTHUMBNAIL> thumbnails;
    vector<SIZE> sources;
    Str media;
    int hot=0;
    bool playing=false;
} peek;
bool previewOpen(){return preview&&IsWindowVisible(preview);}
void releaseCards(){
    for(auto t:peek.thumbnails)if(t)DwmUnregisterThumbnail(t);
    peek.thumbnails.clear();peek.sources.clear();
}
void hidePreview(){
    if(bar){KillTimer(bar,43);KillTimer(bar,49);KillTimer(bar,55);}
    if(dockTipVisible&&tip)ShowWindow(tip,SW_HIDE);
    dockTipVisible=false;
    if(previewOpen())ShowWindow(preview,SW_HIDE);
    releaseCards();peek={};
}
void previewLeave(){
    if(outputs::previewOwner!=dock)return;
    if(bar)KillTimer(bar,43);
    if(previewOpen())SetTimer(bar,49,280,nullptr);
    else hidePreview();
}
void checkPreviewLeave(){
    KillTimer(bar,49);POINT pt{};GetCursorPos(&pt);
    HWND w=WindowFromPoint(pt);
    if(w!=preview&&(w!=dock||hover<0))hidePreview();
}
void queuePreview(int i){
    if(outputs::previewOwner!=dock){hidePreview();outputs::previewOwner=dock;}
    if(i<0&&previewOpen()){previewLeave();return;}
    if(previewOpen()&&i>=0&&i<(int)items.size()&&items[i].key==peek.app.key){
        KillTimer(bar,49);return;
    }
    bool switching=previewOpen();hidePreview();
    if(i>=0&&i<(int)items.size())SetTimer(bar,43,switching?110:270,nullptr);
}
void mediaForPreview(){
    peek.media.clear();
    auto w=peek.app.hwnd;
    auto exe=shelfui::mediaToken(windowExe(w));
    auto package=lower(packageId(w));
    for(auto& [id,playing]:playbackById){
        if(!package.empty()&&package==lower(id)){peek.media=id;peek.playing=playing;return;}
        if(exe.empty()||shelfui::mediaToken(id)!=exe)continue;
        if(peek.media.empty()||playing){peek.media=id;peek.playing=playing;}
    }
}
void refreshPreviewPlayback(){
    if(!previewOpen()||peek.media.empty())return;
    auto it=playbackById.find(peek.media);
    if(it==playbackById.end()){peek.media.clear();InvalidateRect(preview,nullptr,FALSE);return;}
    if(peek.playing!=it->second){
        peek.playing=it->second;InvalidateRect(preview,nullptr,FALSE);
    }
}
void previewTransport(int button){
    if(test||peek.media.empty()||!opt.mediaFilter.accepts(peek.media)||button<1||button>3)return;
    background([id=peek.media,button,m=sessions,to=bar]()mutable{
        bool sent=false,playing=false;
        try{
            if(!m)m=Sessions::RequestAsync().get();
            Session target{nullptr};
            for(auto s:m.GetSessions())if(id==s.SourceAppUserModelId().c_str()){
                if(!target||s.GetPlaybackInfo().PlaybackStatus()==Playback::Playing)target=s;
            }
            if(target){
                if(button==1)sent=target.TrySkipPreviousAsync().get();
                if(button==2)sent=target.TryTogglePlayPauseAsync().get();
                if(button==3)sent=target.TrySkipNextAsync().get();
                playing=target.GetPlaybackInfo().PlaybackStatus()==Playback::Playing;
            }
        }catch(...){}
        post(to,[id,playing,sent]{
            if(previewOpen()&&peek.media==id&&sent){peek.playing=playing;InvalidateRect(preview,nullptr,FALSE);}
            SetTimer(bar,14,300,nullptr);
        });
    });
}
void drawPreview(){
    PAINTSTRUCT paint{};auto canvas=BeginPaint(preview,&paint);
    RECT area{};GetClientRect(preview,&area);
    auto dc=CreateCompatibleDC(canvas);
    auto buffer=CreateCompatibleBitmap(canvas,area.right,area.bottom);
    auto original=SelectObject(dc,buffer);
    SetBkMode(dc,TRANSPARENT);
    auto& g=peek.grid;
    auto box=[&](int x,int y,int w,int h,int radius,COLORREF c){
        auto brush=CreateSolidBrush(c);auto old=SelectObject(dc,brush);
        auto pen=SelectObject(dc,GetStockObject(NULL_PEN));
        RoundRect(dc,px(x),px(y),px(x+w)+1,px(y+h)+1,px(radius*2),px(radius*2));
        SelectObject(dc,pen);SelectObject(dc,old);DeleteObject(brush);
    };
    bool pale=plusui::isLight(false);
    auto surface=appearance::surface(pale);
    auto card=[&](int n){return appearance::nativeColor(appearance::blend(surface,pale?0:0xffffff,n));};
    auto text=[&](const Str& s,int x,int y,int w,int h,bool icon=false,bool center=false,int height=13,COLORREF color=0xFAFAFA){
        HFONT f=CreateFontW(-px(height),0,0,0,icon?FW_NORMAL:FW_MEDIUM,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,icon?L"Segoe Fluent Icons":L"Segoe UI");
        auto old=SelectObject(dc,f);SetTextColor(dc,pale&&color==0xFAFAFA?0x202020:pale&&color==0xC8C8C8?0x525252:color);
        RECT r{px(x),px(y),px(x+w),px(y+h)};
        DrawTextW(dc,s.c_str(),-1,&r,DT_NOPREFIX|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|(center?DT_CENTER:0));
        SelectObject(dc,old);DeleteObject(f);
    };
    auto bg=CreateSolidBrush(card(18));FillRect(dc,&area,bg);DeleteObject(bg);
    box(1,1,g.w-2,g.h-2,int(appearance::curve(13)),card(0));
    for(int i=0;i<g.count;++i){
        int x=g.x(i),k=g.first()+i,cell=g.cell(i);
        if(k>=int(peek.app.windows.size()))break;
        auto w=peek.app.windows[k];
        wchar_t name[384]{};GetWindowTextW(w,name,int(size(name)));
        bool hot=abs(peek.hot)==i+1,closeHot=peek.hot==-(i+1);
        box(x,6,cell,g.picture+37,9,card(hot?13:6));
        Str caption=name;
        if(caption.empty())caption=peek.app.name;
        else if(cell>=160&&!StrStrIW(caption.c_str(),peek.app.name.c_str()))caption=peek.app.name+L"  ·  "+caption;
        text(caption,x+8,7,cell-(cell<116&&!hot?14:39),28,false,false,cell<116?11:13);
        if(closeHot)box(x+cell-28,9,24,24,6,RGB(187,57,62));
        if(cell>=116||hot)text(L"\uE711",x+cell-28,9,24,24,true,true,11);
        if(i>=int(peek.thumbnails.size())||!peek.thumbnails[i])
            text(IsIconic(w)?L"Minimized":peek.app.name,x+6,36,cell-12,g.picture,false,true,13,0xC8C8C8);
    }
    if(g.media){
        const wchar_t* symbols[]={L"\uE892",peek.playing?L"\uE769":L"\uE768",L"\uE893"};
        for(int i=0;i<3;++i){
            int x=g.mediaX()+42*i;
            box(x+2,g.mediaY(),38,31,8,card(peek.hot==111+i?20:8));
            text(symbols[i],x,g.mediaY(),42,31,true,true,14);
        }
    }
    if(g.footer){
        int y=g.h-g.footer;
        if(g.page)text(L"\uE76B",8,y,42,26,true,true);
        if(g.page+1<g.pages)text(L"\uE76C",g.w-50,y,42,26,true,true);
        text(to_wstring(g.page+1)+L"  /  "+to_wstring(g.pages),50,y,g.w-100,26,false,true,12,0xC1C1C1);
    }
    BitBlt(canvas,0,0,area.right,area.bottom,dc,0,0,SRCCOPY);
    SelectObject(dc,original);DeleteObject(buffer);DeleteDC(dc);EndPaint(preview,&paint);
}
int previewAnchor=0;
void sizeCards(bool force){
    auto& g=peek.grid;
    bool changed=force;
    for(int i=0;i<g.count;++i){
        SIZE size{};
        if(!peek.thumbnails[i]||FAILED(DwmQueryThumbnailSourceSize(peek.thumbnails[i],&size))||
            size.cx<=0||size.cy<=0)continue;
        auto& prior=peek.sources[i];
        if(prior.cx!=size.cx||prior.cy!=size.cy){prior=size;changed=true;}
    }
    if(!changed)return;
    vector<double> ratios;
    for(auto size:peek.sources)ratios.push_back(size.cy>0?double(size.cx)/size.cy:1.6);
    RECT r{};GetWindowRect(dock,&r);
    g.fitImages(ratios,int((dockArea().right-dockArea().left-(dockSide()?dxp(84):0))/dpi)-10,int((dockArea().bottom-dockArea().top-(dockSide()?0:dxp(84)))/dpi)-9);
    auto at=byDock(previewAnchor,px(g.w),px(g.h));
    auto region=CreateRoundRectRgn(0,0,px(g.w)+1,px(g.h)+1,px(28),px(28));
    if(region&&!SetWindowRgn(preview,region,FALSE))DeleteObject(region);
    SetWindowPos(preview,HWND_TOPMOST,at.x,at.y,px(g.w),px(g.h),SWP_NOACTIVATE|SWP_SHOWWINDOW);
    for(int i=0;i<g.count;++i){
        auto& t=peek.thumbnails[i];
        if(!t)continue;
        int tw=min(px(g.cell(i)-12),max(1,int(lround(px(g.picture)*ratios[i]))));
        int tx=px(g.x(i)+g.cell(i)*.5f)-tw/2,ty=px(36);
        DWM_THUMBNAIL_PROPERTIES props{};
        props.dwFlags=DWM_TNP_VISIBLE|DWM_TNP_RECTDESTINATION|DWM_TNP_OPACITY;
        props.fVisible=TRUE;props.opacity=255;props.rcDestination={tx,ty,tx+tw,ty+px(g.picture)};
        if(FAILED(DwmUpdateThumbnailProperties(t,&props))){DwmUnregisterThumbnail(t);t=nullptr;}
    }
    InvalidateRect(preview,nullptr,FALSE);
}
void showCards(int page){
    releaseCards();peek.hot=0;
    auto& g=peek.grid;
    g=shelfui::Grid::layout(int(peek.app.windows.size()),int((dockArea().right-dockArea().left-(dockSide()?dxp(84):0))/dpi)-10,page,!peek.media.empty());
    if(!g.count){hidePreview();return;}
    for(int i=0;i<g.count;++i){
        HWND w=peek.app.windows[g.first()+i];HTHUMBNAIL t=nullptr;
        if(!matchesDockWindow(peek.app,w)||FAILED(DwmRegisterThumbnail(preview,w,&t)))t=nullptr;
        peek.thumbnails.push_back(t);
        peek.sources.push_back({});
    }
    sizeCards(true);
    SetTimer(bar,55,300,nullptr);
}
void previewHover(){
    hidePreview();
    if(!tip||test||dockFullscreen||tucked||hover<0||hover>=int(items.size())||IsWindowVisible(pop)||!IsWindowVisible(dock))return;
    const Item& item=items[hover];
    if(item.kind==DIVIDER)return;
    RECT r{};GetWindowRect(dock,&r);
    previewAnchor=int(lround(sprites[hover].x1))+dxp(shelfui::pivot(item));
    if(opt.previews&&preview&&item.hwnd&&!item.windows.empty()){
        peek.app=item;mediaForPreview();showCards(0);return;
    }
    Str name=compact(item.name,32);
    bool folder=item.kind==FOLDER;
    if(item.windows.size()>1)name+=L"  ·  "+to_wstring(item.windows.size())+L" windows";
    int width=clamp(24+int(name.size())*8,folder?187:72,384),height=folder?48:30;
    tooltip.draw(width,height,[&](Paint& p){
        p.glass(1,1,width-2,height-2,10,.93f);
        p.text(name,7,0,width-14,folder?27:30,13,white,true,true);
        if(folder)p.text(L"Ctrl + drag an app here to add",7,22,width-14,20,11,dim,true);
    });
    check(comp->Commit());
    auto at=byDock(previewAnchor,px(width),px(height));
    SetWindowPos(tip,HWND_TOPMOST,at.x,at.y,px(width),px(height),SWP_NOACTIVATE|SWP_SHOWWINDOW);
    dockTipVisible=true;
}
bool previewMessage(UINT msg,WPARAM wp,int x,int y){
    if(msg==WM_PAINT){drawPreview();return true;}
    if(msg==WM_MOUSELEAVE){previewLeave();return true;}
    if(msg==WM_MOUSEWHEEL){showCards(peek.grid.page+(GET_WHEEL_DELTA_WPARAM(wp)>0?-1:1));return true;}
    int hit=peek.grid.hit(x,y);
    if(msg==WM_MOUSEMOVE){
        KillTimer(bar,49);
        TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,preview,0};TrackMouseEvent(&t);
        if(hit!=peek.hot){peek.hot=hit;InvalidateRect(preview,nullptr,FALSE);}
        return true;
    }
    if(msg!=WM_LBUTTONUP&&msg!=WM_MBUTTONUP)return false;
    if(hit==101||hit==102){showCards(peek.grid.page+(hit==101?-1:1));return true;}
    if(hit>=111){previewTransport(hit-110);return true;}
    int index=peek.grid.first()+abs(hit)-1;
    if(hit&&index>=0&&index<int(peek.app.windows.size())){
        HWND w=peek.app.windows[index];
        bool valid=matchesDockWindow(peek.app,w);
        hidePreview();
        if(valid){
            if(hit<0||msg==WM_MBUTTONUP)PostMessageW(w,WM_CLOSE,0,0);
            else focusDockWindow(w);
        }
    }
    return true;
}
