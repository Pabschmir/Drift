#pragma once
void hourStrip(Paint& p,int x,int y,int step,int first,int count){
    for(int i=0;i<count&&first+i<int(outlook.hours.size());++i){
        auto& h=outlook.hours[first+i];int cx=x+i*step;
        p.text(h.label,cx-step/2,y,step,20,11,dim,true);
        weatherIcon(p,cx,y+32,.85f,h.condition,h.night);
        p.text(to_wstring(h.temp)+L"°",cx-step/2,y+43,step,21,12,white,true,true);
    }
}
void paintDockWeather(Paint& p){
    p.light=plusui::isLight(false);
    p.box(1,29,94,41,11,accent,.095f);
    auto icon=[&](int x,int y){
        if(degrees.empty())p.glyph(0xE706,x,y,17,accent);
        else weatherIcon(p,x,y,.96f,conditions,!outlook.hours.empty()&&outlook.hours.front().night);
    };
    auto text=degrees.empty()?(opt.location.empty()?L"Set up":L"…"):degrees;
    auto upright=[&](float x,auto draw){
        D2D1::Matrix3x2F orig;p.dc->GetTransform(&orig);
        auto inv=dockMatrix(0);inv.Invert();
        p.dc->SetTransform(D2D1::Matrix3x2F::Translation(-x,-49)*inv*D2D1::Matrix3x2F::Translation(x,49)*orig);
        draw();p.dc->SetTransform(orig);
    };
    if(dockSide()){
        upright(24,[&]{icon(24,49);});
        upright(67,[&]{p.text(text,47,39,40,20,11,white,true,true);});
    }else upright(48,[&]{
        icon(20,49);p.text(text,37,32,54,20,14,white,false,true);
        p.text(compact(place.substr(0,place.find(L',')),9),37,51,54,16,10,dim);
    });
}
void refreshDockWeather(){
    outputs::eachVisible(refreshDockWeather);
    if(dockFullscreen||(!test&&tucked))return;
    for(size_t i=0;i<items.size()&&i<sprites.size();i++)if(shelfui::weatherTile(items[i])){
        sprites[i].draw(96,70,paintDockWeather,dockFactor());check(comp->Commit());
    }
}
void weatherSummary(Paint& p){
    p.glass(1,1,386,80,18,.97f);
    p.box(2,2,384,78,17,0x77B8CD,.11f);
    p.box(187,18,1,46,0,white,.12f);
    weatherIcon(p,34,41,1.4f,conditions,!outlook.hours.empty()&&outlook.hours.front().night);
    p.text(degrees,60,9,122,25,19,white,false,true);
    p.text(conditions,60,32,122,19,12,white,false,true);
    p.text(compact(place.substr(0,place.find(L',')),18),60,50,122,18,11,dim);
    hourStrip(p,211,9,38,1,5);
}
void mediaHint(){
    for(auto& b:buttons)if(b.id==SONGTEXT){
        tooltip.draw(344,96,[](Paint& p){
            p.light=plusui::isLight(false);
            p.glass(1,1,342,94,18,.95f);
            if(style13::mediaTint)p.box(1,1,342,94,18,track.tint,.22f);
            if(!opt.cover||!paintLogo(p,track.album,12,12,72))p.glyph(0xE8D6,48,48,26,accent);
            p.text(compact(track.title.empty()?L"No media playing":track.title,27),97,12,234,25,15,white,false,true);
            p.text(compact(track.artist,31),97,36,234,20,12,dim);
            p.text(compact(sessionName(track.source),32),97,57,234,20,11,accent);
            p.box(98,81,220,3,2,white,.15f);
            if(track.duration>0)p.box(98,81,220*clamp(track.position/track.duration,0.,1.),3,2,accent);
        });
        auto at=byBar(bx(b.x+b.w/2),px(344),px(96));check(comp->Commit());
        SetWindowPos(tip,HWND_TOPMOST,at.x,at.y,px(344),px(96),SWP_NOACTIVATE|SWP_SHOWWINDOW);return;
    }
}
void weatherHint(){
    for(auto& b:buttons)if(b.id==CLIMATE){
        tooltip.draw(388,82,weatherSummary);check(comp->Commit());
        auto at=byBar(bx(b.x+b.w/2),px(388),px(82));
        SetWindowPos(tip,HWND_TOPMOST,at.x,at.y,px(388),px(82),SWP_NOACTIVATE|SWP_SHOWWINDOW);return;
    }
}
void forecastPanel(Paint& p){
    p.glass(1,1,342,464,21,clamp(tint(),.84f,.93f));
    p.text(L"Weather",19,10,125,22,12,dim);
    p.text(degrees,18,29,160,32,25,white,false,true);
    p.text(conditions+(outlook.feels.empty()?Str{}:L", feels like "+outlook.feels),19,60,260,21,13);
    p.text(place,19,81,296,21,12,dim);
    weatherIcon(p,302,54,1.95f,conditions,!outlook.hours.empty()&&outlook.hours.front().night);
    if(!outlook.days.empty()){
        p.box(14,112,316,78,16,white,.082f);
        hourStrip(p,39,119,38,0,8);
        auto tile=[&](int x,Str title,Str value){
            p.box(x,198,100,53,13,white,.085f);
            p.text(value,x+11,204,87,21,14,white,false,true);
            p.text(title,x+11,224,87,19,12,dim);
        };
        tile(14,L"Wind "+outlook.direction,outlook.wind);tile(122,L"Humidity",outlook.humidity);tile(230,L"UV index",outlook.uv);
        int low=999,high=-999;
        for(auto& d:outlook.days){low=min(low,d.low);high=max(high,d.high);}
        int y=260;
        for(auto& d:outlook.days){
            p.text(d.label,18,y,52,29,13,white,false,true);
            weatherIcon(p,81,y+14,.81f,d.condition);
            p.text(to_wstring(d.low)+L"°",91,y,40,29,12,dim,false,false,false,true);
            p.box(140,y+13,139,4,2,white,.15f);
            float unit=134.f/max(1,high-low),x=140+(d.low-low)*unit,len=(d.high-d.low)*unit;
            for(int j=0;j<=int(len);j++){
                float t=j/max(1.f,len);
                int r=t<.5f?86-int(50*t):61+int((t-.5f)*364),g=203+int(18*sin(t*3.14f)),b=223-int(t*132);
                p.box(x+j,y+13,5,4,2,(r<<16)|(g<<8)|b);
            }
            p.text(to_wstring(d.high)+L"°",283,y,41,29,13,white,false,true,false,true);y+=29;
        }
    }else{
        p.box(14,112,316,292,16,white,.052f);
        p.glyph(0xE753,172,225,36,dim);
        p.text(opt.location.empty()?L"Choose a town to see the forecast":conditions==L"Checking…"?L"Updating forecast…":L"Forecast unavailable · Try refreshing",20,265,304,29,13,dim,true);
    }
    if(opt.location.empty()){
        p.box(14,417,202,33,16,white,.116f);
        p.text(L"Choose a town",14,417,202,33,12,white,true,true);
    }else{
        p.box(14,417,81,33,16,white,.116f);p.text(L"Refresh",14,417,81,33,12,white,true,true);
        p.box(102,417,114,33,16,white,.116f);p.text(L"Change place",102,417,114,33,12,white,true,true);
    }
    p.text(L"Open-Meteo",221,417,103,33,11,dim,false,false,false,true);
}
void forecastClick(int x,int y){
    if(opt.location.empty()&&x>=20&&x<324&&y>=258&&y<303){openPrefs(6);return;}
    if(y<417||y>450)return;
    if(x>=(opt.location.empty()?14:102)&&x<=216)openPrefs(6);
    else if(x>=14&&x<=95){if(opt.location.empty())openPrefs(6);else{getWeather();drawBar();drawPanel();}}
    else if(x>226){hidePanel();run(L"https://open-meteo.com/");}
}
