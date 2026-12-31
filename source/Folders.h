// A native edit control provides keyboard, selection, clipboard and IME support.
struct NameDialog { Str text;bool editing;Str prompt;HFONT font=nullptr;HBRUSH bg=nullptr,field=nullptr;HFONT title=nullptr; };
INT_PTR CALLBACK folderProc(HWND w,UINT m,WPARAM wp,LPARAM lp){
    auto* d=reinterpret_cast<NameDialog*>(GetWindowLongPtrW(w,DWLP_USER));
    if(m==WM_INITDIALOG){
        d=reinterpret_cast<NameDialog*>(lp);
        SetWindowLongPtrW(w,DWLP_USER,(LONG_PTR)d);
        SetLayeredWindowAttributes(w,0,238,LWA_ALPHA);
        BOOL dark=TRUE;DwmSetWindowAttribute(w,20,&dark,sizeof(dark));
        d->bg=CreateSolidBrush(RGB(35,35,35));d->field=CreateSolidBrush(RGB(52,52,52));
        Str caption=!d->prompt.empty()?d->prompt:d->editing?L"Rename folder":L"New app folder";
        SetWindowTextW(w,caption.c_str());
        int x=(screenW-px(344))/2,y=(screenH-px(158))/2;
        if(panel==TOOLS){
            RECT r{};GetWindowRect(pop,&r);x=r.left;y=clamp(int(r.top)-px(166),4,max(4,screenH-px(162)));
            if(y<4+px(8)&&r.bottom+px(166)<screenH)y=r.bottom+px(8);
        }
        SetWindowPos(w,HWND_TOPMOST,x,y,px(344),px(158),0);
        SetWindowRgn(w,CreateRoundRectRgn(0,0,px(344)+1,px(158)+1,px(30),px(30)),TRUE);
        d->title=CreateFontW(-px(17),0,0,0,FW_SEMIBOLD,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        d->font=CreateFontW(-px(15),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        auto control=[&](const wchar_t* clsName,const wchar_t* title,int id,DWORD style,int x,int y,int cx,int cy){
            HWND c=CreateWindowExW(0,clsName,title,WS_CHILD|WS_VISIBLE|style,
                px(x),px(y),px(cx),px(cy),w,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);
            SendMessage(c,WM_SETFONT,(WPARAM)d->font,TRUE);return c;
        };
        auto label=control(L"STATIC",caption.c_str(),100,0,18,14,310,26);
        SendMessage(label,WM_SETFONT,(WPARAM)d->title,TRUE);
        HWND edit=control(L"EDIT",d->text.c_str(),101,ES_AUTOHSCROLL|WS_TABSTOP,26,58,292,23);
        SendMessage(edit,EM_SETLIMITTEXT,d->prompt.empty()?26:d->prompt==L"Full path or web URL"?2048:d->prompt.starts_with(L"LRCLIB")?256:d->prompt.starts_with(L"Media app ID")?160:64,0);
        control(L"BUTTON",L"Cancel",IDCANCEL,BS_OWNERDRAW|WS_TABSTOP,130,105,92,35);
        control(L"BUTTON",d->editing?L"Save":L"Create",IDOK,BS_OWNERDRAW|WS_TABSTOP,230,105,96,35);
        SendMessage(w,DM_SETDEFID,IDOK,0);
        SetFocus(edit);SendMessage(edit,EM_SETSEL,0,-1);return FALSE;
    }
    if(d&&m==WM_PAINT){
        PAINTSTRUCT ps{};auto dc=BeginPaint(w,&ps);
        RECT r{};GetClientRect(w,&r);FillRect(dc,&r,d->bg);
        SelectObject(dc,GetStockObject(NULL_PEN));SelectObject(dc,d->field);
        RoundRect(dc,px(17),px(47),px(327),px(88),px(15),px(15));EndPaint(w,&ps);return TRUE;
    }
    if(d&&m==WM_CTLCOLOREDIT){SetTextColor((HDC)wp,RGB(250,250,250));SetBkColor((HDC)wp,RGB(52,52,52));return (INT_PTR)d->field;}
    if(d&&m==WM_DRAWITEM){
        auto& a=*(DRAWITEMSTRUCT*)lp;auto dc=a.hDC;int saved=SaveDC(dc);
        bool primary=a.CtlID==IDOK,down=a.itemState&ODS_SELECTED;
        FillRect(dc,&a.rcItem,d->bg);
        SelectObject(dc,GetStockObject(NULL_PEN));SelectObject(dc,GetStockObject(DC_BRUSH));
        SetDCBrushColor(dc,primary?(down?RGB(202,202,206):RGB(242,242,245)):(down?RGB(80,80,85):RGB(53,53,58)));
        RoundRect(dc,0,0,a.rcItem.right,a.rcItem.bottom,px(16),px(16));
        SetTextColor(dc,primary?RGB(23,23,26):RGB(243,243,246));SetBkMode(dc,TRANSPARENT);
        SelectObject(dc,d->font);wchar_t text[32]{};GetWindowTextW(a.hwndItem,text,32);
        DrawTextW(dc,text,-1,&a.rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        if(a.itemState&ODS_FOCUS){auto r=a.rcItem;InflateRect(&r,-5,-5);DrawFocusRect(dc,&r);}
        RestoreDC(dc,saved);return TRUE;
    }
    if(m==WM_COMMAND&&d){
        if(LOWORD(wp)==IDOK){
            wchar_t buf[2049]{};GetDlgItemTextW(w,101,buf,2049);
            Str s=buf;auto begin=s.find_first_not_of(L" \t");
            if(begin==Str::npos){MessageBeep(MB_ICONINFORMATION);return TRUE;}
            s=s.substr(begin,s.find_last_not_of(L" \t")-begin+1);
            if(d->prompt.empty())for(int i=0;i<(int)folders.size();++i)if((!d->editing||i!=activeFolder)&&!_wcsicmp(s.c_str(),folders[i].name.c_str())){
                MessageBoxW(w,L"Choose a different folder name.",L"Drift",MB_OK|MB_ICONINFORMATION);return TRUE;
            }
            d->text=s;EndDialog(w,IDOK);return TRUE;
        }
        if(LOWORD(wp)==IDCANCEL){EndDialog(w,IDCANCEL);return TRUE;}
    }
    if(m==WM_CLOSE){EndDialog(w,IDCANCEL);return TRUE;}
    if(d&&(m==WM_CTLCOLORSTATIC||m==WM_CTLCOLORDLG)){
        SetTextColor((HDC)wp,RGB(240,240,240));SetBkMode((HDC)wp,TRANSPARENT);return (INT_PTR)d->bg;
    }
    return FALSE;
}
bool inputName(NameDialog& data){
    if(test)return false;
    struct alignas(4) DialogSpec{DLGTEMPLATE body;WORD menu,windowClass,title;} dialog{};
    dialog.body.dwExtendedStyle=WS_EX_LAYERED;
    dialog.body.style=WS_POPUP|DS_CENTER|WS_CLIPCHILDREN;
    dialog.body.cx=190;dialog.body.cy=96;
    inMenu=true;
    auto result=DialogBoxIndirectParamW(GetModuleHandle(nullptr),&dialog.body,IsWindowVisible(pop)?pop:bar,folderProc,(LPARAM)&data);
    inMenu=false;
    if(data.title)DeleteObject(data.title);if(data.field)DeleteObject(data.field);
    if(data.font)DeleteObject(data.font);if(data.bg)DeleteObject(data.bg);
    return result==IDOK;
}
void nameFolder(bool rename){
    if(test||(!rename&&folders.size()>=8)||!validGroup(activeFolder))return;
    NameDialog data{rename?folders[activeFolder].name:L"",rename};
    if(!inputName(data))return;
    if(rename)folders[activeFolder].name=data.text;
    else{folders.push_back({data.text,{}});activeFolder=(int)folders.size()-1;}
    persist();rebuild(true);reveal();if(panel==TOOLS)drawPanel();else showPanel(TOOLS);
}
