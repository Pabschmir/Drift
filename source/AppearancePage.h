#pragma once
// Opt-in Appearance pilot. The list is rebuilt from the same rows as Settings search.
namespace preferencesWindow {void history(bool);bool available(bool);}
void navigatePrefs(int,bool);
namespace appearancePage {
namespace a=appearance;
namespace t=themeUI;
constexpr int inset=design::space::margin,gap=design::space::group,pad=design::space::group,row=48,top=92,corner=14,button=8;
enum Kind {Filter,Mode,Browse,Customize,Swatch,Fold,Field,Reset,Segment,Desktop,Tool,GlassChoice,GlassAction};
struct Target {
    Kind kind;int arg,index,x,y,w,h;
    int code()const{return (kind+1)*100000+arg+1;}
    bool contains(int u,int v)const{return u>=x&&v>=y&&u<x+w&&v<y+h;}
    bool fixed()const{return kind==Filter||kind==Tool;}
};
vector<Target> targets;
constexpr bool fixture=false,forceContrast=false;
bool editing=false,modified=false;
int focus=0,press=0,limit=0,reveal=-1,changeAccent=-1,editScope=14;
Str status,savedName;
int memory[6]{};
bool open[]={true,false,false,false,false,false,true,false};
bool explicitFold[8]{};
constexpr PCWSTR headings[]={L"Materials",L"Individual surfaces",L"Desktop bar",L"Typography & icons",L"Motion",L"More appearance options",L"Desktop previews",L"Glass & tint"};
int anchor=-1,lastW=0,lastH=0;
constexpr int chooserHeight=132;
int pending=-1;
bool saveError=false;
void cancelGlass(){pending=-1;saveError=false;}
void stageGlass(int n){
    if(n<0||n>treatment::Crystal)return;
    pending=n==int(treatment::selected)?-1:n;saveError=false;
}
void applyGlass(){
    if(pending<0)return;
    auto next=treatment::Kind(pending);
    if(!test&&!treatment::write(settings,next)){saveError=true;return;}
    treatment::selected=next;cancelGlass();liquid::invalidateMaterial();t::refresh();
}
void leave(){cancelGlass();focus=press=0;reveal=anchor=-1;}
void scroll(int n){anchor=-1;pageScroll=clamp(pageScroll+n,0,limit);focus=0;}
Str name(){return t::active()?t::current.name:a::themes[a::theme];}
Str hex(UINT c){wchar_t b[9];swprintf_s(b,L"#%06X",c&0xffffff);return b;}
void editor(bool custom,int ac=-1,int scope=14){
    editing=custom;changeAccent=ac;editScope=scope;savedName=name();modified=false;
    status=L"Opening theme editor…";t::open();
}
int group(int id){
    if((id>=570&&id<570+personal::Count)||(id>=4110&&id<=4118))return 1;
    if(id==4100||id==liquid::first+2||id==liquid::first+3)return 0;
    if(id==signature::action||id==a::LoadTheme||id==a::SaveTheme||id==ResetStyle||id==a::TextColor)return 5;
    if(id==a::Radius||id==a::Finish||id==liquid::modeId||id==a::Opacity)return 0;
    switch(appearanceGroup(id)){case 5:return 2;case 3:return 3;case 4:return 4;default:return 7;}
}
int indexOf(int id){
    for(int i=0;i<int(rows.size());++i)if(rows[i].id==id)return i;
    return -1;
}
Target hit(int x,int y){
    for(auto b:targets)if((b.fixed()|| (y>=top&&y<prefsHeight()-12))&&b.contains(x,y))return b;
    return {Field,-1,-1,0,0,0,0};
}
int hot(int x,int y){auto b=hit(x,y);return b.w?b.code():0;}
void invalidate(){if(!fixture)preferencesWindow::paint();}
void applyMode(int k){
    t::current.enabled=false;t::invalidate();a::preset(k);plusui::adaptive=k==a::Automatic;
    status.clear();rememberChange(ThemeChoice,L"Classic themes");
    if(!test){plusui::sampleGlass();plusui::settingsIO(true);rebuild(true);t::refresh();utility::pad::refresh();}
}
void activate(Target b,int x,bool keyboard){
    if(!b.w||t::preview)return;
    anchor=-1;
    prefEdit::reset();prefFocus=false;highlightRow=-1;bindings::editing=-1;
    if(b.kind==GlassChoice||b.kind==GlassAction){
        if(b.kind==GlassChoice)stageGlass(b.arg);
        else if(b.arg==0)stageGlass(treatment::Reference);
        else if(b.arg==1)cancelGlass();
        else applyGlass();
        if(keyboard&&pending<0)focus=Target{GlassChoice,int(treatment::selected)}.code();
        invalidate();return;
    }
    if(b.kind==Filter){
        cancelGlass();
        memory[appearanceSection]=pageScroll;appearanceSection=b.arg;pageScroll=memory[b.arg];
    }else if(b.kind==Tool){
        if(b.arg<2)preferencesWindow::history(b.arg==1);
        else if(b.arg==3)preferencesWindow::close();
        else if(!test){
            using namespace preferencesWindow;
            pinned=!pinned;SetWindowPos(window,pinned?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE);
        }
    }else if(b.kind==Mode)applyMode(b.arg);
    else if(b.kind==Fold){explicitFold[b.arg]=true;open[b.arg]=!open[b.arg];}
    else if(b.kind==Desktop){
        if(b.arg==0)settingsAction(indexOf(IslandMode),329+75*((plusui::island+1)%4));
        else navigatePrefs(b.arg==1?2:1,true);
    }else if(b.kind==Customize)editor(true);
    else if(b.index>=0&&b.index<int(rows.size())){
        int id=rows[b.index].id;
        if(t::active()&&(id==a::Background||id==a::TextColor||id==a::IconColor||
            (id>=570&&id<=575&&t::layer(id-570).material))){
            editor(true,-1,id>=570?id-570:14);return;
        }
        if(b.kind==Reset)settingsAction(b.index,580);
        else if(b.kind==Segment)settingsAction(b.index,329+b.arg*75);
        else if(b.kind==Swatch)settingsAction(b.index,418+b.arg*30);
        else if(sliderFor(id).field){
            if(keyboard)return;
            sliderOffset=b.x+10-405;settingsAction(b.index,clamp(x-sliderOffset,405,556));
        }else settingsAction(b.index,0);
    }
}
void click(int x,int y){
    auto b=hit(x,y);focus=0;
    if(!b.w)return;
    press=b.code();activate(b,x,false);
}
void ensure(Target b){
    if(b.fixed())return;
    int delta=min(0,b.y-top-4)+max(0,b.y+b.h-prefsHeight()+16);
    pageScroll=clamp(pageScroll+delta,0,limit);
}
bool key(WPARAM key){
    if(key==VK_ESCAPE&&pending>=0&&!prefFocus){cancelGlass();focus=Target{GlassChoice,int(treatment::selected)}.code();invalidate();return true;}
    if(prefFocus&&key!=VK_TAB)return false;
    if(targets.empty())return false;
    int i=0;while(i<int(targets.size())&&targets[i].code()!=focus)++i;
    if(key==VK_TAB){
        bool back=GetKeyState(VK_SHIFT)&0x8000;
        if(i==int(targets.size()))i=back?int(targets.size())-1:0;
        else i+=back?-1:1;
        if(i<0||i>=int(targets.size())){prefFocus=true;focus=0;}
        else{prefFocus=false;focus=targets[i].code();ensure(targets[i]);}
    }else if(key==VK_NEXT||key==VK_PRIOR)scroll((key==VK_NEXT?1:-1)*(prefsHeight()-top-64));
    else if(key==VK_HOME||key==VK_END)scroll(key==VK_HOME?-limit:limit);
    else if(i==int(targets.size()))return false;
    else{
        auto b=targets[i];
        if(key==VK_RETURN||key==VK_SPACE){activate(b,b.x,true);}
        else if(key>=VK_LEFT&&key<=VK_DOWN){
            int n=key==VK_RIGHT||key==VK_UP?1:-1;
            auto s=sliderFor(b.arg);
            if(b.kind==Field&&s.field){
                activeSlider=b.arg;sliderStart=*s.field;
                *s.field=clamp(sliderStart+n*max(1,(s.high-s.low)/100),s.low,s.high);
                preferencesWindow::finish();
            }else{
                i+=key==VK_RIGHT||key==VK_DOWN?1:-1;
                if(i>=0&&i<int(targets.size())){focus=targets[i].code();ensure(targets[i]);}
            }
        }else return false;
    }
    invalidate();return true;
}
UINT raw(UINT c){return c|0x1000000;}
UINT system(int code){auto c=GetSysColor(code);return GetRValue(c)*65536+GetGValue(c)*256+GetBValue(c);}
float luminance(UINT c){
    static const auto values=[](){array<float,256> v{};for(int i=0;i<256;i++){float n=i/255.f;v[i]=n<.04045f?n/12.92f:powf((n+.055f)/1.055f,2.4f);}return v;}();
    return .2126f*values[(c>>16)&255]+.7152f*values[(c>>8)&255]+.0722f*values[c&255];
}
UINT readable(UINT fg,UINT bg,float ratio=4.5f){
    float x=luminance(fg)+.05f,y=luminance(bg)+.05f;
    if(max(x,y)>=ratio*min(x,y))return raw(fg);
    return raw(y>.229f?0:0xffffff);
}
struct Colors{
    UINT bg,card,ink,muted,line,control,ac,mark;
    bool hc;
    Colors(Paint& p){
        HIGHCONTRASTW h{sizeof(h)};
        hc=forceContrast||(SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(h),&h,0)&&(h.dwFlags&HCF_HIGHCONTRASTON));
        auto role=[](t::Role r,UINT def){return raw(t::active()?t::get(r):def);};
        bg=hc?raw(system(COLOR_WINDOW)):role(t::Base,a::theme==a::Amber?0x171513:a::surface(p.light));
        UINT fg=hc?system(COLOR_WINDOWTEXT):a::useText?a::foreground:t::active()?t::get(t::Text):p.light?a::onLight[0]:a::onDark[0];
        card=hc?bg:role(t::Card,a::blend(bg,p.light?0xffffff:fg,p.light?85:6));
        ink=readable(fg,card);
        muted=readable(hc?fg:role(t::Muted,a::blend(card,ink,71)),card);
        control=hc?card:role(t::Raised,a::blend(card,ink,8));
        line=hc?ink:role(t::Separator,a::blend(card,ink,11));
        ac=hc?raw(system(COLOR_HIGHLIGHT)):role(t::Accent,a::shade(p.light,a::color));
        if(t::active()&&!t::preview&&!hc&&(a::color!=6||UINT(a::custom)!=t::get(t::Accent)))ac=raw(a::shade(p.light,a::color));
        if(!t::active()&&personal::wallpaper&&personal::sampled&&!hc)
            ac=raw(a::legible(a::blend(ac,personal::hue,personal::intensity),p.light));
        mark=readable(ac,card,3);
    }
};
void miniature(Paint& p,int x,int y,int mode,UINT ac){
    // Split Automatic between Drift's day and night presets.
    for(int side=0;side<2;side++){
        bool light=mode==a::Automatic?!side:mode==a::Light;
        auto v=a::palettes[light?a::Light:a::Dark];
        UINT base=raw(a::blend(light?0xeef0f3:0x202226,v.base,v.strength));
        UINT fg=raw(light?a::onLight[0]:a::onDark[0]),tone=readable(ac,base,2);
        p.dc->PushAxisAlignedClip({float(x+side*46),float(y),float(x+46+side*46),float(y+56)},D2D1_ANTIALIAS_MODE_ALIASED);
        p.box(x,y,92,56,8,raw(a::blend(base,ac,light?44:32)));
        p.box(x+3,y+9,86,33,14,raw(a::blend(base,ac,light?60:45)),.55f);
        p.box(x+6,y+5,18,3,1.5f,fg,.66f);p.box(x+34,y+5,24,3,1.5f,fg,.66f);p.box(x+68,y+5,18,3,1.5f,fg,.66f);
        p.box(x+12,y+13,68,31,5,base);
        p.box(x+15,y+16,17,25,3,fg,.09f);
        p.box(x+17,y+23,13,4,2,tone,.85f);
        p.box(x+37,y+19,22,3,1,fg,.7f);
        p.box(x+37,y+27,35,2,1,fg,.22f);
        p.box(x+37,y+34,16,3,1,tone);
        p.box(x+63,y+32,11,6,3,tone);
        p.box(x+69,y+33,4,4,2,base);
        p.box(x+23,y+46,46,8,4,base,.95f);
        for(int j=0;j<5;j++)p.box(x+28+8*j,y+47,6,6,2,j%2?tone:fg,.8f);
        p.dc->PopAxisAlignedClip();
    }
}


struct Block {int g,x,y,w,height;bool expanded;};
// Report the last presented lens, never infer desktop access from a style.
Str desktopState(){
    if(!liquid::quality)return L"Capture disabled · No live refraction";
    if(!liquid::granted)return L"Capture permission unconfirmed";
    if(!liquid::active||!(strip.liveLens||shelf.liveLens||fly.liveLens))
        return L"Capture allowed · No live refraction";
    if(liquid::status==L"Active · Balanced"&&liquid::quality==2)
        return L"Capture allowed · Live refraction · Reduced to Balanced";
    Str state=L"Capture allowed · Live refraction";
    if(liquid::status==L"Active · Full")state+=L" · Full";
    else if(liquid::status==L"Active · Balanced")state+=L" · Balanced";
    return state;
}
Str settingsState(){
    if(treatment::opaqueOnly)return L"Settings · Opaque fallback (Windows)";
    auto surface=treatment::resolve(personal::Settings,personal::Settings);
    if(surface.finish==personal::Matte||surface.finish==personal::Solid)
        return L"Settings · "+personal::names[surface.finish]+L" · Opaque";
    if(surface.finish!=personal::Liquid&&surface.finish!=personal::Default)
        return L"Settings · "+personal::names[surface.finish]+L" · Native";
    if(!treatment::alpha(personal::Settings))return L"Settings · Glass hidden at 0%";
    return Str(L"Settings · Native glass · ")+treatment::labels[surface.kind];
}
void paint(Paint& p,const Colors& c){
    const int width=prefsWidth(),h=prefsHeight(),space=width-181-sideExtra()-2*inset;
    const int W=min(space,appearanceSection?1040:2080),left=181+sideExtra()+inset+(space-W)/2;
    const bool main=appearanceSection<=1,split=W>=910&&appearanceSection==0;
    bool triple=split&&W>=1472;
    const int column=triple?(W-2*gap)/3:split?(W-gap)/2:W;
    int X=left,Y=top,B=column;
    auto text=[&](const Str& s,int x,int y,int w,int height,int size,UINT color,bool mid=false,bool bold=false,bool right=false){
        if(w<1)return;
        p.text(s,x,y,w,height,size,color,mid,bold,false,right);
    };
    if(c.hc)p.box(left-inset+1,6,W+inset*2-8,h-12,12,c.bg);
    targets.clear();
    auto add=[&](Kind kind,int arg,int index,int x,int y,int w,int height){
        Target b{kind,arg,index,x,y,w,height};
        targets.push_back(b);
        if(y>=h||y+height<0)return false;
        bool hover=b.contains(motion::pointer.x,motion::pointer.y)&&(b.fixed()||motion::pointer.y>=top);
        bool marked=index>=0&&highlightRow==index&&kind!=Reset&&kind!=Customize;
        if(hover||press==b.code()||marked){
            p.box(x,y,w,height,button,marked?c.mark:c.ink,press==b.code()?.15f:marked?.13f:.06f);
            if(marked&&kind!=Swatch)p.box(x,y+height/2-8,3,16,1,c.mark);
        }
        return hover;
    };
    auto groupBox=[&](int x,int y,int w,int height){
        p.box(x,y,w,height,a::curve(corner),c.card);
        if(c.hc)p.box(x,y,w,height,corner,c.ink,1,true);
    };
    auto rule=[&](int x,int y,int w){p.box(x+pad,y,w-2*pad,1,0,c.line);};
    auto chip=[&](Str label,int right,int y,bool primary=false){
        int w=int(launcher::textWidth(label,13))+32;
        auto fill=primary?c.ac:c.control;
        p.box(right-w,y-15,w,30,button,fill);
        text(label,right-w,y-15,w,30,13,readable(primary?c.bg:c.ink,fill),true,true);
    };
    UINT title=readable(c.ink,c.bg);
    // The common window tint also protects the title and caption buttons.
    text(L"Appearance",201+sideExtra(),9,220,38,design::type::page,title,false,true);
    for(int i=0;i<4;i++){
        int x=width-167+i*39;
        bool enabled=i>=2||preferencesWindow::available(i==1);
        if(enabled)add(Tool,i,-1,x,12,34,32);
        wchar_t icons[]={0xE7A7,0xE7A6,0xE718,0xE711};
        p.elementOpacity=enabled||c.hc?1:.5f;
        p.glyph(icons[i],x+17,28,14,i==2&&preferencesWindow::pinned?c.mark:title);p.elementOpacity=1;
    }
    int tabs=min(W,1040);
    p.box(X,50,tabs,33,10,c.card);
    for(int j=0;j<6;j++){
        int x=X+3+(tabs-6)*j/6,w=(tabs-6)*(j+1)/6-(tabs-6)*j/6;
        bool on=appearanceSection==j;
        if(on)p.box(x,53,w,27,8,c.mark,.17f);
        add(Filter,j,-1,x,53,w,27);
        text(sections[j],x,53,w,27,tabs<545?11:13,on?c.ink:c.muted,true,on);
        if(on)p.box(x+w/2-8,78,16,2,1,c.mark);
    }
    int source=exchange(reveal,-1);
    if(lastW!=width||lastH!=h){if(anchor<0)anchor=pageScroll;pageScroll=anchor;lastW=width;lastH=h;}
    else if(anchor>=0&&pageScroll!=clamp(anchor,0,limit))anchor=-1;
    if(source>=0&&source<int(rows.size())){int g=group(rows[source].id);open[g]=true;explicitFold[g]=true;}
    int start=main?top+348:top;
    Block blocks[8]{};int count=0,other=start;
    Y=start;
    for(int g:{6,5,0,7,1,2,3,4}){
        if((g==0&&split)||(g==2&&triple)){other=max(other,Y);Y=top+4;X+=column+gap;B=triple&&g==0?column:W-(X-left);}
        int n=0;
        for(auto& r:rows)if(group(r.id)==g&&r.id!=3950&&r.id!=ThemeChoice&&r.id!=AccentChoice)++n;
        if(g==6&&appearanceSection==0)n=1;
        if(!n)continue;
        if(!explicitFold[g]&&!appearanceSection&&source<0)open[g]=(g==0||g==6||(triple&&(g==1||g==3||g==5))||(h>=1000&&split&&(g==4||g==5)));
        bool expanded=open[g]||appearanceSection>0;
        int height=row+(expanded?(g==6?82:n*row+(g==0?chooserHeight:0)):0);
        blocks[count++]={g,X,Y,B,height,expanded};Y+=height+gap;
    }
    limit=max(0,max(Y,other)-h+design::space::tight);
    pageScroll=clamp(pageScroll,0,limit);
    if(source>=0&&source<int(rows.size())){
        int id=rows[source].id;
        pageScroll=0;
        if(id!=3950&&id!=ThemeChoice&&id!=AccentChoice)
            for(int j=0;j<count;++j)if(blocks[j].g==group(id)){
                int y=blocks[j].y+row+(blocks[j].g==0?chooserHeight:0);
                for(int i=0;i<source;i++)if(group(rows[i].id)==group(id)&&rows[i].id!=3950&&rows[i].id!=ThemeChoice&&rows[i].id!=AccentChoice)y+=row;
                pageScroll=clamp(y-h/2,0,limit);
            }
    }
    X=left;B=column;Y=top+4-pageScroll;
    p.dc->PushAxisAlignedClip({float(left-4),float(top),float(width-8),float(h-12)},D2D1_ANTIALIAS_MODE_ALIASED);
    if(main){
        int right=X+B-pad;
        groupBox(X,Y,B,110);
        int ids[]={a::Automatic,a::Light,a::Dark};
        PCWSTR labels[]={L"Automatic",L"Light",L"Dark"};
        bool tinted=t::active()||a::theme>a::Light;
        int selected=tinted?(p.light?a::Light:a::Dark):a::theme;
        int step=min(146,(B-116)/3);
        text(L"Mode",X+pad,Y+24,90,28,15,c.ink,false,true);
        text(tinted?L"Theme tone":L"Classic",X+pad,Y+52,110,23,12,c.muted);
        for(int k=0;k<3;k++){
            int x=right-(3-k)*step,mid=x+step/2;
            bool on=ids[k]==selected;
            add(Mode,ids[k],-1,x+1,Y+5,step-2,100);
            miniature(p,mid-46,Y+15,ids[k],c.ac);
            if(on){
                p.dc->DrawRoundedRectangle(D2D1::RoundedRect({float(mid-49),float(Y+12),float(mid+49),float(Y+74)},10,10),p.ink(c.mark),2);
                p.box(mid+30,Y+53,19,19,10,c.mark);p.glyph(0xE73E,mid+39,Y+62,11,readable(c.card,c.mark));
            }
            text(labels[k],x,Y+77,step,24,13,on?c.ink:c.muted,true,on);
        }
        Y+=126;
        groupBox(X,Y,B,202);
        int gallery=indexOf(3950);
        add(Browse,3950,gallery,X+4,Y+3,B-8,54);
        text(name(),X+pad,Y+4,B-145,26,16,c.ink,false,true);
        Str state=t::preview?Str(modified?L"Unsaved edits":L"Preview")+(savedName.empty()?Str{}:L"   ·   Saved  "+savedName):status.empty()?L"Current theme":status;
        text(state,X+pad,Y+29,B-145,22,12,c.muted);
        chip(L"Browse themes",right,Y+29);
        Y+=58;
        rule(X,Y,B);
        add(Field,ThemeChoice,indexOf(ThemeChoice),X+4,Y+1,B-8,row-2);
        text(L"Classic themes",X+pad,Y,B/2,row,14,c.ink);
        text(t::active()?L"Custom":a::themes[a::theme],X+B/2,Y,B/2-38,row,13,c.muted,false,false,true);
        p.glyph(0xE70D,right-6,Y+24,12,c.muted);
        Y+=row;rule(X,Y,B);
        text(L"Accent color",X+pad,Y,110,row,14,c.ink);
        int sw=34,first=right-7*sw;
        text(t::active()?hex(c.ac):a::names[a::color],X+126,Y,first-X-136,row,12,c.muted,false,false,true);
        for(int k=0;k<7;++k){
            int x=first+sw*k,cx=x+sw/2;
            bool on=(t::preview?6:a::color)==k;
            add(Swatch,k,indexOf(AccentChoice),x,Y+5,sw,38);
            if(k==6&&!on)paintLogo(p,wheel::disk(),cx-10,Y+14,20);
            else p.box(cx-10,Y+14,20,20,10,on?c.ac:raw(a::shade(p.light,k)));
            if(on){
                p.box(cx-14,Y+10,28,28,14,c.ink,1,true);
                p.glyph(0xE73E,cx,Y+24,11,readable(c.bg,c.ac));
            }
        }
        Y+=row;rule(X,Y,B);
        add(Customize,0,gallery,X+4,Y+2,B-8,44);
        p.glyph(0xE790,X+pad+9,Y+24,17,c.mark);
        text(L"Colors, gradients & materials",X+pad+28,Y,B-165,row,14,c.ink);
        chip(L"Customize",right,Y+24,true);
    }
    for(int j=0;j<count;++j){
        auto [g,x,y,w,height,expanded]=blocks[j];y-=pageScroll;
        int right=x+w-pad;
        groupBox(x,y,w,height);
        if(!appearanceSection)add(Fold,g,-1,x+4,y+2,w-8,row-4);
        text(headings[g],x+pad,y,expanded?w-54:w/2-pad-4,row,design::type::section,c.ink,false,true);
        if(!appearanceSection)p.glyph(expanded?0xE70D:0xE76C,right-6,y+24,12,c.muted);
        if(g==2&&expanded){
            text(L"Experimental · Pill and Island behaviour may change",x+132,y,w-169,row,12,c.muted,false,false,true);
        }
        if(!expanded){
            Str hint[]={L"Finish & opacity",L"Bar, dock & panels",L"Experimental styles",style13::family,plusui::reduced?L"Reduced":studioPrefs::effects[studioPrefs::effect],L"Import, export & reset",L"Bar, dock & widgets",L"Tint, blur & shadow"};
            text(hint[g],x+w/2,y,w/2-44,row,12,c.muted,false,false,true);
        }
        if(!expanded)continue;
        y+=row;
        if(g==0){
            int choice=pending<0?int(treatment::selected):pending;
            int left=x+pad,span=w-pad*2;
            for(int k=0;k<4;k++){
                int u=left+span*k/4,b=left+span*(k+1)/4-u-6;
                bool on=k==choice;
                auto kind=treatment::Kind(k);
                p.box(u,y,b,77,button,c.control);
                int cx=u+b/2;
                // Embedded swatch, using the same transmission and rim response.
                // No acquisition, render targets or nested live glass.
                p.box(cx-33,y+8,66,36,9,c.bg);
                p.box(cx-26,y+11,29,29,14,c.ac);
                p.box(cx+2,y+15,24,24,12,c.mark,.48f);
                p.box(cx-34,y+17,68,21,7,c.card,c.hc?1.f:treatment::alpha(4));
                p.box(cx-34,y+17,68,21,7,c.ink,treatment::profile(kind).rimGain*.46f,true);
                if(on){
                    p.box(cx+18,y+28,18,18,9,c.mark);
                    p.glyph(0xE73E,cx+27,y+37,10,readable(c.bg,c.mark));
                }
                add(GlassChoice,k,-1,u,y,b,77);
                if(on)p.box(u+1,y+1,b-2,75,button,c.mark,1,true);
                text(treatment::labels[k],u+1,y+44,b-2,28,b<105?12:13,readable(on?c.ink:c.muted,c.control),true,on);
            }
            Str hint=saveError?L"Couldn’t save. Try again.":pending>=0?L"Selection pending":settingsState();
            text(hint,left,y+80,span-(pending>=0?224:80),22,design::type::status,c.ink);
            text(desktopState(),left,y+102,span,22,design::type::status,c.muted);
            for(int k=0;k<3;k++){
                bool enabled=k==0?choice!=0:pending>=0;
                if(k&&pending<0)continue;
                int u=right-72*(pending>=0?3-k:1);
                if(k==2)p.box(u,y+80,68,30,button,c.mark);
                if(enabled)add(GlassAction,k,-1,u,y+80,68,30);
                p.elementOpacity=enabled?1:.46f;
                text(k==0?L"Reset":k==1?L"Cancel":L"Apply",u,y+80,68,30,13,k==2?readable(c.bg,c.mark):c.ink,true,k==2);
                p.elementOpacity=1;
            }
            y+=chooserHeight;
        }
        if(g==6){
            int step=(w-2*pad)/3;
            for(int k=0;k<3;k++){
                int u=x+pad+step*k;
                add(Desktop,k,-1,u,y,step,72);
                if(k==0){
                    int n=plusui::island==3?3:1,cx=u+step/2;
                    for(int i=0;i<n;++i)if(n==1||design::visibility[i]!=2){
                        int barX=cx-55+i*38;
                        bool folded=n==3&&design::visibility[i];
                        p.box(barX,y+10,114/n-4,folded?4:23,plusui::island?10:4,c.mark,.21f);
                        if(folded)continue;
                        if(n==1||i==0)p.glyph(0xE701,n==1?cx-41:barX+17,y+21,12,c.mark);
                        if(n==1||i==1)text(L"9:41",cx-16,y+10,32,23,11,c.ink,true,true);
                        if(n==1||i==2)p.glyph(0xE767,n==1?cx+41:barX+17,y+21,12,c.mark);
                    }
                }else if(k==1){
                    int space=clamp(opt.dockSize/5,18,25);
                    p.box(u+step/2-2*space-6,y+6,4*space+12,31,11,c.mark,.12f);
                    for(int i=0;i<4;i++)p.glyph(pageIcon[i],u+step/2+(i-1.5f)*space,y+22,15,c.mark);
                }else{
                    int n=0;for(int zone=1;zone<=3;zone++)for(int i=0;i<ui::WidgetCount&&n<5;i++)if(opt.widgets.zone[i]==zone)p.glyph(widgetSymbols[i],u+step/2-44+22*n++,y+22,14,c.mark);
                }
                text(k==0?L"Cycle bar style":k==1?L"Dock settings":L"Bar widgets",u,y+36,step,28,12,c.ink,true);
            }
        }
        for(int i=0;i<int(rows.size());++i){
            auto& r=rows[i];int id=r.id;
            if(group(id)!=g||id==3950||id==AccentChoice||id==ThemeChoice)continue;
            bool slider=sliderFor(id).field;
            int mid=y+row/2;
            rule(x,y,w);
            bool hot=id&&id!=IslandMode&&!slider&&add(Field,id,i,x+4,y+2,w-8,row-4);
            int label=slider?w-272:id==IslandMode?w-300:w/2;
            if(id==iconManager::Preview&&iconManager::ready){
                text(r.title,x+pad,y,label,row,design::type::label,c.ink);
                iconManager::paintSamples(p,right-259,mid,235);
                p.glyph(0xE70D,right-7,mid,10,hot?c.ink:c.muted);
                y+=row;continue;
            }
            if(id==iconManager::Provider||id==iconManager::Names||id==iconManager::Approve){
                text(r.title,x+pad,y,label,row/2,design::type::label,c.ink);
                text(iconManager::detail(id),x+pad,y+row/2,label,row/2,design::type::secondary,c.muted);
            }else text(r.title,x+pad,y,label,row,design::type::label,c.ink);
            if(slider){
                int u=right-238;
                bool over=add(Field,id,i,u-10,y+4,171,40);
                if(c.hc){
                    p.box(u,mid-2,151,4,2,c.ink);
                    p.box(u+151*sliderFor(id).ratio()-7,mid-7,14,14,7,c.mark);
                }else settingControl::slider(p,u,mid,sliderFor(id).ratio(),{over,activeSlider==id});
                text(r.value,right-77,y,54,row,13,c.ink,true,true);
                bool reset=add(Reset,id,i,right-23,y+6,32,36);
                p.glyph(0xE777,right-7,mid,14,reset?c.mark:c.muted);
            }else if(r.toggle){
                if(!c.hc)settingControl::toggle(p,right-38,mid-11,r.on,id,{hot,press==Target{Field,id}.code()});
                else{p.box(right-38,mid-11,38,22,11,c.ink,1,true);p.box(right-35+16*r.on,mid-8,16,16,8,c.ink);}
            }else if(id==IslandMode){
                for(int k=0;k<4;k++){
                    int u=right-66*(4-k);
                    add(Segment,k,i,u,y+7,66,34);
                    if(plusui::island==k)p.box(u+2,y+8,62,32,8,c.mark,.24f);
                    text(plusui::barStyles[k],u,y,66,row,11,c.ink,true,plusui::island==k);
                    if(plusui::island==k)p.box(u+25,y+37,16,2,1,c.mark);
                }
            }else{
                Str value=r.value;
                if(t::active()&&(id==a::Background||id==a::IconColor||id==a::TextColor))value=hex(t::get(id==a::Background?t::Base:id==a::IconColor?t::Icon:t::Text));
                text(value,x+w/2+pad,y,w/2-54,row,design::type::value,c.muted,false,false,true);
                if(id)p.glyph(0xE70D,right-7,mid,10,hot?c.ink:c.muted);
            }
            y+=row;
        }
    }
    p.dc->PopAxisAlignedClip();
    if(limit){
        float track=h-top-16,thumb=max(20.f,track*track/(track+limit));
        p.box(width-10,top+(track-thumb)*pageScroll/limit,3,thumb,2,title,.36f);
    }
    if(focus&&!prefFocus)for(auto b:targets)if(b.code()==focus&&(b.fixed()||(b.y>=top&&b.y+b.h<=h-12))){
        p.dc->DrawRoundedRectangle(D2D1::RoundedRect({float(b.x+1),float(b.y+1),float(b.x+b.w-1),float(b.y+b.h-1)},8,8),p.ink(c.ink),2);
    }
}
}
