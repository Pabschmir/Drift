#pragma once
#include "CalendarTransport.h"
#include "AppleCalendar.h"
#include "GoogleCalendar.h"
namespace agenda {
using List=vector<Calendar>;
List calendars,choices;
Str preferred,status;
bool busy=false;
// Do not repeat a write whose server result is unknown.
Str pendingRefresh;
ULONGLONG next=0;
void showError(const Str&);
void chooseFolder();
void redraw();
Calendar* lookup(List& list,const Str& id){for(auto& c:list)if(c.key()==id)return &c;return nullptr;}
Str label(const Calendar& c){return (c.google?L"Google · ":L"iCloud · ")+c.name;}
void publish(){
    erase_if(schedule,[](auto& e){return !e.calendarKey.empty();});
    set<pair<Str,Str>> seen;
    for(auto& c:calendars)if(c.visible)for(auto& ev:c.events){
        if(!ev.uid.empty()&&!seen.emplace(ev.uid,ev.start).second)continue;
        schedule.push_back(ev);auto& row=schedule.back();row.calendarKey=c.key();row.color=c.color;
    }
    stable_sort(schedule.begin(),schedule.end(),[](auto& a,auto& b){return a.start<b.start;});
}
// Current-user DPAPI protects both calendar identifiers and cached event summaries.
namespace cache {
fs::path path(){
    if(test)return fs::current_path()/L"build"/L"calendar-test.bin";
    return fs::path(expandPath(L"%LOCALAPPDATA%"))/L"Drift"/L"agenda-v1.bin";
}
struct Block{DATA_BLOB data{};~Block(){if(data.pbData){SecureZeroMemory(data.pbData,data.cbData);LocalFree(data.pbData);}}};
bool save(const List& list,const Str& selected){
    try{
        wostringstream out;
        out<<quoted(selected)<<L' '<<list.size()<<L'\n';
        for(auto& c:list){
            out<<c.google<<L' '<<quoted(c.path)<<L' '<<quoted(c.name)<<L' '<<c.visible<<L' '<<c.writable<<L' '<<c.color<<L' '<<c.events.size()<<L'\n';
            for(auto& e:c.events)out<<quoted(e.start)<<L' '<<quoted(e.title)<<L' '<<quoted(e.resource)<<L' '<<quoted(e.tag)<<L' '<<quoted(e.uid)<<L'\n';
        }
        auto raw=winrt::to_string(out.str());
        if(raw.size()>12*1024*1024)return false;
        DATA_BLOB input{DWORD(raw.size()),reinterpret_cast<BYTE*>(raw.data())};Block encrypted;
        if(!CryptProtectData(&input,L"Drift Calendar",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&encrypted.data))return false;
        auto file=path();fs::create_directories(file.parent_path());auto temp=file;temp+=L".tmp";
        ofstream f(temp,ios::binary|ios::trunc);
        f.write(reinterpret_cast<char*>(encrypted.data.pbData),encrypted.data.cbData);f.close();
        return f&&MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    }catch(...){return false;}
}
bool read(List& list,Str& selected){
    try{
        string raw=localBytes(path().wstring(),13*1024*1024);
        if(raw.empty())return false;
        DATA_BLOB input{DWORD(raw.size()),reinterpret_cast<BYTE*>(raw.data())};Block decoded;
        if(!CryptUnprotectData(&input,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&decoded.data))return false;
        wistringstream in(utf16(string(reinterpret_cast<char*>(decoded.data.pbData),decoded.data.cbData)));
        Str primary;size_t n;
        if(!(in>>quoted(primary)>>n)||n>16)return false;
        List nextList(n);
        for(auto& c:nextList){
            size_t count;
            if(!(in>>c.google>>quoted(c.path)>>quoted(c.name)>>c.visible>>c.writable>>c.color>>count)||count>5000)return false;
            c.events.resize(count);
            for(auto& e:c.events)if(!(in>>quoted(e.start)>>quoted(e.title)>>quoted(e.resource)>>quoted(e.tag)>>quoted(e.uid)))return false;
        }
        list=std::move(nextList);selected=primary;return true;
    }catch(...){return false;}
}
}
enum Job{Apple,Google,Refresh,Write};
void sync(Job job=Refresh,ui::Event event={},Str title={},bool manual=false){
    if(test||busy||closing||(job==Refresh&&calendars.empty()))return;
    if(health::blockLookups){status=L"Offline · Cached";if(manual)showError(L"Online access disabled");return;}
    if(job==Write&&!pendingRefresh.empty()){
        showError(L"Refresh your calendars before making another edit.");return;
    }
    busy=true;status=job==Write?L"Saving…":L"Connecting…";
    auto revision=++epoch;
    background([job,revision,to=bar,list=calendars,selected=preferred,event,title,manual]()mutable{
        Str error;List found;bool written=false,changed=false;
        try{
            if(job==Google)found=google::discover(google::Client(revision));
            else if(job==Apple){
                for(auto& f:icloud::discover(icloud::Client{Transport{revision}}))
                    found.push_back({false,f.location.url(),f.name,true,f.writable});
            }else{
                for(bool g:{false,true}){
                    if(none_of(list.begin(),list.end(),[&](auto& c){return c.google==g&&(job==Write?event.calendarKey==c.key():c.visible);}))continue;
                    try{
                        unique_ptr<google::Client> googleClient;
                        if(g)googleClient=make_unique<google::Client>(revision);
                        icloud::Client appleClient{Transport{revision}};
                        for(auto& c:list){
                            if(c.google!=g||(job==Write?event.calendarKey!=c.key():!c.visible))continue;
                            if(job==Write&&!c.writable)throw Error{L"Read-only calendar"};
                            if(g){
                                if(job==Write){google::saveEvent(*googleClient,c,event,title);written=true;}
                                c.events=google::pull(*googleClient,c);
                            }else{
                                auto loc=icloud::resolve({},c.path);
                                if(loc.path.size()<2||!loc.path.ends_with(L"/"))throw Error{L"Reconnect iCloud"};
                                if(job==Write){icloud::saveEvent(appleClient,loc,event,title);written=true;}
                                c.events=icloud::pull(appleClient,loc);
                            }
                            changed=true;
                        }
                    }catch(Error e){error=(g?L"Google · ":L"iCloud · ")+Str(e.message);}
                    catch(...){error=g?L"Check Google connection":L"Check iCloud connection";}
                }
                if(changed&&epoch==revision&&!cache::save(list,selected))error=L"Could not update offline cache";
            }
        }catch(Error e){error=e.message;}catch(...){error=L"Could not read calendars";}
        post(to,[job,revision,error,key=event.calendarKey,list=std::move(list),found=std::move(found),written,changed,manual]()mutable{
            if(epoch!=revision||closing)return;
            busy=false;
            next=GetTickCount64()+(error.empty()?300000:30000);
            if(changed){calendars=std::move(list);publish();}
            if(job==Write&&!error.empty())pendingRefresh=key;
            if(job==Refresh&&error.empty()){
                auto* target=lookup(calendars,pendingRefresh);
                if(!target||target->visible)pendingRefresh.clear();
            }
            if(!error.empty()){
                status=written?L"Saved · Refresh needed":error;
                if(manual)showError(status);
            }else if(job==Apple||job==Google){
                choices=std::move(found);status=L"Choose calendar";chooseFolder();
            }else status=L"Up to date";
            redraw();
        });
    });
}
void refreshIfDue(){if(GetTickCount64()>=next)sync();}
void load(){
    if(test||!cache::read(calendars,preferred)||calendars.empty())return;
    publish();status=L"Cached";sync();
}
}
