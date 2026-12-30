#pragma once
namespace translation {
using sticky::put;
using sticky::text;
using sticky::Val;
bool validCode(const Str& code){
    return !code.empty()&&code.size()<=12&&code.find_first_not_of(L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-")==Str::npos;
}
// Keep each query within MyMemory's UTF-8 segment limit.
vector<Str> segments(const Str& s){
    vector<Str> parts;
    for(size_t start=0;start<s.size();){
        size_t end=start,split=start,bytes=0;
        while(end<s.size()){
            unsigned c=s[end];
            bool pair=c>=0xd800&&c<=0xdbff&&end+1<s.size();
            bytes+=pair?4:c<128?1:c<2048?2:3;
            if(bytes>500)break;
            end+=pair?2:1;
            if(iswspace(c))split=end;
        }
        if(end<s.size()&&split>start)end=split;
        parts.push_back(s.substr(start,end-start));start=end;
    }
    return parts;
}
pair<Str,Str> translate(const Str& value,Str from,const Str& to,const shared_ptr<atomic<bool>>& cancel={}){
    Str result,detected;
    if(from==L"auto")from=L"autodetect";
    for(auto& part:segments(value)){
        if(cancel&&cancel->load())return {};
        auto start=part.find_first_not_of(L" \r\n\t");
        if(start==Str::npos||from==to){result+=part;continue;}
        auto end=part.find_last_not_of(L" \r\n\t")+1;
        auto q=part.substr(start,end-start);
        auto path=L"/get?q="+encoded(q)+L"&langpair="+from+L"%7C"+to;
        auto response=weatherJson(L"api.mymemory.translated.net",path);
        if(response.GetNamedBoolean(L"quotaFinished",false))throw E_FAIL;
        auto status=response.GetNamedValue(L"responseStatus").Stringify();
        if(status!=L"200"&&status!=L"\"200\"")throw E_FAIL;
        auto data=response.GetNamedObject(L"responseData");
        auto translated=text(data,L"translatedText");
        if(translated.empty())throw E_FAIL;
        result+=part.substr(0,start)+translated+part.substr(end);
        if(from==L"autodetect"){
            auto code=text(data,L"detectedLanguage");
            if(validCode(code))detected=from=code;
        }
    }
    return {result,detected};
}
struct Widget final:sticky::Page{
    Widget():Page(-1){}
    bool running=false,verified=false;
    shared_ptr<atomic<bool>> cancelled;
    void finish() override{if(cancelled)*cancelled=true;queued=nullptr;}
    JObject queued{nullptr};
    void render() override{
        if(!ready)return;
        JObject output;
        wchar_t from[16]=L"auto",to[16]=L"en";
        if(!test){
            GetPrivateProfileStringW(L"Translate",L"From",L"auto",from,16,settings.c_str());
            GetPrivateProfileStringW(L"Translate",L"To",L"en",to,16,settings.c_str());
        }
        put(output,L"from",from);put(output,L"to",to);
        put(output,L"initial",search);search.clear();
        output.SetNamedValue(L"pin",Val::CreateBooleanValue((GetWindowLongPtrW(window,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0));
        send(output);
    }
    void request(JObject input){
        auto from=text(input,L"from"),to=text(input,L"to"),value=text(input,L"value");
        if(!validCode(from)||!validCode(to)||to==L"auto"||value.empty()||value.size()>2000)return;
        auto query=L"sl="+from+L"&tl="+to;
        if(text(input,L"op")==L"web"){
            if(!test)run(L"https://translate.google.com/?"+query+L"&op=translate&text="+encoded(value));
            return;
        }
        if(test&&!GetEnvironmentVariableW(L"DRIFT_CHECK_TRANSLATE",nullptr,0))return;
        if(running){queued=input;return;}
        auto serial=input.GetNamedNumber(L"serial");
        running=true;
        auto weak=weak_ptr<Widget>(static_pointer_cast<Widget>(shared_from_this()));
        cancelled=make_shared<atomic<bool>>(false);
        background([weak,from,to,value,serial,cancel=cancelled]{
            Str translated,language;
            try{
                auto result=translate(value,from,to,cancel);
                translated=result.first;language=result.second;
            }catch(...){}
            post(bar,[weak,serial,translated,language]{
                auto page=weak.lock();if(!page||!page->window||closing)return;
                page->running=false;
                JObject reply;
                reply.SetNamedValue(L"serial",Val::CreateNumberValue(serial));
                put(reply,L"translated",translated);put(reply,L"language",language);page->send(reply);
                if(page->queued){auto next=page->queued;page->queued=nullptr;page->request(next);}
            });
        });
    }
    void message(Str raw) override{
        if(!window||closing)return;
        auto input=JObject::Parse(raw);auto op=text(input,L"op");
        if(op==L"ready"){ready=true;render();return;}
        if(!ready)return;
        if(op==L"close"){sticky::closePage(id);return;}
        if(op==L"pin"){
            bool on=input.GetNamedBoolean(L"on");
            if(SetWindowPos(window,on?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE)&&!test)
                WritePrivateProfileStringW(L"Translate",L"Pinned",on?L"1":L"0",settings.c_str());
        }else if(op==L"languages"&&!test){
            auto from=text(input,L"from"),to=text(input,L"to");
            if(validCode(from)&&validCode(to)){
                WritePrivateProfileStringW(L"Translate",L"From",from.c_str(),settings.c_str());
                WritePrivateProfileStringW(L"Translate",L"To",to.c_str(),settings.c_str());
            }
        }else if(op==L"copy"&&!test){
            auto data=text(input,L"value");JObject reply;
            put(reply,L"info",!data.empty()&&picker::copy(data)?L"Copied":L"Could not copy");send(reply);
        }else if(op==L"cancel")finish();
        else if(op==L"translate"||op==L"web")request(input);
        else if(test&&op==L"verified")verified=true;
    }
};
void open(Str value){
    if(sticky::windows.contains(-1)){
        auto page=sticky::windows.at(-1);
        if(!value.empty()){page->search=value;page->render();}
        if(!test){
            if(IsIconic(page->window))ShowWindow(page->window,SW_RESTORE);
            SetForegroundWindow(page->window);
        }
        return;
    }
    auto page=make_shared<Widget>();sticky::windows[-1]=page;page->search=value;page->start();
}
}
