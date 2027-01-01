using Art=shared_ptr<int>;
constexpr auto exe=L"C:\\Fixture\\Cloudflare WARP.exe";
HWND host=HWND(21),callback=HWND(42),overflow=HWND(23);
RECT target{-480,0,-448,48};
enum Mode{Normal,Missing,Duplicate,Reordered,Reused,Stale,ByGuid,Offscreen,Expired,OverBudget,WrongPath};
Mode mode=Normal;
int queries=0,scans=0,loads=0;
namespace appbars {
struct Identity{HWND task;DWORD pid=7;};
Identity probe(){return {host};}
DWORD owner(HWND w){return w==callback?44:7;}
}
namespace traySession {
struct Scope {appbars::Identity shell;unsigned generation=0;};
struct Request {
    Scope scope;
    uint64_t deadline=GetTickCount64()+3500;
    bool cancelled=false;
    bool active(){return !cancelled&&mode!=Expired;}
    bool valid(){return active();}
};
using Ticket=shared_ptr<Request>;
struct Process {DWORD pid=0;DWORD born=123;bool operator==(const Process&)const=default;};
Process process(DWORD pid){return {pid,DWORD(mode==Reused?321:123)};}
struct Owner{};
Owner ownerOf(HWND){return {};}
HWND overflow(appbars::Identity,bool){return ::overflow;}
}
Str processPath(DWORD){return exe;}
struct Element {
    RECT bounds;
    HRESULT get_CurrentBoundingRectangle(RECT* r){*r=bounds;return S_OK;}
};
struct TrayButton{shared_ptr<Element> element;Str name,help;HWND host;vector<int> runtime;};
vector<TrayButton> buttons;
struct TrayControls {
    bool icons=true;
    explicit TrayControls(traySession::Ticket){}
    vector<TrayButton> read(HWND w){
        vector<TrayButton> found;
        for(auto& b:buttons)if(b.host==w)found.push_back(b);
        return found;
    }
};
Art warpArtwork(const auto&,const Str&){return {};}
HWND batteryWidget(HWND,const auto&){return nullptr;}
bool sameButton(const TrayButton&,const traySession::Ticket&){return mode!=Stale;}
