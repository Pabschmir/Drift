#pragma once
namespace bindings {
constexpr int first=600;
const vector<Str> actions={L"Open Start",L"Control Center",L"Quick notes",L"Converter",L"Clipboard history",L"Media player",L"Lyrics",L"Toggle crosshair",L"Screenshot",L"Emoji picker",L"Search local drives",L"Scan QR code",L"Volume mixer",L"Toggle gaming mode",L"Power menu",L"Settings",L"Save instant replay",L"Start or stop recording",L"Toggle instant replay",L"Toggle capture microphone",L"Open recordings",L"Start recording",L"Stop recording"};
struct Binding{UINT chord=0;bool registered=false;};
vector<Binding> shortcuts(actions.size());
int editing=-1;
bool assigned(int i){return shortcuts[i].chord!=0;}
Str label(int i){
    auto [value,ok]=shortcuts[i];
    if(i==editing)return L"Press keys…";
    if(!value)return L"Set shortcut";
    UINT mods=value>>8,key=value&255;
    Str s=ok?L"":L"Busy · ";
    if(mods&MOD_CONTROL)s+=L"Ctrl + ";
    if(mods&MOD_ALT)s+=L"Alt + ";
    if(mods&MOD_SHIFT)s+=L"Shift + ";
    return s+(key>=VK_F1?L"F"+to_wstring(key-VK_F1+1):Str(1,wchar_t(key)));
}
bool assign(int i,UINT chord){
    auto& old=shortcuts[i];
    if(chord)for(auto& other:shortcuts)if(&other!=&old&&other.chord==chord)return false;
    if(chord==old.chord&&old.registered)return true;
    if(chord==(((MOD_CONTROL|MOD_ALT|MOD_SHIFT)<<8)|'D'))return false;
    if(old.registered)UnregisterHotKey(bar,first+i);
    auto install=[&](UINT v){return RegisterHotKey(bar,first+i,(v>>8)|MOD_NOREPEAT,v&255)!=FALSE;};
    if(chord&&!install(chord)){
        if(old.registered)old.registered=install(old.chord);
        return false;
    }
    old={chord,chord!=0};return true;
}
void init(){
    bool assignSave=false;
    for(int i=0;i<int(actions.size());++i){
        UINT value=GetPrivateProfileIntW(L"Shortcuts",to_wstring(i).c_str(),i==16?-1:0,settings.c_str());
        if(i==16&&value==UINT(-1)){assignSave=true;continue;}
        if(value&&!assign(i,value))shortcuts[i]={value,false};
    }
    if(assignSave){
        UINT key=((MOD_CONTROL|MOD_ALT)<<8)|VK_F10;
        if(!assign(16,key))shortcuts[16]={key,false};
    }
}
bool capture(UINT key){
    if(editing<0)return false;
    int i=editing;
    if(key==VK_ESCAPE){editing=-1;drawPanel();return true;}
    UINT mods=(GetKeyState(VK_CONTROL)<0?MOD_CONTROL:0)|(GetKeyState(VK_MENU)<0?MOD_ALT:0)|(GetKeyState(VK_SHIFT)<0?MOD_SHIFT:0);
    bool clear=key==VK_DELETE||key==VK_BACK;
    if(!clear&&(!(mods&(MOD_ALT|MOD_CONTROL))||!((key>='A'&&key<='Z')||(key>='0'&&key<='9')||(key>=VK_F1&&key<=VK_F11))))return true;
    editing=-1;
    if(!assign(i,clear?0:(mods<<8)|key))utility::tell(L"This shortcut is already in use. Choose another combination.");
    else WritePrivateProfileStringW(L"Shortcuts",to_wstring(i).c_str(),to_wstring(shortcuts[i].chord).c_str(),settings.c_str());
    drawPanel();return true;
}
void runAction(int i){
    if(test||closing||inMenu||i<0||i>=int(actions.size()))return;
    if(editing>=0){editing=-1;drawPanel();return;}
    switch(i){
        case 0:showStart();break;
        case 1:showPanel(CENTER);break;
        case 2:utility::perform(tiles::Notes);break;
        case 3:utility::perform(tiles::Convert);break;
        case 4:plusui::openHub(L">clip");break;
        case 5:floating::open(PLAYER);break;
        case 6:floating::open(LYRICVIEW);break;
        case 7:crosshair::toggle();break;
        case 8:utility::perform(tiles::Shot);break;
        case 9:plusui::openHub(L">emoji ");break;
        case 10:plusui::openHub(L"/");break;
        case 11:hidePanel();utility::scan::begin(false,true);break;
        case 12:showPanel(MIX);break;
        case 13:plusui::toggleGame();break;
        case 14:showPanel(POWER_LIST);break;
        case 15:openPrefs();break;
        case 16:case 17:case 18:case 19:case 20:case 21:case 22:captureUI::action(i-16);break;
    }
}
}
