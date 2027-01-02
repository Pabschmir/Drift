#pragma once
namespace unified {
int previewWidth(){
    int j=indexAt(over<0?selected:over,Local);
    return j>=0&&appearance::previewPane&&plusui::quick&&width()>=740&&room()>=240?222:0;
}
PCWSTR hint(const Link& d){
    static const pair<PCWSTR,PCWSTR> descriptions[]={
        {L"Wi-Fi",L"Wireless networks and connection options"},
        {L"Network Connections",L"View and manage network adapters"},
        {L"Power & battery",L"Screen timeout, sleep and energy use"},
        {L"Power Options",L"Choose or change a power plan"},
        {L"Installed apps",L"Manage or remove applications"},
        {L"Programs and Features",L"Uninstall or change a desktop program"},
        {L"Display settings",L"Resolution, scaling and orientation"},
        {L"Device Manager",L"View devices and manage drivers"},
        {L"Liquid Glass",L"Appearance and rendering"},
        {L"Desktop bar",L"Widgets and monitor layouts"},
        {L"Media exclusions",L"Hide playback from selected apps"},
        {L"Sound control panel",L"Playback and recording devices"}
    };
    for(auto [name,text]:descriptions)if(d.title==name)return text;
    return nullptr;
}
void paint(Paint& p){
    int w=width(),bottom=bodyHeight();
    for(int n=0;n<Tabs;n++){
        int x=16+(w-32)*n/Tabs,end=16+(w-32)*(n+1)/Tabs;
        if(n==current||n==hot)p.box(x+1,75,end-x-2,29,10,n==current?accent:white,n==current?.19f:.075f);
        p.text(tabs[n],x,74,end-x,30,w<410?11:12,n==current||n==hot?white:dim,true,n==current);
        if(n==current)p.box((x+end)/2-9,102,18,2,1,accent);
    }
    paintCard(p,112);
    ensure();
    int side=previewWidth(),area=w-side;
    if(side){
        auto& f=files[indexAt(over<0?selected:over,Local)];
        p.box(area,top()+4,side-16,room()-8,13,white,.055f);
        if(!paintThumbnail(p,f.preview,area+103,top()+89,140))p.glyph(f.folder?0xe8b7:0xe7c3,area+103,top()+89,42,accent);
        p.text(compact(f.name,24),area+8,top()+165,190,28,13,white,true,true);
        p.text(f.folder?L"Show in Explorer":L"Space for Quick View",area+8,top()+194,190,24,12,dim,true);
    }
    int y=top(),end=scroll+visible(scroll);
    for(int n=scroll;n<end;n++){
        auto h=list[n];
        if(h.heading){
            p.text(h.best?L"Best match":names[h.group],25,y,area-50,24,12,dim,false,true);y+=24;
        }
        bool focus=selected==n&&keyboardFocus;
        bool on=(over<0?selected:over)==n;
        int row=h.kind==Expand?32:46;
        if(on)p.box(16,y,area-32,row,10,focus?accent:white,focus?.14f:.095f);
        if(focus)p.box(16.5f,y+.5f,area-33,row-1,10,accent,.92f,true);
        if(h.kind==Expand){
            p.glyph(0xe70d,39,y+16,12,accent);
            p.text(L"Show "+to_wstring(h.index)+L" more",61,y,area-95,32,12,accent,false,true);y+=34;continue;
        }
        Str title,detail;wchar_t icon=0xe7c3;Art art;
        switch(h.kind){
        case App:{
            auto& a=apps[results[h.index]];title=a.name;
            art=a.folder?a.image:packs::lookup(a.target,a.name,a.image);
            icon=a.folder?0xe8b7:0xecaa;
            detail=a.folder?L"Start menu folder":appLaunch::prefix(a.target,appLaunch::folder)?
                (a.target.find(L'!')!=Str::npos?L"Packaged app":L"Windows app"):L"Application";
            if(!a.parent.empty())detail+=L"  ·  "+a.parent;
            else if(appLaunch::extension(a.target,L".lnk"))detail+=a.desktop?L"  ·  Desktop":L"  ·  Shortcut";
            break;}
        case Destination:{
            auto& d=catalog[h.index];title=d.title;icon=d.icon;
            detail=d.group==Other?L"Drift command  ·  Review shortcut":d.group==Applications?L"Windows utility":names[d.group];
            if(!d.description.empty())detail=L"Command  ·  "+d.description;
            if(d.title==L"Environment Variables")detail+=L"  ·  Advanced system properties";
            if(auto text=hint(d)){
                if(!h.best&&d.group!=Applications)detail=text;
                else if(area>520)detail+=Str(L"  ·  ")+text;
            }
            break;}
        case Local:{
            auto& f=files[h.index];title=f.name;detail=f.path;art=packs::recent(f.path,f.name,f.preview);
            if(f.folder)icon=0xe8b7;
            break;}
        case Recent:{
            auto& s=suggestions[picks[h.index]];title=s.name;art=packs::recent(s.path,s.name,s.image);
            detail=s.path.substr(0,s.path.find_first_of(L"?#"));icon=s.kind==2?(s.folder?0xe8b7:0xe7c3):0xe774;
            break;}
        case Online:title=L"Search Google for “"+term()+L"”";detail=L"Open web results";icon=0xe774;break;
        default:break;
        }
        if(!paintThumbnail(p,art,40,y+23,28))p.glyph(icon,40,y+23,18,on?accent:dim);
        bool actions=h.kind==Local||h.kind==Recent||h.kind==App;
        int right=on&&actions?61:28;
        p.text(compact(title,(area-right-62)/7),63,y+2,area-right-63,23,14,white,false,true);
        p.text(compact(detail,(area-right-62)/6),63,y+23,area-right-63,19,12,dim);
        if(on&&actions)p.glyph(0xe712,area-37,y+23,15,dim);
        y+=48;
    }
    if(list.empty()){
        bool disabled=(current==Documents&&!filesEnabled())||(current==Directories&&!foldersEnabled())||
            (current==Settings&&!shown(ModernPages)&&!shown(Classic)&&!shown(Drift));
        p.text(looking?L"Searching this PC…":disabled?L"Disabled in Start & search":L"No matches",20,top()+8,w-40,42,14,dim,true);
    }
    p.box(19,bottom-43,w-38,1,0,white,.085f);
    p.text(w>=520?L"Ctrl + Tab   Change category":L"Ctrl + Tab",24,bottom-42,w/2-26,40,12,dim);
    bool file=indexAt(selected,Local)>=0;
    p.text(looking?L"Finding files…":file?L"Tab   File actions":partial&&wantsIndex()?L"Ctrl + F   Explorer":current==Web?L"Enter   Search web":L"Ctrl + Enter   Web",w/2,bottom-42,w/2-24,40,12,dim,false,false,false,true);
}
}
