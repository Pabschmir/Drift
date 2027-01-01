#pragma once
namespace dockUI {
void select(int i){
    if(i<0||i>=count())return;
    auto& d=displays::connected[i];
    if(d.handle!=mainMonitor&&d.key.empty()){
        if(!test)utility::tell(L"Windows did not identify this display uniquely. Extend the desktop or reconnect the display.");
        return;
    }
    selection=d.handle==mainMonitor?L"":d.key;
    pageScroll=0;highlightRow=settingsHover=settingControl::focus=settingControl::pressed=-1;
    prefFocus=false;settingsRows();if(!test)drawPanel();
}
void commit(){
    if(!test){save(selected());position();drawPanel();}
}
bool click(int x,int y){
    if(!active()||count()<2)return false;
    x-=201+sideExtra();y-=rowTop;
    if(x<0||x>=width()||y<0)return false;
    if(y<63){select(first()+x/slotWidth());return true;}
    if(cards()&&y>=74&&y<165){
        selected().mode=min(2,x/(width()/3));pageScroll=0;commit();return true;
    }
    return false;
}
void apply(int id){
    auto& p=selected();auto& a=p.look;
    auto chooseIndex=[](const vector<Str>& values,int& field){
        int n=choose(values,values[field]);if(n>=0)field=n;
    };
    switch(id){
    case Display:{
        vector<Str> names;
        for(int i=0;i<count();++i)names.push_back(label(i)+L" · "+displays::connected[i].name);
        select(choose(names,names[index()]));return;
    }
    case Enabled:p.enabled=!p.enabled;break;
    case Content:chooseIndex(titles,p.mode);break;
    case Filter:chooseIndex(filters,p.running);break;
    case Match:
        if(p.match&&!p.customized){
            p.customized=true;
            a.size=opt.dockSize;a.icon=opt.iconSize;a.mag=zoom;a.gap=appearance::gap;
            a.pad=appearance::padding;a.radius=appearance::radius;a.opacity=opt.opacity;
            a.material=personal::material[personal::Dock];a.glass=treatment::choices[personal::Dock];
            a.tint=appearance::base;
        }
        p.match=!p.match;break;
    case Position:chooseIndex({L"Left",L"Top",L"Right",L"Bottom"},p.edge);break;
    case Alignment:chooseIndex(alignments,p.alignment);break;
    case Automatic:p.automatic=!p.automatic;break;
    case Full:p.hide=!p.hide;break;
    case Reveal:p.reveal=!p.reveal;break;
    case Copy:
        if(MessageBoxW(preferencesWindow::window,L"Replace the independent pins, folders and icons on this display with a copy of the primary layout?",L"Copy primary layout",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
        p.layout={pins,folders,shelfOrder};p.icons=mainProfile.icons;break;
    case Reset:
        if(MessageBoxW(preferencesWindow::window,L"Remove the independent layout, reset appearance and turn off this display’s dock?",L"Reset this display",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
        p=Profile{};break;
    case Material:chooseIndex(personal::names,a.material);break;
    case Glass:{int k=a.glass+1;chooseIndex(glasses,k);a.glass=k-1;break;}
    case Tint:{int k=wheel::chooseColor(a.tint);if(k>=0)a.tint=k;break;}
    case Gradient:chooseIndex(gradients,a.gradient);break;
    default:return;
    }
    commit();
}
}
