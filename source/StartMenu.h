#pragma once
struct MenuRow{Str label;wchar_t mark;bool warning;};
bool menuPaint(UINT msg,LPARAM data){
    if(msg==WM_MEASUREITEM){
        auto item=(MEASUREITEMSTRUCT*)data;
        if(item->CtlType!=ODT_MENU)return false;
        item->itemHeight=px(38);item->itemWidth=px(233);return true;
    }
    if(msg!=WM_DRAWITEM)return false;
    auto d=(DRAWITEMSTRUCT*)data;if(d->CtlType!=ODT_MENU||!d->itemData)return false;
    auto& row=*(MenuRow*)d->itemData;
    auto dc=d->hDC;auto rect=d->rcItem;int saved=SaveDC(dc);
    SelectObject(dc,GetStockObject(DC_BRUSH));SelectObject(dc,GetStockObject(NULL_PEN));
    SetDCBrushColor(dc,RGB(32,36,37));FillRect(dc,&rect,(HBRUSH)GetStockObject(DC_BRUSH));
    if(d->itemState&ODS_SELECTED){
        SetDCBrushColor(dc,row.warning?RGB(84,53,55):RGB(57,64,65));
        RoundRect(dc,rect.left+px(4),rect.top+px(2),rect.right-px(4),rect.bottom-px(2),px(15),px(15));
    }
    SetBkMode(dc,TRANSPARENT);
    auto draw=[&](bool icon){
        auto f=CreateFontW(-px(icon?15:13),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,icon?L"Segoe Fluent Icons":L"Segoe UI");
        auto old=SelectObject(dc,f);RECT r=rect;r.left+=px(icon?15:43);r.right-=px(12);
        SetTextColor(dc,row.warning?RGB(255,170,168):icon?RGB(196,210,211):RGB(246,247,247));
        DrawTextW(dc,icon?&row.mark:row.label.c_str(),icon?1:-1,&r,DT_NOPREFIX|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
        SelectObject(dc,old);DeleteObject(f);
    };
    if(row.mark)draw(true);draw(false);RestoreDC(dc,saved);return true;
}
int choose(const vector<Str>& values,Str current){
    if(values.size()>16)return ::choose(values,current);
    auto menu=CreatePopupMenu();if(!menu)return -1;
    MENUINFO info{sizeof(info),MIM_BACKGROUND};info.hbrBack=CreateSolidBrush(RGB(32,36,37));SetMenuInfo(menu,&info);
    vector<MenuRow> rows;rows.reserve(values.size());
    for(auto& s:values){
        wchar_t mark=s==current?0xE73E:s.starts_with(L"Sign out")?0xF3B1:s.starts_with(L"Account")?0xE77B:
            s==L"Restart"?0xE777:s==L"Shut down"?0xE7E8:s.starts_with(L"Remove")?0xE74D:
            s.starts_with(L"Copy")?0xE8C8:s.starts_with(L"Pin")?0xE718:s.starts_with(L"Unpin")?0xE77A:
            s.starts_with(L"Rename")?0xE70F:s.starts_with(L"New")?0xE710:s.starts_with(L"Open in")?0xE774:s.find(L"folder")!=Str::npos?0xE8B7:0;
        rows.push_back({s,mark,s==L"Shut down"||s==L"Sign out"||s.starts_with(L"Remove")});
        AppendMenuW(menu,MF_OWNERDRAW,rows.size(),(LPCWSTR)&rows.back());
    }
    POINT pt;GetCursorPos(&pt);inMenu=true;
    auto id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON|(pt.x>screenW/2?TPM_RIGHTALIGN:0),pt.x,pt.y,0,pop,nullptr);
    DestroyMenu(menu);DeleteObject(info.hbrBack);inMenu=false;return int(id)-1;
}
