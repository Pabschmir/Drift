#pragma once
void paint(Paint& p){
    int w=width(),h=height();
    p.glass(1,1,w-2,h-2,21,clamp(tint(),.84f,.93f));

    SYSTEMTIME st{};GetLocalTime(&st);wchar_t clock[64]{};
    GetDateFormatW(MAKELCID(MAKELANGID(LANG_ENGLISH,SUBLANG_ENGLISH_UK),SORT_DEFAULT),0,&st,L"ddd d MMM",clock,64);
    wchar_t time[12]{};swprintf_s(time,L"  %02d:%02d",st.wHour,st.wMinute);wcscat_s(clock,time);
    if(header){
        Str info=clock;
        if(style13::headerMode==2)info=(degrees.empty()?Str(L"Weather unavailable"):degrees+L"  "+conditions)+L"   ·  "+time;
        if(style13::headerMode==3)info=track.title.empty()?L"No media playing":track.title+L"   ·   "+track.artist;
        if(style13::headerMode==4)info=L"CPU  "+to_wstring(stats.cpu)+L"%      Memory  "+to_wstring(stats.ram)+L"%";
        p.text(compact(info,(w-44)/10),14,8,w-28,36,style13::headerMode==1?18:15,white,true,true);
    }
    if(!bare()){
    p.box(20,h-footer,w-40,1,0,white,.095f);
    p.box(23,h-41,30,30,15,white,.10f);
    p.glyph(0xE77B,38,h-26,15,white);
    p.text(test?L"Windows account":account,64,h-footer,210,footer,13,white,false,true);
    p.glyph(0xE713,w-83,h-26,16,dim);
    p.glyph(0xE7E8,w-39,h-26,17,white);
    }
    D2D1::Matrix3x2F original;p.dc->GetTransform(&original);
    p.dc->SetTransform(D2D1::Matrix3x2F::Translation(0,header)*original);
    if(resultsView::active)resultsView::paint(p);else paintContent(p);
    if(historyOpen){
        float t=min(1.f,float(GetTickCount64()-historyStart)/170.f);
        float y=75-18*(1-t)*(1-t);
        p.glass(12,71,w-24,bodyHeight()-72,13,.97f);
        p.box(16,y,w-32,bodyHeight()-79,13,white,.055f);
        p.text(L"Recent searches",33,y+3,w-180,42,15,white,false,true);
        if(!history.empty())p.text(L"Clear all",w-125,y+3,89,42,13,dim,false,true,false,true);
        else p.text(L"Searches you use will appear here.",33,y+48,w-77,34,13,dim);
        for(int i=0;i<int(history.size())&&126+i*40+38<bodyHeight();++i){
            int row=int(y)+48+i*40;
            p.glyph(0xE81C,44,row+18,14,dim);
            p.text(compact(history[i],(w-137)/8),68,row,w-136,37,14,white);
            p.glyph(0xE711,w-47,row+18,11,dim);
        }
    }
    if(dragPin.moved&&dragPin.index>=0&&dragPin.index<int(pinned.size())){
        float x=dragPin.cursor.x,y=dragPin.cursor.y;
        p.box(x-28,y-28,56,56,13,night,.86f);
        drawTile(p,pinned[dragPin.index],x,y-27);
    }
    p.dc->SetTransform(original);
}
void dismiss(const Str& path){
    if(test)return;
    Str key=hiddenKey(path);
    if(!WritePrivateProfileStringW(L"StartHidden",key.c_str(),L"1",settings.c_str()))return;
    erase_if(suggestions,[&](auto& a){return a.path==path;});
    hiddenPaths.insert(key);
    erase_if(files,[&](auto& a){return a.path==path;});
    refreshSearchHistory();over=-1;scroll=selected=0;loadIcons();drawPanel();
}
void context(int x,int y){
    if(!resultsView::active&&hub::active&&!historyOpen){hub::execute(hub::hitRow(x,y),true);return;}
    if(historyOpen||resultsView::active)return;
    int page=categoryAt(x,y);
    if(page>0){
        int action=choose({L"Rename page",L"Remove page…"},L"");
        if(action==1){
            inMenu=true;
            auto confirm=MessageBoxW(pop,(L"Remove "+categories[page]+L"? Its pins and folders will move to Home.").c_str(),L"Remove page",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION);
            inMenu=false;
            if(confirm==IDYES){removePage(page);changedPins();}
        }
        if(action!=0)return;
        auto name=pagePrompt(categories[page]);
        if(!name.empty()&&name.size()<=16){
            categories[page]=name;
            WritePrivateProfileStringW(L"StartPages",to_wstring(page).c_str(),name.c_str(),settings.c_str());drawPanel();
        }
        return;
    }
    int i=hit(x,y);
    if(i==-1){if(showingPins()&&y>=gridY())addMenu();return;}
    int app=i<0?-1:appIndex(i);
    if(app>=0){
        if(showingPins()){pinMenu(results[app]);return;}
        auto a=apps[results[app]];
        if(a.folder){if(choose({L"Open folder"},L"")==0)launch(i);return;}
        auto target=pinTarget(a);
        if(pinExists(target)){
            int pick=choose({L"Unpin from "+categories[category],L"Edit icon…"},L"");
            if(pick==1){iconManager::edit(target,a.name);return;}
            if(pick==0){
                erase_if(pinned,[&](auto& pin){return !pin.folder&&pin.target==target&&(category?pin.parent.starts_with(rootFor(category)):!pin.parent.starts_with(L"@"));});changedPins();
            }
        }else{
            int choice=choose({L"Pin to "+categories[category],L"Pin to page…",L"Edit icon…"},L"");
            if(choice==2){iconManager::edit(target,a.name);return;}
            if(choice==0)pinApp(a);
            if(choice==1){int n=choose(categories,L"");if(n>=0){int saved=category;category=n;pinApp(a);category=saved;}}
        }
        return;
    }
    if(unified::active){
        if(unified::fileAction(i,false))return;
        int n=unified::indexAt(i,unified::Recent);if(n<0)return;
        auto s=suggestions[picks[n]];
        int choice=choose({L"Open in browser",L"Copy link",L"Remove from suggestions"},L"");
        if(choice==0)useSuggestion(s);
        if(choice==1)picker::copy(s.path);
        if(choice==2)dismiss(s.path);
        return;
    }
    int k=i<0?-2-i:i-firstApps();
    bool suggestion=k<int(picks.size());
    Suggestion s=suggestion?suggestions[picks[k]]:Suggestion{};
    Str path=suggestion?s.path:files[k-picks.size()].path;
    if(suggestion&&s.kind==5){desk::openSuggestion(s.path);return;}
    if(!suggestion||s.kind==2){desk::fileMenu(path,suggestion);return;}
    int choice=choose({L"Open in browser",L"Copy link",L"Remove from suggestions"},L"");
    if(choice==0)useSuggestion(s);
    if(choice==1)picker::copy(path);
    if(choice==2)dismiss(path);
}
void down(int x,int y){
    if(!resultsView::active&&hub::active&&!historyOpen&&y>=70&&y<bodyHeight()-54){hub::click(x,y);return;}
    if(y<0)return;
    if(resultsView::active&&y<bodyHeight()){resultsView::click(x,y);return;}
    if(y<70&&x>=width()-103&&x<width()-64){
        historyOpen=!historyOpen;historyStart=GetTickCount64();
        if(historyOpen&&motion::enabled)SetTimer(pop,89,16,nullptr);
        else historyStart-=200;
        drawPanel();return;
    }
    if(historyOpen){
        if(y>=75&&y<120&&x>width()-132)history.clear();
        else if(y>=123&&y<bodyHeight()){
            int i=(y-123)/40;
            if(i<int(history.size())&&126+i*40+38<bodyHeight()){
                if(x>width()-69)history.erase(history.begin()+i);
                else{query=history[i];querySelected=false;historyOpen=false;filter();}
            }else historyOpen=false;
        }else historyOpen=false;
        drawPanel();return;
    }
    if(y>=bodyHeight()){
        if(x>width()-62)powerOptions();
        else if(x>=width()-106){hidePanel();run(L"ms-settings:");}
        else if(x<228)profileMenu();
        return;
    }
    int i=hit(x,y);
    if(unified::active&&i>=0&&x>=width()-unified::previewWidth()-58&&x<width()-unified::previewWidth()&&
        (appIndex(i)>=0||unified::fileAt(i)>=0||unified::indexAt(i,unified::Recent)>=0)){context(x,y);return;}
    if(!unified::active&&x>=width()-64&&i!=-1&&(i<0||searching())){context(x,y);return;}
    if(i>=0&&showingPins()){
        dragPin={results[i],{x,y},{x,y},false,i,i};SetCapture(pop);return;
    }
    click(x,y);
}
void drag(int x,int y,bool finish,bool cancel){
    if(dragPin.index<0)return;
    dragPin.cursor={x,y};
    if(abs(x-dragPin.start.x)+abs(y-dragPin.start.y)>6)dragPin.moved=true;
    int i=hit(x,y);over=-1;
    if(dragPin.moved&&!cancel){
        dragPin.page=categoryAt(x,y);
        dragPin.merge=-1;
        int gap=dragPin.from;
        if(x>=16&&x<width()-16&&y>=gridY()&&y<bodyHeight()){
            int cell=min(cols()-1,(x-16)/pitch());
            int target=scroll+(y-gridY())/rowHeight*cols()+cell;
            auto center=slotPoint(target);
            if(i>=0&&i!=dragPin.from&&!pinned[dragPin.index].folder&&home()&&
                abs(x-center.x)<=21&&abs(y-center.y-27)<=22){
                dragPin.merge=i;
            }else{
                int before=target+(x>center.x);
                gap=clamp(before-(before>dragPin.from),0,int(results.size())-1);
            }
        }
        setGap(gap);
        if(!finish&&!test&&last()&&!dragPin.scrolling)dragPin.scrolling=SetTimer(pop,91,160,nullptr)!=0;
    }
    if(!finish){motion::request();return;}
    vector<TilePoint> previous;
    if(dragPin.moved){
        for(int j=0;j<int(results.size());++j)previous.push_back(tilePoint(j));
        previous[dragPin.from]={float(x),float(y-27)};
    }
    auto current=dragPin;dragPin={};KillTimer(pop,91);
    if(GetCapture()==pop)ReleaseCapture();
    origins.clear();motionStart=0;
    if(cancel||!showingPins()||panel!=START_APPS){drawPanel();return;}
    if(current.moved){
        if(current.page>=0&&current.page!=category){
            movePage(current.index,current.page);savePins();selectPage(current.page,current.index);return;
        }
        if(current.merge>=0&&combine(current.index,results[current.merge])){changedPins();return;}
        if(current.gap!=current.from){
            reorder(current.from,current.gap);savePins();int saved=scroll;filter();scroll=min(saved,last());
            origins.resize(previous.size());
            for(int j=0;j<int(previous.size());++j)origins[shifted(j,current.from,current.gap)]=previous[j];
            animatePins();
        }
        else if(current.gap==current.from){origins=std::move(previous);animatePins();}
    }else if(i>=0&&results[i]==current.index){launch(i);return;}
    drawPanel();
}
void dragScroll(){
    if(!dragPin.moved){KillTimer(pop,91);return;}
    int y=dragPin.cursor.y;
    if(y<gridY()||y>=bodyHeight())return;
    int delta=y<gridY()+13?-1:y>=bodyHeight()-22?1:0;
    int next=clamp(scroll+delta*cols(),0,last());
    if(next!=scroll){scroll=next;origins.clear();drag(dragPin.cursor.x,y,false,false);}
}
