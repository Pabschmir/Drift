#pragma once
namespace agenda {
void showError(const Str& reason){
    if(test)return;
    Str text=reason;
    if(reason.starts_with(L"Add Drift."))text=L"Open Windows Credential Manager → Windows Credentials → Add a generic credential.\n\nAddress   Drift.AppleCalendar\nUser name   Apple Account email\nPassword   Apple app-specific password for Drift\n\nNever use your main password. Return here and connect again.";
    MessageBoxW(preferencesWindow::visible()?preferencesWindow::window:bar,text.c_str(),L"Calendars",MB_OK|MB_ICONINFORMATION);
}
bool confirm(const Str& info){
    return !test&&MessageBoxW(preferencesWindow::visible()?preferencesWindow::window:bar,info.c_str(),L"Calendars",MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)==IDYES;
}
void commit(List list,Str primary,bool fetch){
    if(busy)return;
    auto* selected=lookup(list,primary);
    if(!selected||!selected->writable||!selected->visible){
        primary.clear();
        for(auto& c:list)if(c.writable&&c.visible){primary=c.key();break;}
    }
    if(!cache::save(list,primary)){showError(L"Could not save your calendar selection.");return;}
    if(!lookup(list,pendingRefresh))pendingRefresh.clear();
    ++epoch;calendars=std::move(list);preferred=primary;publish();
    status.clear();choices.clear();if(fetch)sync();redraw();
}
void chooseFolder(){
    if(choices.empty()||!preferencesWindow::visible()||page!=3)return;
    vector<Str> names;
    for(auto& item:choices)names.push_back((lookup(calendars,item.key())?L"✓ ":L"")+label(item));
    auto rev=epoch.load();int n=choose(names,L"");
    if(rev!=epoch||n<0||n>=int(choices.size()))return;
    auto item=choices[n];
    if(lookup(calendars,item.key())){choices.clear();status.clear();return;}
    if(calendars.size()>=16){showError(L"Disconnect a calendar first. Maximum 16.");return;}
    List copy=calendars;copy.push_back(item);commit(std::move(copy),preferred,true);
}
void manage(int id){
    if(test||busy)return;
    if(id==4210||id==4211){choices.clear();sync(id==4210?Apple:Google,{},L"",true);return;}
    if(id==4212){sync(Refresh,{},L"",true);return;}
    if(id==4213){chooseFolder();return;}
    auto rev=epoch.load();List copy=calendars;
    if(id==4214){
        vector<Str> names,keys;
        for(auto& c:copy)if(c.visible&&c.writable){names.push_back(label(c));keys.push_back(c.key());}
        if(names.empty()){showError(L"Show a writable calendar first.");return;}
        int n=choose(names,L"");if(rev==epoch&&n>=0&&n<int(keys.size()))commit(std::move(copy),keys[n],false);
        return;
    }
    int index=id-4220;if(index<0||index>=int(copy.size()))return;
    auto& c=copy[index];
    int action=choose({c.visible?L"Hide calendar":L"Show calendar",L"Calendar colour…",L"Disconnect…"},L"");
    bool fetch=false;
    if(action==0){c.visible=!c.visible;fetch=c.visible;}
    else if(action==1){int color=wheel::chooseColor(c.color);if(color<0)return;c.color=color;}
    else if(action==2){
        if(!confirm(L"Remove "+label(c)+L" and its cached events from Drift? The online calendar stays intact."))return;
        copy.erase(copy.begin()+index);
    }else return;
    if(rev==epoch)commit(std::move(copy),preferred,fetch);
}
void edit(ui::Event ev){
    if(test||calendars.empty())return;
    if(busy){showError(L"Please wait for calendar sync.");return;}
    bool create=ev.resource.empty();
    if(create)ev.calendarKey=preferred;
    auto* c=lookup(calendars,ev.calendarKey);
    if(!c||!c->writable||!c->visible){showError(L"Select a visible writable calendar in Settings.");return;}
    Str name=label(*c);
    auto revision=epoch.load();
    if(create){
        if(ev.start<windowDay(-30).substr(0,8)||ev.start>windowDay(182).substr(0,8)){showError(L"Choose a day within the synced range.");return;}
    }else{
        if(!strongTag(ev.tag)||ev.title.size()>64){showError(L"Edit recurring events, meetings and long titles in the original calendar.");return;}
        int action=choose({L"Edit title…",L"Delete event…"},L"");
        if(action==1){
            if(confirm(L"Delete “"+ev.title+L"” from "+name+L" on all devices?")&&revision==epoch)sync(Write,ev,L"",true);
            return;
        }
        if(action!=0)return;
    }
    NameDialog dialog{ev.title,!create,create?L"All day · "+name:L"Edit event title"};
    if(!inputName(dialog)||dialog.text.empty()||dialog.text==ev.title)return;
    if(busy||revision!=epoch){showError(L"Calendar refreshed. Please reopen the event.");return;}
    if(create&&any_of(c->events.begin(),c->events.end(),[&](auto& e){return e.start==ev.start&&e.title==dialog.text;})){
        showError(L"This all-day event already exists.");return;
    }
    sync(Write,ev,dialog.text,true);
    drawPanel();
}
}
