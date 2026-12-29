#pragma once
namespace everyday {
struct FileTools final:sticky::Page {
    explicit FileTools(int key):Page(key){}
    void prepare(Str& html)override{
        auto replace=[&](Str tag,Str value){html.replace(html.find(tag),tag.size(),value);};
        replace(L"/*LIGHT*/",plusui::isLight(false)?L"true":L"false");
        replace(L"/*TYPE*/",id==-4?L"true":L"false");
        if(id==-4){
            auto r=FindResourceW(nullptr,MAKEINTRESOURCEW(131),RT_RCDATA);
            if(r)replace(L"/*LIBRARY*/",utf16(string((char*)LockResource(LoadResource(nullptr,r)),SizeofResource(nullptr,r))));
        }
    }
    Str pendingPath;
    void importFile(Str path){
        if(!ready){pendingPath=std::move(path);return;}
        background([weak=weak_from_this(),to=bar,path]{
            auto bytes=localBytes(path,16*1024*1024);DWORD n=0;
            constexpr DWORD flags=CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF;
            if(!bytes.empty())CryptBinaryToStringW((BYTE*)bytes.data(),DWORD(bytes.size()),flags,nullptr,&n);
            Str b64(n,0);
            if(n&&CryptBinaryToStringW((BYTE*)bytes.data(),DWORD(bytes.size()),flags,b64.data(),&n))b64.resize(n);
            post(to,[weak,path,data=std::move(b64)]{
                if(auto page=weak.lock()){
                    if(data.empty()){utility::tell(L"Use Choose files for items over 16 MB. Check that the file is available locally.");return;}
                    JObject out;sticky::put(out,L"name",PathFindFileNameW(path.c_str()));sticky::put(out,L"data",data);page->send(out);
                }
            });
        });
    }
    void render()override{}
    void message(Str raw)override{
        auto op=sticky::text(JObject::Parse(raw),L"op");
        if(op==L"ready"){ready=true;present();if(!pendingPath.empty())importFile(exchange(pendingPath,Str{}));}
        else if(test)search=op;
    }
};
void open(bool pdf){
    hidePanel();int key=pdf?-4:-3;
    if(auto it=sticky::windows.find(key);it!=sticky::windows.end()){
        HWND w=it->second->window;if(w){ShowWindow(w,SW_RESTORE);SetForegroundWindow(w);}return;
    }
    auto page=make_shared<FileTools>(key);sticky::windows[key]=page;page->start();
}
void remind(Str label,Str due){
    sticky::load();
    JObject n;auto stamp=sticky::now();
    sticky::put(n,L"created",stamp);sticky::put(n,L"updated",stamp);
    sticky::put(n,L"plain",label);sticky::put(n,L"title",label);sticky::put(n,L"due",due);
    if(!sticky::store(sticky::nextId++,n)){utility::tell(L"Could not save this reminder.");return;}
    sticky::indexDates();sticky::refreshList();hidePanel();utility::tell(L"Reminder saved in Quick Notes and Calendar.");
}
}
