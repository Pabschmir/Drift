#pragma once
namespace agenda::google {
using Value=winrt::Windows::Data::Json::JsonValue;
Str encode(const Str& value){
    Str out;constexpr auto hex=L"0123456789ABCDEF";
    for(unsigned char b:winrt::to_string(value)){
        if((b>='a'&&b<='z')||(b>='A'&&b<='Z')||(b>='0'&&b<='9')||b=='-'||b=='_'||b=='.'||b=='~')out+=b;
        else{out+=L'%';out+=hex[b>>4];out+=hex[b&15];}
    }
    return out;
}
Str field(const JObject& item,PCWSTR key){return Str(item.GetNamedString(key,L""));}
Str refreshForm(const JObject& data){
    auto id=field(data,L"client_id"),token=field(data,L"refresh_token"),secret=field(data,L"client_secret");
    if(id.empty()||token.empty())throw Error{L"Reconnect Google Calendar."};
    auto body=L"grant_type=refresh_token&client_id="+encode(id)+
        (secret.empty()?Str{}:L"&client_secret="+encode(secret))+L"&refresh_token="+encode(token);
    wipe(token);wipe(secret);return body;
}
struct Client:Transport{
    Str bearer;
    Client(unsigned rev,Str token):Transport{rev},bearer(std::move(token)){
        if(bearer.empty()||bearer.find_first_of(L"\r\n")!=Str::npos)throw Error{L"Google did not return a valid sign-in. Try again."};
    }
    explicit Client(unsigned rev):Transport{rev}{
        Login login(true);auto& r=*login.record;
        if(!r.CredentialBlob||!r.CredentialBlobSize||r.CredentialBlobSize%2)throw Error{L"Reconnect Google Calendar"};
        auto data=JObject::Parse(Str(reinterpret_cast<wchar_t*>(r.CredentialBlob),r.CredentialBlobSize/2));
        Str form=refreshForm(data);
        auto result=request(L"POST",L"oauth2.googleapis.com",L"/token",form,L"",L"application/x-www-form-urlencoded");
        bearer=field(JObject::Parse(result.data),L"access_token");wipe(form);wipe(result.data);
        if(bearer.empty()||bearer.find_first_of(L"\r\n")!=Str::npos)throw Error{L"Reconnect Google Calendar"};
    }
    ~Client(){if(!bearer.empty())SecureZeroMemory(bearer.data(),bearer.size()*sizeof(wchar_t));}
    Reply operator()(PCWSTR method,const Str& path,Str body,Str extra)const{
        return request(method,L"www.googleapis.com",L"/calendar/v3/"+path,body,
            L"Authorization: Bearer "+bearer+L"\r\n"+extra,L"application/json; charset=utf-8");
    }
};
template<class Send,class Each>void pages(const Send& send,Str path,Each handle){
    Str token;
    for(int i=0;i<24;i++){
        auto json=JObject::Parse(send(L"GET",path+(token.empty()?L"":L"&pageToken="+encode(token)),L"",L"").data);
        if(json.HasKey(L"items"))for(auto row:json.GetNamedArray(L"items"))handle(row.GetObject());
        token=field(json,L"nextPageToken");if(token.empty())return;
    }
    throw Error{L"Calendar response too large"};
}
template<class Send>vector<Calendar> discover(const Send& send){
    vector<Calendar> list;
    pages(send,L"users/me/calendarList?maxResults=250&minAccessRole=reader",[&](JObject item){
        auto path=field(item,L"id"),role=field(item,L"accessRole");
        UINT color=0x549DFB;auto bg=field(item,L"backgroundColor");
        if(bg.size()==7&&bg[0]==L'#'&&bg.find_first_not_of(L"0123456789ABCDEFabcdef",1)==Str::npos)color=wcstoul(bg.c_str()+1,nullptr,16);
        if(!path.empty()&&list.size()<64)list.push_back({true,path,field(item,L"summary").substr(0,96),true,
            role==L"owner"||role==L"writer",color});
    });
    if(list.empty())throw Error{L"No Google calendars available"};
    return list;
}
Str iso(Str day){return day.substr(0,4)+L"-"+day.substr(4,2)+L"-"+day.substr(6,2);}
Str bound(int days){auto s=windowDay(days);return iso(s)+L"T"+s.substr(9,2)+L":"+s.substr(11,2)+L":"+s.substr(13,2)+L"Z";}
Str eventsPath(const Calendar& c){return L"calendars/"+encode(c.path)+L"/events";}
bool editable(const JObject& item){
    return !item.HasKey(L"recurringEventId")&&!item.HasKey(L"recurrence")&&!item.HasKey(L"attendees")&&
        !item.GetNamedBoolean(L"attendeesOmitted",false)&&!item.GetNamedBoolean(L"locked",false)&&field(item,L"eventType")==L"default";
}
Str localTime(Str s){
    auto error=Error{L"Invalid Google event time"};
    SYSTEMTIME st{},out{};
    if(swscanf_s(s.c_str(),L"%4hu-%2hu-%2huT%2hu:%2hu:%2hu",&st.wYear,&st.wMonth,&st.wDay,&st.wHour,&st.wMinute,&st.wSecond)!=6)throw error;
    FILETIME file{};if(!SystemTimeToFileTime(&st,&file))throw error;
    if(!s.ends_with(L"Z")){
        auto at=s.find_first_of(L"+-",19);int h=0,m=0;
        if(at==Str::npos||swscanf_s(s.c_str()+at+1,L"%2d:%2d",&h,&m)!=2||h>23||m>59)throw error;
        ULARGE_INTEGER t{};t.LowPart=file.dwLowDateTime;t.HighPart=file.dwHighDateTime;
        t.QuadPart+=(s[at]=='+'?-1:1)*(h*60+m)*600000000LL;file={t.LowPart,t.HighPart};
        if(!FileTimeToSystemTime(&file,&st))throw error;
    }
    if(!SystemTimeToTzSpecificLocalTime(nullptr,&st,&out))throw error;
    return dateKey(out,true);
}
template<class Send>vector<ui::Event> pull(const Send& send,const Calendar& c){
    vector<ui::Event> events;
    pages(send,eventsPath(c)+L"?singleEvents=true&timeZone=UTC&maxResults=1000&timeMin="+encode(bound(-31))+L"&timeMax="+encode(bound(183)),[&](JObject row){
        if(field(row,L"status")==L"cancelled")return;
        auto start=row.GetNamedObject(L"start");
        ui::Event ev;ev.start=field(start,L"date");
        if(ev.start.empty())ev.start=localTime(field(start,L"dateTime"));else erase(ev.start,L'-');
        ev.title=field(row,L"summary").substr(0,180);if(ev.title.empty())ev.title=L"Busy";
        ev.resource=field(row,L"id");ev.uid=field(row,L"iCalUID");
        if(c.writable&&editable(row))ev.tag=field(row,L"etag");
        if(events.size()>=5000)throw Error{L"Too many calendar events"};
        events.push_back(std::move(ev));
    });
    return events;
}
template<class Send>void saveEvent(const Send& send,const Calendar& c,const ui::Event& ev,Str title){
    if(!c.writable)throw Error{L"Calendar is read-only"};
    Str path=eventsPath(c);JObject body;
    body.Insert(L"summary",Value::CreateStringValue(title));
    if(ev.resource.empty()){
        if(title.empty()||ev.start.size()!=8)throw Error{L"Check event details"};
        auto day=iso(ev.start);SYSTEMTIME st{};FILETIME file{};
        if(swscanf_s(day.c_str(),L"%4hu-%2hu-%2hu",&st.wYear,&st.wMonth,&st.wDay)!=3||!SystemTimeToFileTime(&st,&file))throw Error{L"Invalid date"};
        ULARGE_INTEGER t{};t.LowPart=file.dwLowDateTime;t.HighPart=file.dwHighDateTime;
        t.QuadPart+=864000000000ULL;file={t.LowPart,t.HighPart};FileTimeToSystemTime(&file,&st);
        JObject start,end;start.Insert(L"date",Value::CreateStringValue(day));end.Insert(L"date",Value::CreateStringValue(iso(dateKey(st))));
        body.Insert(L"start",start);body.Insert(L"end",end);body.Insert(L"id",Value::CreateStringValue(guid()));
        send(L"POST",path,Str(body.Stringify()),L"");return;
    }
    if(!strongTag(ev.tag)||ev.resource.find_first_not_of(L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=Str::npos)throw Error{L"Read-only event"};
    path+=L"/"+encode(ev.resource);
    auto condition=L"If-Match: "+ev.tag+L"\r\n";
    auto fresh=JObject::Parse(send(L"GET",path,L"",condition).data);
    if(field(fresh,L"etag")!=ev.tag||!editable(fresh))throw Error{L"Event changed. Refresh before editing."};
    if(title.empty())send(L"DELETE",path,L"",condition);
    else send(L"PATCH",path,Str(body.Stringify()),condition);
}
}
