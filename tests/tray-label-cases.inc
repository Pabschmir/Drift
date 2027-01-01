#define CHECK(x) do{if(!(x)){printf("FAIL %d %s\n",__LINE__,#x);return 1;}}while(0)
Str example(){
    // Synthetic serialization, no captured provider buffer.
    string bytes="A.resource_hash";
    bytes.push_back(char(0xcf));bytes+="x.spill_threshold";
    bytes.push_back(char(0xb0));bytes+=".user_data_limit";
    bytes.resize(320,'X');
    Str s(160,L' ');
    memcpy(s.data(),bytes.data(),bytes.size());
    return s;
}
vector<TrayItem> replay(const Str& value,Mode test=Normal,bool inOverflow=false,bool duplicateUI=false,Art cached={}){
    mode=test;queries=scans=loads=0;
    auto w=inOverflow?overflow:host;
    buttons={{make_shared<Element>(test==Offscreen?RECT{}:target),value,L"",w,{3,17}}};
    if(duplicateUI)buttons.push_back({buttons.front().element,L"other",L"",w,{3,18}});
    vector<TrayItem> items={{exe,L"Cloudflare WARP",L"old status",L"new",make_shared<int>(7)}};
    items[0].process={44};
#ifndef BEFORE
    items[0].alternateKeys={L"older"};
    items[0].fallbackLogo=cached;
#else
    (void)cached;
#endif
    TrayItem eject;
    mergeLiveTray(items,eject,false,{});
    return items;
}
int main(){
    auto broken=example();
    auto rows=replay(broken);
    CHECK(rows.size()==1);
    auto item=rows[0];
#ifdef BEFORE
    CHECK(item.path.starts_with(L"uia:")&&!item.snapshot);
    CHECK(item.name[0]==broken[0]&&tooltip(item)==compact(broken,47));
    puts("EXPECTED FAIL old code exposed the binary label in tooltip, fallback initial and pin key; missing app logo");
    return 42;
#else
    CHECK(item.path==exe&&item.name==L"Cloudflare WARP"&&tooltip(item)==item.name);
    CHECK(item.snapshot&&*item.snapshot==9&&loads==1&&scans==1);
    CHECK(item.host==host&&item.actionName()==broken&&actionMatches(item,buttons));
    auto changed=buttons;changed[0].name=item.name;
    CHECK(!actionMatches(item,changed));
    changed=buttons;changed[0].runtime[1]++;
    CHECK(!actionMatches(item,changed));
    changed=buttons;changed.push_back(buttons[0]);
    CHECK(!actionMatches(item,changed));
    CHECK(replay(broken,Normal,false,false,item.snapshot)[0].snapshot==item.snapshot&&loads==0);
    CHECK(replay(broken,ByGuid,true)[0].path==exe&&scans==1);
    puts("PASS exact HWND/alternate UID, GUID, negative coordinates, overflow, logo cache, unchanged raw action identity and stale/duplicate rejection");
    for(auto failure:{Missing,Duplicate,Reordered,Reused,Stale,Offscreen,OverBudget,WrongPath}){
        auto out=replay(broken,failure);
        CHECK(out.size()==1&&out[0].unidentified()&&tooltip(out[0])==L"Tray app");
        CHECK(!out[0].snapshot&&out[0].path.find(broken)==Str::npos&&actionMatches(out[0],buttons));
    }
    CHECK(replay(broken,Normal,false,true)[0].unidentified());
    CHECK(replay(broken,Expired).empty());
    puts("PASS ambiguous, absent, moved, stale, recycled, hidden, capped, wrong owner, overlapping UIA and cancelled lookups");
    for(Str text:{L"Cloudflare WARP: Connected",L"日本語の入力方法を切り替える",L"同步已完成，所有檔案皆已更新",L"한국어 알림 영역 상태",
                  L"النسخ الاحتياطي",L"Синхронизация",L"📂 Folder",L"my_resource_hash and app_data_limit",L"Status\r\nLine 2"}){
        auto out=replay(text);
        CHECK(out.size()==1&&tooltip(out[0])==compact(text,47)&&!scans&&!loads);
        CHECK(out[0].rejectedName.empty()&&out[0].actionName()==text&&actionMatches(out[0],buttons));
    }
    CHECK(trayLabel::initial(L"📂 File")==L"📂");
    CHECK(tooltip(replay(Str(45,L'a')+L"📂 here")[0])==Str(45,L'a')+L"…");
    for(auto bad:{Str(1,0xd800),Str(1,0xdfff),Str(1,1),Str(1,0xffff),Str(L"Bad\0label",9)})
        CHECK(tooltip(replay(bad)[0])==L"Cloudflare WARP");
    for(int n=0;n<100;n++){
        CHECK(tooltip(replay(broken)[0])==L"Cloudflare WARP");
        CHECK(tooltip(replay(L"Cloudflare WARP: Connected")[0])==L"Cloudflare WARP: Connected"&&!scans);
    }
    puts("PASS Unicode names, malformed UTF-16, controls, emoji clipping and 100 transitions back to normal status with no normal-label lookup");
    return 0;
#endif
}
