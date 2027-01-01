#pragma once
// A logical primary layout follows the existing DockDisplay choice. Other
// layouts are keyed by the opaque display path already used by the bar.
namespace outputs {
enum Mode {Mirror,Local,Independent};
enum Running {Everywhere,Here,Pins};
struct Look {
    int size=100,icon=100,mag=150,gap=0,pad=22,radius=100;
    int material=0,glass=-1,opacity=82,tint=0x283743,gradient=0;
    void exchange(){
        swap(size,opt.dockSize);swap(icon,opt.iconSize);swap(mag,zoom);
        swap(gap,appearance::gap);swap(pad,appearance::padding);swap(radius,appearance::radius);
        swap(material,personal::material[personal::Dock]);swap(glass,treatment::choices[personal::Dock]);
        swap(opacity,opt.opacity);
    }
};
struct Layout {
    vector<Str> shortcuts;
    vector<Group> groups{{L"Tools",{}}};
    shelfui::Order order;
    void exchange(){shortcuts.swap(pins);groups.swap(folders);swap(order,shelfOrder);}
};
struct Profile {
    bool enabled=false,match=true,automatic=true,hide=true,reveal=true,customized=false;
    int edge=ABE_BOTTOM,alignment=1,mode=Mirror,running=Everywhere;
    Look look;
    Layout layout;
    vector<int> localWidgets;
    map<Str,Str> icons;
};
struct Surface;
map<Str,Profile> profiles;
Profile mainProfile{true};
Surface* bound=nullptr;
Profile* current=nullptr;
HMONITOR mainMonitor=nullptr;
int alignDock=1;
HWND panelOwner=nullptr,previewOwner=nullptr;
bool extra(){return current!=nullptr;}
bool local(){return current&&current->mode==Local;}
bool separate(){return current&&current->mode==Independent;}
void bind(Surface*);
Surface* owner(HWND);
unsigned revision=0;
int leases=0;
struct Scope {
    Surface* previous=bound;
    bool lease=false;
    explicit Scope(Surface* next):lease(next||previous){if(lease)++leases;bind(next);}
    explicit Scope(HWND w):Scope(owner(w)){}
    Scope(const Scope&)=delete;
    ~Scope(){bind(previous);if(lease)--leases;}
};
void reconcile();
void refreshAll(bool force=false);
void registerSurfaces();
void closeAll();
void start(bool opening);
void save(Profile&);
void changed();
void persistActive();
void load(const Str&,Profile&);
HMONITOR monitor();
map<Str,Str>& overrides(){return separate()?current->icons:mainProfile.icons;}
void collectArt(vector<pair<Str,HWND>>&,vector<Str>&,bool);
void redrawArt(const vector<pair<Str,HWND>>&);
void tintDock(Paint&);
void eachVisible(void (*paint)());
bool hasExtras();
}
