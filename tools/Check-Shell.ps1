# Build only test programs. No setup, package, desktop application or shell action.
[CmdletBinding()]
param(
    [ValidateSet('host','both')][string]$Arch='host',
    [ValidateRange(0,600)][int]$ObserveSeconds=0,
    [string]$Trace,
    [string]$Toolchain='Drift-build'
)
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$false # Negative controls expect exit code 1.
if ($Trace) { $Trace=(Resolve-Path -LiteralPath $Trace).Path }
Push-Location (Split-Path $PSScriptRoot)
try {
    $native=[Runtime.InteropServices.RuntimeInformation]::OSArchitecture.ToString().ToLowerInvariant()
    if ($native -notin 'x64','arm64') { throw 'Expected x64 or ARM64' }
    $cpu=@{x64='x86_64';arm64='aarch64'}
    $bin="$Toolchain/llvm-mingw-20261215-ucrt-$($cpu[$native])/bin"
    if (!(Test-Path "$bin/llvm-readobj.exe")) { throw "Missing cached LLVM tools in $bin" }
    $out=(New-Item -ItemType Directory -Force build/shell-tests).FullName

    # Take the current functions verbatim. Fail on missing or ambiguous boundaries.
    # The harness defines fake types and functions and includes no Windows SDK headers.
    function Get-DriftTestSlice([string]$File,[string]$From,[string]$Until) {
        $s=[IO.File]::ReadAllText("$PWD/source/$File.h").Replace("`r`n","`n")
        $i=$s.IndexOf($From,[StringComparison]::Ordinal)
        if ($i -lt 0 -or $i -ne $s.LastIndexOf($From,[StringComparison]::Ordinal)) { throw "Check $File start marker $From" }
        $j=$s.IndexOf($Until,$i+$From.Length,[StringComparison]::Ordinal)
        if ($j -lt 0) { throw "Check $File end marker $Until" }
        $part=$s.Substring($i,$j-$i)
        if ($part -match '(?m)^\s*#') { throw "Unexpected preprocessor directive in $File" }
        return $part
    }
    # The import table alone cannot distinguish SHAppBarMessage operations.
    $observer=[IO.File]::ReadAllText("$PWD/tools/Observe-Shell.cpp")
    if ([regex]::Matches($observer,'\bSHAppBarMessage\b').Count -ne 1 -or
        $observer -notmatch 'SHAppBarMessage\(ABM_GETSTATE,&ab\)') { throw 'Review observer shell calls' }
    $parts=@(
        '#include "../../source/AppBars.h"'
        '#include "../../source/TraySession.h"'
        'using traySession::Ticket;'
        'traySession::Lane trayActionBusy,trayBusy;'
        'struct TrayItem{Str path;traySession::Scope scope{};int click{};bool eject=false; HWND host{};vector<int> runtime;traySession::Owner callback{};traySession::Process process{};shared_ptr<atomic<bool>> retired;};'
        'vector<TrayItem> tray;TrayItem ejectItem;int trayScroll=0;'
        'struct Popup{bool invoked{};traySession::Scope scope{};} trayPopup;'
        'bool pendingDiscovery=false,pendingRefresh=false;'
        'void scanTray(bool=false){++sim.scans;}'
        'void expectTrayPopup(const TrayItem&,const Ticket&){}'
        'HWND openWindowsTray(const Ticket& job){return job->valid()?overflow:nullptr;}'
        Get-DriftTestSlice Tray 'bool targetLive(' 'bool invokeTrayButton('
        'bool invokeIcon(const TrayItem& item,bool right,const Ticket& job,bool twice){'
        'if(!targetLive(item)||!job->valid()||item.scope!=job->scope||sim.noTarget)return false;'
        'sim.actions.push_back(item.path+(right?L"R":twice?L"D":L"L"));return !sim.noMenu;}'
        'void captureTrayPoint(TrayItem&){} void showOverflowHere(HWND,traySession::Scope,int){++sim.presented;}'
        'void cancelTrayWork();'
        Get-DriftTestSlice TrayUpdates 'HWND explorerTaskbar(){' 'void mergeBatteries();'
        'namespace trayUpdates {'
        'traySession::Scope bound;unsigned revision=0;'
        'void stop(){receiver=nullptr;bound={};++revision;}'
        'void start(){if(!closing&&replaceBar&&sim.task&&sim.shell&&!receiver){bound=traySession::capture();receiver=proxy;}}'
        'traySession::Owner packetOwner(const COPYDATASTRUCT&){return traySession::ownerOf(ids+19);}'
        'void update(const COPYDATASTRUCT&,const traySession::Owner&){++sim.updates;}'
        Get-DriftTestSlice TrayUpdates 'LRESULT CALLBACK receive(' 'void stop(){'
        '}'
        Get-DriftTestSlice Tray 'traySession::Placement adjustedTray;' 'void showOverflowHere('
        Get-DriftTestSlice Tray 'struct TrayGesture{' 'void doubleTray('
        Get-DriftTestSlice Tray 'void doubleTray(' "`n}"
        '}'
        Get-DriftTestSlice Edge 'HANDLE guardProcess=' 'bool tucked='
        Get-DriftTestSlice GuardLink 'namespace shellGuard {' 'bool born('
        'struct Link {Journal* state{};HANDLE done{};void close(){state=nullptr;done=nullptr;}}; }'
        '#include "../../source/ShellGuard.h"'
        Get-DriftTestSlice Edge 'shellGuard::Link guardLink;' 'bool launchGuard(){'
        Get-DriftTestSlice Host 'void removeBar(){' 'HRGN islandRegion('
        'void primary(){'
        Get-DriftTestSlice Host 'RECT screen{0,0,screenW,screenH};' 'desktopArea={0,0,screenW,screenH};'
        '(void)bounds;(void)previous;} namespace displays { int edge(bool second){return second?opt.secondEdge:opt.barEdge;} } namespace companion {'
        Get-DriftTestSlice Companion 'void unregisterBar(){' 'void detach(){'
        'void reserve(){'
        Get-DriftTestSlice Companion 'edge=displays::edge(true);' 'int cx=bounds.right-bounds.left'
        '} }'
        'void reconcile(unsigned previous){'
        Get-DriftTestSlice Host 'bool recovering=appbars::attempts' "`n    }"
        '}'
        'int created(HWND w,UINT msg){'
        Get-DriftTestSlice Host 'if(w==bar&&taskbarCreated&&msg==taskbarCreated&&!closing)' "`n    }"
        '}'
        'return -1;}'
        'void powerNotice(HWND w,UINT msg,UINT wp){'
        Get-DriftTestSlice Host 'if(w==bar&&msg==WM_POWERBROADCAST&&wp==PBT_APMRESUMEAUTOMATIC' 'if(w==bar&&!test){if(msg==WM_TIMECHANGE'
        '}'
        'int releaseTick(HWND w,UINT wp){'
        Get-DriftTestSlice Host 'if(w==bar&&wp==releaseTimer){' 'if(w==bar&&wp==taskbarRetry){'
        'return -1;}'
        'void watchdog(UINT wp){'
        Get-DriftTestSlice Host 'if(wp==17&&guardProcess&&!releasingShell){' "`n        }"
        '}'
        '}'
        Get-DriftTestSlice DoubleClick 'void autoHide(){' 'void execute(){'
    )
    [IO.File]::WriteAllText("$out/CurrentShell.inc",($parts -join "`n"),[Text.UTF8Encoding]::new($false))
    $relay=(Get-DriftTestSlice TrayUpdates 'Owner packetOwner(' 'void update(') +
        (Get-DriftTestSlice TrayUpdates 'LRESULT CALLBACK receive(' 'void stop(){')
    [IO.File]::WriteAllText("$out/CurrentRelay.inc",("using traySession::Owner;`n"+$relay),[Text.UTF8Encoding]::new($false))
    $targets=if($Arch -eq 'both'){@('x64','arm64')}else{@($native)}
    foreach ($a in $targets) {
        $cc="$bin/$($cpu[$a])-w64-mingw32-clang++.exe"
        $flags=@('-std=c++20','-O2','-static','-Wall','-Wextra','-Werror','-Wno-missing-field-initializers')
        & $cc @flags -I $out tests/shell.cpp -o "$out/replay-$a.exe"
        if($LASTEXITCODE){throw "$a replay compile failed"}
        & $cc @flags tools/Observe-Shell.cpp -o "$out/observe-$a.exe" -luser32 -lshell32
        if($LASTEXITCODE){throw "$a observer compile failed"}
        & $cc @flags tests/guard-ipc.cpp -o "$out/guard-ipc-$a.exe"
        if($LASTEXITCODE){throw "$a guard IPC compile failed"}
        & $cc @flags -ffunction-sections '-Wl,--gc-sections' -I $out tests/tray-ipc.cpp -o "$out/tray-ipc-$a.exe" -luser32
        if($LASTEXITCODE){throw "$a tray IPC compile failed"}
        foreach ($program in 'replay','observe','guard-ipc','tray-ipc') {
            $imports=& "$bin/llvm-readobj.exe" --coff-imports "$out/$program-$a.exe"
            if($LASTEXITCODE){throw 'Cannot verify imports'}
            if(!($imports -match 'Name: KERNEL32.dll') -or !($imports -match 'Symbol: ')){throw 'Unknown import format'}
            $lib=''
            foreach($line in $imports){
                if($line -match '^\s*Name: (\S+)') { $lib=$Matches[1] }
                if($line -notmatch '^\s*Symbol: (\S+)') { continue }
                $sym=$Matches[1]
                if($lib -match '^(kernel32|ntdll|api-ms-win-crt-[\w-]+|ucrtbase|msvcrt)\.dll$'){continue}
                if($program -eq 'tray-ipc' -and $lib -eq 'user32.dll' -and $sym -in @(
                    'CreateIcon','CreateWindowExW','DefWindowProcW','DestroyIcon','DestroyWindow',
                    'GetWindowThreadProcessId','RegisterClassW','SendMessageTimeoutW','SendMessageW'
                )){continue}
                if($program -eq 'observe' -and $lib -eq 'shell32.dll' -and $sym -eq 'SHAppBarMessage'){continue}
                if($program -eq 'observe' -and $lib -eq 'user32.dll' -and $sym -in @(
                    'EnumDisplayMonitors','GetMonitorInfoW','GetShellWindow','FindWindowExW',
                    'GetWindowThreadProcessId','IsWindowVisible','MonitorFromWindow','SetThreadDpiAwarenessContext'
                )){continue}
                throw "Review unexpected import $program $lib $sym"
            }
        }
        Write-Output "$a test executables built and imports checked"
    }
    & "$out/guard-ipc-$native.exe"
    if($LASTEXITCODE){throw "Isolated guard IPC failure $LASTEXITCODE"}
    & "$out/tray-ipc-$native.exe"
    if($LASTEXITCODE){throw "Owned tray IPC failure $LASTEXITCODE"}
    $exe="$out/replay-$native.exe"
    & $exe --0112
    if($LASTEXITCODE){throw "Secondary rapid re-show failed"}
    & $exe --0111
    if($LASTEXITCODE){throw "Secondary regression failed"}
    & $exe --recovery
    if($LASTEXITCODE){throw "Recovery invariants failed"}
    # Exercise the observation reader on synthetic data, even on headless builders.
    $screen='M 1 1 0 0 1920 1080 0 30 1920 1080 0 0'
    $fixture="$out/reader-test.trace"
    @('OBS1 4','S 0 1 2 0 1 1 0 1 1 1',$screen,'G 10',
      'S 20 0 0 -1 0 1 0 1 -1 1',$screen,'S 30 3 4 1 1 0 0 0 0 1',$screen) |
        Set-Content -LiteralPath $fixture -Encoding ascii
    $parsed=& $exe $fixture
    if($LASTEXITCODE -or !($parsed -match 'samples=3 gaps=1 transitions=2 unavailable=1 equal-endpoints=0 recovery=UNVERIFIED')){
        throw 'Synthetic observation parse failed'
    }
    $bad=@(
        'OBS9 3','OBS1 0','OBS1 3 G 0','SYN1 2 only ok start stop',
        'SYN1 1 bad ok start xyz stop','SYN1 1 wrong stale start stop',
        'SYN1 2 a ok start stop a ok start stop','SYN1 1 test ok start',
        'OBS1 1 S 0 1 2 0 1 0 0 1 1 1 M 1 1 0 0 20 20 0 -1 20 20 0 0',
        'OBS1 2 G 2 G 1','OBS1 1 G 0','OBS1 1 G 0 extra'
    )
    foreach($case in $bad){
        Set-Content -LiteralPath $fixture -Value $case -Encoding ascii
        $result=& $exe $fixture 2>&1
        if($LASTEXITCODE -ne 1 -or !($result -match 'FAIL')){throw "Invalid trace accepted ($case)"}
    }
    'Synthetic observation transitions passed, 12 negative controls rejected'
    if(!$Trace){$Trace="$PWD/tests/shell-cases.trace"}
    $first=& $exe $Trace
    $first
    if($LASTEXITCODE){throw 'Trace check failed'}
    $again=& $exe $Trace
    if($LASTEXITCODE -or ($first -join "`n") -cne ($again -join "`n")){throw 'Replay mismatch'}
    'Identical output on second process replay'
    if($ObserveSeconds){
        $file="$out/observed-$([Guid]::NewGuid().ToString('N')).trace"
        & "$out/observe-$native.exe" $ObserveSeconds | Set-Content -LiteralPath $file -Encoding ascii
        if($LASTEXITCODE){throw 'Incomplete shell observation'}
        Write-Output "Passive trace $file"
        & $exe $file
        if($LASTEXITCODE){throw 'Observation read failed'}
    }
} finally { Pop-Location }
