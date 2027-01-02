#pragma once
namespace searchPrefs {
enum View {Home,LayoutView,Results,Order,Commands,ViewCount};
constexpr PCWSTR views[]={L"Start",L"Layout",L"Results",L"Result order",L"Commands"};
int viewOf(int id){
    if(id>=slot&&id<=slot+Count)return Order;
    if(id>=first&&id<=customize)return id<=first+1?Home:Results;
    switch(id){
        case 513:case 514:case 518:case 517:return Commands;
        case appearance::Size:case appearance::ResetLauncher:case SearchPlacement:
        case StartKeyboard:case StartSpecific:case 75:case 76:case 79:return LayoutView;
        case 82:case 83:case appearance::PreviewPane:return Results;
        default:return Home;
    }
}
void append(){
    auto& c=opt.search;
    rows.push_back({first,L"Default category",tabs[c.category]});
    for(int n=0;n<Options;n++)rows.push_back({first+1+n,labels[n],L"",true,c.enabled[n]});
    rows.push_back({customize,L"Search result order",L"Edit order"});

    for(int n=0;n<Count;n++)
        rows.push_back({slot+n,Str(names[c.order[n]]),L"Position "+to_wstring(n+1)});
    rows.push_back({slot+Count,L"Restore result order",L"Reset"});
}
bool edit(int id,int step=0){
    if(id<first||id>slot+Count)return false;
    Config next=opt.search;
    if(id==first){
        int n=choose(tabs,tabs[next.category]);if(n<0||n>=Tabs)return true;
        next.category=n;
    }else if(id<customize){
        bool& flag=next.enabled[id-first-1];flag=!flag;
    }else if(id==customize){
        return true; // The Settings tab strip handles this action.
    }else if(id==slot+Count)next.order=Config{}.order;
    else if(step)next.move(id-slot,id-slot+step);
    else{
        vector<Str> choices;
        for(int n=0;n<Count;n++)choices.push_back(to_wstring(n+1)+L"   ·   "+names[next.order[n]]);
        next.move(id-slot,choose(choices,choices[id-slot]));
    }
    if(next.encode()==opt.search.encode())return true;
    if(!test&&!next.save(settings)){utility::tell(L"Search preferences could not be saved.");return true;}
    opt.search=next;drawPanel();return true;
}
}
