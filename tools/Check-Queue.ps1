param([string]$toolchain="$(Split-Path $PSScriptRoot)/Drift-build")
$ErrorActionPreference='Stop'
$bin=(Resolve-Path "$toolchain/llvm-mingw-*/bin" | Select-Object -First 1).Path
Push-Location (Split-Path $PSScriptRoot)
try {
    $out=(New-Item -ItemType Directory -Force build/queue).FullName
    $bars=[IO.File]::ReadAllText("$PWD/source/AppBars.h")
    $hostCode=[IO.File]::ReadAllText("$PWD/source/Host.h")
    $slice=$bars.Substring(0,$bars.IndexOf('RECT stripRect('))+"}`n"+$hostCode.Substring($hostCode.IndexOf('bool coversDisplay('),$hostCode.IndexOf('void position(){')-$hostCode.IndexOf('bool coversDisplay('))
    [IO.File]::WriteAllText("$out/Active.inc",$slice)
    & "$bin/x86_64-w64-mingw32-clang++.exe" -std=c++20 -O2 -Wall -Wextra -Wno-missing-field-initializers -static -municode -DUNICODE -I $out tests/queue.cpp -o "$out/queue.exe" -luser32 -lpsapi
    if($LASTEXITCODE){throw 'Queue compile failed'}
    $imports=& "$bin/llvm-readobj.exe" --coff-imports "$out/queue.exe"
    if($LASTEXITCODE -or !($imports -match 'Symbol: CreateDesktopW') -or ($imports -match 'Symbol: (SwitchDesktop|OpenInputDesktop|SendInput|SetWindowsHookEx|SetWinEventHook|SHAppBarMessage|Shell_NotifyIcon|SetCursorPos|GetCursorPos|GetShellWindow|SystemParametersInfo)')){throw 'Queue import check'}
    'PASS queue import audit'
    & "$out/queue.exe"
    if($LASTEXITCODE){throw 'Private queue regression'}
}finally{Pop-Location}
