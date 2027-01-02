#pragma once
// Preview is staged separately. A late decode cannot commit a pack or change a launch route.
namespace iconManager {
unsigned previewTicket=0;
struct Sample {Str name;Art image;};
vector<Sample> samples;
Str candidate;
bool staging=false,ready=false,preparing=false;
Str previewTitle(){return packs::title(staging?candidate:personal::pack);}
void paintSamples(Paint& p,int x,int y,int width){
    int n=min(int(samples.size()),min(6,width/38));
    for(int i=0;i<n;i++){
        int left=x+width-(n-i)*38;
        if(!paintLogo(p,samples[i].image,left,y-16,32))p.glyph(0xECAA,left+16,y,18,dim);
    }
}
void stopPreview(){
    ++previewTicket;staging=false;candidate.clear();samples.clear();ready=false;preparing=false;
}
void preview(const Str& path){
    auto token=++previewTicket;
    preparing=true;ready=false;samples.clear();
    background([to=bar,token,path,apps=list.apps]{
        vector<Sample> gallery,originals;
        Str title;int matched=0;bool valid=false;
        try{
            auto base=lib::root();auto pref=packs::preferences(base);
            auto index=packs::scan(path,base,pref,true,&title);
            valid=packs::kind(path)!=packs::Kind::Local||!index.empty();
            set<Str> seen;
            int fallbackAttempts=0;
            for(auto& a:apps){
                if(!seen.insert(lib::alias(a.name)).second)continue;
                auto source=packs::resolve(index,a.id,a.id,a.name,L"");
                if(source&&source->file!=packs::original){
                    ++matched;
                    if(gallery.size()<6)try{
                        if(auto art=packs::decode(*source))gallery.push_back({a.name,art});
                    }catch(...){}
                }else if(originals.size()<6&&gallery.size()<6&&fallbackAttempts++<12)try{
                    if(auto art=resolveIcon(a.id,nullptr))originals.push_back({a.name,art});
                }catch(...){}
            }
            for(auto& s:originals)if(gallery.size()<6)gallery.push_back(s);
        }catch(...){}
        post(to,[token,path,title,valid,matched,gallery=std::move(gallery)]()mutable{
            if(closing||token!=previewTicket)return;
            if(!title.empty())packs::titles[path]=title;
            samples=std::move(gallery);ready=valid;preparing=false;
            if(!valid)status=L"Check pack format and artwork";
            else if(path.empty())results=L"Original Windows artwork";
            else results=to_wstring(matched)+L" of "+to_wstring(list.names.size())+L" matched · "+
                to_wstring(max(0,int(list.names.size())-matched))+L" unmatched";
            repaint();
        });
    });
}
void showSamples(){
    vector<Art> art;vector<Str> names;
    for(auto& item:samples){art.push_back(item.image);names.push_back(item.name);}
    if(!names.empty())launcher::choose(names,L"",false,0,&art);
}
}
