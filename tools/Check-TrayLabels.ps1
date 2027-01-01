param([string]$Tree=(Split-Path $PSScriptRoot),[string]$Toolchain,[string]$Out,[switch]$Passive,[switch]$Before,[switch]$Both,[switch]$BuildOnly)
$ErrorActionPreference='Stop'
if(!$Toolchain){$Toolchain="$Tree/Drift-build/llvm-mingw-20261215-ucrt-x86_64/bin"}
if(!$Out){$Out="$Tree/build/tray-labels"}
$Out=(New-Item -Force -ItemType Directory -Path $Out).FullName
$src=(Resolve-Path "$Tree/source").Path
function Get-LabelSlice([string]$Name,[string]$From,[string]$To){
    $s=[IO.File]::ReadAllText("$src/$Name")
    $i=$s.IndexOf($From,[StringComparison]::Ordinal)
    if($i -lt 0 -or $i -ne $s.LastIndexOf($From,[StringComparison]::Ordinal)){throw "Check marker $From"}
    $end=$s.IndexOf($To,$i+$From.Length,[StringComparison]::Ordinal)
    if($end -le $i){throw "Missing $To"}
    $s.Substring($i,$end-$i)
}
$parts=@(
    Get-LabelSlice Services.h 'Str lower(Str s){' 'HWND spotifyWindow='
    if(!$Before){'#include "TrayLabels.h"'}
    if($Passive){
        Get-LabelSlice AppBars.h 'namespace appbars {' 'RECT stripRect('
        '}'
        '#include "TraySession.h"'
        Get-LabelSlice Drift.cpp 'Str processPath(DWORD pid){' '#include "Preferences.h"'
        Get-LabelSlice DockGroups.h 'inline constexpr wchar_t stickyNotesTarget[]' 'Str dockTarget('
        Get-LabelSlice ShellArt.h 'struct Pixels{' '// Match the full family'
    }
    'using traySession::Ticket;'
    Get-LabelSlice Tray.h 'struct TrayItem{' 'vector<TrayItem> tray;'
    Get-LabelSlice Tray.h 'bool matchesTray(' 'Str uiaText('
    if($Passive){
        if(!$Before){Get-LabelSlice Tray.h 'Str trayExecutable(' 'vector<TrayItem> liveTray('}
        Get-LabelSlice Tray.h 'vector<TrayItem> liveTray(' 'void mergeLiveTray('
        Get-LabelSlice Tray.h 'Str uiaText(' '// Explorer builds the overflow'
        Get-LabelSlice Tray.h 'bool sameButton(' 'void discoverOverflow('
    }else{
        Get-LabelSlice Tray.h 'TrayItem* trayArtwork(' 'struct TrayControls{'
        '#include "tray-label-fixture.inc"'
    }
    'void discoverOverflow(TrayControls&){abort();}'
    if(!$Before){'#include "TrayRegistration.h"'}
    Get-LabelSlice Tray.h 'void mergeLiveTray(vector<TrayItem>& list,TrayItem& eject,bool discover,Ticket request){' 'bool targetLive('
    'Str tooltip(const TrayItem& i){Str text;'
    Get-LabelSlice PopupExtras.h 'if(!i.liveName.empty())text=' '}else if(button==ARROW)'
    'return text;}'
    if(!$Passive){
        'bool actionMatches(const TrayItem& app,const vector<TrayButton>& buttons){'
        Get-LabelSlice Tray.h 'const TrayButton* match=nullptr;' 'if(match)return invokeTrayButton'
        'return match!=nullptr;}'
    }
)
$name=$(if($Passive){'passive'}else{'fixture'})+$(if($Before){'-before'}else{'-after'})
$dest=(New-Item -ItemType Directory -Force -Path "$Out/$name").FullName
[IO.File]::WriteAllText("$dest/production.inc",($parts -join [Environment]::NewLine))
$flags=@()
if($Passive){$flags+='-DPASSIVE'}
if($Before){$flags+='-DBEFORE'}
$targets=if($Both){'x86_64','aarch64'}else{'x86_64'}
foreach($cpu in $targets){
    $exe="$dest/$cpu.exe"
    & "$Toolchain/$cpu-w64-mingw32-clang++.exe" -std=c++20 -fms-extensions -O2 -static -Wall -Wextra -Werror -Wno-missing-field-initializers @flags -I $dest -I $src -I "$PSScriptRoot/../tests" "$PSScriptRoot/../tests/tray-labels.cpp" -o $exe -luser32 -lole32 -loleaut32 -luuid -lshell32 -lshlwapi -ladvapi32 -lwindowscodecs
    if($LASTEXITCODE){throw "Compile failed $name $cpu"}
    $imports=& "$Toolchain/llvm-readobj.exe" --coff-imports $exe
    if($LASTEXITCODE -or ($imports -match 'Symbol: (SwitchDesktop|SetCursorPos|Shell_NotifyIcon[AW]|SHAppBarMessage|SendInput|RegSetValue|SetWindowPos|CreateProcess|SetWindowsHookEx)')){throw "Unexpected imports"}
    if(!$Passive -and ($imports -match 'Symbol: (GetShellWindow|FindWindowEx|RegOpenKey|Shell_NotifyIconGetRect)')){throw 'Fixture should be entirely offline'}
}
if(!$BuildOnly){
    & "$dest/x86_64.exe"
    if($Before -and !$Passive){if($LASTEXITCODE -ne 42){throw 'Expected the old path to expose the broken label'}}
    elseif($LASTEXITCODE){throw "$name failed $LASTEXITCODE"}
    $global:LASTEXITCODE=0
}
