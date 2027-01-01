// Instance identity survives movement, page transfers and undo.
enum Extra { VolumeControl=Count, MediaControl, Connections, Outputs, Actions, Shared, Kinds=widgets::count+1 };
static_assert(VolumeControl==26);
constexpr int pitch=72,topY=90;
Str title(int kind){
    constexpr PCWSTR extras[]={L"Volume",L"Now playing",L"Connections",L"Audio devices",L"Quick actions"};
    if(kind>=Shared)return widgetPins[widgets::indexKind(kind)].name;
    return kind<Count?names[kind]:extras[kind-Count];
}
struct Module {
    int uid=0,kind=0,w=1,h=1,cell=0,flags=0;
    bool locked()const{return flags&1;}
    unsigned encoded()const{return layoutCore::drift_module(kind,w,h,cell,flags);}
    void set(unsigned v){kind=v&255;w=(v>>8)&15;h=(v>>12)&15;cell=(v>>16)&511;flags=v>>25;}
    void normalize(){
        set(encoded());
        if(kind==Outputs||kind==Actions){w=4;h=1;}
        cell=min(cell,512-w);cell-=max(0,cell%4+w-4);
    }
};
struct Page {Str name=L"Home";int icon=0;vector<Module> items;};
struct Book {vector<Page> pages{Page{}};int index=0,serial=1;Page& current(){return pages[index];}};
Book book,initial,gesture;
bool loaded=false,resizing=false,adding=false;
Book snapshots[33];unsigned cursor=0;
int sourcePage=0,offsetX=0,offsetY=0;
Str query;
constexpr wchar_t pageGlyphs[]={0xe80f,0xe8d6,0xe701,0xe7fc,0xe706,0xe713,0xe74a,0xe720};
Module& add(Book& data,int kind,int width=2,int height=1){
    auto& v=data.current().items;
    v.push_back({data.serial++,kind,width,height});v.back().normalize();return v.back();
}
void resolve(Page& pg,int selected=-1){
    if(pg.items.size()>32)throw E_INVALIDARG;
    layoutCore::Batch batch{};
    int i=0;
    for(auto& m:pg.items){
        m.normalize();
        int priority=m.locked()?0:m.uid==selected?1:2;
        batch.cells[i++]=unsigned(m.w)|(m.h<<8)|(priority<<16)|(unsigned(m.cell+1)<<20);
    }
    // One fixed-size call for the entire gesture proposal.
    auto out=layoutCore::drift_grid(batch);i=0;
    for(auto& m:pg.items)m.cell=int(out.cells[i++])-1;
}
Book migrate(){
    Book data;
    add(data,VolumeControl,4);
    for(int id:opt.center.order)if(id==Brightness)add(data,id,4);
    add(data,MediaControl,4);
    for(int id:opt.center.order)if(id!=Retired19&&id!=Brightness)add(data,id,opt.center.span[id]);
    add(data,Outputs,4);add(data,Actions,4);
    resolve(data.current());return data;
}
Str serialize(const Book& data){
    wostringstream s;s<<1<<L' '<<data.index<<L' '<<data.serial<<L' '<<data.pages.size();
    for(auto& pg:data.pages){
        s<<L' '<<pg.icon<<L' '<<quoted(pg.name)<<L' '<<pg.items.size();
        for(auto& m:pg.items)s<<L' '<<m.uid<<L' '<<m.encoded();
    }
    return s.str();
}
bool deserialize(Str value,Book& dest){
    wistringstream s(value);Book temp;int version,n;set<int> ids;
    if(!(s>>version>>temp.index>>temp.serial>>n)||version!=1||n<1||n>8||temp.index<0||temp.index>=n||temp.serial<1||temp.serial>100000000)return false;
    temp.pages.resize(n);
    for(auto& pg:temp.pages){
        int count;
        if(!(s>>pg.icon>>quoted(pg.name)>>count)||pg.icon<0||pg.icon>=8||pg.name.size()>32||count<0||count>32)return false;
        for(int i=0;i<count;i++){
            Module m;unsigned bits;
            if(!(s>>m.uid>>bits)||m.uid<=0||m.uid>=temp.serial||!ids.insert(m.uid).second)return false;
            m.set(bits);if(m.kind>=Kinds)return false;
            if(m.kind!=Retired19)pg.items.push_back(m);
        }
        resolve(pg);
    }
    dest=std::move(temp);return true;
}
int profile=0;
Str profileKey(){return L"Board"+to_wstring(profile);}
bool hasPicker(){
    if(!loaded)return opt.center.has(tiles::Picker);
    auto& items=book.current().items;
    return any_of(items.begin(),items.end(),[](auto& m){return m.kind==Picker;});
}
bool readBook(Book& data){
    wchar_t raw[8192]{};
    if(test||settings.empty())return false;
    GetPrivateProfileStringW(L"ControlCenter",profileKey().c_str(),L"",raw,8192,settings.c_str());
    return deserialize(raw,data);
}
void ensure(){
    if(loaded)return;
    if(!test)profile=clamp(int(GetPrivateProfileIntW(L"ControlCenter",L"Profile",0,settings.c_str())),0,2);
    if(!readBook(book))book=migrate();loaded=true;
}
void persistBoard(){
    if(test||!loaded)return;
    if(!WritePrivateProfileStringW(L"ControlCenter",profileKey().c_str(),serialize(book).c_str(),settings.c_str())){
        utility::tell(L"Could not save Control Center.");return;
    }
    WritePrivateProfileStringW(L"ControlCenter",L"Profile",to_wstring(profile).c_str(),settings.c_str());
}
void checkpoint(const Book& data){
    snapshots[cursor&255]=data;cursor=layoutCore::drift_history(cursor,0);
}
void history(bool forward){
    unsigned next=layoutCore::drift_history(cursor,forward?2:1);
    if(cursor==next||held>=0)return;
    snapshots[cursor&255]=book;cursor=next;book=snapshots[cursor&255];scroll=0;drawPanel();
}
struct Pose{motion::Value x,y,w,h,alpha,glow;Module last{};bool present=false;};
map<int,Pose> poses;
motion::Value transition;
double previewTime=0;
Box bounds(const Module& m){return {m.kind,16+m.cell%4*80,topY+m.cell/4*pitch-scroll,m.w*80-8,m.h*pitch-8};}
int rowsUsed(){int n=0;for(auto& m:book.current().items)n=max(n,m.cell/4+m.h);return n;}
int height(){
    ensure();
    int available=companion::opened?int((companion::monitor.bottom-companion::monitor.top)/companion::popupScale)-92:
        int((desktopArea.bottom-desktopArea.top)/dpi)-24;
    return min(max(260,available),editing?684:clamp(topY+rowsUsed()*pitch+10,248,684));
}
int category(int k){
    if(k==Net||k==Blue||k==Connections)return 0;
    if(k==VolumeControl||k==MediaControl||k==Outputs||k==tiles::Microphone)return 1;
    if(k==Mode||k==Night||k==Quiet||k==Brightness||k==Actions)return 2;
    return k>=Cpu&&k<=Gpu?3:4;
}
constexpr PCWSTR categories[]={L"Connectivity",L"Audio & media",L"System",L"Monitoring",L"Tools"};
template<class F> int catalog(F visit){
    int y=topY-scroll;
    for(int group=0;group<5;group++){
        int n=0;
        for(int k=0;k<Kinds;k++)if(k!=Retired19&&category(k)==group&&(query.empty()||lower(title(k)+L" "+categories[group]).find(lower(query))!=Str::npos)){
            if(!n){visit(-1-group,16,y);y+=28;}
            visit(k,16+n%2*160,y+n/2*76);n++;
        }
        y+=(n+1)/2*76;
    }
    return y+scroll;
}
int extent(){return max(0,(gallery?catalog([](int,int,int){}):topY+(rowsUsed()+(editing?4:0))*pitch)+10-height());}
int indexAt(int x,int y){
    if(y<topY||y>=height()-6)return -1;
    int i=0;for(auto& m:book.current().items){if(bounds(m).contains(x,y))return i;++i;}return -1;
}
int hit(int x,int y){int i=indexAt(x,y);return i<0?-1:book.current().items[i].kind;}
void toggleGallery(){gallery=!gallery;query.clear();scroll=0;hover(-1);drawPanel();}
void enter(){
    ensure();initial=book;editing=true;gallery=false;cursor=0;hover(-1);drawPanel();
}
void leave(bool cancel){
    if(cancel)book=initial;
    else persistBoard();
    editing=gallery=false;cursor=0;scroll=0;drawPanel();
}
Box dragBox{};
float fraction(Box b,int x,int y){
    return clamp(b.h>b.w?float(b.y+b.h-y)/b.h:float(x-b.x)/b.w,0.f,1.f);
}
void slide(int x,int y){
    float v=fraction(dragBox,x,y);
    if(draggingVolume)volumeAt(59+int(lround(208*v)));
    else {lightDraft=lround(100*v);motion::request();}
}
void capsule(Paint& p,Box b,bool hideValue){
    auto [id,x,y,w,h]=b;
    bool sun=id==Brightness,vertical=h>w;
    bool available=sun?light>=0:ready;
    float value=sun?max(0,lightDraft>=0?lightDraft:light)*.01f:level;
    float fill=clamp((sun?motion::brightnessValue:audioLevel).display(available?value:0,false,105),0.f,1.f);
    float r=min(w,h)*.5f;
    auto content=[&](UINT color){
        float cx=vertical?x+w*.5f:x+26,cy=vertical?y+h-29:y+h*.5f;
        p.glyph(sun?0xE706:muted?0xE74F:level<.4?0xE74E:0xE767,cx,cy,20,color);
        if(!vertical&&(w>187||hideValue))p.text(sun?L"Brightness":L"Volume",x+48,y,w-(hideValue?53:119),h,14,color,false,true);
        if(!hideValue)p.text(available?to_wstring(lround(value*100))+L"%":L"—",vertical?x:x+w-66,vertical?y+19:y,vertical?w:54,vertical?25:h,13,color,true,true);
    };
    p.box(x,y,w,h,r,white,.145f);content(white);
    if(fill<=0)return;
    p.dc->PushAxisAlignedClip(D2D1::RectF(x,vertical?y+h*(1-fill):y,vertical?x+w:x+w*fill,y+h),D2D1_ANTIALIAS_MODE_ALIASED);
    p.box(x,y,w,h,r,white,.97f);content(night);p.dc->PopAxisAlignedClip();
}
void module(Paint& p,Box b,int flags=0,motion::Value* glow=nullptr){
    auto [id,x,y,w,h]=b;int cy=y+h/2;
    if(id>=Shared){
        int i=widgets::indexKind(id);if(i<0)return;
        auto& info=widgetPins[i];
        p.box(x,y,w,h,18,white,.105f);
        float cx=x+(w<125?w/2:25);
        if(info.barId==ui::CaptureWidget)widgets::captureMark(p,cx,cy,1.26f);
        else p.glyph(info.glyph,cx,cy,19,white);
        if(w>=125){
            p.text(info.name,x+45,cy-22,w-51,23,13,white,false,true);
            p.text(widgets::state(i),x+45,cy+1,w-51,21,12,dim);
        }
        return;
    }
    if(id==VolumeControl||id==Brightness){capsule(p,b,flags&2);return;}
    if(id==MediaControl){
        p.box(x,y,w,h,18,white,.105f);
        bool large=h>90,wide=w>=230;
        int end=large?w-20:wide?w-125:w-48;
        p.text(track.title.empty()?L"Now playing":track.title,x+14,y+9,end,24,14,white,false,true);
        p.text(track.artist.empty()?track.source:track.artist,x+14,y+32,end,21,design::type::description,dim);
        for(int i=0;i<3;i++)if(i==1||large||wide)p.glyph(i==0?0xE892:i==2?0xE893:track.playing?0xE769:0xE768,
                large?x+w/2+(i-1)*40:wide?x+w-90+i*34:x+w-24,large?y+h-31:cy,i==1?18:14);
        if(large&&track.duration>0){p.box(x+16,y+h-62,w-32,3,1,white,.17f);p.box(x+16,y+h-62,(w-32)*clamp(float(track.elapsed())/float(track.duration),0.f,1.f),3,1,white);}
        if(h>185)p.glyph(0xE8D6,x+w/2,cy-4,44,dim);
    }else if(id==Connections){
        p.box(x,y,w,h,18,white,.09f);
        for(int i=0;i<2;i++){
            int cx=x+w*(2*i+1)/4;
            p.glyph(i?0xE702:0xE701,cx,cy-(h>90?14:0),23,(i?bluetooth:wifi)==1?accent:dim);
            if(h>90)p.text(i?L"Bluetooth":L"Wi-Fi",cx-w/4,cy+6,w/2,24,12,white,true,true);
        }
    }else if(id==Outputs||id==Actions){
        int n=id==Outputs?2:4;
        for(int i=0;i<n;i++){
            int left=x+i*320/n;
            bool on=id==Actions&&(i==0?utility::muted:i==2?plusui::focusing:i==3&&plusui::game);
            p.box(left,y,320/n-8,h,16,on?accent:white,on?.24f:.08f);
            constexpr wchar_t icons[]={0xE720,0xE9E9,0xE708,0xE7FC};
            PCWSTR labels[]={utility::muted?L"Mic off":L"Mic on",L"Mixer",L"Focus",L"Gaming"};
            p.glyph(n==2?(i?0xE720:0xE7F5):icons[i],left+160/n-4,cy-10,17);
            p.text(n==2?compact(portName(i),19):Str(labels[i]),left+3,cy+3,320/n-14,21,n==2?design::type::secondary:design::type::compact,dim,true);
        }
    }else if(id==Mode)modes(p,y+29);
    else{
        tile(p,b,glow);
        if(h>110&&w>=145){
            Str info=id==Net?networks.current:id==Blue?connectedBluetooth:id>=Cpu&&id<=Gpu?metric(id,w):utility::hint(id);
            if(!info.empty())p.text(compact(info,(w-24)/7),x+12,y+h-34,w-24,22,12,dim,true);
        }
    }
}
int pageAt(int x,int y){
    if(y<48||y>=85)return -1;
    int start=172-18*int(book.pages.size());
    return x<start||x>=344-start?-1:(x-start)/36;
}
void paint(Paint& p){
    ensure();if(test){ready=true;level=.68f;muted=false;}
    scroll=clamp(scroll,0,extent());
    if(gallery){
        p.glyph(0xE72B,30,26,16);
        p.text(L"Add controls",54,8,202,36,19,white,false,true);
        p.text(L"Back",260,8,67,36,13,accent,true,true);
        p.box(16,48,312,34,17,white,.11f);p.glyph(0xE721,35,65,14,dim);
        p.text(query.empty()?L"Type to search":query,53,48,251,34,13,query.empty()?dim:white);
    }else{
        p.text(editing?L"Edit controls":book.current().name==L"Home"?L"Control Center":book.current().name,18,7,editing?128:158,37,design::type::window,white,false,true);
        if(editing){
            p.glyph(0xE7A7,159,26,15,(cursor&0xff00)?white:dim);p.glyph(0xE7A6,193,26,15,(cursor>>16)?white:dim);
            p.glyph(0xE710,228,26,16);p.glyph(0xE712,261,26,19);
            p.text(L"Done",282,7,55,37,13,accent,true,true);
        }else{
            p.glyph(muted?0xE74F:0xE767,190,26,15);p.glyph(0xE710,230,26,17);
            p.glyph(0xE713,272,26,16,dim);p.glyph(0xE711,315,26,13,dim);
        }
        int n=int(book.pages.size());
        for(int i=0;i<n;i++){
            int c=172-18*n+18+i*36;
            if(i==book.index)p.box(c-16,49,32,30,11,white,.17f);
            p.glyph(pageGlyphs[book.pages[i].icon],c,64,15,i==book.index?white:dim);
        }
    }
    p.dc->PushAxisAlignedClip(D2D1::RectF(6,topY-1,338,height()-6),D2D1_ANTIALIAS_MODE_ALIASED);
    if(gallery){
        catalog([&](int k,int x,int y){
            if(y+72<topY||y>=height())return;
            if(k<0){p.text(categories[-k-1],x,y,300,26,13,dim,false,true);return;}
            if(k>=Shared||k==Brightness||k==VolumeControl||k==Connections||k==MediaControl)module(p,{k,x,y,152,64});
            else if(k<Count&&k!=Mode)tile(p,{k,x,y,152,64});
            else {
                p.box(x,y,152,64,16,white,.1f);
                p.text(title(k),x,y+32,152,26,12,white,true,true);
                constexpr wchar_t symbols[]={0xE720,0xE9E9,0xE708,0xE7FC};
                if(k==Mode){
                    for(int j=0;j<3;j++)p.box(x+19+j*39,y+13,36,15,6,white,j==1?.6f:.18f);
                }else if(k==Outputs){p.glyph(0xE7F5,x+57,y+21,17);p.glyph(0xE720,x+95,y+21,17);}
                else for(int j=0;j<4;j++)p.glyph(symbols[j],x+31+j*30,y+21,16);
            }
        });
    }else{
        if(editing){
            for(int y=topY-scroll%pitch;y<height();y+=pitch)for(int x=16;x<328;x+=80){
                bool occupied=any_of(book.current().items.begin(),book.current().items.end(),
                    [&](const auto& m){return bounds(m).contains(x+36,y+32);});
                if(!occupied)p.box(x,y,72,64,16,white,.045f);
            }
        }
        for(auto& [id,a]:poses)a.present=false;
        float shift=transition.display(float(book.index),false,210);
        for(auto& m:book.current().items){
            auto b=bounds(m);auto& a=poses[m.uid];a.present=true;a.last=m;
            if(editing&&!a.alpha.stamp)a.alpha.display(0);
            float alpha=a.alpha.display(1);
            if(moved&&held==m.uid&&resizing)p.box(b.x,b.y,b.w,b.h,17,white,.10f);
            if(moved&&held==m.uid&&!resizing){
                p.box(b.x,b.y,b.w,b.h,17,white,.18f);continue;
            }
            b.x=lround(a.x.display(b.x)+(book.index-shift)*88);
            b.y=lround(a.y.display(b.y+scroll))-scroll;
            b.w=lround(a.w.display(b.w));b.h=lround(a.h.display(b.h));
            if(b.y+b.h<topY||b.y>height())continue;
            p.elementOpacity=alpha;module(p,b,m.flags,&a.glow);p.elementOpacity=1;
            if(editing){
                if(m.locked())p.glyph(0xE72E,b.x+b.w-12,b.y+13,11,dim);
                else{
                    p.box(b.x+1,b.y+1,18,18,9,night,.93f);p.box(b.x+5,b.y+9,10,2,1,white);
                    if(m.kind!=Mode&&m.kind!=Actions&&m.kind!=Outputs){
                        int r=b.x+b.w-5,d=b.y+b.h-5;
                        for(int j=0;j<15;j++){
                            float angle=j*.1122f;
                            p.box(r-13+11*cosf(angle),d-13+11*sinf(angle),3,3,1.5,white,.95f);
                        }
                    }
                }
            }
        }
        for(auto it=poses.begin();it!=poses.end();){
            auto& a=it->second;
            if(a.present){++it;continue;}
            float opacity=a.alpha.display(0);
            if(opacity<=0){it=poses.erase(it);continue;}
            auto b=bounds(a.last);b.x+=lround((1-opacity)*8);
            p.elementOpacity=opacity;module(p,b,a.last.flags);p.elementOpacity=1;++it;
        }
    }
    p.dc->PopAxisAlignedClip();
    if(moved&&!resizing){
        for(auto& m:book.current().items)if(m.uid==held){
            auto b=bounds(m);auto& pose=poses[m.uid];b.x=clamp(int(pos.x)-offsetX,6,338-b.w);b.y=max(42,int(pos.y)-offsetY-4);
            pose.x.from=pose.x.target=b.x;pose.y.from=pose.y.target=b.y+scroll;pose.x.velocity=pose.y.velocity=0;
            for(int k=3;k>0;k--)p.box(b.x-k*2,b.y-k+4,b.w+k*4,b.h+k*2,20,0,.12f);
            p.box(b.x,b.y,b.w,b.h,18,p.light?0xf1f1f1:0x1b1b1b,.98f);
            module(p,b,m.flags);
        }
    }
    if(int n=extent()){float track=height()-topY-9,thumb=max(20.f,track*track/(track+n));p.box(334,topY+scroll*(track-thumb)/n,3,thumb,1.5,dim,.5);}
}
int galleryY=0;
void selectPage(int i){
    if(i<0||i>=int(book.pages.size()))return;
    book.index=i;scroll=0;if(!editing)persistBoard();drawPanel();
}
void finish(bool);
bool renamePage(Str&);
void pageMenu(){
    int k=choose({L"New page",L"Rename page",L"Page icon",L"Move left",L"Move right",L"Delete page",L"Reset layout",L"Cancel edits",L"Switch profile…"},L"");
    if(k<0)return;
    if(k==7){leave(true);return;}
    if(k==8){
        int i=choose({L"Everyday",L"Work",L"Play"},L"");if(i<0||i==profile)return;
        persistBoard();profile=i;if(!readBook(book))book=migrate();initial=book;cursor=0;persistBoard();
    }else{
        Book prior=book;
        auto& pages=book.pages;int& at=book.index;
        if(k==0&&pages.size()<8){pages.emplace_back();at=int(pages.size())-1;pages.back().name=L"Page "+to_wstring(at+1);pages.back().icon=at;}
        else if(k==1){if(!renamePage(pages[at].name))return;}
        else if(k==2){int i=choose({L"Home",L"Music",L"Wireless",L"Gaming",L"Display",L"Settings",L"Apps",L"Microphone"},L"");if(i<0)return;pages[at].icon=i;}
        else if(k==3&&at){swap(pages[at],pages[at-1]);at--;}
        else if(k==4&&at+1<int(pages.size())){swap(pages[at],pages[at+1]);at++;}
        else if(k==5&&pages.size()>1){pages.erase(pages.begin()+at);at=min(at,int(pages.size())-1);}
        else if(k==6)book=migrate();
        else return;
        checkpoint(prior);
    }
    scroll=0;poses.clear();drawPanel();
}
bool key(WPARAM code){
    if(held>=0){if(code==VK_ESCAPE)finish(true);return true;}
    if(editing&&code==VK_ESCAPE){if(gallery)toggleGallery();else leave(true);return true;}
    if(editing&&(GetKeyState(VK_CONTROL)&0x8000)&&(code=='Z'||code=='Y')){history(code=='Y'||GetKeyState(VK_SHIFT)<0);return true;}
    if(!gallery&&(code==VK_LEFT||code==VK_RIGHT||code==VK_PRIOR||code==VK_NEXT)){
        selectPage(book.index+(code==VK_LEFT||code==VK_PRIOR?-1:1));return true;
    }
    return false;
}
void wheel(int step){
    int n=clamp(scroll-step*56,0,extent());
    if(!gallery&&n==scroll&&book.pages.size()>1)selectPage(book.index-step);
    else{scroll=n;drawPanel();}
}
void move(int x,int y){
    pos={x,y};
    if(!moved&&abs(x-start.x)+abs(y-start.y)<5)return;
    moved=true;gallery=false;
    int to=pageAt(x,y);if(!resizing&&to>=0&&to!=book.index&&gesture.pages[to].items.size()<32){book.index=to;scroll=0;}
    int dest=book.index;
    for(int j=0;j<int(book.pages.size());j++)if(j!=dest&&j!=sourcePage)book.pages[j]=gesture.pages[j];
    auto& pg=book.current();pg.items=gesture.pages[dest].items;
    Module m{};
    if(adding){m={held,target,target>=Picker&&target<Count?1:target==Mode?4:2,1};}
    else{
        auto& src=gesture.pages[sourcePage].items;
        auto found=find_if(src.begin(),src.end(),[](auto& a){return a.uid==held;});if(found==src.end())return;
        m=*found;
        if(dest!=sourcePage){
            book.pages[sourcePage].items=src;
            erase_if(book.pages[sourcePage].items,[](auto& v){return v.uid==held;});
        }
    }
    if(resizing){
        Box b=bounds(m);
        m.w=clamp((x-b.x+48)/80,1,4-m.cell%4);
        m.h=clamp((y-b.y+44)/pitch,1,4);
    }else{
        m.cell=4*clamp((y-topY+scroll-offsetY+pitch/2)/pitch,0,127)+clamp((x-16-offsetX+40)/80,0,4-m.w);
    }
    m.normalize();
    auto it=find_if(pg.items.begin(),pg.items.end(),[](auto& a){return a.uid==held;});
    if(it!=pg.items.end())*it=m;else if(pg.items.size()<32)pg.items.push_back(m);
    resolve(pg,held);motion::request();
}
void tick(){
    if(!moved||pos.y<48||held<0)return;
    int n=clamp(scroll+(pos.y<topY+12?-12:pos.y>height()-23?12:0),0,extent());
    if(n!=scroll){scroll=n;move(pos.x,pos.y);}
}
void finish(bool cancel){
    int id=exchange(held,-1);KillTimer(pop,63);
    if(GetCapture()==pop)ReleaseCapture();
    if(cancel){book=gesture;gallery=adding;if(adding)scroll=galleryY;}
    else if(moved||adding){
        if(!moved){gallery=false;auto& inserted=add(book,target,target>=Picker&&target<Count?1:2);resolve(book.current());scroll=clamp(topY+(inserted.cell/4+inserted.h)*pitch-height()+10,0,extent());}
        else if(adding)book.serial++;
        checkpoint(gesture);
    }else{
        for(auto& m:book.current().items)if(m.uid==id){
            vector<Str> actions{m.locked()?L"Unlock":L"Lock position",L"Remove",L"Reset size"};
            if(m.kind==Brightness||m.kind==VolumeControl)actions.insert(actions.end(),{L"Horizontal · 2 × 1",L"Horizontal · 3 × 1",L"Horizontal · 4 × 1",L"Vertical · 1 × 2",m.flags&2?L"Show percentage":L"Hide percentage"});
            int i=choose(actions,L"");if(i<0||(i>0&&m.locked()))break;
            checkpoint(gesture);
            if(i==0)m.flags^=1;
            else if(i==7)m.flags^=2;
            else if(i==1)erase_if(book.current().items,[id](auto& a){return a.uid==id;});
            else{m.w=i==6?1:i>=3?i-1:2;m.h=i==6?2:1;resolve(book.current(),id);}
            break;
        }
    }
    if(poses.size()>256)poses.clear();
    moved=adding=resizing=false;target=-1;drawPanel();
}
void editClick(int x,int y){
    if(y<47){
        if(gallery){toggleGallery();return;}
        if(x>=280)leave(false);else if(x>=245)pageMenu();else if(x>=210)toggleGallery();
        else if(x>=140)history(x>=177);
        return;
    }
    if(y<topY){if(!gallery)selectPage(pageAt(x,y));return;}
    gesture=book;sourcePage=book.index;adding=gallery;resizing=moved=false;
    if(gallery){
        if(book.current().items.size()>=32){utility::tell(L"Page full · add a page first");return;}
        target=-1;catalog([&](int k,int a,int b){if(k>=0&&x>=a&&x<a+152&&y>=b&&y<b+64)target=k;});
        if(target<0){adding=false;return;}
        held=book.serial;offsetX=34;offsetY=30;galleryY=scroll;scroll=0;
    }else{
        int i=indexAt(x,y);if(i<0)return;
        auto& v=book.current().items;auto& m=v[i];Box b=bounds(m);
        offsetX=x-b.x;offsetY=y-b.y;
        if(!m.locked()&&offsetX<22&&offsetY<22){checkpoint(book);v.erase(v.begin()+i);drawPanel();return;}
        resizing=offsetX>b.w-24&&offsetY>b.h-24&&m.kind!=Mode&&m.kind!=Outputs&&m.kind!=Actions;
        held=m.uid;
        if(m.locked()){resizing=false;finish(false);return;}
    }
    start=pos={x,y};if(!test){SetCapture(pop);SetTimer(pop,63,42,nullptr);}
}
void reset(){
    if(held>=0){book=gesture;held=-1;if(GetCapture()==pop)ReleaseCapture();}
    if(editing&&loaded)persistBoard();
    draggingVolume=false;audioLevel={};hover(-1);KillTimer(pop,63);KillTimer(pop,197);
    held=target=-1;editing=moved=gallery=adding=resizing=false;scroll=0;query.clear();poses.clear();
    if(test)loaded=false;
}
