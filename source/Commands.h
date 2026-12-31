struct Entry{int id;Str name;bool selected;int y;wchar_t glyph=0;Art image;};
vector<Entry> commands;
int commandHeight=0,commandHot=-1,commandScroll=0,commandFull=0;
unsigned menuSerial=0;
POINT menuPoint{};
Item menuItem{};
int menuTool=-1;
void dispatch(int id);
void resetCommands(){
    commands.clear();commandScroll=0;commandHeight=9;commandFull=0;commandHot=-1;
}
void finishCommands(){
    commandFull=commandHeight+9;
    commandHeight=min(commandFull,max(120,int((screenH-top-barHeightPx())/dpi)-76));
}
int commandAt(int y){
    y+=commandScroll;
    for(int i=0;i<(int)commands.size();i++)if(commands[i].id&&y>=commands[i].y&&y<commands[i].y+29)return i;
    return -1;
}
void scrollMenu(int delta){
    commandScroll=clamp(commandScroll+delta,0,max(0,commandFull-commandHeight));commandHot=-1;drawPanel();
}
wchar_t commandIcon(int id){
    switch(id){
    case 1:case 11:return id==11&&menuItem.pinned?0xE77A:0xE718;
    case 2:case 12:return 0xE8F4;
    case 4:return 0xE74B;
    case 5:return 0xE7E8;
    case 6:return 0xE7F4;
    case 7:return 0xE890;
    case 8:return 0xE962;
    case 10:case 17:case 22:case 28:return 0xE711;
    case 13:case 14:return 0xE74D;
    case 15:return 0xE8F4;
    case 16:return 0xE8AC;
    case 18:return 0xE713;
    case 19:return 0xE9D9;
    case 20:return 0xE8A7;
    case 21:return 0xE921;
    case 23:return 0xE78B;
    case 24:return 0xE838;
    case 25:return 0xE7F4;
    case 26:return 0xE923;
    case 27:return 0xE922;
    case 29:return 0xE7E8;
    case 30:return 0xE700;
    case 31:return 0xE894;
    case 32:return 0xE710;
    case 33:return 0xE711;
    default:return 0xE8B7;
    }
}
void commandUI(Paint& p){
    p.dc->PushAxisAlignedClip(D2D1::RectF(6,6,338,commandHeight-6),D2D1_ANTIALIAS_MODE_ALIASED);
    for(int i=0;i<(int)commands.size();i++){
        auto& c=commands[i];int y=c.y-commandScroll;
        if(y+29<5||y>=commandHeight-5)continue;
        if(!c.id){
            if(c.name.empty())p.box(15,y+4,314,1,0,white,.14f);
            else p.text(c.name,17,y,305,23,11,dim,false,true);
            continue;
        }
        float glow=motion::toggles[1000+i].display(i==commandHot?.12f:0.f,false,95);
        if(glow>.001f)p.box(8,y,328,29,9,c.id==29?0xFF9999:white,glow);
        if(!paintLogo(p,c.image,16,y+6,17))p.glyph(c.glyph?c.glyph:commandIcon(c.id),25,y+15,14,c.id==29?0xFFA1A3:white);
        if(c.selected)p.glyph(0xE73E,312,y+15,12,accent);
        p.text(compact(c.name,c.selected?36:42),44,y,c.selected?252:282,29,13,white);
    }
    p.dc->PopAxisAlignedClip();
    if(commandFull>commandHeight){
        float ratio=(commandHeight-20.f)/commandFull;
        p.box(337,10+commandScroll*ratio,2,commandHeight*ratio,1,white,.48f);
    }
}
