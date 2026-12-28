#pragma once
struct FileQuery {
    Str text,extension,drive;
    struct Token{Str word;bool exclude,path,glob;};
    vector<vector<Token>> groups{{}};
    bool filtered=false,paths=false;
    int type=0;
    explicit FileQuery(Str value){
        text=lower(value);
        if(text.size()>=2&&text[0]>=L'a'&&text[0]<=L'z'&&text[1]==L':'){
            drive=text.substr(0,2);text.erase(0,2);
            while(!text.empty()&&(text.front()==L'\\'||text.front()==L'/'||text.front()==L' '))text.erase(0,1);
        }
        Str word;bool quote=false;
        auto add=[&]{
            if(word.empty())return;
            Str s=exchange(word,{});
            if(s.starts_with(L"ext:")){extension=s.substr(4);filtered=true;return;}
            for(auto [prefix,mode]:{pair{L"folder:",1},pair{L"file:",2}})if(s.starts_with(prefix)){
                type=mode;filtered=true;s.erase(0,wcslen(prefix));
            }
            if(s==L"pic:"||s==L"video:"||s==L"audio:"||s==L"doc:"){
                extension=s==L"pic:"?L"jpg;jpeg;png;gif;bmp;webp;heic;avif;tiff;svg":
                    s==L"video:"?L"mp4;mov;mkv;webm;avi;wmv;m4v;mpg;mpeg;ogv":
                    s==L"audio:"?L"mp3;wav;flac;ogg;m4a;aac;opus":L"doc;docx;pdf;xls;xlsx;txt;md;ppt;pptx;csv";
                filtered=true;return;
            }
            bool exclude=s.starts_with(L"!");
            if(exclude)s.erase(0,1);
            if(s.empty())return;
            bool path=s.find(L'\\')!=Str::npos,glob=s.find_first_of(L"*?")!=Str::npos;
            paths|=path;filtered|=exclude||path||glob;
            groups.back().push_back({s,exclude,path,glob});
        };
        for(auto ch:text){
            if(ch==L'"'){quote=!quote;filtered=true;}
            else if(!quote&&(ch==L' '||ch==L'|')){
                add();if(ch==L'|'&&!groups.back().empty()){groups.emplace_back();filtered=true;}
            }else word+=ch;
        }
        add();if(groups.size()>1&&groups.back().empty())groups.pop_back();
    }
    bool matches(const Str& path,const Str& name,bool folder)const{
        if((type==1&&!folder)||(type==2&&folder))return false;
        if(!extension.empty()){
            if(folder)return false;
            auto dot=name.rfind(L'.');if(dot==Str::npos)return false;
            auto ext=lower(name.substr(dot+1));
            bool found=false;
            for(size_t i=0;i<extension.size();){
                auto end=extension.find(L';',i);
                auto e=wstring_view(extension).substr(i,end-i);
                if(e.starts_with(L'.'))e.remove_prefix(1);
                if(e==ext){found=true;break;}
                if(end==Str::npos)break;i=end+1;
            }
            if(!found)return false;
        }
        // Fold each candidate once. StrStrIW's locale comparison dominates
        // large indexes even on single plain ASCII terms.
        thread_local Str folded,full;
        auto fold=[](const Str& s,Str& out){
            out.assign(s);
            for(auto& c:out)if(c>=L'A'&&c<=L'Z')c+=32;else if(c>127)c=towlower(c);
        };
        fold(name,folded);
        if(paths)fold(path,full);
        for(auto& group:groups){
            bool ok=true;
            for(auto& t:group){
                auto& value=t.path?full:folded;
                bool has=t.glob?PathMatchSpecW(value.c_str(),t.word.c_str())!=FALSE:value.find(t.word)!=Str::npos;
                if(has==t.exclude){ok=false;break;}
            }
            if(ok)return true;
        }
        return false;
    }
    int score(const Str& name)const{
        if(!_wcsicmp(name.c_str(),text.c_str()))return 0;
        if(!_wcsnicmp(name.c_str(),text.c_str(),text.size()))return 1;
        if(!groups.front().empty()&&!_wcsnicmp(name.c_str(),groups.front()[0].word.c_str(),groups.front()[0].word.size()))return 2;
        return 3;
    }
};
