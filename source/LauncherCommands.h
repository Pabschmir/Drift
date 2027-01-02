#pragma once
// Explicit commands only. A normal search for "restart" remains a search.
#include "MachineInfo.h"
#include "Reminder.h"
#include "Transfers.h"
struct Command {PCWSTR name,example,description;bool info=false;};
constexpr Command commands[]={
    {L"workspace",L"workspace",L"Save or restore workspace sessions"},
    {L"widgets",L"widgets",L"Arrange desktop widgets"},
    {L"library",L"library",L"Widget library"},
    {L"capture",L"capture",L"Instant Replay and manual recording"},
    {L"notifications",L"notifications",L"Notification hub"},
    {L"shelf",L"shelf",L"Smart file shelf"},
    {L"focus",L"focus",L"Focus timer · try >focus 25m"},
    {L"break",L"break",L"Start a short break"},
    {L"gaming",L"gaming",L"Gaming dashboard"},
    {L"visualizer",L"visualizer",L"Live output levels"},
    {L"devices",L"devices",L"Device hub"},
    {L"battery",L"battery",L"Accessory batteries"},
    {L"mixer",L"mixer",L"App volumes & outputs"},
    {L"output",L"output",L"Choose audio devices"},
    {L"sound",L"sound",L"Windows sound settings"},
    {L"display",L"display",L"Display settings"},
    {L"storage",L"storage",L"Manage disk space"},
    {L"restart",L"restart",L"Restart Windows after confirmation"},
    {L"shutdown",L"shutdown",L"Shut down after confirmation"},
    {L"sleep",L"sleep",L"Put the PC to sleep"},
    {L"lock",L"lock",L"Lock this PC"},
    {L"signout",L"signout",L"Sign out of Windows"},
    {L"settings",L"settings",L"Drift settings"},
    {L"keybinds",L"keybinds",L"Edit keyboard shortcuts"},
    {L"dock",L"dock",L"Dock and taskbar settings"},
    {L"controls",L"controls",L"Open Control Center"},
    {L"taskmgr",L"taskmgr",L"Open Task Manager"},
    {L"downloads",L"downloads",L"Open Downloads"},
    {L"transfers",L"transfers",L"Monitor active and recent downloads"},
    {L"remind",L"remind me in 2h to eat",L"Create a calendar reminder"},
    {L"resize",L"resize",L"Resize an image"},
    {L"compress",L"compress",L"Compress a photo"},
    {L"convert",L"convert image",L"Convert PNG, JPEG or WebP"},
    {L"pdf",L"pdf",L"Merge, extract or compress PDFs"},
    {L"clean",L"clean",L"Review temporary files in Windows"},
    {L"colour",L"colour",L"Pick a colour on screen"},
    {L"record",L"record",L"Toggle recording · start or stop"},
    {L"obs",L"obs",L"OBS Studio recorder controls"},
    {L"saveclip",L"saveclip",L"Save instant replay"},
    {L"recordings",L"recordings",L"Open recordings folder"},
    {L"updates",L"updates",L"Open Windows Update"},
    {L"documents",L"documents",L"Open Documents"},
    {L"mute",L"mute",L"Toggle system mute"},
    {L"playpause",L"playpause",L"Play or pause media"},
    {L"next",L"next",L"Next track"},
    {L"prev",L"prev",L"Previous track"},
    {L"ip",L"ip",L"Local IPv4 and IPv6 addresses",true},
    {L"specs",L"specs",L"PC specs and System Information",true},
    {L"dns",L"dns",L"DNS servers by adapter",true},
    {L"gateway",L"gateway",L"Network gateways",true},
    {L"drives",L"drives",L"Local drive space",true},
    {L"ram",L"ram",L"Memory usage and available RAM",true},
    {L"monitors",L"monitors",L"Resolution and refresh rates",true},
    {L"winver",L"winver",L"Windows edition and build",true},
    {L"uptime",L"uptime",L"Time since Windows started"},
    {L"date",L"date",L"Copy today’s date"},
    {L"uuid",L"uuid",L"Generate a unique identifier"},
    {L"flip",L"flip",L"Flip a coin"},
    {L"roll",L"roll 2d6",L"Roll dice"},
    {L"pick",L"pick Pizza, Tacos, Sushi",L"Choose from a comma-separated list"},
    {L"random",L"random 1 100",L"Pick a number between two limits"},
    {L"8ball",L"8ball",L"Ask a yes or no question"},
    {L"color",L"color",L"Generate a random hex color"},
    {L"joke",L"joke",L"Get a desktop joke"}
};
int drawNumber(int lo,int hi){
    static mt19937 engine{unsigned(GetTickCount64()^GetCurrentProcessId())};
    return uniform_int_distribution<int>(lo,hi)(engine);
}
void resultRow(Str value,bool again=true){
    auto copy=[value]{if(picker::copy(value))hidePanel();};
    if(again)add(value,L"Enter to try again  ·  Right-click to copy",[s=query]{set(s);},copy);
    else add(value,L"Enter to copy",copy);
}
bool extraCommands(Str q){
    auto last=q.find_last_not_of(L" ");
    if(last==Str::npos)return false;
    q.resize(last+1);
    if(q==L"shut down")q=L"shutdown";
    if(q==L"sign out"||q==L"logoff")q=L"signout";
    if(q==L"reboot")q=L"restart";
    if(q==L"coin")q=L"flip";
    if(q==L"dice"||q.starts_with(L"dice "))q.replace(0,4,L"roll");
    if(q==L"recent downloads")q=L"transfers";
    if(q==L"taskmanager"||q==L"task manager")q=L"taskmgr";
    auto pos=q.find(L' ');auto cmd=q.substr(0,pos);
    auto arg=pos==Str::npos?Str{}:q.substr(pos+1);
    if(cmd==L"shutdown"&&!arg.empty())return false; // Existing timed command.
    auto it=find_if(std::begin(commands),std::end(commands),[&](auto& c){return cmd==c.name;});
    if(it==std::end(commands))return false;
    begin();
    if(cmd==L"workspace"){
        if(arg==L"save")add(L"Save workspace",L"Applications, folders and layout",[]{workspace::save();});
        else if(arg==L"restore")add(L"Restore workspace",L"Choose a saved session",[]{workspace::restore();});
        else add(L"Workspace sessions",L"Save, restore or remove a layout",[]{workspace::manage();});
        return true;
    }
    if(cmd==L"widgets"){
        if(arg==L"library")add(L"Widget library",L"Desktop bars, Control Center and docks",[]{widgets::manage();});
        else add(it->description,L"Add, remove or snap floating widgets to a grid",[]{floating::manage();});
        return true;
    }
    if(cmd==L"library"){add(it->description,L"Desktop bars, Control Center and docks",[]{widgets::manage();});return true;}
    if(cmd==L"capture"&&arg.empty()){add(it->description,L"Open Capture controls",[]{showPanel(CAPTURE_VIEW);});return true;}
    if(cmd==L"notifications"){add(it->description,L"Inbox, snoozed and history",[]{showPanel(INBOX);});return true;}
    if(cmd==L"remind"){
        Str original=query.substr(0,query.find_last_not_of(L" ")+1);
        auto parsed=reminder::parse(original.size()>=arg.size()?original.substr(original.size()-arg.size()):arg,time(nullptr));
        if(parsed.stamp.empty())add(L"Choose a time and message",L"Try >remind tomorrow at 9am to call Sam",[]{set(L">remind me in 15m to ");});
        else add(parsed.label,parsed.display+L"  ·  Enter to save in Quick Notes",[parsed]{everyday::remind(parsed.label,parsed.stamp);});
        rows.back().symbol=0xE823;return true;
    }
    if(cmd==L"transfers"){transfers::start();return true;}
    if(cmd==L"pdf"||cmd==L"resize"||cmd==L"compress"||(cmd==L"convert"&&arg==L"image")){
        add(it->description,L"Create a local copy · Originals stay untouched",[pdf=cmd==L"pdf"]{everyday::open(pdf);});
        rows.back().symbol=cmd==L"pdf"?0xE8A5:0xEB9F;return true;
    }
    if(cmd==L"obs"&&arg.empty()){add(it->description,L"Open OBS",[]{showPanel(RECORDING);});return true;}
    if(cmd==L"record"&&arg.empty()){add(it->description,L"Record",[]{captureUI::recordRoute();});return true;}
    int operation=cmd==L"record"?(arg==L"start"?5:arg==L"stop"?6:arg==L"toggle"?1:-1):
        cmd==L"saveclip"&&arg.empty()?0:cmd==L"recordings"&&arg.empty()?4:-1;
    if(operation>=0){
        add(operation==5?L"Start recording":operation==6?L"Stop recording":it->description,L"Drift Capture",[operation]{captureUI::action(operation);});return true;
    }
    if(cmd==L"colour"){add(it->description,L"Select a pixel",[]{picker::start();});return true;}
    if(cmd==L"clean"||cmd==L"updates"){
        add(it->description,L"Open Windows Settings",[cmd]{hidePanel();run(cmd==L"clean"?L"ms-settings:storagesense":L"ms-settings:windowsupdate");});return true;
    }
    if(it->info){machine::show(cmd);return true;}
    if(cmd==L"focus"||cmd==L"break"){
        bool rest=cmd==L"break";
        int sec=arg.empty()&&rest?300:duration(arg);
        if(!rest&&arg.empty())add(L"Focus",L"Start a session or resume · Try >focus 25m",[]{floating::open(FOCUSVIEW);});
        else if(sec)add(rest?L"Start break":L"Start focus",arg.empty()?L"5 minutes":arg,[=]{studio::startFocus(rest?-sec:sec);floating::open(FOCUSVIEW);});
        else add(L"Choose a duration",L"Use 10m or 1h",[=]{set(rest?L">break 5m":L">focus 25m");});
        return true;
    }
    if(arg.empty()){
        PanelType t=cmd==L"shelf"?SHELFVIEW:cmd==L"gaming"?GAMEVIEW:cmd==L"visualizer"?VISUALVIEW:
            cmd==L"devices"||cmd==L"battery"||cmd==L"output"?DEVICEVIEW:NONE;
        if(t!=NONE){add(it->description,L"Open pinnable widget",[t]{floating::open(t);});return true;}
        if(cmd==L"mixer"){add(it->description,L"Open volume mixer",[]{showPanel(MIX);});return true;}
        if(cmd==L"sound"||cmd==L"display"||cmd==L"storage"){
            add(it->description,L"Open Windows Settings",[cmd]{hidePanel();run(L"ms-settings:"+(cmd==L"storage"?Str(L"storagesense"):cmd));});return true;
        }
    }
    if(!arg.empty()&&cmd!=L"pick"&&cmd!=L"roll"&&cmd!=L"random"&&cmd!=L"8ball"){
        add(L"Try >"+Str(it->example),it->description);return true;
    }
    int power=cmd==L"restart"?2:cmd==L"shutdown"?3:cmd==L"lock"?0:cmd==L"sleep"?1:cmd==L"signout"?4:-1;
    if(power>=0){
        add(powerMenu::labels[power],L"Open confirmation",[power]{powerMenu::execute(power);});
        rows.back().symbol=powerMenu::icons[power];
    }else if(cmd==L"uptime"){
        auto minutes=GetTickCount64()/60000;
        resultRow(to_wstring(minutes/1440)+L"d "+to_wstring(minutes/60%24)+L"h "+to_wstring(minutes%60)+L"m",false);
    }else if(cmd==L"date"){
        SYSTEMTIME now{};GetLocalTime(&now);wchar_t buf[32]{};
        swprintf(buf,size(buf),L"%04d-%02d-%02d",now.wYear,now.wMonth,now.wDay);resultRow(buf,false);
    }else if(cmd==L"uuid"){
        GUID id{};wchar_t buf[48]{};
        if(SUCCEEDED(CoCreateGuid(&id))&&StringFromGUID2(id,buf,48))resultRow(lower(Str(buf).substr(1,36)),false);
        else add(L"Could not create an ID",L"Try again");
    }else if(cmd==L"flip")resultRow(drawNumber(0,1)?L"Heads":L"Tails");
    else if(cmd==L"8ball"){
        static constexpr PCWSTR replies[]={L"Absolutely.",L"Ask again after lunch.",L"All signs point to yes.",L"Sleep on it.",L"Probably not.",L"Trust your first instinct.",L"Nope.",L"Give it a shot."};
        resultRow(replies[drawNumber(0,int(size(replies))-1)]);
    }else if(cmd==L"joke"){
        static constexpr PCWSTR jokes[]={L"My tabs formed a union. They demand more space.",L"I told my PC to sleep. It asked for five more updates.",L"My keyboard quit. It needed some space.",L"My mouse took a day off. Nothing clicked.",L"I tried to organize my desktop. Now I have a folder called Desktop 2."};
        resultRow(jokes[drawNumber(0,int(size(jokes))-1)]);
    }else if(cmd==L"color"){
        wchar_t hex[10]{};swprintf(hex,size(hex),L"#%06X",unsigned(drawNumber(0,0xffffff)));resultRow(hex);
        rows.back().swatch=int(wcstoul(hex+1,nullptr,16));
    }else if(cmd==L"pick"){
        vector<Str> options;Str piece;
        auto start=query.find_first_not_of(L" ",1);
        wistringstream in(pos==Str::npos?Str{}:query.substr(start+pos+1));
        while(getline(in,piece,L',')){
            auto first=piece.find_first_not_of(L" ");
            if(first!=Str::npos)options.push_back(piece.substr(first,piece.find_last_not_of(L" ")-first+1));
        }
        if(options.size()<2)add(L"Enter two or more choices",L"Try >pick Pizza, Tacos, Sushi");
        else resultRow(options[drawNumber(0,int(options.size())-1)]);
    }else if(cmd==L"random"){
        auto dash=arg.find(L'-',1);if(dash!=Str::npos&&arg.find(L' ')==Str::npos)arg[dash]=L' ';
        int lo=1,hi=100;Str extra;wistringstream in(arg);
        if(!arg.empty()&&(!(in>>lo>>hi)||(in>>extra)||lo>hi||lo< -1000000||hi>1000000))
            add(L"Enter two numbers in ascending order",L"Try >random 1 100 · Limits ±1,000,000");
        else resultRow(to_wstring(drawNumber(lo,hi)));
    }else if(cmd==L"roll"){
        int count=1,sides=6;
        if(!arg.empty()){
            auto d=arg.find(L'd');
            auto parse=[](Str s){return s.empty()||s.size()>4||s.find_first_not_of(L"0123456789")!=Str::npos?0:_wtoi(s.c_str());};
            if(d&&d!=Str::npos)count=parse(arg.substr(0,d));
            sides=parse(d==Str::npos?arg:arg.substr(d+1));
        }
        if(count<1||count>20||sides<2||sides>1000)add(L"Try >roll 2d6 or >roll d20",L"1–20 dice, 2–1000 sides each");
        else{
            int total=0;Str parts;
            for(int i=0;i<count;i++){int n=drawNumber(1,sides);total+=n;if(i)parts+=L" + ";parts+=to_wstring(n);}
            resultRow(to_wstring(total)+(count>1?L"   ·   "+parts:Str{}));
        }
    }else add(it->description,L"Press Enter",[cmd]{
        if(cmd==L"settings"||cmd==L"keybinds"||cmd==L"dock"){openPrefs(cmd==L"settings"?0:cmd==L"keybinds"?16:2);return;}
        if(cmd==L"controls"){showPanel(CENTER);return;}
        hidePanel();
        if(cmd==L"taskmgr")run(sysFile(L"Taskmgr.exe"));
        else if(cmd==L"mute")sendKey(VK_VOLUME_MUTE,false);
        else if(cmd==L"downloads"||cmd==L"documents"){
            PWSTR path=nullptr;
            if(SUCCEEDED(SHGetKnownFolderPath(cmd==L"downloads"?FOLDERID_Downloads:FOLDERID_Documents,0,nullptr,&path))){
                Str folder=path;CoTaskMemFree(path);run(folder);
            }else utility::tell(L"Windows couldn’t locate this folder.");
        }else if(cmd==L"playpause"||cmd==L"next"||cmd==L"prev")syncTrack(cmd==L"next"?3:cmd==L"prev"?1:2);
    });
    return true;
}
