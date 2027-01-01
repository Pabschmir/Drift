// Pin/reorder is an internal gesture. A shell drop creates references only.
// Holding a document over a running icon raises the app so the original drag can continue there.
struct ShelfPress{
    bool down=false,moved=false;POINT origin{};Item app;
    int source=-1,previous=-2;
};
ShelfPress dockPress;
int hoverDrop=-1;
HWND raiseTarget=nullptr;
void markDrop(int n){
    if(n==hoverDrop)return;
    hoverDrop=n;
    if(!closing&&shelf.visual&&shelfWidth){
        shelf.draw(shelfWidth,78,[](Paint& p){
            shelfBackground(p);
            if(hoverDrop>=0&&hoverDrop<int(items.size())){
                if(items[hoverDrop].kind==FOLDER)p.box(slot(hoverDrop)-19,31,38,41,10,white,.29f);
                else p.box(slot(hoverDrop)-21,36,3,32,1.5,accent);
            }
        },dockFactor());check(comp->Commit());
    }
}
void completeDockEdit(){
    persist();rebuild(true);dockSides();if(autoDock)reveal();
}
bool placeDockPin(const Str& path,int index){
    if(path.empty()||outputs::local())return false;
    auto key=pinKey(path);
    int id=0;while(id<int(pins.size())&&pinKey(pins[id])!=key)++id;
    if(id==int(pins.size())){
        if(pins.size()>=shelfui::maxPins)return false;
        pins.push_back(dockTarget(path));
    }
    shelfOrder.place(id,index<0?int(shelfOrder.ids.size()):index);
    return true;
}
bool dockAdd(const Str& path,int index){
    if(path.empty()||outputs::local())return false;
    if(index>=0&&index<int(items.size())){
        const auto& to=items[index];
        if(to.kind==BIN)return false;
        if(to.kind==FOLDER&&validGroup(to.group))return ui::putShortcut(folders[to.group].apps,dockTarget(path));
    }
    return placeDockPin(path,index);
}
void dockClick(Item item){
    if(item.path==startTarget){showDockStart();return;}
    if(int i=widgetIndex(item.path);i>=0){openWidget(i);return;}
    if(item.kind==FOLDER){
        if(!validGroup(item.group))return;
        if(activeFolder!=item.group&&panel==TOOLS)hidePanel();
        activeFolder=item.group;showPanel(TOOLS);return;
    }
    hidePanel();
    if(item.kind==BIN){run(L"shell:RecycleBinFolder");return;}
    if(item.path==L"drift:notes"&&!preferredWindow(item)){sticky::open();return;}
    if(item.windows.empty()){newInstance(item);return;}
    if(auto w=preferredWindow(item)){
        if(item.windows.size()==1&&GetForegroundWindow()==w&&!IsIconic(w))ShowWindowAsync(w,SW_MINIMIZE);
        else focusDockWindow(w);
    }else PostMessage(bar,REFRESH,0,0);
}
void dockDown(int index){
    if(index<0||index>=int(items.size()))return;
    hidePreview();auto item=items[index];
    if(item.kind==BIN){dockClick(item);return;}
    if(item.kind==DIVIDER&&item.token<0)return;
    dockPress={true,false,{},item,index};
    movingDock=true;
    GetCursorPos(&dockPress.origin);SetCapture(dock);
}
// Keep item identity and hit testing stable throughout capture. Move only the
// composition visuals until the pointer is released inside the dock.
void glideDock(int i,float destination){
    auto& s=sprites[i];float delta=destination-s.x1;
    if(abs(delta)<.01f)return;
    auto now=motion::nowMs();float k=(now-s.tick)/motion::scaledDuration(dockTweenMs);
    s.x0=ease(s.x0,s.x1,k);s.x1=destination;
    s.visual->SetOffsetX(tween(s.x0,s.x1).Get());
    if(s.marker.visual){
        s.markStart=ease(s.markStart,s.markEnd,k);s.markEnd+=delta;
        s.marker.visual->SetOffsetX(tween(s.markStart,s.markEnd).Get());
    }
    s.tick=now;
}
void dockDrag(bool finish,bool cancel){
    if(!dockPress.down)return;
    POINT pt{};GetCursorPos(&pt);
    int src=dockPress.source;
    if(outputs::local()&&abs(pt.x-dockPress.origin.x)+abs(pt.y-dockPress.origin.y)>dxp(6)){
        dockPress={};movingDock=false;if(GetCapture()==dock)ReleaseCapture();return;
    }
    if(!dockPress.moved&&abs(pt.x-dockPress.origin.x)+abs(pt.y-dockPress.origin.y)>dxp(6)){
        dockPress.moved=true;hidePanel();magnify(-1);
        auto& s=sprites[src];
        shelf.visual->RemoveVisual(s.visual.Get());
        shelf.visual->AddVisual(s.visual.Get(),TRUE,nullptr);
        float lift=shelfui::wideTile(items[src])?1.f:items[src].kind==DIVIDER?.55f:.63f;
        auto grow=tween(s.goal,lift,.105f);
        s.scale->SetScaleX(grow.Get());s.scale->SetScaleY(grow.Get());
        s.visual->SetOffsetY(tween(float(dxp(3)),float(-dxp(5)),.115f).Get());
    }
    ScreenToClient(dock,&pt);pt=logicalDock(pt);
    float factor=dpi*dockFactor(),x=pt.x/factor;
    bool inside=pt.y>=0&&pt.y<dxp(78)&&pt.x>=0&&pt.x<dxp(shelfWidth);
    int at=shelfui::insertion(items,src,x,appearance::padding,appearance::gap);
    bool fixed=items[src].token>=0;
    int firstRunning=0;
    while(firstRunning<int(items.size())&&(items[firstRunning].token>=0||items[firstRunning].kind==DIVIDER))++firstRunning;
    bool transient=!fixed&&x>=slot(firstRunning)-20;
    if(transient){
        at=firstRunning;
        for(int i=firstRunning;i<int(items.size())-1;++i)if(i!=src&&x>slot(at)+tileSpan(items[at])*.5f)++at;
    }
    int folder=-1;
    if(inside&&items[src].kind==APP&&(GetKeyState(VK_CONTROL)&0x8000))
        for(int i=0;i<int(items.size());++i)
            if(items[i].kind==FOLDER&&abs(x-slot(i))<20)folder=i;
    if(dockPress.moved&&!finish){
        int gap=inside&&folder<0?at:-1;
        if(dockPress.previous!=gap){
            float left=float(appearance::padding);int rank=0;
            for(int i=0;i<int(items.size());++i){
                if(i==src)continue;
                if(rank++==gap)left+=tileSpan(items[src]);
                float width=tileSpan(items[i]);
                float center=gap<0||items[i].kind==BIN?slot(i):left+width*.5f;
                glideDock(i,(center-shelfui::pivot(items[i]))*factor);
                left+=width;
            }
            dockPress.previous=gap;
        }
        auto& selected=sprites[src];
        float offset=(clamp(x,19.f,float(shelfWidth-19))-shelfui::pivot(items[src]))*factor;
        selected.visual->SetOffsetX(offset);
        if(selected.marker.visual)selected.marker.visual->SetOffsetX(offset+(shelfui::pivot(items[src])-5)*factor);
        markDrop(folder);comp->Commit();
        SetCursor(LoadCursorW(nullptr,inside?IDC_HAND:IDC_NO));return;
    }
    if(!finish)return;
    auto action=dockPress;dockPress={};movingDock=false;markDrop(-1);
    if(GetCapture()==dock)ReleaseCapture();
    if(closing)return;
    if(!action.moved){
        if(!cancel&&inside&&shelfui::mediaTile(action.app)){
            float local=x-sprites[src].x1/factor;
            if(local>=46){
                int job=local<79?1:local<111?2:3;
                if(track.enabled[job])syncTrack(job);
                return;
            }
        }
        if(!cancel&&inside&&action.app.kind!=DIVIDER)dockClick(action.app);
        return;
    }
    int token=action.app.token;
    bool changed=false;
    if(!cancel&&inside){
        if(folder>=0)changed=dockAdd(action.app.path,folder);
        else if(fixed){
            // Reordering changes no shortcuts. Avoid rewriting every folder before settling.
            if(src!=at){
                shelfOrder.place(token,at);
                if(!test)saveDockOrder();
            }
        }
        else if(transient){
            auto running=items[src];
            items.erase(items.begin()+src);
            items.insert(items.begin()+at,std::move(running));
            outputs::rememberOrder();
        }else{
            changed=placeDockPin(action.app.path,at);
            if(changed)token=shelfOrder.ids[min(at,int(shelfOrder.ids.size())-1)];
        }
    }
    if(changed)persist();
    rebuild(true);dockSides();if(autoDock)reveal();
    for(int i=0;i<int(items.size());++i){
        if(token>=0?items[i].token!=token:items[i].key!=action.app.key)continue;
        auto& s=sprites[i];
        float start=(clamp(x,19.f,float(shelfWidth-19))-shelfui::pivot(items[i]))*factor;
        s.x0=start;s.tick=motion::nowMs();
        s.visual->SetOffsetX(tween(start,s.x1,.14f).Get());
        s.visual->SetOffsetY(tween(float(-dxp(5)),float(dxp(3)),.15f).Get());
        auto shrink=tween(shelfui::wideTile(items[i])?1.f:items[i].kind==DIVIDER?.55f:.63f,s.goal,.15f);
        s.scale->SetScaleX(shrink.Get());s.scale->SetScaleY(shrink.Get());
        comp->Commit();break;
    }
}
vector<Str> shortcutDrop(IDataObject* object){
    vector<Str> paths;
    FORMATETC format{CF_HDROP,nullptr,DVASPECT_CONTENT,-1,TYMED_HGLOBAL};
    STGMEDIUM storage{};
    if(!object||FAILED(object->GetData(&format,&storage)))return paths;
    if(storage.tymed==TYMED_HGLOBAL&&storage.hGlobal){
        HDROP h=reinterpret_cast<HDROP>(storage.hGlobal);
        UINT n=DragQueryFileW(h,0xffffffff,nullptr,0);
        if(n<=12)for(UINT i=0;i<n;i++){
            wchar_t path[4096]{};UINT count=DragQueryFileW(h,i,path,int(size(path)));
            if(!count||count>=size(path)-1||!shelfui::localPath(path)){paths.clear();break;}
            paths.emplace_back(path);
        }
    }
    ReleaseStgMedium(&storage);
    return paths;
}
struct DockTarget final: IDropTarget {
    ULONG refs=1;
    HWND host;
    vector<Str> paths;
    int over=-2;
    explicit DockTarget(HWND w):host(w){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid,void** p) override{
        if(!p)return E_POINTER;*p=nullptr;
        if(iid!=IID_IUnknown&&iid!=IID_IDropTarget)return E_NOINTERFACE;
        *p=static_cast<IDropTarget*>(this);AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release() override{auto n=--refs;if(!n)delete this;return n;}
    int slotAt(POINTL pt){
        POINT p{pt.x,pt.y};ScreenToClient(dock,&p);
        return dockIndex(logicalDock(p).x/(dpi*dockFactor()));
    }
    bool onShelf(POINTL pt)const{
        POINT local{pt.x,pt.y};
        return host==bar&&ScreenToClient(bar,&local)&&hitBar(int((barSide()?local.y:local.x)/(dpi*barFactor())))==SHELFBUTTON;
    }
    HRESULT STDMETHODCALLTYPE DragEnter(IDataObject* data,DWORD keys,POINTL pt,DWORD* effect) override{
        outputs::Scope scope(host);
        hidePreview();if(host!=bar)reveal();paths=host==dock||host==bar?shortcutDrop(data):vector<Str>{};
        if(host==bar&&!paths.empty())islandEvents::show(0xE896,L"Smart Drop",paths.size()==1&&!onShelf(pt)?L"Release to choose a file action":L"Release to add files to the shelf",-1,true);
        return DragOver(keys,pt,effect);
    }
    HRESULT STDMETHODCALLTYPE DragOver(DWORD keys,POINTL pt,DWORD* effect) override{
        outputs::Scope scope(host);
        if(host==bar&&!closing){*effect=paths.empty()?0:(*effect&DROPEFFECT_COPY);return S_OK;}
        if(host!=dock||closing){*effect=DROPEFFECT_NONE;return S_OK;}
        int n=slotAt(pt);
        if(n!=over){
            over=n;KillTimer(dock,51);raiseTarget=nullptr;
            if(paths.empty()&&n>=0&&items[n].kind==APP){
                raiseTarget=preferredWindow(items[n]);if(raiseTarget)SetTimer(dock,51,470,nullptr);
            }
            markDrop(paths.empty()?-1:n);
        }
        if((outputs::local()&&!(keys&MK_SHIFT)&&!canOpen(n))||paths.empty()||(n>=0&&items[n].kind==BIN)||(!(keys&MK_SHIFT)&&!canOpen(n)&&!all_of(paths.begin(),paths.end(),shelfui::dropFile)))*effect=DROPEFFECT_NONE;
        else *effect=(*effect&DROPEFFECT_LINK)?DROPEFFECT_LINK:(*effect&DROPEFFECT_COPY);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DragLeave() override{
        outputs::Scope scope(host);
        if(host==bar&&islandEvents::dropping)islandEvents::hide();
        KillTimer(dock,51);raiseTarget=nullptr;markDrop(-1);paths.clear();over=-2;return S_OK;
    }
    bool canOpen(int n){
        return n>=0&&n<int(items.size())&&items[n].kind==APP&&
            all_of(paths.begin(),paths.end(),shelfui::safeDocument)&&
            (lower(items[n].path).ends_with(L".exe")||lower(items[n].path).ends_with(L".lnk"));
    }
    HRESULT STDMETHODCALLTYPE Drop(IDataObject*,DWORD keys,POINTL pt,DWORD* effect) override{
        outputs::Scope scope(host);
        if(host==bar){
            bool direct=onShelf(pt);auto batch=std::move(paths);DragLeave();
            *effect=(batch.empty()||closing)?0:(*effect&DROPEFFECT_COPY);
            if(*effect)post(bar,[batch=std::move(batch),direct]{
                if(closing)return;
                if(!direct&&batch.size()==1){plusui::openHub(L">stash");desk::fileMenu(batch.front());return;}
                for(auto& path:batch)if(find(plusui::stash.begin(),plusui::stash.end(),path)==plusui::stash.end())plusui::toggleStash(path);
                floating::open(SHELFVIEW);
            });
            return S_OK;
        }
        int n=slotAt(pt);bool open=canOpen(n);auto files=paths;DragLeave();
        DWORD operation=(*effect&DROPEFFECT_LINK)?DROPEFFECT_LINK:(*effect&DROPEFFECT_COPY);
        bool changed=false;
        if(operation&&host==dock&&!closing){
            if(keys&MK_SHIFT){
                for(auto& path:files)if(find(plusui::stash.begin(),plusui::stash.end(),path)==plusui::stash.end())plusui::toggleStash(path);
                *effect=operation;post(bar,[]{floating::open(SHELFVIEW);});return S_OK;
            }
            if(open){
                Str args;
                for(auto& path:files)args+=L"\""+path+L"\" ";
                *effect=(INT_PTR)ShellExecuteW(nullptr,L"open",items[n].path.c_str(),args.c_str(),nullptr,SW_SHOWNORMAL)>32?operation:0;return S_OK;
            }
            if(!all_of(files.begin(),files.end(),shelfui::dropFile)){*effect=0;return S_OK;}
            bool folder=n>=0&&items[n].kind==FOLDER;
            if(!folder&&n>=0&&items[n].kind==BIN)operation=0;
            if(!folder&&n>=0)n=min(n,int(shelfOrder.ids.size()));
            if(operation)for(auto& file:files){
                bool ok=folder?dockAdd(file,n):placeDockPin(file,n);
                if(ok){changed=true;if(!folder&&n>=0)++n;}
            }
        }
        *effect=changed?operation:DROPEFFECT_NONE;
        if(changed&&!closing)completeDockEdit();
        return S_OK;
    }
};
bool shellDropReady=false;
void registerDrops(){
    if(FAILED(OleInitialize(nullptr)))return;
    shellDropReady=true;outputs::registerSurfaces();
    for(auto w:{dock,edge,bar}){
        auto target=new DockTarget(w);RegisterDragDrop(w,target);target->Release();
    }
}
void unhookDrops(){
    if(!shellDropReady)return;
    RevokeDragDrop(dock);RevokeDragDrop(edge);RevokeDragDrop(bar);shellDropReady=false;OleUninitialize();
}
void hoverRaise(){
    KillTimer(dock,51);
    if(!raiseTarget)return;
    for(auto& app:items)if(matchesDockWindow(app,raiseTarget)){
        focusDockWindow(raiseTarget);break;
    }
    raiseTarget=nullptr;
}
