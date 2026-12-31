#pragma once
namespace appearance {
// Only numeric appearance fields cross the theme file boundary.
bool themeIO(const Str& file,bool load){
    constexpr auto section=L"DriftTheme";
    if(load&&GetPrivateProfileIntW(section,L"Version",0,file.c_str())!=1)return false;
    bool ok=true;
    auto value=[&](PCWSTR key,int v){
        if(load)return int(GetPrivateProfileIntW(section,key,v,file.c_str()));
        if(!WritePrivateProfileStringW(section,key,to_wstring(v).c_str(),file.c_str()))ok=false;
        return v;
    };
    value(L"Version",1);fields(value);
    theme=clamp(value(L"Theme",theme),0,int(Liquid));
    color=clamp(value(L"Accent",color),0,6);
    custom=clamp(value(L"RGB",custom),0,0xffffff);
    opt.opacity=clamp(value(L"Opacity",opt.opacity),0,100);
    plusui::adaptive=theme==Automatic||theme==Crystal;
    return ok;
}
void themeFile(bool importing){
    if(test)return;
    if(importing){
        auto path=chooseFile(L"Import theme",L"Drift theme\0*.drifttheme\0\0");
        if(path.empty())return;
        if(!themeIO(path,true))utility::tell(L"Choose a valid Drift theme.");
        else plusui::sampleGlass();
        return;
    }
    wchar_t path[MAX_PATH]=L"My theme.drifttheme";
    OPENFILENAMEW dialog{sizeof(dialog)};dialog.hwndOwner=pop;dialog.lpstrFile=path;dialog.nMaxFile=MAX_PATH;
    dialog.lpstrFilter=L"Drift theme\0*.drifttheme\0\0";dialog.lpstrDefExt=L"drifttheme";
    dialog.Flags=OFN_OVERWRITEPROMPT|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
    inMenu=true;bool ok=GetSaveFileNameW(&dialog);inMenu=false;
    if(!ok)return;
    if(!lower(path).ends_with(L".drifttheme")){utility::tell(L"Use the .drifttheme extension.");return;}
    Str tmp=Str(path)+L"."+to_wstring(GetTickCount64())+L".tmp";
    auto f=_wfopen(tmp.c_str(),L"wbx");if(!f){utility::tell(L"Unable to create theme file.");return;}
    fclose(f);
    if(!themeIO(tmp,false)||!MoveFileExW(tmp.c_str(),path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        DeleteFileW(tmp.c_str());utility::tell(L"Could not save theme.");
    }
}
void customLayout(bool save){
    constexpr auto section=L"CustomDesktop";
    auto field=[&](PCWSTR name,int v,int low,int high){
        if(save){WritePrivateProfileStringW(section,name,to_wstring(v).c_str(),settings.c_str());return v;}
        return clamp(int(GetPrivateProfileIntW(section,name,v,settings.c_str())),low,high);
    };
    opt.barSize=field(L"Bar",opt.barSize,80,140);opt.dockSize=field(L"Dock",opt.dockSize,80,150);
    launcherSize=field(L"Launcher",launcherSize,75,130);autoDock=field(L"Hide",autoDock,0,1);
    opt.quiet=field(L"Quiet",opt.quiet,0,1);plusui::island=field(L"Style",plusui::island,0,3);
    for(int i=0;i<ui::WidgetCount;i++)if(i!=ui::Retired28)opt.widgets.zone[i]=field((L"Zone"+to_wstring(i)).c_str(),opt.widgets.zone[i],0,3);
    if(save)WritePrivateProfileStringW(section,L"Order",ui::encode(opt.widgets.order).c_str(),settings.c_str());
    else{
        wchar_t order[512]{};GetPrivateProfileStringW(section,L"Order",L"",order,512,settings.c_str());
        if(*order)opt.widgets.order=ui::decode(order,ui::WidgetCount,true);
        opt.widgets.clean();
    }
}
int beforeRule=-1,ignoredRule=-1;
void rememberReturn(int id){
    beforeRule=id;
    if(!test)WritePrivateProfileStringW(L"LocalTools",L"ReturnProfile",id<0?nullptr:to_wstring(id).c_str(),settings.c_str());
}
int activeRule(){
    if(autoProfile&&plusui::playingGame)return 2;
    if(!linkedApp.empty())for(auto& item:items)
        if(!item.windows.empty()&&!_wcsicmp(item.path.c_str(),linkedApp.c_str()))return target;
    return -1;
}
void switchProfile(int n,bool automatic){
    if(n>=int(profileNames.size())||n< -1)return;
    if(!automatic&&!test){ignoredRule=activeRule();rememberReturn(-1);}
    if(n==-1){
        customLayout(true);current=0;plusui::settingsIO(true);drawPanel();return;
    }
    if(n==current)return;
    if(!current)customLayout(true);
    else customLayout(false);
    if(n==1){
        opt.widgets.move(ui::ToolNotes,3);opt.widgets.move(ui::ToolClip,3);opt.widgets.move(ui::Clock,3);
    }else if(n>=2){
        opt.widgets=ui::Layout{};
        for(int i=0;i<ui::WidgetCount;i++)opt.widgets.zone[i]=0;
        for(auto key:{ui::Clock,ui::Volume,ui::Controls})opt.widgets.move(key,3);
        plusui::island=1;autoDock=true;opt.barSize=90;opt.dockSize=90;
        if(n==2)for(auto key:{ui::ToolCpu,ui::ToolGpu,ui::ToolReticle})opt.widgets.move(key,1);
        if(n==3){opt.quiet=true;opt.widgets.move(ui::ToolNotes,1);}
    }
    current=n;if(test)return;
    plusui::settingsIO(true);persist();position();drawPanel();
    if(n==3&&!automatic)floating::open(FOCUSVIEW);
}
void watchGames(){
    if(test||inMenu||movingDock||activeSlider||panel!=NONE)return;
    static bool initialized=false;
    if(!initialized){
        initialized=true;
        int id=int(GetPrivateProfileIntW(L"LocalTools",L"ReturnProfile",99,settings.c_str()));
        if(id>=0&&id<int(profileNames.size()))beforeRule=id;
    }
    int next=activeRule();
    if(ignoredRule>=0&&ignoredRule==next)return;
    ignoredRule=-1;
    if(next>=0){
        if(current==next)return;
        if(beforeRule<0)rememberReturn(current);
        switchProfile(next,true);
    }else if(beforeRule>=0){
        switchProfile(beforeRule,true);rememberReturn(-1);
    }
}
void restoreClicks(){floating::restoreInput();}
}
