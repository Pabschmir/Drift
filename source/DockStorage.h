#pragma once
namespace outputs {
constexpr auto primaryKey=L"Main";
Str section(const Str& key){return L"DockV1."+key;}
bool writeError=false;
void transfer(const Str& key,Profile& p,bool writing){
    if(key.empty()||settings.empty())return;
    auto name=section(key);
    auto value=[&](Str id,Str& data){
        if(writing){
            if(!WritePrivateProfileStringW(name.c_str(),id.c_str(),data.c_str(),settings.c_str()))writeError=true;
        }else{
            wchar_t buf[4096]{};
            GetPrivateProfileStringW(name.c_str(),id.c_str(),data.c_str(),buf,4096,settings.c_str());
            data=buf;
        }
    };
    auto number=[&](Str id,auto& n,int low,int high){
        Str s=to_wstring(int(n));value(id,s);
        if(!writing)n=clamp(_wtoi(s.c_str()),low,high);
    };
    number(L"Enabled",p.enabled,0,1);number(L"HideFull",p.hide,0,1);
    number(L"RevealStart",p.reveal,0,1);number(L"Align",p.alignment,0,2);
    if(key!=primaryKey){
        Str local=ui::encode(p.localWidgets);
        value(L"LocalWidgets",local);
        if(!writing){
            p.localWidgets=ui::decode(local,ui::WidgetCount);
            erase(p.localWidgets,int(ui::Retired28));
        }
        number(L"Edge",p.edge,0,3);number(L"Auto",p.automatic,0,1);
        number(L"Mode",p.mode,0,2);number(L"Running",p.running,0,2);number(L"Match",p.match,0,1);number(L"Custom",p.customized,0,1);
        auto& a=p.look;
        number(L"Size",a.size,80,150);number(L"Icon",a.icon,80,115);number(L"Zoom",a.mag,100,170);
        number(L"Gap",a.gap,0,24);number(L"Pad",a.pad,12,64);number(L"Radius",a.radius,0,150);
        number(L"Material",a.material,0,personal::Smoked);number(L"Glass",a.glass,-1,3);
        number(L"Tint",a.tint,0,0xffffff);number(L"Opacity",a.opacity,0,100);number(L"Gradient",a.gradient,0,3);
        auto& l=p.layout;
        auto paths=[&](Str prefix,vector<Str>& v,int cap){
            int count=int(v.size());number(prefix+L"Count",count,0,cap);
            if(!writing)v.resize(count);
            for(int i=0;i<count;++i)value(prefix+to_wstring(i),v[i]);
            if(!writing)erase(v,Str{});
        };
        paths(L"Pin",l.shortcuts,shelfui::maxPins);
        int count=int(l.groups.size());
        int previous=writing?min(8u,GetPrivateProfileIntW(name.c_str(),L"Groups",0,settings.c_str())):0;
        number(L"Groups",count,0,8);
        // Drop the retired slot's shortcut paths too. Linked directories and
        // their contents are never touched.
        for(int k=count;k<previous;++k){
            auto prefix=L"Group"+to_wstring(k)+L".";
            auto clear=[&](Str field){
                if(!WritePrivateProfileStringW(name.c_str(),(prefix+field).c_str(),nullptr,settings.c_str()))writeError=true;
            };
            for(auto key:{L"Title",L"Link",L"View",L"Count"})clear(key);
            for(int j=0;j<12;++j){clear(to_wstring(j));clear(L"Name"+to_wstring(j));}
        }
        if(!writing)l.groups.resize(count);
        for(int i=0;i<count;++i){
            auto& group=l.groups[i];auto id=L"Group"+to_wstring(i)+L".";
            value(id+L"Title",group.name);value(id+L"Link",group.linked);number(id+L"View",group.view,0,2);
            paths(id,group.apps,12);
            for(int j=0;j<int(group.apps.size());++j){
                auto& path=group.apps[j];Str alias;
                if(group.aliases.contains(path))alias=group.aliases[path];
                value(id+L"Name"+to_wstring(j),alias);
                if(!writing&&!alias.empty())group.aliases[path]=alias;
            }
        }
        Str order=ui::encode(l.order.ids);value(L"Order",order);
        if(!writing){l.order.ids=ui::decode(order,shelfui::Order::limit);l.order.reconcile(int(l.shortcuts.size()),count);}
    }
    int count=int(p.icons.size());number(L"Images",count,0,shelfui::maxPins);
    auto it=p.icons.begin();
    for(int i=0;i<count;++i){
        Str app,file;if(writing){app=it->first;file=it->second;++it;}
        value(L"App"+to_wstring(i),app);value(L"Image"+to_wstring(i),file);
        if(!writing&&!app.empty()&&!file.empty())p.icons[app]=file;
    }
}
void load(const Str& key,Profile& p){
    p=Profile{};p.enabled=key==primaryKey;
    transfer(key,p,false);
}
void save(Profile& p){
    writeError=false;
    if(&p==&mainProfile)transfer(primaryKey,p,true);
    else for(auto& [key,item]:profiles)if(&item==&p){transfer(key,p,true);break;}
    if(writeError)shellStage("dock.profile.write.failed");
}
void discover(){
    static Str path;
    if(path!=settings){
        path=settings;load(primaryKey,mainProfile);
        if(health::safe)mainProfile.enabled=true;
    }
    for(auto& d:displays::connected)if(!d.key.empty()&&!profiles.contains(d.key))load(d.key,profiles[d.key]);
}
}
