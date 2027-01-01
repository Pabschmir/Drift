#pragma once
namespace widgetLibrary {
int boardIndex=-1,browseScroll=0;
bool second=false;
center::Page& board(){
    center::ensure();
    if(unsigned(boardIndex)>=center::book.pages.size())boardIndex=center::book.index;
    return center::book.pages[boardIndex];
}
auto module(center::Page& pg,const WidgetPin& w){
    return find_if(pg.items.begin(),pg.items.end(),[&](auto& m){return m.kind==w.kind;});
}
// A scoped secondary dock exchanges the primary globals. Always edit from the
// primary scope, then notify mirrors, or save only the selected profile.
struct Pins {
    outputs::Profile& profile;
    bool local,independent;
    vector<Str>& shortcuts;
    shelfui::Order& order;
    explicit Pins(outputs::Profile& p):profile(p),
        local(&p!=&outputs::mainProfile&&p.mode==outputs::Local),
        independent(&p!=&outputs::mainProfile&&p.mode==outputs::Independent),
        shortcuts(independent?p.layout.shortcuts:pins),order(independent?p.layout.order:shelfOrder){}
    int slot(const WidgetPin& w)const{
        if(local){
            auto& v=profile.localWidgets;
            auto it=find(v.begin(),v.end(),w.barId);
            return it==v.end()?-1:int(it-v.begin());
        }
        auto it=find(shortcuts.begin(),shortcuts.end(),w.path);
        return it==shortcuts.end()?-1:order.index(int(it-shortcuts.begin()));
    }
    bool change(const WidgetPin& w,int step=0){
        if(local){
            auto& v=profile.localWidgets;
            int at=slot(w);
            if(step){
                if(at<0||unsigned(at+step)>=v.size())return false;
                swap(v[at],v[at+step]);
            }else if(at<0)v.push_back(w.barId);else v.erase(v.begin()+at);
            return true;
        }
        auto it=find(shortcuts.begin(),shortcuts.end(),w.path);
        int id=int(it-shortcuts.begin());
        if(it==shortcuts.end()&&(step||id>=shelfui::maxPins))return false;
        order.reconcile(int(shortcuts.size()),int(independent?profile.layout.groups.size():folders.size()));
        if(step){
            int next=order.index(id)+step;
            if(unsigned(next)>=order.ids.size())return false;
            order.place(id,next);
        }else if(it==shortcuts.end()){
            shortcuts.push_back(w.path);order.place(id,int(order.ids.size()));
        }else{
            shortcuts.erase(it);order.remove(id);
        }
        return true;
    }
    void save(){
        if(local||independent){outputs::save(profile);outputs::changed();}
        else{saveLayout();rebuild(true);}
    }
};
bool moveBar(ui::Layout& bar,int id,int step){
    auto it=find(bar.order.begin(),bar.order.end(),id);
    if(it==bar.order.end()||!bar.zone[id])return false;
    for(int i=int(it-bar.order.begin())+step;unsigned(i)<bar.order.size();i+=step)
        if(bar.zone[bar.order[i]]==bar.zone[id]){iter_swap(it,bar.order.begin()+i);return true;}
    return false;
}
bool changeBoard(const WidgetPin& w,int step=0){
    auto& pg=board();auto it=module(pg,w);
    if(center::editing||it!=pg.items.end()&&it->locked())return false;
    if(step){
        if(it==pg.items.end())return false;
        auto other=pg.items.end();
        for(auto m=pg.items.begin();m!=pg.items.end();++m)
            if(!m->locked()&&step*(m->cell-it->cell)>0&&(other==pg.items.end()||abs(m->cell-it->cell)<abs(other->cell-it->cell)))other=m;
        if(other==pg.items.end())return false;
        swap(other->cell,it->cell);center::resolve(pg,it->uid);
    }else if(it==pg.items.end()){
        if(pg.items.size()>=32)return false;
        center::Module m{center::book.serial++,w.kind,2,1};
        for(auto& a:pg.items)m.cell=max(m.cell,(a.cell/4+a.h)*4);
        m.cell=min(m.cell,508);pg.items.push_back(m);center::resolve(pg);
    }else pg.items.erase(it);
    return true;
}
void build(){
    auto row=[](int id,Str title,Str value=L""){rows.push_back({id,title,value});};
    auto toggle=[](int id,Str title,bool on){rows.push_back({id,title,L"",true,on});};
    if(!prefQuery.empty()||unsigned(selected)>=widgets::count){
        for(int i=0;i<widgets::count;i++){
            const auto& w=widgetPins[i];
            row(Browse+i,w.name,w.description);
        }
        return;
    }
    const auto& w=widgetPins[selected];
    row(Back,L"All widgets",L"Back");
    row(Preview,Str(L"Use ")+w.name,widgets::state(selected));
    row(Configure,L"Configure widget",pages[w.page]);
    if(displays::connected.size()<2)second=false;
    auto& layout=displays::layout(second);int zone=layout.zone[w.barId];
    row(BarScreen,L"Desktop bar",second?L"Companion":L"Primary");
    if(second&&(!opt.secondBar||displays::follows()))
        row(BarOptions,displays::follows()?L"Follows primary":L"Bar is disabled",L"Bar settings");
    else{
        bool side=vertical(displays::edge(second));
        row(BarZone,L"Bar placement",side&&zone==1?L"Top":side&&zone==3?L"Bottom":ui::sides[zone]);
    }
    auto& pg=board();auto it=module(pg,w);
    row(BoardPage,L"Control Center page",pg.name);
    if(it!=pg.items.end()&&it->locked())row(0,L"Locked in Control Center",L"Unlock in editor");
    else{
        toggle(BoardPin,L"Pin to Control Center",it!=pg.items.end());
    }
    auto& p=dockUI::selected();
    row(DockScreen,L"Dock display",dockUI::count()?dockUI::label(dockUI::index()):L"Main dock");
    row(DockOptions,L"Dock settings",!p.enabled?L"Disabled":dockUI::secondary()?dockUI::titles[p.mode]:L"Main dock");
    if(p.enabled){
        bool present=Pins(p).slot(w)>=0;
        toggle(DockPin,dockUI::secondary()&&p.mode==outputs::Mirror?L"Pin to main dock and mirrors":L"Pin to dock",present);
    }
    if(zone&&(!second||opt.secondBar&&!displays::follows()))row(BarOrder,L"Bar order",L"Move…");
    if(it!=pg.items.end()&&!it->locked())row(BoardOrder,L"Tile order",L"Move…");
    if(p.enabled&&Pins(p).slot(w)>=0)row(DockOrder,L"Dock order",L"Move…");
    if(*w.dependency)row(0,L"Requires",w.dependency);
}
void edit(int id){
    outputs::Scope primary(static_cast<outputs::Surface*>(nullptr));
    if(entry(id)||id==Back){
        if(id!=Back)browseScroll=pageScroll;
        int before=selected;
        selected=id==Back?-1:id-Browse;
        pageScroll=id==Back?browseScroll:0;
        settingControl::focus=id==Back?before:0;
        settingControl::pressed=settingsHover=highlightRow=-1;
        drawPanel();return;
    }
    if(unsigned(selected)>=widgets::count)return;
    const auto& w=widgetPins[selected];
    if(id==Preview){widgets::invoke(selected);return;}
    if(id==Configure){if(w.page==18)captureUI::section=0;openPrefs(w.page);return;}
    if(id==DockOptions){openPrefs(2);return;}
    if(id==BarOptions){editingSecond=second;openPrefs(1);return;}
    int step=0;
    if(id==DockOrder||id==BarOrder||id==BoardOrder){
        int n=choose({L"Move earlier",L"Move later"},L"");if(n<0)return;
        step=n?1:-1;
    }
    if(id==BarScreen){
        if(displays::connected.size()<2){utility::tell(L"Only the primary bar is connected.");return;}
        int n=choose({L"Primary · "+displays::connected[0].name,L"Companion · "+displays::connected[1].name},L"");
        if(n>=0)second=n==1;
    }else if(id==BarZone||id==BarOrder){
        if(second&&(displays::connected.size()<2||displays::follows()||!opt.secondBar))return;
        auto& layout=second?opt.secondWidgets:opt.widgets;
        if(step){
            if(!moveBar(layout,w.barId,step)){utility::tell(L"Already at this end of the bar group.");return;}
        }else{
            bool side=vertical(displays::edge(second));
            vector<Str> names={L"Off",side?L"Top":L"Left",L"Center",side?L"Bottom":L"Right"};
            int& zone=layout.zone[w.barId];int n=choose(names,names[zone]);
            if(n<0||n==zone)return;
            opt.lastZone[second][w.barId]=n?n:zone;zone=n;
            if(n&&!test){
                if(w.barId==ui::Desktops)desktops::refresh();
                if(w.barId==ui::WifiButton||w.barId==ui::BluetoothButton)radios();
                if(w.barId==ui::Wireless||w.barId==ui::Limits)localData();
                if(w.barId==ui::Monitor||w.barId==ui::Privacy)samplePC();
            }
        }
        opt.profile(true);drawBar();
    }else if(id==BoardPage){
        vector<Str> names;
        for(auto& pg:center::book.pages)names.push_back(pg.name);
        int n=choose(names,board().name);if(n>=0)boardIndex=n;
    }else if(id==BoardOrder||id==BoardPin){
        if(changeBoard(w,step))center::persistBoard();
        else utility::tell(step?L"No movable tile in that direction.":L"Finish editing, unlock the tile or choose a page with space.");
    }else if(id==DockScreen){
        vector<Str> names;
        for(int i=0;i<dockUI::count();i++)names.push_back(dockUI::label(i));
        if(names.empty())return;
        int n=choose(names,names[dockUI::index()]);
        if(n>=0&&n<dockUI::count())dockUI::selection=displays::connected[n].key;
    }else if(id==DockPin||id==DockOrder){
        Pins p(dockUI::selected());if(!p.profile.enabled)return;
        if(p.change(w,step))p.save();
        else utility::tell(step?L"Already at this end of the dock.":L"Unpin an item to make room.");
    }
    drawPanel();
}
}
void widgets::manage(int index,bool fromDock){
    bool secondaryBar=companion::invoking||companion::opened;
    if(fromDock){
        dockUI::selection.clear();
        for(auto& d:displays::connected)if(d.handle==outputs::monitor())dockUI::selection=d.key;
    }
    hidePanel();
    outputs::Scope primary(static_cast<outputs::Surface*>(nullptr));
    widgetLibrary::second=secondaryBar;
    widgetLibrary::selected=index;widgetLibrary::boardIndex=-1;widgetLibrary::browseScroll=0;
    scrollMemory[19]=0;if(page==19)pageScroll=0;
    openPrefs(19);
}
