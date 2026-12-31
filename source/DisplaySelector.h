#pragma once
void drawSelectedBar(bool second);
void position();
namespace displayUI {
using displays::connected;
bool dual(){return connected.size()>1;}
bool active(){return page==1&&prefQuery.empty()&&personal::wizard<0;}
int stripH(){return prefsHeight()>=510?125:82;}
int available(){return 435+prefsExtra();}
int mapWidth(){return clamp(available()/4,109,225);}
int tileWidth(){return (available()-mapWidth()-8)/(dual()?2:1);}
int tileX(int i){return 201+mapWidth()+8+i*tileWidth();}
RECT mapRect(int i){
    RECT bounds=connected.at(0).rect;
    if(dual()){auto b=connected[1].rect;UnionRect(&bounds,&bounds,&b);}
    float w=max(1L,bounds.right-bounds.left),h=max(1L,bounds.bottom-bounds.top);
    float unit=min((mapWidth()-20)/w,55.f/h);
    auto r=connected[i].rect;
    float x=201+(mapWidth()-w*unit)*.5f,y=rowTop+(73-h*unit)*.5f;
    LONG left=lround(x+(r.left-bounds.left)*unit)+1,top=lround(y+(r.top-bounds.top)*unit)+1;
    return {left,top,max(left+3,lround(x+(r.right-bounds.left)*unit)-1),max(top+3,lround(y+(r.bottom-bounds.top)*unit)-1)};
}
int hit(int x,int y){
    if(!active()||y<rowTop||y>=rowTop+73)return -1;
    x-=sideExtra();
    for(int i=0;i<(dual()?2:1);i++){
        if(x>=tileX(i)&&x<tileX(i)+tileWidth()-4)return i;
        if(i<int(connected.size())){auto r=mapRect(i);if(PtInRect(&r,{x,y}))return i;}
    }
    return -1;
}
Str title(int i){
    if(i>=int(connected.size()))return L"Primary display";
    return connected[i].name;
}
Str caption(){
    if(displays::writeFailed)return L"Display layout could not be saved.";
    if(editingSecond&&displays::follows())return L"Following primary  ·  Your independent layout is saved";
    if(connected.size()>size_t(editingSecond)&&connected[editingSecond].key.empty())return L"Temporary display identity  ·  Session layout only";
    return (editingSecond?Str(L"Editing display 2  ·  "):Str(L"Editing primary  ·  "))+title(editingSecond);
}
void changed(){
    if(activeSlider==1||activeSlider==65){activeSlider=0;if(preferencesWindow::window&&GetCapture()==preferencesWindow::window)ReleaseCapture();}
    if(page==1){pageScroll=0;settingsHover=highlightRow=settingControl::focus=settingControl::pressed=-1;}
    if(!prefQuery.empty())findSettings();
    if(preferencesWindow::visible())preferencesWindow::paint();
}
void select(bool second,bool keyboard){
    if(second&&!dual())return;
    if(editingSecond!=second){
        editingSecond=second;pageScroll=0;settingsHover=highlightRow=settingControl::focus=settingControl::pressed=-1;
        settingsRows();
    }
    prefFocus=false;displays::cardFocus=keyboard;
    if(!test)preferencesWindow::paint();
}
bool reorder(int index,int direction){
    if(!active()||index<0||index>=int(rows.size())||!isBarWidget(rows[index].id)||(editingSecond&&displays::follows()))return false;
    auto& w=editingSecond?opt.secondWidgets:opt.widgets;
    int id=rows[index].id-100;
    auto pos=find(w.order.begin(),w.order.end(),id);
    if(pos==w.order.end())return false;
    int at=int(pos-w.order.begin());
    for(int n=at+direction;n>=0&&n<int(w.order.size());n+=direction){
        if(w.zone[w.order[n]]!=w.zone[id])continue;
        swap(w.order[at],w.order[n]);
        index+=n-at;settingControl::focus=index;
        pageScroll=clamp(pageScroll,max(0,index-pageRows()+1),index);
        settingsRows();
        if(!test){opt.profile(true);drawSelectedBar(editingSecond);preferencesWindow::paint();}
        return true;
    }
    return false;
}
bool keyboard(WPARAM key,bool ctrl){
    if(!active()||activeSlider)return false;
    bool shift=GetKeyState(VK_SHIFT)&0x8000;
    if(ctrl&&(key==VK_PRIOR||key==VK_NEXT)){select(key==VK_NEXT,true);return true;}
    if(ctrl&&!prefFocus&&(key==VK_UP||key==VK_DOWN)&&settingControl::focus>=0){
        reorder(settingControl::focus,key==VK_UP?-1:1);return true;
    }
    if(displays::cardFocus){
        if(key==VK_LEFT||key==VK_RIGHT){select(key==VK_RIGHT,true);return true;}
        if(key==VK_DOWN||key==VK_RETURN||key==VK_SPACE){displays::cardFocus=false;settingControl::focus=0;pageScroll=0;preferencesWindow::paint();return true;}
        if(key==VK_TAB){
            displays::cardFocus=false;
            if(shift){prefFocus=true;preferencesWindow::paint();return true;}
            return false;
        }
        if(key==VK_ESCAPE){displays::cardFocus=false;preferencesWindow::paint();return true;}
    }else if(key==VK_TAB&&((!shift&&(prefFocus||settingControl::focus<0))||(shift&&settingControl::focus==0))){
        settingControl::focus=-1;select(editingSecond,true);return true;
    }
    return false;
}
motion::Value selectMotion[2];
void paint(Paint& p,UINT ink,UINT muted,UINT mark){
    int hot=hit(motion::pointer.x,motion::pointer.y);
    p.box(201,rowTop,mapWidth(),73,12,ink,.055f);
    for(int i=0;i<(dual()?2:1);i++){
        bool selected=i==editingSecond;
        int x=tileX(i),w=tileWidth()-4;
        float amount=selectMotion[i].display(selected?1.f:0.f,false,125);
        p.box(x,rowTop,w,73,12,ink,i==hot?.105f:.052f);
        if(amount>.001f)p.box(x,rowTop,w,73,12,mark,.14f*amount);
        if(selected)p.box(x+1,rowTop+1,w-2,71,11,mark,.84f,true);
        if(selected&&displays::cardFocus)settingControl::ring(p,x+3,rowTop+3,w-6,67,mark);
        if(i<int(connected.size())){
            auto& d=connected[i];auto r=mapRect(i);
            int rw=r.right-r.left,rh=r.bottom-r.top;
            p.box(r.left,r.top,rw,rh,min(4,min(rw,rh)/2),selected?mark:muted,selected?.90f:.25f);
            p.box(r.left,r.top,rw,rh,min(4,min(rw,rh)/2),selected?mark:muted,.9f,true);
            if(rw>=13&&rh>=14)p.text(to_wstring(i+1),r.left,r.top,rw,rh,11,selected?appearancePage::readable(ink,mark,4.f):ink,true,true);
            Str resolution=to_wstring(d.rect.right-d.rect.left)+L" × "+to_wstring(d.rect.bottom-d.rect.top);
            if(w>=198)resolution+=L"   ·   "+to_wstring(d.percent)+L"%";
            p.text(resolution,x+12,rowTop+46,w-20,19,12,muted);
        }
        p.text(!i?L"1   Primary":opt.secondBar?L"2   Extended":L"2   Bar off",x+12,rowTop+5,w-37,20,12,muted,false,true);
        p.text(title(i),x+12,rowTop+24,w-20,23,14,ink,false,true);
        if(selected)p.glyph(0xE73E,x+w-18,rowTop+15,12,ink);
    }
    if(stripH()<100)return;
    auto& w=displays::layout(editingSecond);
    int y=rowTop+82,width=available()-4;
    p.box(201,y,width,34,9,ink,.065f);
    int step=clamp(displays::sizeOf(editingSecond)/6+7,21,31),cell=(width-18)/3;
    for(int z=1;z<=3;z++){
        int count=0;
        for(int id:w.order)if(w.zone[id]==z)count++;
        int visible=min(count,max(1,cell/step)),left=210+(z-1)*cell+(z-1)*(cell-visible*step)/2;
        int n=0;
        for(int id:w.order)if(w.zone[id]==z&&n<visible){
            int cx=left+n*step+step/2;
            if(n==visible-1&&count>visible)p.glyph(0xE712,cx,y+17,12,muted);
            else p.glyph(widgetSymbols[id],cx,y+17,clamp(step-10,12,16),ink);
            n++;
        }
    }
}
bool confirm(PCWSTR message){
    return !test&&MessageBoxW(preferencesWindow::window,message,L"Desktop bar",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES;
}
void action(int id){
    using namespace displays;
    bool secondary=editingSecond,resize=false;
    auto version=generation;
    if(id==4400){
        if(!dual())return;
        linked=!linked;resize=true;
    }else if(id==4401){
        if(!dual()||!confirm(L"Replace this display’s saved layout with an independent copy of the primary bar?")||version!=generation)return;
        copyPrimary();resize=true;
    }else if(id==4402){
        if(!confirm(L"Reset the layout, clock and glass for this display only?")||version!=generation)return;
        reset(secondary);resize=true;
    }else if(id==4403)styles[secondary].date=!styles[secondary].date;
    else if(id==4404){
        vector<Str> values{L"Use Appearance"};
        for(auto label:treatment::labels)values.push_back(label);
        int k=choose(values,values[styles[secondary].glass+1]);
        if(k<0||version!=generation)return;
        styles[secondary].glass=k-1;
    }else if(id==4405){
        vector<Str> names;
        for(size_t i=1;i<connected.size();i++)names.push_back(to_wstring(i+1)+L"   "+connected[i].name);
        int n=choose(names,names.front());
        if(n<=0||version!=generation||n+1>=int(connected.size()))return;
        auto key=connected[n+1].key;
        if(key.empty()){utility::tell(L"Windows did not report a unique display identity.");return;}
        if(!displays::write(L"Preferred",key))return;
        preferred=key;dirty=true;position();select(true,false);return;
    }else return;
    settingControl::focus=settingControl::pressed=-1;pageScroll=0;
    if(!test){
        opt.profile(true);if(resize)position();else drawSelectedBar(secondary);
        preferencesWindow::paint();
    }
}
}
