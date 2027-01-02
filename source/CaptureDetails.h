#pragma once
bool viaOBS(){return recorder::active||(!active()&&external);}
void recordRoute(){if(viaOBS())showPanel(RECORDING);else action(1);}
int tabFor(int id){
    if(id>=600+16&&id<600+23)return 5;
    if(id>=Usage&&id<=Organize)return 4;
    if(id==ClipSound)return 3;
    if((id>=Speaker&&id<Folder&&id!=Voice)||(id>=Gate&&id<=MicTest))return 3;
    if(id==Encoder||id==Disk||id==Detect||id==Indicator||(id>=Include&&id<=Delay)||id==External||id==Obs)return 2;
    if(id==Size||id==Rate||id==Cursor||id==Bitrate||(id>=Border&&id<=RateNumber))return 1;
    return 0;
}
PCWSTR detail(int id){
    switch(id){
        case Replay:return gameAuto()?L"Waiting or buffering in games.":L"Keep recent video ready.";
        case AutoGames:return activation==1&&!automatic?L"Confirm to resume replay.":L"Only eligible game windows.";
        case ManageGames:return L"Add, detect or exclude apps.";
        case ShowReady:return L"Recording stays visible.";
        case GameBack:return L"Return to Capture.";
        case RefreshGames:return L"Check running games.";
        case Save:return L"Save available history.";
        case Show:return L"Record from now on.";
        case Duration:return L"How much to keep.";
        case Quality:return L"Balance detail and size.";
        case Screen:return L"For full display video.";
        case Voice:return L"Allow separately. Turn off to revoke.";
        case Sound:return L"Choose what you hear.";
        case Startup:return L"Choose when to buffer.";
        case Source:return L"Window or full screen.";
        case Rate:return L"Frames per second.";
        case RatePreset:return L"24, 30, 48, 60, 90, 120.";
        case Bitrate:return L"More detail, larger files.";
        case Border:return L"Requires permission from Windows.";
        case Position:return L"Drag it on each display.";
        case Disk:return L"Use drive space to reduce RAM use.";
        case Detect:return L"Also match known game locations.";
        case Include:return L"Choose a game EXE.";
        case Exclude:return L"Overrides added games.";
        case Delay:return L"Keep clips available.";
        case External:return L"Use the optional OBS controls.";
        case ClipSound:return studioPrefs::appSound(L"drift.capture")==studioPrefs::silent||!appearance::alertVolume?
            L"Muted in Sounds.":L"Plays after the file is saved.";
        case Permit:return L"Remember or revoke.";
        case MicState:return state.micStatus==L"Denied"?L"Select to retry access.":state.mic?L"Select to mute.":L"Select to unmute.";
        case Gate:return L"Quiet sounds below the threshold.";
        case Threshold:return L"Line on the mic meter.";
        case Separate:return L"Keep voice and desktop audio apart.";
        case MicTest:return L"3 s · No file saved.";
        case Listen:return L"Stops on leaving Audio.";
        case Organize:return L"Save each game in its own folder.";
        case Quota:return L"Stop before filling up.";
        default:return nullptr;
    }
}
