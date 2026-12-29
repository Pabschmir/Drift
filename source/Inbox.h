#pragma once
namespace inbox {
struct Snooze {Alert item;ULONGLONG due;};
vector<Snooze> later;
vector<Alert> history,visible;
int tab=0;
Str filter;
bool same(const Alert& a,const Alert& b){return a.id==b.id&&a.stamp==b.stamp&&a.source==b.source;}
void archive(const vector<Alert>& next){
    for(auto& old:alerts)if(none_of(next.begin(),next.end(),[&](auto& a){return same(a,old);})){
        if(any_of(history.begin(),history.end(),[&](auto& a){return same(a,old);}))continue;
        history.insert(history.begin(),old);history.front().logo={};
        if(history.size()>100)history.pop_back();
    }
}
void rebuild(){
    visible.clear();
    auto append=[](const Alert& a){if(filter.empty()||a.app==filter)visible.push_back(a);};
    if(tab==1){for(auto& s:later)append(s.item);}
    else if(tab==2){for(auto& a:history)append(a);}
    else for(auto& a:alerts)if(none_of(later.begin(),later.end(),[&](auto& s){return same(a,s.item);}))append(a);
    // Keep the newest app first and group its other messages directly beneath it.
    map<Str,int> order;for(auto& a:visible)order.try_emplace(a.app,int(order.size()));
    stable_sort(visible.begin(),visible.end(),[&](auto& a,auto& b){return order.at(a.app)<order.at(b.app);});
    scrollNotices=clamp(scrollNotices,0,max(0,int(visible.size())-1));
}
void reset(){visible.clear();later.clear();history.clear();filter.clear();tab=scrollNotices=0;}
void tick(){
    if(later.empty()||noticeOpen||fullscreen||plusui::quiet()||notifyPaused||IsWindowVisible(toast))return;
    auto it=find_if(later.begin(),later.end(),[](auto& s){return GetTickCount64()>=s.due;});
    if(it==later.end())return;
    auto item=it->item;later.erase(it);
    if(opt.banners)banner(item);
}
}
