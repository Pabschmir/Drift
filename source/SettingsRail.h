#pragma once

// Settings page IDs are persisted and used by launcher links. Only the rail groups change.
namespace settingsRail {
struct Group {
    const wchar_t *title,*compact;
    int first,count;
};
constexpr int order[]={0,14,17, 15, 1,2,10,13, 19,3,4,6,7,8,9, 5, 11,16, 12,18};
constexpr Group groups[]={
    {L"General",L"General",0,3},
    {L"Appearance",L"Appearance",3,1},
    {L"Desktop",L"Desktop",4,4},
    {L"Widgets",L"Widgets",8,7},
    {L"Notifications",L"Notifications",15,1},
    {L"Search & shortcuts",L"Search & keys",16,2},
    {L"Tools & integrations",L"Tools & apps",18,2}
};
constexpr int groupCount=sizeof(groups)/sizeof(Group);
constexpr int count=sizeof(order)/sizeof(int);
constexpr bool valid(){
    bool seen[count]{};
    int next=0;
    for(auto g:groups){
        if(g.first!=next||g.count<1)return false;
        next+=g.count;
    }
    for(int id:order){
        if(id<0||id>=count||seen[id])return false;
        seen[id]=true;
    }
    return next==count;
}
static_assert(valid());
constexpr int owner(int id){
    for(int i=0;i<groupCount;++i)
        for(int j=0;j<groups[i].count;++j)
            if(order[groups[i].first+j]==id)return i;
    return 0;
}
constexpr const wchar_t* section(int id,const wchar_t* original){
    switch(id){
        case 0:return L"Startup & gaming";
        case 17:return L"Advanced & recovery";
        case 19:return L"Widget library";
        case 16:return L"Keyboard shortcuts";
        default:return original;
    }
}
struct Item {int group,id,top,height;};
struct Layout {
    Item items[count]{};
    int length=0,bottom=86,selected=0;
    constexpr Layout(int page,int height){
        // Every destination keeps the same position when the selection changes.
        // Group aliases above are retained for search and existing shortcuts.
        constexpr int visible[]={0,15,5, 1,2,10,13, 11,16,12,18, 19,3,4,6,7,8,9, 14,17};
        static_assert(size(visible)==count);
        const int step=height>=826?35:height>=770?32:30;
        for(int id:visible){
            if(id==1||id==11||id==19||id==14)bottom+=9;
            if(id==page)selected=length;
            items[length++]={owner(id),id,bottom,step-1};
            bottom+=step;
        }
    }
    constexpr int limit(int h)const{return bottom+12>h?bottom+12-h:0;}
    constexpr int reveal(int offset,int h)const{
        auto r=items[selected];
        if(r.top-offset<84)offset=r.top-84;
        if(r.top+r.height-offset>h-12)offset=r.top+r.height-h+12;
        return offset<0?0:offset>limit(h)?limit(h):offset;
    }
    constexpr int hit(int y,int offset,int h)const{
        if(y<80||y>=h-9)return -1;
        for(int i=0;i<length;i++){
            auto r=items[i];
            if(y+offset>=r.top&&y+offset<r.top+r.height)return i;
        }
        return -1;
    }
};
}
