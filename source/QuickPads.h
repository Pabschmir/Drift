// Each utility owns its controls. Currency rates are shared with Start.
namespace pad {
HFONT font=nullptr,heading=nullptr,small=nullptr;
map<Str,double> rates;
Str rateDate;
bool loading=false;
ULONGLONG fetched=0;
void fetchRates();
void open(int tool,Str value={},int index=0);
const vector<Str> categories{L"Length",L"Mass",L"Temperature",L"Speed",L"Volume",L"Area",L"Currency"};
const vector<Str> langs{L"English",L"Indonesian",L"Japanese",L"Korean",L"Chinese",L"Spanish",L"French",L"German",L"Portuguese",L"Thai",L"Vietnamese",L"Italian",L"Arabic"};
const wchar_t* codes[]={L"en",L"id",L"ja",L"ko",L"zh-CN",L"es",L"fr",L"de",L"pt",L"th",L"vi",L"it",L"ar"};
struct Window {
    HWND win=nullptr,input=nullptr,action=nullptr,status=nullptr,category=nullptr,fromBtn=nullptr,toBtn=nullptr;
    HBRUSH bg=nullptr,field=nullptr;
    bool dirty=false,pinned=false;
    int mode=0,kind=0,a=0,b=1,lang=0,index=0;
    Str result,key;
    COLORREF base{},paper{},ink{},mutedInk{},tintColor{},tintText{},secondary{};
    Str notePath(){return (fs::path(settings).parent_path()/(index?L"Drift-notes-"+to_wstring(index+1)+L".txt":Str(L"Drift-notes.txt"))).wstring();}
    void store(PCWSTR name,int value){
        if(!test)WritePrivateProfileStringW(key.c_str(),name,to_wstring(value).c_str(),settings.c_str());
    }
    void pin(){
        if(SetWindowPos(win,pinned?HWND_NOTOPMOST:HWND_TOPMOST,0,0,0,0,SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOMOVE)){
            pinned=!pinned;store(L"Pinned",pinned);
            SetWindowTextW(GetDlgItem(win,19),pinned?L"Unpin":L"Pin");
            InvalidateRect(GetDlgItem(win,19),nullptr,TRUE);
        }
    }
    void theme(){
        MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mi);
        bool pale=plusui::isLight(!(mi.dwFlags&MONITORINFOF_PRIMARY));
        auto rgb=appearance::shade(pale,appearance::color);
        tintColor=RGB(rgb>>16,rgb>>8,rgb);
        if(win)SetLayeredWindowAttributes(win,0,BYTE(255*(appearance::solid?1.f:clamp(tint(),.89f,.96f)*max(.85f,.01f*appearance::coverage))),LWA_ALPHA);
        auto ground=appearance::surface(pale);
        base=appearance::nativeColor(ground);
        paper=appearance::nativeColor(appearance::blend(ground,0xffffff,pale?45:7));
        ink=pale?RGB(26,27,32):RGB(245,246,248);
        mutedInk=pale?RGB(77,81,89):RGB(179,182,191);
        secondary=appearance::nativeColor(appearance::blend(ground,pale?0:0xffffff,10));
        tintText=pale?RGB(255,255,255):RGB(16,17,20);
        if(bg)DeleteObject(bg);
        if(field)DeleteObject(field);
        bg=CreateSolidBrush(base);field=CreateSolidBrush(paper);
        RedrawWindow(win,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
    }
Str read(){
    Str s(GetWindowTextLengthW(input)+1,0);s.resize(GetWindowTextW(input,s.data(),int(s.size())));return s;
}
void info(Str text){SetWindowTextW(status,text.c_str());}
bool save(){
    if(test||!dirty||mode!=Notes)return true;
    bool ok=recorder::saveFile(notePath(),winrt::to_string(winrt::hstring(read())),true);
    dirty=!ok;info(ok?L"Saved locally":L"Could not save · Copy your text");return ok;
}
void compute(){
    if(!win||mode!=Convert)return;
    const auto& u=units::groups[kind];
    SetWindowTextW(category,categories[kind].c_str());SetWindowTextW(fromBtn,u[a].name);SetWindowTextW(toBtn,u[b].name);
    result.clear();auto s=read();replace(s.begin(),s.end(),L',',L'.');
    wchar_t* end=nullptr;double n=wcstod(s.c_str(),&end);
    if(end==s.c_str()||*end||!isfinite(n)){info(L"Enter a number");return;}
    if(kind==6){
        if(!rates.contains(u[a].name)||!rates.contains(u[b].name)){
            info(loading?L"Getting reference rates…":L"No rate · Retry Currency");return;
        }
        n=n/rates[u[a].name]*rates[u[b].name];
    }else n=units::convert(n,u[a],u[b]);
    if(!isfinite(n)){info(L"Value out of range");return;}
    wchar_t buf[360]{};swprintf_s(buf,kind==6?L"%.2f":L"%.10g",abs(n)<1e-12?0.:n);
    result=buf;info(result+L" "+u[b].name);
    SetWindowTextW(GetDlgItem(win,18),kind==6?(L"Frankfurter · Reference rates  "+rateDate).c_str():L"Use a decimal point or comma");
}
int menu(const vector<Str>& values,int selected){
    int k=::choose(values,selected>=0&&selected<int(values.size())?values[selected]:Str{});return k<0?selected:k;
}
void updateScrollbar(){
    if(!input||mode==Convert)return;
    auto dc=GetDC(input);
    auto old=SelectObject(dc,font);
    TEXTMETRICW metrics{};GetTextMetricsW(dc,&metrics);
    SelectObject(dc,old);ReleaseDC(input,dc);
    RECT bounds{};GetClientRect(input,&bounds);
    bool overflow=SendMessageW(input,EM_GETLINECOUNT,0,0)*metrics.tmHeight>bounds.bottom;
    if(overflow!=bool(GetWindowLongPtrW(input,GWL_STYLE)&WS_VSCROLL))ShowScrollBar(input,SB_VERT,overflow);
}
void command(int id){
    if(id==2){SendMessageW(win,WM_CLOSE,0,0);return;}
    if(id==19){pin();return;}
    if(id==20){
        vector<Str> labels;
        for(int i=0;i<8;i++)labels.push_back(L"Note "+to_wstring(i+1));
        int n=::choose(labels,labels[index]);if(n>=0)open(Notes,{},n);
        return;
    }
    if(id==10){
        updateScrollbar();
        if(mode==Notes){dirty=true;info(L"Saving…");SetTimer(win,1,400,nullptr);}
        if(mode==Convert)compute();
        return;
    }
    if(id==11){
        if(mode==Translate){lang=menu(langs,lang);SetWindowTextW(category,langs[lang].c_str());return;}
        int next=menu(categories,kind);if(next!=kind){kind=next;a=0;b=1;}
        if(kind==6)fetchRates();compute();return;
    }
    if(id==12||id==14){
        vector<Str> labels;for(auto item:units::groups[kind])labels.push_back(item.description?Str(item.name)+L"  ·  "+item.description:Str(item.name));
        auto& index=id==12?a:b;index=menu(labels,index);compute();return;
    }
    if(id==13){swap(a,b);compute();return;}
    if(id!=15)return;
    auto text=mode==Convert?result:read();if(text.empty())return;
    if(mode==Translate){
        Str url=Str(L"https://translate.google.com/?sl=auto&tl=")+codes[lang]+L"&op=translate&text=";
        for(unsigned char c:winrt::to_string(winrt::hstring(text))){
            if(isalnum(c)||c=='-'||c=='.')url+=wchar_t(c);
            else{wchar_t hex[5]{};swprintf_s(hex,L"%%%02X",unsigned(c));url+=hex;}
        }
        if(url.size()>1980){info(L"Shorten the text to open it in your browser.");return;}
        run(url);return;
    }
    if(picker::copy(text)){SetWindowTextW(action,L"Copied");SetTimer(win,2,1000,nullptr);}
}

static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM wp,LPARAM lp){
    Window* self=reinterpret_cast<Window*>(GetWindowLongPtrW(w,GWLP_USERDATA));
    if(m==WM_NCCREATE){
        self=static_cast<Window*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
        self->win=w;SetWindowLongPtrW(w,GWLP_USERDATA,LONG_PTR(self));
    }
    if(!self)return DefWindowProcW(w,m,wp,lp);
    return self->message(w,m,wp,lp);
}
LRESULT message(HWND w,UINT m,WPARAM wp,LPARAM lp){
    if(m==WM_CLOSE){
        if(!save()&&MessageBoxW(w,L"Your note could not be saved. Close and discard these edits?",L"Drift",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return 0;
        DestroyWindow(w);return 0;
    }
    if(m==WM_NCDESTROY){
        if(bg)DeleteObject(bg);
        if(field)DeleteObject(field);
        bg=field=nullptr;win=input=action=status=category=fromBtn=toBtn=nullptr;dirty=false;
        SetWindowLongPtrW(w,GWLP_USERDATA,0);
    }
    if(m==WM_EXITSIZEMOVE){
        RECT bounds{};GetWindowRect(w,&bounds);store(L"X",bounds.left);store(L"Y",bounds.top);
        theme();return 0;
    }
    if(m==WM_TIMER){
        KillTimer(w,wp);
        if(wp==1)save();else SetWindowTextW(action,L"Copy");
        return 0;
    }
    if(m==WM_COMMAND&&input){
        if(HIWORD(wp)==EN_CHANGE||HIWORD(wp)==BN_CLICKED)command(LOWORD(wp));
        return 0;
    }
    if(m==WM_ERASEBKGND&&bg){
        RECT r;GetClientRect(w,&r);HDC dc=(HDC)wp;
        FillRect(dc,&r,bg);
        auto pen=SelectObject(dc,GetStockObject(NULL_PEN));
        auto brush=SelectObject(dc,field);
        RoundRect(dc,px(14),px(49),px(354),px(mode==Convert?91:213),px(18),px(18));
        SelectObject(dc,brush);SelectObject(dc,pen);
        return TRUE;
    }
    if(m==WM_CTLCOLORSTATIC||m==WM_CTLCOLOREDIT){
        bool edit=m==WM_CTLCOLOREDIT;
        SetBkColor((HDC)wp,edit?paper:base);
        SetTextColor((HDC)wp,edit||GetDlgCtrlID((HWND)lp)==16?ink:(HWND)lp==status&&mode==Convert?tintColor:mutedInk);
        return (LRESULT)(edit?field:bg);
    }
    if(m==WM_DRAWITEM){
        auto& d=*(DRAWITEMSTRUCT*)lp;
        int old=SaveDC(d.hDC);
        bool primary=d.CtlID==15||(d.CtlID==19&&pinned);
        FillRect(d.hDC,&d.rcItem,bg);
        SelectObject(d.hDC,GetStockObject(NULL_PEN));SelectObject(d.hDC,GetStockObject(DC_BRUSH));
        SetDCBrushColor(d.hDC,primary?tintColor:(d.itemState&ODS_SELECTED)?paper:d.CtlID==2?base:secondary);
        RoundRect(d.hDC,0,0,d.rcItem.right,d.rcItem.bottom,px(15),px(15));
        SelectObject(d.hDC,d.CtlID==2||d.CtlID==13?heading:small);SetBkMode(d.hDC,TRANSPARENT);SetTextColor(d.hDC,primary?tintText:ink);
        wchar_t title[100]{};GetWindowTextW(d.hwndItem,title,100);
        DrawTextW(d.hDC,title,-1,&d.rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
        if(d.itemState&ODS_FOCUS)DrawFocusRect(d.hDC,&d.rcItem);
        RestoreDC(d.hDC,old);return TRUE;
    }
    if(m==WM_LBUTTONDOWN){SendMessageW(w,WM_NCLBUTTONDOWN,HTCAPTION,0);return 0;}
    if(m==WM_KEYDOWN&&wp==VK_ESCAPE){SendMessageW(w,WM_CLOSE,0,0);return 0;}
    return DefWindowProcW(w,m,wp,lp);
}
void show(int tool,Str value,int slot){
    if(win){
        if(tool==Ocr){
            SetWindowTextW(input,value.c_str());SetWindowTextW(win,names[Ocr]);
            SetWindowTextW(GetDlgItem(win,16),names[Ocr]);info(L"Recognized on this PC");
        }
        if(!test){ShowWindow(win,SW_RESTORE);SetForegroundWindow(win);SetFocus(input);}
        return;
    }
    mode=tool;index=slot;bool convert=mode==Convert,translate=mode==Translate;
    key=L"Window-"+to_wstring(mode)+L"-"+to_wstring(slot);
    auto inst=GetModuleHandle(nullptr);
    if(!font){
        auto make=[](int size,int weight){return CreateFontW(-px(size),0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");};
        font=make(14,FW_NORMAL);heading=make(16,FW_SEMIBOLD);small=make(12,FW_MEDIUM);
        WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.lpszClassName=L"Drift.QuickPad";wc.hInstance=inst;
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(101));RegisterClassW(&wc);
    }
    if(tool==Notes&&!test)value=utf16(localBytes(notePath(),1024*1024));
    if(convert)value=L"1";
    POINT pt{};GetCursorPos(&pt);
    int h=convert?219:translate?298:264;
    auto get=[&](PCWSTR name,int fallback){return test?fallback:int(GetPrivateProfileIntW(key.c_str(),name,fallback,settings.c_str()));};
    pinned=get(L"Pinned",0)!=0;
    int x=get(L"X",int(pt.x)-px(184)+slot*18),y=get(L"Y",int(pt.y)+px(16)+slot*18);
    MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromPoint({x,y},MONITOR_DEFAULTTONEAREST),&mi);
    auto r=mi.rcWork;
    x=clamp(x,int(r.left)+8,max(int(r.left)+8,int(r.right)-px(368)-8));
    y=clamp(y,int(r.top)+8,max(int(r.top)+8,int(r.bottom)-px(h)-8));
    Str title=names[mode];if(slot)title+=L" "+to_wstring(slot+1);
    win=CreateWindowExW(WS_EX_APPWINDOW|WS_EX_LAYERED|(pinned?WS_EX_TOPMOST:0),L"Drift.QuickPad",title.c_str(),WS_POPUP|WS_CLIPCHILDREN,
        x,y,px(368),px(h),nullptr,nullptr,inst,this);
    if(!win)return;
    theme();
    SetWindowRgn(win,CreateRoundRectRgn(0,0,px(368)+1,px(h)+1,px(appearance::curve(14)*2),px(appearance::curve(14)*2)),FALSE);
    auto add=[&](PCWSTR type,int id,PCWSTR text,int left,int top,int width,int height,DWORD style=0){
        HWND ctl=CreateWindowExW(0,type,text,WS_CHILD|WS_VISIBLE|style,px(left),px(top),px(width),px(height),win,(HMENU)(INT_PTR)id,inst,nullptr);
        auto face=id==16||(id==17&&convert)?heading:id==10?font:small;
        SendMessageW(ctl,WM_SETFONT,(WPARAM)face,TRUE);return ctl;
    };
    auto button=[&](int id,PCWSTR text,int left,int top,int width){
        return add(L"BUTTON",id,text,left,top,width,29,BS_OWNERDRAW|WS_TABSTOP);
    };
    add(L"STATIC",16,title.c_str(),17,8,108,32,SS_CENTERIMAGE);
    button(19,pinned?L"Unpin":L"Pin",271,10,51);button(2,L"×",326,10,30);
    if(mode==Notes)button(20,L"Notes  ▾",180,10,82);
    input=add(L"EDIT",10,value.c_str(),24,convert?59:58,320,convert?23:146,WS_TABSTOP|(convert?ES_AUTOHSCROLL:ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN));
    SendMessageW(input,EM_SETLIMITTEXT,convert?28:180000,0);
    if(convert||translate)category=button(11,translate?langs[lang].c_str():categories[kind].c_str(),128,10,136);
    if(convert){
        fromBtn=button(12,L"",14,101,141);button(13,L"⇄",161,101,46);toBtn=button(14,L"",213,101,141);
        add(L"STATIC",18,L"Use a decimal point or comma",18,181,332,25,SS_CENTERIMAGE);
    }
    status=add(L"STATIC",17,convert?L"":translate?L"Opens this text in Google Translate":mode==Ocr?L"Recognized on this PC":L"Saved locally",18,translate?216:convert?143:223,translate?332:246,30,SS_CENTERIMAGE|SS_NOPREFIX|SS_ENDELLIPSIS);
    action=button(15,translate?L"Open Google Translate":L"Copy",translate?14:270,translate?255:convert?144:223,translate?340:84);
    if(convert){if(kind==6)fetchRates();compute();SendMessageW(input,EM_SETSEL,0,-1);}
    updateScrollbar();
    dirty=false;if(test)return;
    ShowWindow(win,SW_SHOW);SetForegroundWindow(win);SetFocus(input);
}
};
array<Window,8> notes;
Window converter,translator,ocr;
void save(){for(auto& note:notes)note.save();}
void refresh(){
    for(auto& note:notes)if(note.win)note.theme();
    for(auto w:{&converter,&translator,&ocr})if(w->win)w->theme();
}
void open(int tool,Str value,int index){
    Window& target=tool==Notes?notes.at(index):tool==Convert?converter:tool==Translate?translator:ocr;
    target.show(tool,std::move(value),index);
}
void fetchRates(){
    if(loading||(fetched&&GetTickCount64()-fetched<3600000))return;
    loading=true;
    background([to=bar]{
        map<Str,double> data;Str date;
        try{
            Str query=L"/v2/rates?base=USD&quotes=";
            for(auto unit:units::groups.back())if(Str(unit.name)!=L"USD"){if(query.back()!=L'=')query+=L",";query+=unit.name;}
            auto rows=winrt::Windows::Data::Json::JsonArray::Parse(utf16(getJsonBytes(L"api.frankfurter.dev",query)));
            for(auto value:rows){
                auto row=value.GetObject();double r=row.GetNamedNumber(L"rate");
                if(r<=0||!isfinite(r)||row.GetNamedString(L"base")!=L"USD")continue;
                data[row.GetNamedString(L"quote").c_str()]=r;
                Str day=row.GetNamedString(L"date").c_str();if(date.empty()||day<date)date=day;
            }
        }catch(...){data.clear();}
        post(to,[data,date]{
            loading=false;if(!data.empty()){rates=data;rates[L"USD"]=1;rateDate=date;fetched=GetTickCount64();}
            if(converter.win&&converter.kind==6)converter.compute();
        });
    });
}
}
bool padKey(MSG m){
    if(m.message!=WM_KEYDOWN)return false;
    HWND root=GetAncestor(m.hwnd,GA_ROOT);
    wchar_t name[40]{};
    if(!root||!GetClassNameW(root,name,40)||wcscmp(name,L"Drift.QuickPad"))return false;
    auto self=reinterpret_cast<pad::Window*>(GetWindowLongPtrW(root,GWLP_USERDATA));
    if(!self||!IsChild(root,m.hwnd))return false;
    if(m.wParam==VK_ESCAPE){SendMessageW(root,WM_CLOSE,0,0);return true;}
    if(m.wParam==VK_TAB){
        SetFocus(GetNextDlgTabItem(root,m.hwnd,GetKeyState(VK_SHIFT)<0));return true;
    }
    if(m.hwnd==self->input&&m.wParam=='A'&&GetKeyState(VK_CONTROL)<0){
        SendMessageW(self->input,EM_SETSEL,0,-1);return true;
    }
    if(m.wParam==VK_RETURN&&m.hwnd!=self->input){SendMessageW(m.hwnd,BM_CLICK,0,0);return true;}
    return false;
}
