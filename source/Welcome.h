#pragma once
void syncGlass();
namespace personal {
int picks[3]{};
void begin(){
    prefFocus=false;prefQuery.clear();bindings::editing=-1;
    wizard=0;for(auto& n:picks)n=0;drawPanel();
}
constexpr PCWSTR titles[]={L"Make Drift yours",L"Choose your launcher",L"Set the pace"};
constexpr PCWSTR hints[]={L"Choose a starting look. You can fine-tune every surface later.",
    L"All three layouts search apps, commands and files.",L"Your Windows animation preference always takes priority."};
constexpr PCWSTR cards[][3]={{L"Current",L"Soft matte",L"Liquid glass"},{L"Current",L"Search only",L"Full launcher"},{L"Current",L"Calm",L"Still"}};
constexpr PCWSTR detail[][3]={{L"Keep my theme",L"Quiet graphite",L"Tinted and airy"},{L"Keep my layout",L"Just the field",L"Apps and picks"},{L"Keep my motion",L"Gentle easing",L"No transitions"}};
constexpr int symbols[][3]={{0xE790,0xE91B,0xE81E},{0xE8A9,0xE721,0xECAA},{0xE916,0xE945,0xE769}};
int cardY(){return max(151,prefsHeight()/2-54);}
void welcome(Paint& p){
    int w=prefsWidth(),h=prefsHeight(),y=cardY(),cell=(w-72)/3;
    p.glass(1,1,w-2,h-2,21,.98f);
    p.glyph(0xE71D,46,34,18,accent);p.text(L"Drift   /   Setup",64,18,210,32,14,white,false,true);
    p.text(L"Skip",w-94,14,62,38,13,dim,true);
    p.text(titles[wizard],18,y-96,w-36,44,26,white,true,true);
    p.text(hints[wizard],18,y-51,w-36,32,14,dim,true);
    for(int i=0;i<3;i++){
        int x=36+i*cell;bool sel=picks[wizard]==i;
        p.box(x+5,y,cell-10,132,17,sel?accent:white,sel?.14f:.055f);
        if(sel)p.box(x+5,y,cell-10,132,17,accent,.85f,true);
        if(!wizard&&i){
            p.box(x+cell/2-31,y+18,62,39,11,i==1?0x303133:0x7895ab,i==1?1.f:.55f);
            p.box(x+cell/2-31,y+18,62,39,11,0xffffff,i==1?.14f:.44f,true);
            for(int k=-1;k<2;k++)p.box(x+cell/2-4+k*14,y+33,8,8,3,0xffffff,.84f);
        }else p.glyph(symbols[wizard][i],x+cell/2,y+38,24,sel?accent:dim);
        p.text(!wizard&&!i&&fresh?signature::name:cards[wizard][i],x,y+67,cell,27,16,white,true,true);
        p.text(detail[wizard][i],x,y+94,cell,23,12,dim,true);
    }
    for(int i=0;i<3;i++)p.box(w/2-23+i*18,h-52,11,5,2.5f,i==wizard?accent:dim,i==wizard?1.f:.3f);
    if(wizard)p.text(L"Back",32,h-70,85,40,14,white,true);
    p.box(w-155,h-70,118,40,20,accent,.19f);
    p.text(wizard==2?L"Finish":L"Continue",w-155,h-70,118,40,14,white,true,true);
}
void advance(){
    if(wizard<2){++wizard;drawPanel();return;}
    wizard=-1;
    if(picks[0]){
        appearance::preset(picks[0]==1?appearance::Graphite:appearance::Liquid);
        plusui::adaptive=false;wallpaper=false;for(auto& v:material)v=Default;
    }
    if(picks[1]){
        bool full=picks[1]==2;style13::applications=style13::suggested=full;style13::headerMode=full?1:0;
        if(full&&opt.startSource==3)opt.startSource=1;
        style13::io(true);opt.profile(true);
    }
    if(picks[2]){
        plusui::reduced=picks[2]==2;
        if(!plusui::reduced){studioPrefs::effect=1;plusui::speed=90;spring=8;studioPrefs::io(true);}
        motion::preferences();
    }
    io(true);plusui::settingsIO(true);syncGlass();rebuild(true);drawBar();floating::refreshTheme();openPrefs(15);
}
void key(WPARAM k){
    if(k==VK_ESCAPE){wizard=-1;hidePanel();return;}
    if(k==VK_RETURN){advance();return;}
    if(k==VK_BACK&&wizard)--wizard;
    if(k==VK_LEFT||k==VK_RIGHT)picks[wizard]=(picks[wizard]+(k==VK_LEFT?2:1))%3;
    drawPanel();
}
void click(int x,int y){
    int w=prefsWidth(),h=prefsHeight(),c=(w-72)/3;
    if(x>w-100&&y<60){key(VK_ESCAPE);return;}
    if(y>=cardY()&&y<cardY()+132&&x>=36&&x<36+3*c)picks[wizard]=(x-36)/c;
    if(y>=h-70&&y<=h-30){
        if(x>=w-155&&x<=w-37){advance();return;}
        if(wizard&&x>=32&&x<=117)--wizard;
    }
    drawPanel();
}
}
