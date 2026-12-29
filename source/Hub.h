#pragma once
namespace hub {
struct Row {Str title,detail;function<void()> go,more;Str file;Art thumb;wchar_t symbol=0;int swatch=-1;HWND window=nullptr;};
vector<Row> rows;
bool active=false,previewing=false;
Art image;
bool grid=false,clipboardView=false,tiles=false;
const vector<Str> categories{L"All",L"Pictures",L"Text",L"Files",L"Links",L"Kept"};
int category=0;
Str clipQuery;
int listTop(){return clipboardView?122:82;}
int clipWidth(){return width()>=590?width()*3/5:width();}
map<int,HTHUMBNAIL> thumbs;
void clearTiles(){for(auto [i,t]:thumbs)DwmUnregisterThumbnail(t);thumbs.clear();}
int columns(){return width()>=630?3:2;}
int limit(){if(tiles)return max(1,(bodyHeight()-150)/132)*columns();if(grid)return max(1,(bodyHeight()-174)/44)*columns();return max(1,(bodyHeight()-listTop()-66)/54);}
struct PreviewOrigin{
    vector<Row> entries;
    int index,offset;
    bool wasActive,wasGrid,wasClipboard;
};
optional<PreviewOrigin> origin;
void reset(){
    origin.reset();
    clearTiles();tiles=clipboardView=grid=active=previewing=false;rows.clear();image.reset();
}
void begin(){
    reset();active=true;cancelFiles();results.clear();picks.clear();answer.clear();destination.clear();
    historyOpen=keyboardFocus=false;scroll=selected=0;over=-1;caret=true;
}
void set(Str s){query=s;querySelected=false;filter();drawPanel();}
void add(Str name,Str detail,function<void()> go={},function<void()> more={},Str path={}){
    rows.push_back({compact(name,160),compact(detail,200),go,more,path});
}
// Store canonical names only. Arguments may contain clipboard text or paths.
vector<Str> starred,used;
void saveStars(){
    if(test)return;
    Str list;for(auto& s:starred)list+=s+L"|";
    WritePrivateProfileStringW(L"Launcher",L"Stars",list.c_str(),settings.c_str());
}
void loadStars(){
    static bool loaded=false;if(test||loaded)return;loaded=true;
    wchar_t buf[2048]{};GetPrivateProfileStringW(L"Launcher",L"Stars",L"",buf,2048,settings.c_str());
    wchar_t past[1024]{};GetPrivateProfileStringW(L"Launcher",L"RecentCommands",L"",past,1024,settings.c_str());
    wistringstream history(past);Str entry;
    while(getline(history,entry,L'|'))if(!entry.empty())used.push_back(entry);
    wistringstream input(buf);Str s;
    while(getline(input,s,L'|'))if(!s.empty())starred.push_back(s);
}
bool star(const Str& title){return find(starred.begin(),starred.end(),title)!=starred.end();}
void execute(int i,bool menu=false){
    if(i<0||i>=int(rows.size()))return;
    if(grid&&menu&&rows[i].title.starts_with(L">")){
        auto title=rows[i].title;
        if(!erase(starred,title))starred.push_back(title);
        saveStars();set(query);return;
    }
    if(!test&&!grid&&!menu&&query.starts_with(L">")&&rows[i].go){
        auto command=lower(query.substr(0,query.find(L' ')));
        if(command.size()>1){
            loadStars();erase(used,command);used.insert(used.begin(),command);if(used.size()>8)used.pop_back();
            Str list;for(auto& item:used)list+=item+L"|";
            WritePrivateProfileStringW(L"Launcher",L"RecentCommands",list.c_str(),settings.c_str());
        }
    }
    auto f=menu?rows[i].more:rows[i].go;
    if(f&&!test)f();
}
void move(int delta){
    selected=clamp(selected+delta,0,max(0,int(rows.size())-1));keyboardFocus=true;over=-1;
    scroll=(grid||tiles)?selected/limit()*limit():clamp(scroll,max(0,selected-limit()+1),selected);drawPanel();
}
int hitRow(int x,int y){
    if(tiles){
        if(y<82||x<16||x>=width()-16)return -1;
        int col=(x-16)/((width()-32)/columns()),i=(y-82)/132*columns()+col;
        return col<columns()&&i<limit()&&scroll+i<int(rows.size())?scroll+i:-1;
    }
    if(grid){
        if(y<82||x<16||x>=width()-16)return -1;
        int cell=(width()-32)/columns(),col=(x-16)/cell,i=(y-82)/44*columns()+col;
        return col<columns()&&i<limit()&&scroll+i<int(rows.size())?scroll+i:-1;
    }
    int i=(y-listTop())/54;
    return x>=18&&x<(clipboardView?clipWidth():width())-18&&y>=listTop()&&i<limit()&&scroll+i<int(rows.size())?scroll+i:-1;
}
void paintTiles(Paint& p){
    int cell=(width()-32)/columns();
    for(auto it=thumbs.begin();it!=thumbs.end();){
        if(it->first<scroll||it->first>=scroll+limit()){DwmUnregisterThumbnail(it->second);it=thumbs.erase(it);}
        else ++it;
    }
    for(int i=scroll;i<int(rows.size())&&i<scroll+limit();i++){
        auto& row=rows[i];int x=16+(i-scroll)%columns()*cell,y=82+(i-scroll)/columns()*132;
        bool hot=i==over||i==selected;
        p.box(x+2,y,cell-5,126,13,hot?accent:white,hot?.23f:.07f);
        p.text(to_wstring(i+1),x+8,y+4,22,24,12,hot?accent:dim,true,true);
        p.text(compact(row.title,max(8,(cell-63)/7)),x+32,y+4,cell-60,24,12,white,false,true);
        if(row.window)p.glyph(0xe711,x+cell-19,y+16,11,dim);
        p.glyph(row.window?0xe737:0xe71d,x+cell/2,y+68,25,dim);
        p.text(row.detail,x+10,y+88,cell-20,22,11,dim,true);
        if(!row.window||test)continue;
        HTHUMBNAIL t=nullptr;
        if(thumbs.contains(i))t=thumbs.at(i);
        else if(SUCCEEDED(DwmRegisterThumbnail(pop,row.window,&t)))thumbs.emplace(i,t);
        SIZE size{};if(!t||FAILED(DwmQueryThumbnailSourceSize(t,&size))||size.cx<=0||size.cy<=0)continue;
        float scale=min((cell-20.f)/size.cx,87.f/size.cy);
        float w=size.cx*scale,h=size.cy*scale,cx=x+cell*.5f,cy=header+y+75;
        DWM_THUMBNAIL_PROPERTIES d{};d.dwFlags=DWM_TNP_VISIBLE|DWM_TNP_RECTDESTINATION;d.fVisible=TRUE;
        d.rcDestination={px(cx-w/2),px(cy-h/2),px(cx+w/2),px(cy+h/2)};
        DwmUpdateThumbnailProperties(t,&d);
    }
    p.text(L"Type to filter    ·    Tab to cycle    ·    Enter to switch",20,bodyHeight()-63,width()-40,21,12,dim,true);
}
void paint(Paint& p){
    if(tiles){paintTiles(p);return;}
    int w=width();
    if(grid){
        int cell=(w-32)/columns();
        for(int i=scroll;i<int(rows.size())&&i<scroll+limit();i++){
            int x=16+(i-scroll)%columns()*cell,y=82+(i-scroll)/columns()*44;
            bool hot=i==over||(keyboardFocus&&i==selected);
            p.box(x+2,y,cell-4,40,10,hot?accent:white,hot?.21f:.055f);
            p.text(compact((star(rows[i].title)?Str(L"★ "):Str{})+rows[i].title,(cell-22)/7),x+10,y+1,cell-21,20,12,hot?accent:white,false,true);
            p.text(compact(rows[i].detail,(cell-22)/6),x+10,y+19,cell-21,18,11,dim);
        }
        int y=bodyHeight()-90;
        p.text(to_wstring(scroll/limit()+1)+L" / "+to_wstring((rows.size()+limit()-1)/limit())+(w>=460?L"    ·    >help filter    ·    Right-click to pin":L"    ·    Right-click to pin"),48,y,w-96,32,12,dim,true);
        p.glyph(0xe76b,32,y+16,13,scroll?white:dim);
        p.glyph(0xe76c,w-32,y+16,13,scroll+limit()<int(rows.size())?white:dim);
        return;
    }
    if(clipboardView){
        int cell=(w-36)/int(categories.size());
        for(int i=0;i<int(categories.size());i++){
            p.box(18+cell*i,78,cell-3,32,11,i==category?accent:white,i==category?.20f:.055f);
            p.text(categories[i],18+cell*i,78,cell-3,32,12,i==category?accent:white,true,true);
        }
        int j=over>=0?over:selected;
        if(w!=clipWidth()&&j>=0&&j<int(rows.size())){
            int x=clipWidth(),cw=w-x-18,ch=bodyHeight()-192;
            p.box(x,122,cw,ch,15,white,.063f);
            auto& r=rows[j];
            if(r.thumb)paintThumbnail(p,r.thumb,x+cw/2,122+ch/2-16,min(cw-16,ch-48));
            else{
                p.glyph(r.symbol?r.symbol:0xE8C8,x+cw/2,159,23,accent);
                int chars=max(12,(cw-30)/8);
                for(int k=0;k<(ch-104)/21&&k*chars<int(r.title.size());k++)
                    p.text(r.title.substr(k*chars,chars),x+14,185+k*21,cw-28,21,13);
            }
            p.text(L"Enter to copy",x,122+ch-36,cw,28,12,accent,true,true);
        }
        w=clipWidth();
    }
    for(int i=scroll;i<int(rows.size())&&i<scroll+limit();++i){
        int y=listTop()+54*(i-scroll);auto& r=rows[i];
        bool hover=over==i||(keyboardFocus&&selected==i);
        if(hover)p.box(18,y,w-36,51,11,white,.09f);
        if(r.thumb)paintThumbnail(p,r.thumb,44,y+25,40);
        else if(r.swatch>=0)p.box(33,y+14,22,22,7,UINT(r.swatch));
        else if(r.symbol)p.glyph(r.symbol,44,y+25,17,accent);
        else p.glyph(r.file.empty()?0xE974:0xE8A5,44,y+25,17,dim);
        p.text(r.title,68,y+3,w-128,24,15,white);
        p.text(r.detail,68,y+26,w-128,21,12,dim);
        if(r.more&&hover)p.glyph(0xE712,w-43,y+25,16,white);
    }
    if(image)paintThumbnail(p,image,w/2,145+(bodyHeight()-218)/2,min(w-50,bodyHeight()-218));
}
void beginPreview(){
    origin.emplace(PreviewOrigin{std::move(rows),selected,scroll,active,grid,clipboardView});clipboardView=false;
    ++revision;looking=false;workers=0;
    if(!test)KillTimer(pop,88);
    rows.clear();image.reset();active=previewing=true;grid=false;
    historyOpen=keyboardFocus=false;scroll=selected=0;over=-1;
}
void endPreview(){
    if(!origin){filter();drawPanel();return;}
    ++revision;previewing=false;image.reset();
    rows=std::move(origin->entries);selected=origin->index;scroll=origin->offset;
    active=origin->wasActive;grid=origin->wasGrid;clipboardView=origin->wasClipboard;origin.reset();
    keyboardFocus=true;over=-1;
    for(auto& f:files)if(!f.preview)f.requested=false;
    if(!active)loadIcons();
    drawPanel();
}
void preview(Str path){
    if(!resultsView::videoMime(path).empty()){resultsView::open(path);return;}
    beginPreview();
    add(fs::path(path).filename().wstring(),L"Loading preview…",[path]{revealPath(path);});
    drawPanel();
    background([path,id=revision.load(),to=bar]{
        auto art=thumbnail(path,800);vector<Str> lines;
        Str ext=lower(fs::path(path).extension().wstring());
        if(!art&&(ext==L".txt"||ext==L".md"||ext==L".log"||ext==L".csv"||ext==L".json")&&
           !(GetFileAttributesW(path.c_str())&(FILE_ATTRIBUTE_OFFLINE|FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS))){
            ifstream f(fs::path(path),ios::binary);string bytes(8192,0);f.read(bytes.data(),bytes.size());bytes.resize(f.gcount());
            wistringstream input(utf16(bytes));Str line;while(lines.size()<60&&getline(input,line))lines.push_back(line);
        }
        post(to,[=]{
            if(!previewing||revision.load()!=id||rows.empty())return;
            image=art;rows[0].detail=art||!lines.empty()?L"Backspace or Esc to return  ·  Enter to locate":L"No Windows preview available  ·  Enter to locate";
            for(auto& line:lines)add(line,L"");drawPanel();
        });
    });
}
void fileRow(Str path,bool stored){
    add(fs::path(path).filename().wstring(),path,[path]{revealPath(path);},[=]{
        int c=choose({L"Show in Explorer",stored?L"Remove from stash":L"Add to stash",L"Copy path",L"Quick Look"},L"");
        if(c==0)revealPath(path);
        if(c==1){plusui::toggleStash(path);set(query);}
        if(c==2)picker::copy(path);
        if(c==3)preview(path);
    },path);
}
void click(int x,int y){
    if(grid&&y>=bodyHeight()-90){
        if(x<=56&&scroll)move(scroll-limit()-selected);
        if(x>=width()-56&&scroll+limit()<int(rows.size()))move(scroll+limit()-selected);
        return;
    }
    if(clipboardView&&y>=78&&y<110&&x>=18){
        int c=(x-18)/((width()-36)/int(categories.size()));
        if(c<int(categories.size()))set(L"~"+lower(categories[c])+L" "+clipQuery);return;
    }
    int i=hitRow(x,y);if(i<0)return;
    if(tiles){
        int cell=(width()-32)/columns();
        if((x-16)%cell>cell-34&&(y-82)%132<32&&rows[i].window)PostMessageW(rows[i].window,WM_CLOSE,0,0);
        else execute(i);return;
    }
    if(x>(clipboardView?clipWidth():width())-66&&rows[i].more){execute(i,true);return;}
    auto path=rows[i].file;
    if(!path.empty()){
        POINT pt{};GetCursorPos(&pt);ScreenToClient(pop,&pt);
        if(DragDetect(pop,pt)){
            Ptr<IShellItem> item;Ptr<IDataObject> data;DWORD effect=0;
            if(SUCCEEDED(SHCreateItemFromParsingName(path.c_str(),nullptr,IID_PPV_ARGS(&item)))&&
               SUCCEEDED(item->BindToHandler(nullptr,BHID_DataObject,IID_PPV_ARGS(&data))))
                SHDoDragDrop(pop,data.Get(),nullptr,DROPEFFECT_COPY,&effect);
            return;
        }
    }
    execute(i);
}
namespace transfer=winrt::Windows::ApplicationModel::DataTransfer;
using Clip=transfer::ClipboardHistoryItem;
vector<Str> favorites;
Art clipImage(const transfer::DataPackageView& view){
    try{
        auto ref=view.GetBitmapAsync().get();
        auto stream=ref.OpenReadAsync().get();if(!stream.Size()||stream.Size()>24*1024*1024)return {};
        auto decoder=winrt::Windows::Graphics::Imaging::BitmapDecoder::CreateAsync(stream).get();
        auto w=decoder.PixelWidth(),h=decoder.PixelHeight();
        if(!w||!h||uint64_t(w)*h>32000000)return {};
        using namespace winrt::Windows::Graphics::Imaging;
        BitmapTransform t;t.ScaledWidth(max(1u,w*420/max(w,h)));t.ScaledHeight(max(1u,h*420/max(w,h)));
        auto buf=decoder.GetPixelDataAsync(BitmapPixelFormat::Bgra8,BitmapAlphaMode::Premultiplied,t,
            ExifOrientationMode::IgnoreExifOrientation,ColorManagementMode::DoNotColorManage).get().DetachPixelData();
        auto art=make_shared<Pixels>();art->w=t.ScaledWidth();art->h=t.ScaledHeight();
        art->data.assign(buf.begin(),buf.end());return art;
    }catch(...){return {};}
}
void emojis(Str arg){
    static vector<array<Str,3>> entries;
    if(entries.empty()){
        auto r=FindResourceW(nullptr,MAKEINTRESOURCEW(116),RT_RCDATA);
        if(!r)return;
        auto raw=(char*)LockResource(LoadResource(nullptr,r));
        wistringstream in(utf16(string(raw,SizeofResource(nullptr,r))));
        Str line;
        while(getline(in,line)){
            auto i=line.find(L'\t'),j=line.rfind(L'\t');
            if(i<j)entries.push_back({line.substr(0,i),line.substr(i+1,j-i-1),lower(line.substr(i+1))});
        }
    }
    for(auto& [symbol,name,keywords]:entries){
        if(!arg.empty()&&keywords.find(arg)==Str::npos&&symbol!=arg)continue;
        add(symbol+L"    "+name,L"Copy to clipboard",[s=symbol]{if(picker::copy(s))hidePanel();});
    }
    if(rows.empty())add(L"No matches",L"Try >emoji heart");
}
void clips(Str match){
    clipboardView=true;category=0;
    for(int i=0;i<int(categories.size());i++){
        auto prefix=lower(categories[i]);
        if(match==prefix||match.starts_with(prefix+L" ")){category=i;match.erase(0,prefix.size()+1);break;}
    }
    clipQuery=match;
    add(L"Clipboard history",L"Reading Windows history…");
    if(test)return;
    background([match,filterBy=category,id=revision.load(),to=bar]{
        vector<tuple<Str,Clip,Art,int>> entries;
        try{
            auto result=transfer::Clipboard::GetHistoryItemsAsync().get();
            for(auto item:result.Items()){
                if(revision.load()!=id)return;
                auto view=item.Content();Str name;Art thumb;int type=2;
                if(view.Contains(transfer::StandardDataFormats::StorageItems())){
                    auto data=view.GetStorageItemsAsync().get();if(!data.Size())continue;
                    name=data.GetAt(0).Name().c_str();type=3;if(data.Size()>1)name+=L" +"+to_wstring(data.Size()-1);
                }else
                if(view.Contains(transfer::StandardDataFormats::Text()))name=view.GetTextAsync().get().c_str();
                else if(view.Contains(transfer::StandardDataFormats::Bitmap())){name=L"Image";type=1;thumb=clipImage(view);}
                else continue;
                auto folded=lower(name);if(type==2&&(folded.starts_with(L"https://")||folded.starts_with(L"http://")))type=4;
                if((filterBy==0||filterBy==5||filterBy==type)&&folded.find(match)!=Str::npos)entries.emplace_back(name,item,thumb,type);
            }
        }catch(...){}
        post(to,[=]{
            if(!active||revision.load()!=id)return;
            rows.clear();
            favorites.clear();
            for(auto& [name,item,thumb,type]:entries){
                Str key=item.Id().c_str();
                if(GetPrivateProfileIntW(L"ClipFavorites",key.c_str(),0,settings.c_str()))favorites.push_back(key);
            }
            for(bool pinned:{true,false})for(auto& [name,item,thumb,type]:entries){
                Str key=item.Id().c_str();
                if(filterBy==5&&!pinned)continue;
                if((find(favorites.begin(),favorites.end(),key)!=favorites.end())!=pinned)continue;
                auto copy=[item]{try{transfer::Clipboard::SetHistoryItemAsContent(item);hidePanel();}catch(...){utility::tell(L"Clipboard entry unavailable.");}};
                add(name,(pinned?L"★ Kept · ":L"")+categories[type]+L" · Copy",copy,[=]{
                    int c=choose({L"Copy",pinned?L"Remove favorite":L"Add favorite",thumb?L"Preview image":L"Copy as plain text",L"Delete from Windows history"},L"");
                    if(c==0)copy();
                    if(c==1){WritePrivateProfileStringW(L"ClipFavorites",key.c_str(),pinned?nullptr:L"1",settings.c_str());set(query);}
                    if(c==2&&thumb){beginPreview();image=thumb;add(L"Image",L"Enter to copy  ·  Backspace or Esc to return",copy);drawPanel();return;}
                    if(c==2&&item.Content().Contains(transfer::StandardDataFormats::Text())){picker::copy(name);hidePanel();}
                    if(c==3){transfer::Clipboard::DeleteItemFromHistory(item);set(query);}
                });
                rows.back().thumb=thumb;rows.back().symbol=type==4?0xE71B:type==3?0xE8A5:0xE8C8;
            }
            add(L"Windows clipboard settings",L"Enable or manage clipboard history",[]{run(L"ms-settings:clipboard");});drawPanel();
        });
    });
}

int duration(Str s){
    wchar_t* end=nullptr;long n=wcstol(s.c_str(),&end,10);
    if(n<1||n>86400)return 0;
    Str unit=end;int factor=unit==L"s"?1:unit==L"m"?60:unit==L"h"?3600:0;
    return factor&&n<=86400/factor?n*factor:0;
}
void weather(Str city){
    rows.clear();add(city,L"Checking Open-Meteo…");drawPanel();
    background([city,id=revision.load(),to=bar]{
        Str value=L"Could not get weather. Check the city and connection.";
        try{
            auto g=weatherJson(L"geocoding-api.open-meteo.com",L"/v1/search?count=1&name="+encoded(city)).GetNamedArray(L"results").GetObjectAt(0);
            auto now=weatherJson(L"api.open-meteo.com",L"/v1/forecast?latitude="+to_wstring(g.GetNamedNumber(L"latitude"))+L"&longitude="+to_wstring(g.GetNamedNumber(L"longitude"))+L"&current=temperature_2m,relative_humidity_2m").GetNamedObject(L"current");
            value=Str(g.GetNamedString(L"country_code",L"").c_str())+L"    "+to_wstring(lround(now.GetNamedNumber(L"temperature_2m")))+L" °C    "+to_wstring(lround(now.GetNamedNumber(L"relative_humidity_2m")))+L"% humidity";
        }catch(...){}
        post(to,[=]{if(active&&revision.load()==id){rows.clear();add(city,value,[=]{picker::copy(value);});drawPanel();}});
    });
}
Str world(Str q){
    int hour=0,n=0;wchar_t half=0;
    if(swscanf(q.c_str(),L"%d%lcm %n",&hour,&half,&n)<2||!n||hour<1||hour>12||(half!=L'a'&&half!=L'p'))return {};
    static map<Str,Str> zones={{L"london",L"GMT"},{L"tokyo",L"Tokyo"},{L"new york",L"Eastern"},{L"los angeles",L"Pacific"},{L"jakarta",L"SE Asia"},{L"paris",L"Romance"},{L"sydney",L"AUS Eastern"},{L"singapore",L"Singapore"}};
    auto z=zones.find(q.substr(n));if(z==zones.end())return {};
    DYNAMIC_TIME_ZONE_INFORMATION zone{};
    for(DWORD i=0;EnumDynamicTimeZoneInformation(i,&zone)==ERROR_SUCCESS;i++){
        if(z->second+L" Standard Time"!=zone.TimeZoneKeyName)continue;
        SYSTEMTIME utc{},there{},local{};GetSystemTime(&utc);
        if(!SystemTimeToTzSpecificLocalTimeEx(&zone,&utc,&there))break;
        there.wHour=hour%12+(half==L'p'?12:0);there.wMinute=there.wSecond=0;
        if(!TzSpecificLocalTimeToSystemTimeEx(&zone,&there,&utc)||!SystemTimeToTzSpecificLocalTimeEx(nullptr,&utc,&local))break;
        wchar_t buf[64]{};swprintf(buf,64,L"%02d:%02d  ·  %04d-%02d-%02d",local.wHour,local.wMinute,local.wYear,local.wMonth,local.wDay);return buf;
    }
    return {};
}
#include "LauncherCommands.h"
bool route(){
    reset();if(query.empty())return false;
    Str q=lower(query);
    if(q==L">prefixes"){
        begin();grid=true;
        for(auto [symbol,label]:vector<pair<Str,Str>>{{L">",L"Terminal · > ipconfig"},{L"?",L"Search the web"},{L"/",L"Find files & folders"},{L"=",L"Calculate or convert"},{L"@",L"Apps & windows"},{L"#",L"System settings / hex"},{L":",L"Drift controls"},{L"!",L"Windows settings"},{L"~",L"Clipboard history"},{L"https://",L"Open a website"}})
            add(symbol,label,[symbol]{set(symbol);});
        return true;
    }
    if(desk::routeCustom(query))return true;
    if(q.front()==L'#'&&(q.size()!=7||q.find_first_not_of(L"0123456789abcdef",1)!=Str::npos))q[0]=L'!';
    if(q.front()==L'!'||q.front()==L'@')q.erase(1,q.find_first_not_of(L' ',1)-1);
    if(q.front()==L'@'){
        begin();auto key=q.substr(1);
        for(auto& item:items)for(auto w:item.windows){
            wchar_t title[512]{};GetWindowTextW(w,title,512);
            if(desk::fuzzy(lower(item.name+L" "+title),key)){
                add(*title?Str(title):item.name,item.name,[w]{hidePanel();if(IsWindow(w))focusDockWindow(w);});rows.back().window=w;
            }
        }
        tiles=true;
        auto order=[](HWND w){return find(::recentWindows.begin(),::recentWindows.end(),w);};
        stable_sort(rows.begin(),rows.end(),[&](auto& a,auto& b){return order(a.window)<order(b.window);});
        if(!key.empty())for(auto& a:apps)if(!a.folder&&a.item&&desk::fuzzy(a.folded,key)){
            add(a.name,L"Application",[app=a]{hidePanel();SHELLEXECUTEINFOW info{sizeof(info)};
                info.fMask=SEE_MASK_IDLIST;info.lpIDList=app.item.get();info.nShow=SW_SHOWNORMAL;
                if(ShellExecuteExW(&info))recordLaunch(app);
            });rows.back().thumb=a.image;
        }
        if(rows.empty())add(L"No matching windows",L"Try an app name or window title");
        return true;
    }
    if(q.front()==L'!'){
        begin();
        for(auto [key,label]:vector<pair<Str,Str>>{{L"display",L"Display"},{L"sound",L"Sound"},{L"bluetooth",L"Bluetooth"},{L"network-wifi",L"Wi-Fi"},{L"notifications",L"Notifications"},{L"appsfeatures",L"Installed apps"},{L"personalization",L"Personalization"},{L"windowsupdate",L"Windows Update"},{L"powersleep",L"Power and sleep"}})
            if(lower(label+L" "+key).find(q.substr(1))!=Str::npos)add(label,L"Windows settings",[key]{hidePanel();run(L"ms-settings:"+key);});
        if(rows.empty())add(L"Open Windows Settings",L"No matching section",[]{hidePanel();run(L"ms-settings:");});
        return true;
    }
    if(q.front()==L':'){begin();emojis(q.substr(1));return true;}
    if(q.front()==L'~'){begin();clips(q.substr(1));return true;}
    if(q.front()==L'#'&&(q.size()!=7||q.find_first_not_of(L"0123456789abcdef",1)!=Str::npos)){
        begin();add(L"Enter six hexadecimal digits",L"Try #77bb88",[ ]{set(L"#77bb88");});return true;
    }
    if(q==L">profile"||q.starts_with(L">profile ")){
        begin();auto key=q.size()>9?q.substr(9):Str{};
        for(int i=0;i<int(appearance::profileNames.size());++i){
            auto name=appearance::profileNames[i];
            if(lower(name).starts_with(key))add(name,i==appearance::current?L"Current desktop":L"Switch desktop profile",[i]{hidePanel();appearance::switchProfile(i);});
        }
        if(rows.empty())add(L"No matching profiles",L"Show profiles",[]{set(L">profile");});
        return true;
    }
    bool explicitCommand=q.front()==L'>';
    if(explicitCommand){q.erase(0,1);q.erase(0,q.find_first_not_of(L' '));}
    auto pos=q.find(L' ');Str cmd=q.substr(0,pos),arg=pos==Str::npos?L"":q.substr(pos+1);
    if(explicitCommand&&extraCommands(q))return true;
    bool help=explicitCommand&&(q.empty()||cmd==L"help");
    if(help){loadStars();begin();grid=true;q=arg;pos=Str::npos;}
    if(explicitCommand&&(q.empty()||pos==Str::npos)){
        for(auto& entry:commands)if(Str(entry.name).starts_with(q)||(help&&lower(entry.description).find(q)!=Str::npos)){
            if(!active)begin();
            add(L">"+Str(entry.example),entry.description,[s=Str(entry.example)]{set(L">"+s);});
        }
        for(Str s:{L"terminal",L"prefixes",L"profile",L"everything",L"qr",L"emoji",L"keepawake",L"lyrics",L"island",L"timer 10m",L"shutdown 30m",L"cancel",L"gamemode",L"note",L"notes",L"converter",L"calendar",L"player",L"weather",L"crosshair",L"xhair",L"screenshot",L"ocr",L"translate",L"power",L"clip",L"stash",L"recent",L"undo",L"wifi",L"bluetooth",L"audio",L"pin screenshot",L"uninstall",L"weather Tokyo",L"translate hello to Japanese",L"speedtest",L"kill discord",L"spotify 30%",L"10pm London"}){
            if(help?lower(s).find(q)==Str::npos:(!lower(s).starts_with(q)||q==lower(s)||q==L"translate"||q==L"weather"||q==L"note"))continue;
            if(!active)begin();
            add(help?L">"+s:s,L"Edit command",[s]{set(L">"+s);});
        }
        if(help){
            auto rank=[](const Str& title){
                if(star(title))return -1;
                return int(find(used.begin(),used.end(),title.substr(0,title.find(L' ')))-used.begin());
            };
            stable_sort(rows.begin(),rows.end(),[&](const auto& a,const auto& b){return rank(a.title)<rank(b.title);});
            for(auto& r:rows){
                if(r.title==L">prefixes")r.detail=L"All search shortcuts";
                if(r.title==L">profile")r.detail=L"Switch desktop layout";
            }
        }
        if(help&&rows.empty())add(L"Clear filter",L"No commands found",[]{set(L">help");});
        if(active)return true;
    }
    if(explicitCommand&&cmd==L"everything"){
        if(pos!=Str::npos)return false;
        begin();add(L"Search local drives",L"Type a filename or extension",[ ]{set(L"/");});
    }else if(explicitCommand&&cmd==L"emoji"){begin();emojis(arg);}
    else if(explicitCommand&&cmd==L"qr"){
        begin();
        Str raw=pos==Str::npos?L"":query.substr(query.find_first_not_of(L" ",1)+pos+1);
        if(query.size()>1200)add(L"Text too long",L"Shorten the text and paste it again.");
        else if(!raw.empty())add(L"Create QR code",raw,[raw]{extras::makeQR(raw);});
        else add(L"Create QR code",L"Type >qr followed by text or a link",[]{set(L">qr ");});
        add(L"Scan screen",L"Select a QR code · Results open as text",[]{hidePanel();utility::scan::begin(false,true);});
    }else if(explicitCommand&&cmd==L"keepawake"){
        begin();
        if(arg.empty())add(L"Keep awake",utility::awakeEnd?L"Active · Choose Off or change duration":L"Choose a duration",[]{utility::caffeine();hidePanel();});
        else if(int sec=duration(arg);sec||arg==L"off")add(sec?L"Keep awake for "+arg:Str(L"Stop keeping awake"),L"Prevent sleep and display timeout",[sec]{
            if(SetThreadExecutionState(ES_CONTINUOUS|(sec?ES_SYSTEM_REQUIRED|ES_DISPLAY_REQUIRED:0)))utility::awakeEnd=sec?GetTickCount64()+1000ull*sec:0;
            else utility::tell(L"Windows could not change sleep behavior.");
            hidePanel();drawBar();
        });
        else add(L"Choose a duration",L"Try >keepawake 30m or >keepawake off");
    }else if(q==L"island"&&explicitCommand){
        begin();add(plusui::island?L"Use full bar":L"Use island bar",L"Primary horizontal desktop bar",[]{hidePanel();plusui::island=!plusui::island;plusui::settingsIO(true);position();});
    }else if(q==L"lyrics"&&explicitCommand){
        begin();add(L"Synced lyrics",L"Open a pinnable window",[]{floating::open(LYRICVIEW);});
    }else if((cmd==L"crosshair"||cmd==L"xhair")&&(arg.empty()||arg==L"setting"||arg==L"settings")){
        begin();
        if(!arg.empty())add(L"Crosshair settings",L"Shape, image, color and position",[]{showPanel(RETICLE);});
        else add(crosshair::active?L"Turn off crosshair":L"Turn on crosshair",L"Use >xhair setting to customize",[]{
            hidePanel();crosshair::toggle();
        });
    }else if(cmd==L"notes"&&arg.size()==1&&arg[0]>=L'1'&&arg[0]<=L'8'){
        begin();add(L"Note "+arg,L"Open this sticky note",[n=arg[0]-L'1']{hidePanel();sticky::open(n+1);});
    }else if(explicitCommand&&(q==L"weather"||q==L"calendar"||q==L"player")){
        begin();add(q==L"weather"?L"Weather":q==L"calendar"?L"Calendar":L"Media player",L"Open a window · Pin it to keep it on top",[q]{
            if(q==L"weather"&&opt.location.empty())openPrefs(6);
            else floating::open(q==L"weather"?FORECAST:q==L"calendar"?CALENDAR:PLAYER);
        });
    }else if(explicitCommand&&(cmd==L"note"||cmd==L"notes")){
        auto value=arg.empty()?Str{}:query.substr(query.size()-arg.size());
        begin();
        if(cmd==L"note")add(L"New note",value.empty()?L"Start writing":value,[value]{hidePanel();sticky::create(value);});
        else add(L"Quick Notes",value.empty()?L"Open your notes library":L"Search for "+value,[value]{hidePanel();sticky::open(0,value);});
    }else if(q==L"notes"||q==L"converter"||q==L"translate"||q==L"screenshot"||q==L"ocr"){
        int id=q==L"notes"?tiles::Notes:q==L"converter"?tiles::Convert:q==L"translate"?tiles::Translate:q==L"ocr"?tiles::Ocr:tiles::Shot;
        begin();add(tiles::names[id],id==tiles::Shot?utility::shotName():id==tiles::Ocr?L"Select text on screen":L"Open a window · Pin it to keep it on top",
            [id]{utility::perform(id);});
    }else if(q==L"power"){
        begin();add(L"Power",L"Lock, sleep, restart or shut down",[]{powerOptions();});
    }else if(cmd==L"gamemode"&&arg.empty()){
        begin();
        if(plusui::playingGame&&plusui::autoGame)add(L"Gaming mode · Automatic",L"Turn off automatic detection",[]{plusui::autoGame=false;plusui::settingsIO(true);set(L">gamemode");});
        else add(plusui::game?L"Gaming mode is on":L"Gaming mode is off",
            plusui::game?L"Press Enter to turn off gaming mode in Drift":L"Press Enter to reduce background activity in full screen",
            []{plusui::toggleGame();set(L">gamemode");});
    }
    else if(cmd==L"clip"){begin();clips(arg);}
    else if(cmd==L"stash"){
        begin();add(L"Add a file",L"Shift-drop on the dock  ·  Drag files out to copy  ·  This session",[]{
            auto f=chooseFile(L"Add to stash",L"Files\0*.*\0\0");
            if(!f.empty()&&find(plusui::stash.begin(),plusui::stash.end(),f)==plusui::stash.end())plusui::toggleStash(f);
            set(query);
        });
        for(auto& f:plusui::stash)if(lower(f).find(arg)!=Str::npos)fileRow(f,true);
    }else if(q==L"recent"){
        begin();add(L"Recent files",L"Loading…");
        if(!test)background([id=revision.load(),to=bar]{
            vector<Suggestion> list;recentWindows(list);
            post(to,[=]{if(!active||revision.load()!=id)return;rows.clear();for(auto& s:list)fileRow(s.path,find(plusui::stash.begin(),plusui::stash.end(),s.path)!=plusui::stash.end());if(rows.empty())add(L"No recent files",L"Windows");drawPanel();});
        });
    }else if(q==L"wifi"||q==L"audio"||q==L"bluetooth"){
        begin();add(q,L"Open controls",[=]{showPanel(q==L"wifi"?WIFI_LIST:q==L"audio"?MIX:BT_LIST);});
    }else if(q==L"pin screenshot"){begin();add(L"Pin screenshot",L"Select an area  ·  Wheel to zoom  ·  Right-click to close",[]{plusui::action(95);});}
    else if(q==L"undo"){begin();add(L"Undo removal",L"Restore the last pin or widget",[]{plusui::undoLast();set(L"");});}
    else if(q==L"cancel"&&(explicitCommand||plusui::due)){begin();add(L"Cancel timer",L"Stop the current Drift timer",[]{plusui::due=0;KillTimer(bar,104);set(L"");});}
    else if((cmd==L"timer"||cmd==L"shutdown")&&duration(arg)){
        begin();add(q,cmd==L"shutdown"?L"Ask before shutting down  ·  Type cancel to stop":L"Start timer  ·  Type cancel to stop",[=]{
            if(plusui::due&&MessageBoxW(pop,L"Replace the active timer?",L"Drift",MB_YESNO)!=IDYES)return;
            plusui::timerLength=duration(arg)*1000;plusui::due=GetTickCount64()+plusui::timerLength;plusui::shutdownDue=cmd==L"shutdown";SetTimer(bar,104,1000,nullptr);hidePanel();if(!plusui::shutdownDue)floating::open(COUNTDOWN);
        });
    }else if(cmd==L"weather"&&!arg.empty()){begin();add(arg,L"Check weather with Open-Meteo",[=]{weather(arg);});}
    else if(cmd==L"translate"&&!arg.empty()){
        auto value=query.substr(query.size()-arg.size());
        begin();add(value,L"Translate with MyMemory in Drift",[value]{hidePanel();translation::open(value);});
    }else if(q==L"speedtest"){begin();add(L"Network speed",L"Measure download speed and latency",[]{floating::open(SPEEDVIEW);});}
    else if(cmd==L"uninstall"){
        begin();
        for(auto& a:apps)if(a.folded.find(L"bulk crap uninstaller")!=Str::npos||a.folded==L"bcuninstaller"){
            add(a.name,L"Review installed programs in BCU",[id=a.item]{if(!id)return;hidePanel();SHELLEXECUTEINFOW s{sizeof(s)};s.fMask=SEE_MASK_IDLIST;s.lpIDList=id.get();s.nShow=SW_SHOWNORMAL;ShellExecuteExW(&s);});break;}
        add(L"Installed apps",L"Windows Settings",[]{run(L"ms-settings:appsfeatures");});
        add(L"Get Bulk Crap Uninstaller",L"bcuninstaller.com",[]{run(L"https://www.bcuninstaller.com/");});
    }else if(cmd==L"kill"&&!arg.empty()){
        begin();for(auto& a:items)if(!a.windows.empty()&&(lower(a.name).find(arg)!=Str::npos||lower(fs::path(a.key).stem().wstring())==arg))
            add(a.name,L"Request window close…",[group=a.windows,name=a.name]{
                if(MessageBoxW(pop,(L"Close windows for "+name+L"?").c_str(),L"Drift",MB_YESNO|MB_DEFBUTTON2)==IDYES)
                    for(auto w:group)if(IsWindow(w))PostMessageW(w,WM_CLOSE,0,0);
            });
        if(rows.empty())add(L"No matching windows",arg);
    }else if(q.size()==7&&q.front()==L'#'&&q.find_first_not_of(L"0123456789abcdef",1)==Str::npos){
        begin();unsigned v=wcstoul(q.c_str()+1,nullptr,16);int r=v>>16,g=(v>>8)&255,b=v&255;
        WORD h,s,l;ColorRGBToHLS(RGB(r,g,b),&h,&l,&s);
        for(Str value:{L"rgb("+to_wstring(r)+L", "+to_wstring(g)+L", "+to_wstring(b)+L")",L"hsl("+to_wstring(h*360/240)+L", "+to_wstring(s*100/240)+L"%, "+to_wstring(l*100/240)+L"%)"})
            add(value,L"Copy color",[value]{picker::copy(value);});
    }else if(auto local=world(q);!local.empty()){begin();add(local,L"Your local time  ·  Copy",[local]{picker::copy(local);});}
    else if(q.ends_with(L"%")&&q.rfind(L' ')!=Str::npos){
        auto i=q.rfind(L' ');auto value=q.substr(i+1,q.size()-i-2);
        if(i&&iswalpha(q[0])&&value.size()&&value.size()<=3&&value.find_first_not_of(L"0123456789")==Str::npos&&stoi(value)<=100){
            begin();add(q,L"Set app volume",[=]{if(plusui::appVolume(q.substr(0,i),stoi(value)/100.f,false))hidePanel();else showPanel(MIX);});
        }
    }
    return active;
}
}
