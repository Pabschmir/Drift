#pragma once
namespace agenda::icloud {
namespace dom=winrt::Windows::Data::Xml::Dom;
struct Location {
    Str host=L"caldav.icloud.com",path=L"/";
    Str url()const{return L"https://"+host+path;}
};
Location resolve(const Location& base,Str link){
    auto fail=Error{L"Unexpected calendar address"};
    Location dest=base;
    if(link.starts_with(L"https://")){
        auto slash=link.find(L'/',8);if(slash==Str::npos)throw fail;
        dest.host=lower(link.substr(8,slash-8));link.erase(0,slash);
        if(dest.host.ends_with(L":443"))dest.host.resize(dest.host.size()-4);
        const Str suffix=L"-caldav.icloud.com";
        if(dest.host!=L"caldav.icloud.com"){
            if(!dest.host.ends_with(suffix)||dest.host.front()!=L'p')throw fail;
            auto digits=dest.host.substr(1,dest.host.size()-1-suffix.size());
            if(digits.empty()||digits.size()>4||digits.find_first_not_of(L"0123456789")!=Str::npos)throw fail;
        }
    }
    if(link.empty()||link.size()>1500||link.starts_with(L"//")||link.find(L"..")!=Str::npos||
       link.find_first_of(L"\\?#:@")!=Str::npos||any_of(link.begin(),link.end(),[](wchar_t c){return c<33||c>126;}))throw fail;
    if(link.front()!=L'/')link=base.path.substr(0,base.path.rfind(L'/')+1)+link;
    auto key=lower(link);
    for(auto token:{L"%2e",L"%2f",L"%5c",L"%0a",L"%0d"})if(key.find(token)!=Str::npos)throw fail;
    dest.path=link;return dest;
}

struct Client:Transport{
    Grant* staged=nullptr;
    Reply operator()(PCWSTR verb,const Location& dest,const Str& content,Str extra)const{
        Login account(false,staged);
        auto checked=resolve({},dest.url());
        return request(verb,checked.host,checked.path,content,extra,Str(verb)==L"PUT"?L"text/calendar; charset=utf-8":L"application/xml; charset=utf-8",&account);
    }
};
dom::XmlDocument xml(const Str& data){
    dom::XmlDocument doc;dom::XmlLoadSettings flags;flags.ProhibitDtd(true);flags.ResolveExternals(false);flags.MaxElementDepth(32);
    doc.LoadXml(data,flags);
    if(!doc.SelectSingleNode(L"/*[local-name()='multistatus']"))throw Error{L"Unexpected iCloud response"};
    return doc;
}
template<class Node> Str field(Node node,PCWSTR expr){
    auto item=node.SelectSingleNode(expr);return item?Str(item.InnerText()):Str{};
}
struct Folder {Location location;Str name;bool writable;};
template<class Send> vector<Folder> discover(Send send){
    Location root;
    auto properties=[&](Location target,Str properties,bool list=false){
        auto body=L"<propfind xmlns='DAV:' xmlns:c='urn:ietf:params:xml:ns:caldav'><prop>"+properties+L"</prop></propfind>";
        return xml(send(L"PROPFIND",target,body,list?L"Depth: 1\r\n":L"Depth: 0\r\n").data);
    };
    auto principal=resolve(root,field(properties(root,L"<current-user-principal/>"),L"//*[local-name()='current-user-principal']/*[local-name()='href']"));
    auto home=resolve(principal,field(properties(principal,L"<c:calendar-home-set/>"),L"//*[local-name()='calendar-home-set']/*[local-name()='href']"));
    auto listing=properties(home,L"<resourcetype/><displayname/><current-user-privilege-set/><c:supported-calendar-component-set/>",true);
    vector<Folder> result;
    for(auto row:listing.SelectNodes(L"//*[local-name()='response']")){
        if(!row.SelectSingleNode(L".//*[local-name()='resourcetype']/*[local-name()='calendar']"))continue;
        if(row.SelectSingleNode(L".//*[local-name()='comp']")&&!row.SelectSingleNode(L".//*[local-name()='comp' and @name='VEVENT']"))continue;
        auto name=field(row,L".//*[local-name()='displayname']");
        auto loc=resolve(home,field(row,L"./*[local-name()='href']"));
        if(!loc.path.ends_with(L"/"))loc.path+=L"/";
        auto grants=row.SelectSingleNode(L".//*[local-name()='current-user-privilege-set']");
        bool writable=grants&&grants.SelectSingleNode(L".//*[local-name()='write' or local-name()='all' or local-name()='write-content']");
        if(loc.path.size()>1&&!name.empty()&&result.size()<64)result.push_back({loc,name.substr(0,96),writable});
    }
    if(result.empty())throw Error{L"No Apple calendars available"};
    return result;
}
template<class Send> vector<ui::Event> pull(Send send,Location calendar){
    Str range=L" start='"+windowDay(-31)+L"' end='"+windowDay(183)+L"'";
    Str query=L"<c:calendar-query xmlns:d='DAV:' xmlns:c='urn:ietf:params:xml:ns:caldav'>"
        L"<d:prop><d:getetag/><c:calendar-data><c:expand"+range+L"/></c:calendar-data></d:prop>"
        L"<c:filter><c:comp-filter name='VCALENDAR'><c:comp-filter name='VEVENT'><c:time-range"+
        range+L"/></c:comp-filter></c:comp-filter></c:filter></c:calendar-query>";
    auto doc=xml(send(L"REPORT",calendar,query,L"Depth: 1\r\n").data);
    vector<ui::Event> list;
    for(auto row:doc.SelectNodes(L"//*[local-name()='response']")){
        auto href=resolve(calendar,field(row,L"./*[local-name()='href']"));
        auto data=field(row,L".//*[local-name()='calendar-data']");
        auto tag=field(row,L".//*[local-name()='getetag']");
        if(href.host!=calendar.host||!href.path.starts_with(calendar.path)||data.empty())throw Error{L"Incomplete calendar response"};
        auto events=ui::events(data);
        Str uid;wistringstream lines(data);Str line;
        while(getline(lines,line))if(line.starts_with(L"UID:")){uid=line.substr(4);if(uid.ends_with(L"\r"))uid.pop_back();break;}
        bool recurring=events.size()>1||data.find(L"RECURRENCE-ID")!=Str::npos||data.find(L"RRULE:")!=Str::npos;
        for(auto ev:events){
            ev.uid=uid;
            if(ev.start.size()>8&&!ev.utc)throw Error{L"Calendar returned an unconverted time zone"};
            if(ev.utc){
                SYSTEMTIME t{},converted{};auto& s=ev.start;
                t.wYear=stoi(s.substr(0,4));t.wMonth=stoi(s.substr(4,2));t.wDay=stoi(s.substr(6,2));
                t.wHour=stoi(s.substr(8,2));t.wMinute=stoi(s.substr(10,2));
                if(SystemTimeToTzSpecificLocalTime(nullptr,&t,&converted))s=dateKey(converted,true);
            }
            ev.resource=href.path;if(!recurring&&data.find(L"ATTENDEE")==Str::npos&&data.find(L"ORGANIZER")==Str::npos)ev.tag=tag;
            if(list.size()>=5000)throw Error{L"Too many calendar events"};
            list.push_back(std::move(ev));
        }
    }
    return list;
}
Str summary(const Str& title){
    if(title.empty()||title.size()>180)throw Error{L"Check event title"};
    Str out=L"SUMMARY:";int col=8;
    for(auto c:title){
        if(c<32)throw Error{L"Use a one-line event title"};
        if(col>68&&!(c>=0xdc00&&c<=0xdfff)){out+=L"\r\n ";col=1;}
        if(c==L','||c==L';'||c==L'\\'){out+=L'\\';++col;}
        out+=c;col+=c<128?1:c<2048?2:c>=0xd800&&c<=0xdfff?2:3;
    }
    return out;
}
// Edit only the outer VEVENT. Preserve unknown properties, time zones and nested alarms.
Str renameEvent(Str raw,const Str& title){
    auto unsupported=Error{L"Edit recurring or shared meetings in Apple Calendar"};
    auto cap=lower(raw);
    if(cap.find(L"\nmethod:")!=Str::npos)throw unsupported;
    bool found=false,changed=false;int depth=0;
    SYSTEMTIME now{};GetSystemTime(&now);
    Str out;
    for(size_t pos=0;pos<raw.size();){
        size_t end=raw.find(L'\n',pos);
        while(end!=Str::npos&&end+1<raw.size()&&(raw[end+1]==L' '||raw[end+1]==L'\t'))end=raw.find(L'\n',end+1);
        auto row=raw.substr(pos,end==Str::npos?end:end-pos);
        pos=end==Str::npos?raw.size():end+1;
        if(row.ends_with(L"\r"))row.pop_back();
        auto token=lower(row.substr(0,row.find_first_of(L":;")));
        if(lower(row)==L"begin:vevent"){if(found)throw unsupported;found=true;depth=1;}
        else if(depth&&token==L"begin")++depth;
        else if(depth&&token==L"end")--depth;
        else if(depth==1){
            if(token==L"attendee"||token==L"organizer"||token==L"rrule"||token==L"rdate"||token==L"recurrence-id")throw unsupported;
            if(token==L"summary"){if(changed)throw unsupported;row=summary(title);changed=true;}
            if(token==L"dtstamp"||token==L"last-modified")row=row.substr(0,row.find(L':')+1)+stamp(now);
        }
        out+=row+L"\r\n";
    }
    if(!found||!changed||depth)throw unsupported;
    return out;
}
template<class Send> void saveEvent(Send send,Location calendar,const ui::Event& event,const Str& title){
    if(event.resource.empty()){
        Str uid=guid();
        SYSTEMTIME now{};GetSystemTime(&now);
        auto day=event.start;
        if(day.size()!=8||day.find_first_not_of(L"0123456789")!=Str::npos)throw Error{L"Invalid date"};
        auto raw=L"BEGIN:VCALENDAR\r\nVERSION:2.0\r\nPRODID:-//Drift//Calendar//EN\r\nBEGIN:VEVENT\r\nUID:"+uid+
            L"\r\nDTSTAMP:"+stamp(now)+L"\r\nDTSTART;VALUE=DATE:"+day+L"\r\n"+summary(title)+L"\r\nEND:VEVENT\r\nEND:VCALENDAR\r\n";
        send(L"PUT",resolve(calendar,uid+L".ics"),raw,L"If-None-Match: *\r\n");return;
    }
    if(!strongTag(event.tag)||!event.resource.starts_with(calendar.path))throw Error{L"Event is read-only"};
    auto dest=resolve(calendar,event.resource);
    Str condition=L"If-Match: "+event.tag+L"\r\n";
    auto latest=send(L"GET",dest,L"",condition);
    if(latest.etag!=event.tag||latest.code!=200)throw Error{L"Event changed. Refresh before editing."};
    auto updated=renameEvent(latest.data,title.empty()?L"Check":title);
    if(title.empty())send(L"DELETE",dest,L"",condition);
    else send(L"PUT",dest,updated,condition);
}

}
