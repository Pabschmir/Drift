// Synthetic provider responses. No browser, personal credential store or external requests.
namespace agenda::fixtures {
void verify(){
    if(!test)throw E_FAIL;
    ofstream log("calendar-check.txt");
    auto expect=[&](bool ok,const char* label){log<<(ok?"PASS ":"FAIL ")<<label<<endl;if(!ok)throw E_FAIL;};
    auto rejects=[](auto fn){try{fn();}catch(const Error&){return true;}return false;};
    namespace auth=google::auth;
    auth::Crypto crypto;
    auto challenge=crypto.challenge(L"dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk");
    expect(challenge==L"E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM"&&crypto.random().size()==43&&crypto.random()!=crypto.random(),"PKCE S256 reference and independent random state");
    Str redirect=L"http://127.0.0.1:43111";
    auto url=auth::authorizeUrl(L"offline",redirect,L"s",challenge);
    expect(url.find(L"code_challenge_method=S256")!=Str::npos&&url.find(L"access_type=offline")!=Str::npos&&url.find(L"code_verifier")==Str::npos,"authorization parameters");
    string host="127.0.0.1:43111";
    auto parse=[&](string query,string target="127.0.0.1:43111"){
        return auth::callback("GET /?"+query+" HTTP/1.1\r\nHost: "+target+"\r\nAccept: */*\r\n\r\n",host,L"s");
    };
    expect(parse("state=s&code=4%2Fabc%2B&scope=email%20openid").code==L"4/abc+"&&parse("error=access_denied&state=s").denied,"code and cancellation");
    for(auto q:{"code=x","state=t&code=x","state=s&code=x&code=y","state=s&code=%00","state=s&code=%GG","state=s&error=x&code=a","state=s&state=s&code=z"})
        expect(rejects([&]{parse(q);}),"reject malformed, duplicate or unrelated response");
    expect(rejects([&]{parse("state=s&code=c","example.invalid");}),"reject non-loopback Host");
    {
        auth::Listener listener;
        auto port=stoi(listener.host.substr(listener.host.find(':')+1));
        auto rev=epoch.load();
        std::thread browser([&]{
            auth::Socket sock{socket(AF_INET,SOCK_STREAM,IPPROTO_TCP)};
            sockaddr_in local{};local.sin_family=AF_INET;local.sin_port=htons(u_short(port));local.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
            if(::connect(sock.s,(sockaddr*)&local,sizeof(local))){++epoch;return;}
            auto r="GET /?state=s&code=fixture HTTP/1.1\r\nHost: "+listener.host+"\r\n\r\n";
            if(send(sock.s,r.c_str(),int(r.size()),0)!=int(r.size()))++epoch;
            DWORD timeout=2500;setsockopt(sock.s,SOL_SOCKET,SO_RCVTIMEO,(const char*)&timeout,sizeof(timeout));
            char reply[512];if(recv(sock.s,reply,sizeof(reply),0)<=0)++epoch;
        });
        Str result;try{result=listener.wait(rev,L"s");}catch(...){}
        browser.join();
        expect(result==L"fixture"&&epoch==rev,"loopback-only disposable browser return");
        expect(rejects([&]{listener.wait(rev+1,L"s");}),"cancelled authorization stops listener");
    }
    Grant grant;
    int calls=0;
    auto exchange=[&](PCWSTR name,PCWSTR path,const Str& data,const Str& headers)->Str{
        if(++calls==1){
            expect(Str(name)==L"oauth2.googleapis.com"&&Str(path)==L"/token"&&data.find(L"code_verifier=fixture")!=Str::npos&&data.find(L"code=4%2Fabc")!=Str::npos&&headers.empty(),"token exchange body");
            return LR"({"access_token":"sample","refresh_token":"synthetic"})";
        }
        expect(Str(name)==L"openidconnect.googleapis.com"&&Str(path)==L"/v1/userinfo"&&headers==L"Authorization: Bearer sample\r\n","account lookup");
        return LR"({"email":"sample@example.invalid","email_verified":true})";
    };
    auth::exchangeCode(exchange,grant,L"offline",redirect,L"fixture",L"4/abc");
    expect(grant.email==L"sample@example.invalid"&&google::refreshForm(JObject::Parse(grant.secret))==L"grant_type=refresh_token&client_id=offline&refresh_token=synthetic","refresh without persisting bearer");
    for(auto data:{LR"({"access_token":"a"})",LR"({"access_token":"a","refresh_token":"b","scope":"email"})"})
        expect(rejects([&]{Grant target;auth::exchangeCode([&](auto&&...){return Str(data);},target,L"offline",redirect,L"fixture",L"4/abc");}),"deny missing refresh token or permissions");
    expect(rejects([&]{validateOwner(true,{L"other@example.invalid",{},true},{},grant);})&&rejects([&]{grant.store(true);}),"protect previous identity and prohibit test writes");
    expect(!appleKey(L"regular-password")&&appleKey(L"abcd-efgh-ijkl-mnop")&&FindResourceW(nullptr,MAKEINTRESOURCEW(506),RT_DIALOG),"iCloud dialog resource and app-specific shape");
    expect(rejects([&]{icloud::resolve({},L"https://example.invalid/");})&&icloud::resolve({},L"https://p39-caldav.icloud.com:443/users/").host==L"p39-caldav.icloud.com","iCloud credential destination allowlist");
    auto calendarsStub=[](PCWSTR,const Str&,Str,Str){return Reply{200,LR"({"items":[{"id":"test","summary":"Test","accessRole":"owner","backgroundColor":"#2358a1"},{"id":"read","summary":"Reader","accessRole":"reader"}]})"};};
    auto list=google::discover(calendarsStub);
    expect(list.size()==2&&list[0].color==0x2358a1&&!list[1].writable&&defaultKey(list,list[1].key())==list[0].key(),"Google discovery, colour, writable default");
    auto read=[](PCWSTR,const Str&,Str,Str){return Reply{200,LR"({"items":[{"start":{"dateTime":"2026-12-31T19:00:00-05:00"},"id":"a","eventType":"default","etag":"\"r1\""},{"start":{"date":"2027-01-01"},"recurringEventId":"series","eventType":"default","id":"b","etag":"\"r2\""},{"status":"cancelled"}]})"};};
    auto rows=google::pull(read,list[0]);
    expect(rows.size()==2&&rows[0].start==google::localTime(L"2027-01-01T00:00:00Z")&&rows[1].start==L"20270101"&&rows[1].tag.empty(),"Google offset, all-day, recurring read-only, cancelled omitted");
    vector<Str> writes;bool conflict=false;
    auto save=[&](PCWSTR method,const Str&,Str body,Str condition){
        if(Str(method)==L"GET")return Reply{200,conflict?LR"({"etag":"\"r2\"","eventType":"default"})":LR"({"etag":"\"r1\"","eventType":"default"})"};
        if(Str(method)==L"POST")expect(body.find(L"2027-01-02")!=Str::npos,"Google exclusive next-day end");
        else expect(condition==L"If-Match: \"r1\"\r\n","Google conditional change");
        writes.push_back(method);return Reply{200};
    };
    google::saveEvent(save,list[0],{L"20270101"},L"Sample");
    google::saveEvent(save,list[0],rows[0],L"Rename");google::saveEvent(save,list[0],rows[0],L"");conflict=true;
    expect(rejects([&]{google::saveEvent(save,list[0],rows[0],L"Edit");})&&rejects([&]{google::saveEvent(save,list[0],rows[1],L"");})&&writes==vector<Str>{L"POST",L"PATCH",L"DELETE"},"Google CRUD and conflict/series rejection");
    for(auto code:{401,403,409,412,429})expect(rejects([&]{checkReply(code,false,false);}),"HTTP error rejection");
    auto folders=icloud::discover([](PCWSTR,const icloud::Location&,const Str& query,Str){
        Str fields=query.find(L"current-user-principal")!=Str::npos?L"<current-user-principal><href>/principal/</href></current-user-principal>":
            query.find(L"calendar-home-set")!=Str::npos?L"<calendar-home-set><href>/personal/</href></calendar-home-set>":
            L"<href>/personal/sample/</href><displayname>Sample</displayname><resourcetype><calendar/></resourcetype><current-user-privilege-set><write/></current-user-privilege-set>";
        return Reply{207,L"<multistatus xmlns='DAV:'><response>"+fields+L"</response></multistatus>"};
    });
    expect(folders.size()==1&&folders[0].writable,"iCloud principal, home and calendar discovery");
    auto loc=folders[0].location;
    Str event=L"BEGIN:VCALENDAR\r\nBEGIN:VEVENT\r\nUID:event\r\nDTSTART:20270101T000000Z\r\nSUMMARY:First\r\nDESCRIPTION:Keep\r\nEND:VEVENT\r\nEND:VCALENDAR\r\n";
    auto dav=[&](PCWSTR,const icloud::Location&,Str,Str){return Reply{207,L"<multistatus xmlns='DAV:'><response><href>/personal/sample/item.ics</href><getetag>\"r1\"</getetag><calendar-data>"+event+L"</calendar-data></response></multistatus>"};};
    auto events=icloud::pull(dav,loc);
    expect(events.size()==1&&events[0].start==rows[0].start&&events[0].tag==L"\"r1\"","CalDAV UTC converted to same instant");
    writes.clear();conflict=false;
    auto edit=[&](PCWSTR method,const icloud::Location&,Str body,Str condition){
        if(Str(method)==L"GET")return Reply{200,event,conflict?L"\"r2\"":L"\"r1\""};
        if(writes.empty())expect(condition==L"If-None-Match: *\r\n"&&body.find(L"DTSTART;VALUE=DATE:20270101")!=Str::npos,"iCloud create without overwrite");
        else expect(condition==L"If-Match: \"r1\"\r\n"&&(body.empty()||body.find(L"DESCRIPTION:Keep")!=Str::npos),"iCloud conditional write preserves properties");
        writes.push_back(method);return Reply{204};
    };
    icloud::saveEvent(edit,loc,{L"20270101"},L"New");icloud::saveEvent(edit,loc,events[0],L"Second");icloud::saveEvent(edit,loc,events[0],L"");
    conflict=true;expect(rejects([&]{icloud::saveEvent(edit,loc,events[0],L"");})&&writes==vector<Str>{L"PUT",L"PUT",L"DELETE"},"CalDAV CRUD and stale deletion rejected");
    event.insert(event.find(L"SUMMARY:"),L"RRULE:FREQ=WEEKLY\r\n");
    expect(icloud::pull(dav,loc)[0].tag.empty()&&rejects([&]{icloud::renameEvent(event,L"bad");}),"CalDAV recurrence read-only");
    event.replace(event.find(L"DTSTART:"),25,L"DTSTART;TZID=Europe/Berlin:20270101T000000\r\n");
    expect(rejects([&]{icloud::pull(dav,loc);}),"unexpanded local date-time fails closed");
    Times stamps{L"",L"2027-01-01  11:15"};List round;Str key;
    list[0].events=rows;list[1].visible=false;
    expect(cache::save(list,list[0].key(),stamps)&&cache::read(round,key)&&key==L"G:test"&&round.size()==2&&!round[1].visible&&lastSync==stamps,"isolated DPAPI settings, events and last sync roundtrip");
    calendars=round;
    calendars.push_back({false,L"https://caldav.icloud.com/sample/",L"Other"});
    preferred=key;accounts[1]={grant.email,{},true};pendingRefresh=key;
    expect(rejects([&]{removeLocalAccount(true,[]{return false;});})&&accounts[1].linked&&
        cache::read(round,key)&&round.size()==3&&key==preferred,"failed login removal restores cache");
    removeLocalAccount(true,[]{return true;});
    expect(calendars.size()==1&&cache::read(round,key)&&round.size()==1&&!round.front().google&&
        !accounts[1].linked&&preferred==round.front().key()&&lastSync[1].empty()&&pendingRefresh.empty(),"disconnect clears one provider and selects the remaining default");
    calendars.clear();preferred.clear();publish();
    lastSync={};
    expect(rejects([&]{Login forbidden(true);}),"no personal vault access");
    for(int i:opt.widgets.order)if(!widgetSymbols[i])throw E_FAIL;
    expect(opt.widgets.order.size()==ui::WidgetCount-1,"all supported widget icon keys");
    expect(design::faces[0]&&design::faces[1],"packaged regular and filled icon fonts loaded");
    vector<Item> windows;
    auto fake=CreateWindowExW(WS_EX_TOOLWINDOW,L"STATIC",L"Review",WS_POPUP,0,0,32,32,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    addDockApp(windows,L"drift:settings",L"drift:settings",fake);addDockApp(windows,L"drift:settings",L"drift:settings",fake);
    expect(fake&&windows.size()==1&&windows.front().windows.size()==1&&!matchesDockWindow(windows.front(),fake),"Settings deduplicates and rejects unrelated HWND");
    DestroyWindow(fake);
}
}