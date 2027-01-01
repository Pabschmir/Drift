# Isolated desktop only. Never register with the real shell or inject input.
[CmdletBinding()]
param([ValidateSet('host','both')][string]$Arch='host',[string]$Toolchain='Drift-build')
$ErrorActionPreference='Stop'
Push-Location (Split-Path $PSScriptRoot)
try {
    $native=[Runtime.InteropServices.RuntimeInformation]::OSArchitecture.ToString().ToLowerInvariant()
    $cpu=@{x64='x86_64';arm64='aarch64'}
    $bin="$Toolchain/llvm-mingw-20261215-ucrt-$($cpu[$native])/bin"
    $out=(New-Item -ItemType Directory -Force build/phase2c2/desktop).FullName
    function Get-DesktopSlice([string]$File,[string]$From,[string]$To) {
        $s=[IO.File]::ReadAllText("$PWD/source/$File.h").Replace("`r","")
        $i=$s.IndexOf($From,[StringComparison]::Ordinal)
        if($i -lt 0 -or $i -ne $s.LastIndexOf($From,[StringComparison]::Ordinal)){throw "Ambiguous $File $From"}
        $j=if($To){$s.IndexOf($To,$i+$From.Length,[StringComparison]::Ordinal)}else{$s.Length}
        if($j -le $i){throw "Missing $To"}
        $s.Substring($i,$j-$i)
    }
    $parts=@(
        'namespace appbars {'
        Get-DesktopSlice AppBars 'RECT stripRect(' 'struct Reservation'
        '}'
        'namespace outputs {int alignDock=1;}'
        Get-DesktopSlice Placement 'LONG nativeDockBottom(' 'D2D1::Matrix3x2F dockMatrix'
        'bool dockFullscreen=false;'
        Get-DesktopSlice Edge 'HHOOK startHook=' 'void dockSides()'
        Get-DesktopSlice Edge 'shellGuard::Link guardLink;' 'void swapShell()'
        Get-DesktopSlice Edge 'void placeEdge()' ''
        'LRESULT CALLBACK fixtureProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){'
        Get-DesktopSlice Host 'if(w==edge&&msg==WM_MOUSEMOVE)' 'switch(msg)'
        'return DefWindowProcW(w,msg,wp,lp);}'
        Get-DesktopSlice Host 'constexpr UINT openLauncher=' 'void stop(){'
        Get-DesktopSlice Tray 'struct TrayItem{' 'vector<TrayItem> tray;'
        Get-DesktopSlice Tray 'bool matchesTray(' 'Str uiaText('
        Get-DesktopSlice Tray 'TrayItem* trayArtwork(' 'struct TrayControls{'
        Get-DesktopSlice Tray 'void captureTrayPoint(' 'POINT trayMenuOrigin('
        Get-DesktopSlice Tray 'POINT trayMenuOrigin(POINT anchor' 'struct TrayPopup'
        Get-DesktopSlice Tray 'traySession::Placement adjustedTray;' '// Track one newly opened menu'
        'using traySession::Ticket;'
        'int trayIconCenter(const TrayItem&){return 0;}'
        'int bx(int x){return x;}'
        'POINT byBar(int,int,int){return {};}'
        '#define GetClassNameW fixturePopupClass'
        Get-DesktopSlice Tray 'struct TrayPopup{' 'struct TrayGesture{'
        '#undef GetClassNameW'
        'namespace trayUpdates {'
        Get-DesktopSlice TrayUpdates 'using traySession::Owner;' 'void queuePaint()'
        Get-DesktopSlice TrayUpdates 'Owner packetOwner(' 'void update('
        Get-DesktopSlice TrayUpdates 'void stop(){' ''
    )
    [IO.File]::WriteAllText("$out/CurrentDesktop.inc",($parts -join "`n"),[Text.UTF8Encoding]::new($false))
    $art=@(
        Get-DesktopSlice ShellArt 'struct Pixels{' 'Art fileArt('
        Get-DesktopSlice DockArt 'bool updateIconArt(' '// Decode once on the icon worker'
        Get-DesktopSlice Tray 'struct TrayItem{' 'vector<TrayItem> tray;'
        Get-DesktopSlice Tray 'bool targetLive(' 'bool invokeTrayButton('
        'namespace trayUpdates {'
        Get-DesktopSlice TrayUpdates 'using traySession::Owner;' 'void queuePaint()'
        'void queuePaint(){++paints;}'
        Get-DesktopSlice TrayUpdates 'Owner packetOwner(' 'LRESULT CALLBACK receive('
        '}'
    )
    [IO.File]::WriteAllText("$out/CurrentArtwork.inc",($art -join "`n"),[Text.UTF8Encoding]::new($false))
    $targets=if($Arch -eq 'both'){@('x64','arm64')}else{@($native)}
    foreach($a in $targets){
        $exe="$out/desktop-$a.exe"
        & "$bin/$($cpu[$a])-w64-mingw32-clang++.exe" -std=c++20 -O2 -static -Wall -Wextra -Werror -Wno-missing-field-initializers -I $out tests/desktop.cpp -o $exe -luser32 -lgdi32
        if($LASTEXITCODE){throw "$a compile failed"}
        $imports=& "$bin/llvm-readobj.exe" --coff-imports $exe
        if($LASTEXITCODE -or !($imports -match 'Symbol: CreateDesktopW') -or
          ($imports -match 'Symbol: (SwitchDesktop|OpenInputDesktop|SendInput|SetWindowsHookEx|SetWinEventHook|SHAppBarMessage|Shell_NotifyIcon|CreateProcess|SetCursorPos|GetCursorPos|GetShellWindow|SystemParametersInfo)')){
            throw "Review $a fixture imports"
        }
        # A separate message-only test may launch two copies of itself, never Drift.
        $artExe="$out/artwork-$a.exe"
        & "$bin/$($cpu[$a])-w64-mingw32-clang++.exe" -std=c++20 -O2 -static -Wall -Wextra -Werror -Wno-missing-field-initializers -I $out tests/tray-artwork.cpp -o $artExe -luser32 -lole32 -lwindowscodecs
        if($LASTEXITCODE){throw "$a artwork compile failed"}
        $imports=& "$bin/llvm-readobj.exe" --coff-imports $artExe
        if($LASTEXITCODE -or ($imports -match 'Symbol: (SwitchDesktop|OpenInputDesktop|SendInput|SetWindowsHookEx|SetWinEventHook|SHAppBarMessage|Shell_NotifyIcon|SetCursorPos|GetCursorPos|GetShellWindow|SystemParametersInfo)')){
            throw "Review $a artwork fixture imports"
        }
    }
    & "$out/artwork-$native.exe"
    if($LASTEXITCODE){throw "Artwork fixture exit $LASTEXITCODE"}
    & "$out/desktop-$native.exe"
    if($LASTEXITCODE){throw "Desktop fixture exit $LASTEXITCODE"}
} finally { Pop-Location }
