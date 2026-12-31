#pragma once
namespace searchPrefs {
void append(){
    auto& c=opt.search;
    rows.push_back({first,L"Default category",tabs[c.category]});
    for(int n=0;n<Options;n++)rows.push_back({first+1+n,labels[n],L"",true,c.enabled[n]});
    rows.push_back({customize,L"Search result order",customizing?L"Done":L"Customize"});
    if(!customizing)return;
    for(int n=0;n<Count;n++)
        rows.push_back({slot+n,Str(names[c.order[n]]),L"Position "+to_wstring(n+1)});
    rows.push_back({slot+Count,L"Restore result order",L"Reset"});
}
bool edit(int id){
    if(id<first||id>slot+Count)return false;
    Config next=opt.search;
    if(id==first){
        int n=choose(tabs,tabs[next.category]);if(n<0||n>=Tabs)return true;
        next.category=n;
    }else if(id<customize){
        bool& flag=next.enabled[id-first-1];flag=!flag;
    }else if(id==customize){
        customizing=!customizing;
        if(customizing)pageScroll=max(0,Options+2+int(Count)-pageRows()+1);
        else pageScroll=0;
        drawPanel();return true;
    }else if(id==slot+Count)next.order=Config{}.order;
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
