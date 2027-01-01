struct Press{
    HWND owner=nullptr;Button id=EMPTY;int widget=-1;
    POINT pt{};bool moved=false;TrayItem item;Str source;
} press;
void startDrag(HWND owner,Button id,int widget,TrayItem item={}){
    if(test||inMenu)return;
    press={owner,id,widget,{},false,item};
    if(id>=BADGE0&&id<PIN0&&int(id)-BADGE0<(int)badgeApps.size())press.source=badgeApps[int(id)-BADGE0].source;
    GetCursorPos(&press.pt);SetCapture(owner);hideTip();
    bool second=owner==companion::window;
    glide::heldPin=item.path;glide::proposed.clear();glide::grab=-1;
    POINT pt=press.pt;ScreenToClient(owner,&pt);
    int hit=(second?(companion::side()?pt.y:pt.x)/companion::scale:(barSide()?pt.y:pt.x)/(dpi*barFactor()));
    for(auto b:(second?companion::boxes:widgetBoxes))if(b.id==widget)glide::grab=clamp(hit-b.x,0,b.w);
}
void updateDrop(){
    POINT pt{};GetCursorPos(&pt);
    if(!press.moved&&abs(pt.x-press.pt.x)+abs(pt.y-press.pt.y)<px(6))return;
    press.moved=true;
    bool second=press.owner==companion::window;
    companion::dragging=second;
    int barWidth=second?companion::width : ::barWidth;
    bool vertical=second?companion::side():barSide();
    float factor=second?companion::scale:dpi*barFactor();
    RECT r{};GetWindowRect(second?companion::window:bar,&r);
    draggingPin=!press.item.path.empty();draggingWidget=press.widget;
    dropAt=clamp((int)((vertical?pt.y-r.top:pt.x-r.left)/factor),0,barWidth);
    dropSide=PtInRect(&r,pt)?min(3,1+3*dropAt/max(1,barWidth)):0;
    SetCursor(LoadCursorW(nullptr,dropSide?IDC_HAND:IDC_NO));drawBar();
}
void endDrop(bool cancel){
    if(!press.owner)return;
    if(!cancel)updateDrop();
    auto action=press;int dest=dropSide;press={};dropSide=0;draggingWidget=-1;draggingPin=false;
    bool second=action.owner==companion::window;
    companion::dragging=false;
    auto& layout=second?opt.secondWidgets:opt.widgets;
    if(GetCapture()==action.owner)ReleaseCapture();
    if(cancel){drawBar();return;}
    if(action.moved){
        if(action.item.unidentified()){trayHint=L"This tray app can't be identified yet";drawBar();redrawTrayPanel();return;}
        if(!action.item.path.empty()){
            if(!dest)erase(trayPins,action.item.path);
            else if(find(glide::proposed.begin(),glide::proposed.end(),action.item.path)!=glide::proposed.end()){
                trayPins=glide::proposed;trayExpanded=false;KillTimer(bar,35);
            }else trayHint=L"Up to twelve pins";
        }else if(dest&&action.widget>=0&&!(second&&displays::follows()))layout.move(action.widget,dest,glide::before);
        if(action.item.path.empty()){if(!test)opt.profile(true);}else persist();
        hidePanel();drawBar();return;
    }
    if(!action.item.path.empty()){hidePanel();if(action.owner==bar)queueTrayClick(action.item);else activateTray(action.item);return;}
    if(action.id>=BADGE0&&action.id<PIN0){
        if(!openSource(action.source))showPanel(INBOX);
        else markApp(action.source);
        return;
    }
    companion::invoking=second;click(action.id);companion::invoking=false;
}
