#pragma once
namespace captureUI {
bool extra(){return active()&&(indicator||state.record||!opt.visible(ui::CaptureWidget));}
bool island(){return active()||opt.widgets.zone[ui::CaptureWidget];}
void mark(Paint& p,float x,float y,float scale=1){
    p.glyph(0xE714,x,y,16*scale,white);
    if(active()){
        auto tone=state.record?themeUI::Error:themeUI::Success;
        UINT color=themeUI::active()?themeUI::literal(tone):state.record?0xff625c:accent;
        if(indicator&&!state.record)p.box(x-12*scale,y-12*scale,24*scale,24*scale,8*scale,color,.22f);
        p.box(x+4*scale,y-10*scale,8*scale,8*scale,4*scale,color);
    }
}
motion::Value glow[11];
void paint(Paint& p){
    using namespace design::type;
    appearancePage::Colors c(p);
    auto text=c.ink,sub=c.muted;
    auto button=[&](int id,int x,int y,int w,int h,wchar_t glyph,Str name,bool primary=false,bool available=true){
        auto m=motion::pointer;
        bool hot=available&&m.x>=x&&m.x<x+w&&m.y>=y&&m.y<y+h;
        float hover=glow[id].display(hot?1.f:0.f,false,110);
        UINT bg=primary&&available?c.ac:c.card,fg=primary&&available?appearancePage::readable(c.ink,bg):c.ink;
        p.box(x,y,w,h,11,bg,available?1.f:.65f);
        if(available&&keyboardFocus==id)settingControl::ring(p,x,y,w,h,c.mark);
        if(hover>.001f)p.box(x,y,w,h,11,fg,hover*(GetKeyState(VK_LBUTTON)<0?.16f:.08f));
        p.elementOpacity=available?1.f:.56f;
        if(glyph)p.glyph(glyph,x+21,y+h/2,15,fg);
        else p.box(x+15,y+h/2-6,12,12,3,fg);
        p.text(name,x+38,y,w-45,h,13,fg,false,primary);
        p.elementOpacity=1;
    };
    p.glyph(0xE714,29,29,18,c.mark);
    p.text(L"Capture",49,8,196,42,window,text,false,true);
    if(!state.pending)p.glyph(0xE713,277,29,15,sub);p.glyph(0xE711,314,29,13,sub);
    if(keyboardFocus==7)settingControl::ring(p,260,12,34,34,c.mark);
    if(state.pending){
        p.box(14,55,316,182,14,c.card);
        p.text(proposal.record?L"Start recording?":L"Start Instant Replay?",29,63,289,35,design::type::section,text,false,true);
        p.text(proposal.window?L"Game window · "+proposal.app:L"Entire display · "+proposal.display.name,29,99,285,25,design::type::label,text);
        p.text(mode==2?L"Audio · "+proposal.app:L"Audio · "+modes[mode],29,126,285,24,13,sub);
        p.text(voice?(remembered?L"Microphone · Remembered":L"Microphone · Allow once"):L"Microphone · Off",29,150,285,24,13,sub);
        p.text(proposal.window?L"Only this game window is captured. Switching apps never switches the video source.":L"Everything visible on this display may appear in your clips, including notifications.",29,174,281,55,13,sub,false,false,false,false,true);
        button(0,14,248,316,42,voice?0xE720:0xE714,voice?L"Start with microphone":L"Start without microphone",true);
        if(voice)button(1,14,298,316,42,0xE74F,L"Start without microphone");
        button(2,14,351,316,40,0xE711,L"Cancel");
        return;
    }
    p.box(14,54,316,72,14,c.card);
    auto warning=appearancePage::readable(themeUI::active()?themeUI::literal(themeUI::Error):0xe84b48,c.card,3);
    p.box(28,70,9,9,5,state.record||!state.error.empty()?warning:active()?c.mark:sub);
    p.text(status(),47,58,260,31,design::type::section,text,false,true);
    p.text(hint(),27,87,292,34,design::type::secondary,sub,false,false,false,false,true);
    bool enabled=!stopping()&&!state.ringPending&&!state.recordPending;
    bool recording=state.record||(active()&&!state.ready&&!state.ring);
    button(2,14,134,316,40,0xE777,gameAuto()&&(!active()||state.automatic)?L"Turn off game replay":state.ring?L"Turn off Instant Replay":L"Turn on Instant Replay",
        !gameAuto()&&!state.ring&&!active(),enabled&&(!active()||state.ready||state.ring));
    button(0,14,181,316,40,0xE8A5,clipLabel(),canSave(),canSave());
    button(1,14,228,188,38,recording?0:0xE7C8,recording?L"Stop recording":L"Start recording",false,
        !state.tail&&enabled&&(!active()||state.ready||recording));
    bool mic=active()?state.mic:voice;
    button(3,209,228,121,38,mic?0xE720:0xE74F,active()?(mic?L"Mic on":state.micStatus==L"Off"?L"Add mic":state.micStatus==L"Unavailable"?L"Missing":state.micStatus):(mic?L"Use mic":L"Mic off"),
        false,!stopping()&&!state.tail);
    p.text(L"Audio · "+modes[active()?state.audio:mode],20,269,193,25,12,sub);
    if(active())button(8,215,270,115,25,0,L"Stop all",false,!stopping());
    p.text(L"Recent clips",19,297,158,27,design::type::label,text,false,true);
    button(6,164,297,166,28,0xE8B7,L"Open recordings");
    if(clips.empty())p.text(L"Your saved clips will appear here.",19,338,300,32,13,sub);
    for(int i=0;i<int(clips.size());i++)button(i+4,14,331+i*33,316,30,0xE768,fs::path(clips[i]).filename().wstring());
}
bool allowed(int id){
    if(state.pending)return id==0||id==2||(id==1&&voice);
    if(id==0)return canSave();
    if(state.tail&&id==1)return false;
    if(id==1||id==2)return !stopping()&&!state.ringPending&&!state.recordPending&&
        (!active()||state.ready||(id==2)==state.ring);
    if(id==3)return !stopping()&&!state.tail;
    if(id==8)return active()&&!stopping();
    return id==6||id==7||(id>=4&&id<4+int(clips.size()));
}
void invoke(int id){
    keyboardFocus=-1;
    if(!allowed(id))return;
    if(state.pending){
        if(id==2){state.pending=false;drawPanel();}
        else launch(id==0&&voice);
    }else if(id==7){hidePanel();section=0;openPrefs(18);}
    else if(id==8){stop();redraw();}
    else if(id==6)action(4);
    else if(id>=4){
        if(!test)ShellExecuteW(nullptr,L"open",clips[id-4].c_str(),nullptr,nullptr,SW_SHOWNORMAL);
    }else action(id);
}
void click(int x,int y){
    if(y<52){if(x>=295)hidePanel();else if(x>=252&&!state.pending)invoke(7);return;}
    if(x<14||x>=330)return;
    if(state.pending){
        if(y>=248&&y<290)invoke(0);
        if(y>=298&&y<340)invoke(1);
        if(y>=351&&y<391)invoke(2);
        return;
    }
    if(y>=134&&y<174)invoke(2);
    else if(y>=181&&y<221)invoke(0);
    else if(y>=228&&y<266&&(x<202||x>=209))invoke(x<202?1:3);
    else if(y>=270&&y<295&&x>=215)invoke(8);
    else if(y>=297&&y<325&&x>=164)invoke(6);
    else if(y>=331&&y<394&&(y-331)%33<30)invoke(4+(y-331)/33);
}
bool key(WPARAM code,LPARAM flags){
    bool next=code==VK_TAB||code==VK_DOWN||code==VK_RIGHT;
    bool prev=code==VK_UP||code==VK_LEFT||(code==VK_TAB&&GetKeyState(VK_SHIFT)<0);
    if(!next&&!prev&&code!=VK_RETURN&&code!=VK_SPACE)return false;
    vector<int> ids=state.pending?vector<int>{2,0,1}:vector<int>{2,0,1,3,8,6,4,5,7};
    erase_if(ids,[](int id){return !allowed(id);});
    auto it=find(ids.begin(),ids.end(),keyboardFocus);
    if(next||prev){
        int n=int(ids.size()),i=it==ids.end()?(prev?0:-1):int(it-ids.begin());
        keyboardFocus=ids[(i+n+(prev?-1:1))%n];drawPanel();return true;
    }
    if(it!=ids.end()&&!(flags&(1u<<30)))invoke(*it);
    return true;
}
}
