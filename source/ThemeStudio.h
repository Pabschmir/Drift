#pragma once
namespace themeUI {
using sticky::Val;
Str path(){return settings+L".appearance.json";}
UINT hex(Str s){
    if(s.size()!=7||s[0]!=L'#'||s.find_first_not_of(L"0123456789abcdefABCDEF",1)!=Str::npos)throw E_INVALIDARG;
    return wcstoul(s.c_str()+1,nullptr,16);
}
int bounded(double v,int lo,int hi){
    if(!(v>=lo&&v<=hi)||int(v)!=v)throw E_INVALIDARG;
    return int(v);
}
Palette parse(JObject obj){
    if(obj.GetNamedNumber(L"version")!=1)throw E_INVALIDARG;
    Palette out;out.name=sticky::text(obj,L"name");
    if(out.name.empty()||out.name.size()>64)throw E_INVALIDARG;
    auto colors=obj.GetNamedArray(L"colors"),layers=obj.GetNamedArray(L"layers");
    if(colors.Size()!=Count||layers.Size()!=15)throw E_INVALIDARG;
    for(int i=0;i<Count;i++)out.rgb[i]=hex(colors.GetStringAt(i).c_str());
    for(int i=0;i<15;i++){
        auto o=layers.GetObjectAt(i);auto& l=out.layers[i];
        auto read=[&](PCWSTR k,int& n,int lo=0,int hi=100){n=bounded(o.GetNamedNumber(k,n),lo,hi);};
        read(L"mode",l.mode,0,3);read(L"material",l.material,0,7);
        read(L"opacity",l.opacity,-1);read(L"blur",l.blur,-1);
        read(L"angle",l.angle,0,360);read(L"x",l.x);read(L"y",l.y);
        read(L"radius",l.radius,1,200);read(L"intensity",l.intensity);
        if(!l.mode)continue;
        auto stops=o.GetNamedArray(L"stops");
        l.n=bounded(stops.Size(),2,12);int prev=0;
        for(int j=0;j<l.n;j++){
            auto stop=stops.GetArrayAt(j);
            prev=bounded(stop.GetNumberAt(0),prev,100);
            l.stops[j]={prev*.01f,D2D1::ColorF(hex(stop.GetStringAt(1).c_str()),bounded(stop.GetNumberAt(2),0,100)*.01f)};
        }
        if(l.mode==1){l.n=2;l.stops[1]=l.stops[0];l.stops[0].position=0;l.stops[1].position=1;}
    }
    if(auto& a=out.layers[13];a.mode)out.rgb[Accent]=hex(layers.GetObjectAt(13).GetNamedArray(L"stops").GetArrayAt(0).GetStringAt(1).c_str());
    inherit(out);out.enabled=true;return out;
}
JObject readState()try{
    return JObject::Parse(utf16(localBytes(path(),1048576)));
}catch(...){return JObject{};}
void load()try{
    if(appearance::theme==appearance::Custom&&GetPrivateProfileIntW(L"Experience",L"StudioPalette",0,settings.c_str()))
        current=parse(readState().GetNamedObject(L"theme"));
}catch(...){current={};}
bool matches(const Str& key){
    static const Str index=[](){
        auto r=FindResourceW(nullptr,MAKEINTRESOURCEW(133),RT_RCDATA);
        if(!r)return Str{};
        auto html=utf16(string((char*)LockResource(LoadResource(nullptr,r)),SizeofResource(nullptr,r)));
        auto a=html.find(L"/* names */"),b=html.find(L"/* end names */");
        return a<b&&b<html.size()?lower(html.substr(a,b-a)):Str{};
    }();
    return index.find(key)!=Str::npos;
}
void refresh(){
    invalidate();
    if(test||closing)return;
    syncGlass();drawBar();drawPanel();preferencesWindow::paint();floating::refreshTheme();
    if(dock&&IsWindowVisible(dock))shelf.draw(shelfWidth,78,shelfBackground,dockFactor());
}
struct Gallery:sticky::Page {
    Palette original=current;
    bool verified=false,applied=false;
    bool pilot=appearancePage::active();
    vector<Palette> fixtures;
    Gallery():Page(-5){}
    void prepare(Str& html)override{
        // Both resources are embedded. Keep the bridge and document policy unchanged.
        constexpr wchar_t marker[]=L"/* colour-studio */";
        auto at=html.find(marker);
        auto resource=FindResourceW(nullptr,MAKEINTRESOURCEW(134),RT_RCDATA);
        if(at==Str::npos||!resource)return;
        html.replace(at,size(marker)-1,utf16(string((char*)LockResource(LoadResource(nullptr,resource)),SizeofResource(nullptr,resource))));
    }
    void saveBounds()override{if(!pilot)Page::saveBounds();}
    void finish()override{
        if(pilot){appearancePage::status=applied?L"Applied":L"";appearancePage::press=0;}
        if(preview){current=original;preview=false;refresh();}
        else if(pilot&&!test)preferencesWindow::paint();
        if(!test&&preferencesWindow::window){EnableWindow(preferencesWindow::window,TRUE);if(pilot&&!closing)SetForegroundWindow(preferencesWindow::window);}
    }
    void report(Str msg){JObject r;sticky::put(r,L"error",msg);send(r);}
    void message(Str raw)override try{
        if(!window||closing)return;
        if(raw.size()>1048576)throw E_INVALIDARG;
        auto obj=JObject::Parse(raw);auto op=sticky::text(obj,L"op");
        if(op==L"ready"){
            if(!test&&preferencesWindow::window)EnableWindow(preferencesWindow::window,FALSE);
            ready=true;auto s=readState();
            s.SetNamedValue(L"test",Val::CreateBooleanValue(test));
            s.SetNamedValue(L"active",Val::CreateBooleanValue(active()));
            if(pilot){
                if(PathFileExistsW(path().c_str())&&!s.HasKey(L"theme"))s.SetNamedValue(L"invalid",Val::CreateBooleanValue(true));
                s.SetNamedValue(L"pilot",Val::CreateBooleanValue(true));
                s.SetNamedValue(L"customize",Val::CreateBooleanValue(appearancePage::editing));
                s.SetNamedValue(L"scope",Val::CreateNumberValue(appearancePage::editScope));
                sticky::put(s,L"savedName",appearancePage::savedName);
                bool light=plusui::isLight(false);
                UINT base=appearance::theme==appearance::Amber?0x171513:appearance::surface(light);
                sticky::put(s,L"base",appearancePage::hex(base));
                sticky::put(s,L"foreground",appearancePage::hex(appearance::useText?UINT(appearance::foreground):light?appearance::onLight[0]:appearance::onDark[0]));
                sticky::put(s,L"accent",appearancePage::hex(appearance::shade(light,appearance::color)));
                if(active()&&(appearance::color!=6||UINT(appearance::custom)!=get(Accent)))s.SetNamedValue(L"accentOverride",Val::CreateBooleanValue(true));
                if(appearancePage::changeAccent>=0)sticky::put(s,L"newAccent",appearancePage::hex(appearancePage::changeAccent));
                if(appearance::useIcons)sticky::put(s,L"icons",appearancePage::hex(appearance::icons));
                appearancePage::status.clear();
            }
            send(s);present();return;
        }
        if(op==L"cancel"){sticky::closePage(id);return;}
        if(!ready)return;
        if(test&&op==L"verified"){
            auto list=obj.GetNamedArray(L"themes");
            for(unsigned i=0;i<list.Size();++i)fixtures.push_back(parse(list.GetObjectAt(i)));
            verified=list.Size()>=79;return;
        }
        auto data=obj.GetNamedObject(L"theme");
        auto next=parse(data);
        if(op==L"export"&&!test){
            wchar_t file[1024]=L"Drift-theme.json";
            OPENFILENAMEW dlg{sizeof(dlg)};dlg.hwndOwner=window;dlg.lpstrFile=file;dlg.nMaxFile=size(file);
            dlg.lpstrFilter=L"Drift theme (*.json)\0*.json\0";dlg.lpstrDefExt=L"json";
            dlg.Flags=OFN_OVERWRITEPROMPT|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
            if(GetSaveFileNameW(&dlg)&&!recorder::saveFile(file,winrt::to_string(data.Stringify()),true))report(L"Could not export theme.");
            return;
        }
        if(op==L"preview"){if(pilot)appearancePage::modified=obj.GetNamedBoolean(L"dirty",false);preview=true;current=next;refresh();return;}
        if(op!=L"apply")return;
        auto library=obj.GetNamedArray(L"library");
        if(library.Size()>64)throw E_INVALIDARG;
        for(unsigned i=0;i<library.Size();i++)parse(library.GetObjectAt(i));
        if(obj.HasKey(L"fills")){
            auto fills=obj.GetNamedArray(L"fills");
            if(fills.Size()>24)throw E_INVALIDARG;
            auto scratch=JObject::Parse(data.Stringify());
            for(unsigned i=0;i<fills.Size();++i){
                auto pair=fills.GetArrayAt(i);
                if(pair.Size()!=2||pair.GetStringAt(0).empty()||pair.GetStringAt(0).size()>40)throw E_INVALIDARG;
                auto layer=pair.GetObjectAt(1);
                bounded(layer.GetNamedNumber(L"mode"),2,3);
                scratch.GetNamedArray(L"layers").SetAt(14,layer);
                parse(scratch);
            }
        }
        auto bytes=winrt::to_string(obj.Stringify());
        if(bytes.size()>1048576||!recorder::saveFile(path(),bytes,true)){report(L"Could not save this palette.");return;}
        current=next;preview=false;applied=true;
        if(!test||appearancePage::fixture){
            appearance::theme=appearance::Custom;appearance::base=get(Base);appearance::strength=100;
            appearance::custom=get(Accent);appearance::color=6;appearance::useText=appearance::useIcons=0;
            plusui::adaptive=false;plusui::settingsIO(true);if(!test){opt.profile(true);persist();}
        }
        refresh();sticky::closePage(id);
    }catch(...){report(L"Unsupported theme or invalid colour data.");}
};
void open(){
    if(sticky::windows.contains(-5)){
        auto w=sticky::windows.at(-5)->window;
        if(!test&&IsWindow(w)){if(IsIconic(w))ShowWindow(w,SW_RESTORE);SetForegroundWindow(w);}return;
    }
    auto view=make_shared<Gallery>();sticky::windows[-5]=view;view->start();
    if(view->pilot&&!test){
        if(!view->window)appearancePage::status=L"Editor unavailable. Try again.";
        else if(preferencesWindow::window){
            SetWindowLongPtrW(view->window,GWLP_HWNDPARENT,LONG_PTR(preferencesWindow::window));
            EnableWindow(preferencesWindow::window,FALSE);
            ShowWindow(view->window,SW_SHOW);
        }
    }
}
}
