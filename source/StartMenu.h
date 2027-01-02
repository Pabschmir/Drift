#pragma once
void paintChoices(Paint& p,const vector<Str>& values,const Str& current,bool fileActions,int w,int h,int first,int shown,int hot,bool second,const vector<Art>* icons=nullptr){
    int count=int(values.size());
    p.light=plusui::isLight(second);
    p.component=12;p.glass(1,1,w-2,h-2,15,.97f);
    for(int i=first;i<first+shown;i++){
        auto& s=values[i];int y=8+32*(i-first);
        bool danger=s==L"Shut down"||s==L"Sign out"||s.starts_with(L"Remove")||s.starts_with(L"Uninstall");
        UINT color=danger?(p.light?0xA61D25:0xFFABAC):white;
        wchar_t mark=s==L"Switch user"?0xE8D4:s.starts_with(L"Sign out")?0xF3B1:s.starts_with(L"Account")?0xE77B:
            s==L"Sleep"?0xE708:s==L"Lock"?0xE72E:
            s==L"Restart"?0xE777:s==L"Shut down"?0xE7E8:danger?0xE74D:
            s.starts_with(L"Copy")?0xE8C8:s.starts_with(L"Pin")?0xE718:s.starts_with(L"Unpin")?0xE77A:
            s.starts_with(L"Rename")?0xE70F:s.starts_with(L"New")?0xE710:s.starts_with(L"Open in")?0xE774:
            s.find(L"folder")!=Str::npos?0xE8B7:0;
        if(fileActions){
            constexpr wchar_t icons[]={0xE8E5,0xE8B7,0xE890,0xE70F,0xE8DE,0xE8C8,0xE71B,0xE756,0xE72D,0xE718,0xE711};
            if(s.starts_with(L"Split or")||s.starts_with(L"Resize,"))mark=0xE91B;
            else if(i<int(size(icons)))mark=i==9&&s.starts_with(L"Unpin")?0xE77A:icons[i];
            if(hot==i)color=accent;
        }
        if(count>=int(size(design::symbols))&&count<=int(size(design::symbols))+1){
            int j=i-(count-int(size(design::symbols)));
            if(j>=0&&s==design::symbols[j].name)mark=design::symbols[j].key;
        }
        if(hot==i)p.box(7,y,w-14,31,9,color,.12f);
        if(mark)p.glyph(mark,25,y+16,14,color);
        int x=mark?44:19;
        if(icons&&i<int(icons->size())&&paintLogo(p,icons->at(i),13,y+2,28))x=49;
        p.text(compact(s,(w-x-28)/7),x,y,w-x-30,32,13,color);
        if(current==s)p.glyph(0xE73E,w-23,y+16,12);
    }
    if(count>shown)p.box(w-6,8+first*32.f*shown/count,2,32.f*shown*shown/count,1,white,.3f);
}
// One transient compositor surface for choices. Keep the parent panel alive.
int choose(const vector<Str>& options,Str current,bool fileActions=false,int preferredWidth=0,const vector<Art>* icons=nullptr){
    if(inMenu||test||options.empty())return -1;
    auto values=options;
    POINT pt{};GetCursorPos(&pt);
    if(fileActions||navigation::startMonitor){
        RECT bounds{};GetWindowRect(pop,&bounds);
        if(!PtInRect(&bounds,pt))pt={(bounds.left+bounds.right)/2,(bounds.top+bounds.bottom)/2};
    }
    auto monitor=MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(monitor,&mi);
    auto area=mi.rcWork;
    auto units=displays::scaleOf(monitor,dpi);
    auto pixels=[&](float n){return int(lround(n*units));};
    int count=int(values.size()),shown=min(count,clamp(int((area.bottom-area.top)/units-42)/32,1,16));
    int w=max(preferredWidth,count>10?328:252),h=shown*32+16;
    units=min({units,(area.right-area.left)/float(w),(area.bottom-area.top)/float(h)});
    if(units<=0)return -1;
    int left=clamp(int(pt.x)-(pt.x>(area.left+area.right)/2?pixels(w):0),int(area.left),int(area.right)-pixels(w));
    int top=clamp(int(pt.y)+(pt.y+pixels(h)>area.bottom?-pixels(h):0),int(area.top),int(area.bottom)-pixels(h));
    HWND owner=GetForegroundWindow();
    HWND win=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOREDIRECTIONBITMAP|WS_EX_NOACTIVATE,
        L"STATIC",L"Drift choices",WS_POPUP,left,top,pixels(w),pixels(h),nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!win)return -1;
    inMenu=true;int answer=-1;
    try{
        Panel surface;surface.attach(win);
        int first=clamp(int(find(values.begin(),values.end(),current)-values.begin())-shown/2,0,count-shown);
        if(find(values.begin(),values.end(),current)==values.end())first=0;
        int hot=fileActions?0:-1;
        auto paint=[&]{
            surface.draw(w,h,[&](Paint& p){
                paintChoices(p,values,current,fileActions,w,h,first,shown,hot,!(mi.dwFlags&MONITORINFOF_PRIMARY),icons);
            },units/dpi);check(comp->Commit());
        };
        paint();ShowWindow(win,SW_SHOWNOACTIVATE);SetCapture(win);
        MSG m{};
        while(!closing&&IsWindow(win)&&GetCapture()==win){
            if(GetMessageW(&m,nullptr,0,0)<=0){PostQuitMessage(int(m.wParam));break;}
            if(m.message==WM_KEYDOWN){
                if(m.wParam==VK_ESCAPE)break;
                if(m.wParam==VK_RETURN){answer=hot;break;}
                if(m.wParam==VK_DOWN||m.wParam==VK_UP){
                    hot=hot<0?first:clamp(hot+(m.wParam==VK_DOWN?1:-1),0,count-1);
                    first=clamp(first,max(0,hot-shown+1),min(hot,count-shown));paint();
                }
                continue;
            }
            if(m.message==WM_MOUSEWHEEL){
                first=clamp(first-(GET_WHEEL_DELTA_WPARAM(m.wParam)>0?3:-3),0,count-shown);hot=-1;paint();continue;
            }
            if(m.message==WM_MOUSEMOVE||m.message==WM_LBUTTONDOWN||m.message==WM_RBUTTONDOWN){
                int x=int((m.pt.x-left)/units),y=int((m.pt.y-top)/units)-8;
                int i=x>=6&&x<w-6&&y>=0&&y<32*shown?first+y/32:-1;
                if(m.message!=WM_MOUSEMOVE){if(m.message==WM_LBUTTONDOWN)answer=i;break;}
                if(hot!=i){hot=i;paint();}
                continue;
            }
            TranslateMessage(&m);DispatchMessageW(&m);
            if(GetForegroundWindow()!=owner)break;
        }
    }catch(...){answer=-1;}
    if(GetCapture()==win)ReleaseCapture();
    DestroyWindow(win);inMenu=false;return answer;
}
