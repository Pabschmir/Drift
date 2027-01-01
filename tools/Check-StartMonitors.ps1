# Simulated foreground, display topology and fullscreen ownership. The native
# test runner creates only hidden windows. No cursor movement or live shell edits.
param([string]$Toolchain='Drift-build',
      [string]$Runner='build/start-monitor/candidate/Drift.exe',
      [switch]$PolicyOnly)
$ErrorActionPreference='Stop'
Push-Location (Split-Path $PSScriptRoot)
try {
    $bin=(Get-Item "$Toolchain/llvm-mingw-*/bin"|Sort-Object FullName -Descending|Select-Object -First 1).FullName
    $work=(New-Item -ItemType Directory -Force 'build/start-monitor').FullName
    $cpu=if([Runtime.InteropServices.RuntimeInformation]::OSArchitecture -eq 'Arm64'){'aarch64'}else{'x86_64'}
    $source=Get-Content source/Host.h -Encoding utf8 -Raw
    $from=$source.IndexOf('void showStartOn(HMONITOR')
    $until=$source.IndexOf('void position(){')
    if($from -lt 0 -or $until -le $from){throw 'Host Start boundaries changed'}
    Set-Content -LiteralPath "$work/StartEntry.inc" -Value $source.Substring($from,$until-$from) -Encoding utf8
    & "$bin/$cpu-w64-mingw32-clang++.exe" -std=c++20 -O2 -static -DUNICODE -D_UNICODE -DDRIFT_TEST_START_ENTRY -I $work tests/navigation.cpp -o "$work/navigation.exe" -luser32
    if($LASTEXITCODE){throw 'Start navigation test compilation failed'}
    & "$work/navigation.exe"
    if($LASTEXITCODE){throw "Start navigation policy failed ($LASTEXITCODE)"}
    if($PolicyOnly){return}
    $exe=(Resolve-Path -LiteralPath $Runner).Path
    if((Split-Path $exe -Leaf) -ne 'Drift.exe' -or (Test-Path (Join-Path (Split-Path $exe) 'Drift.ini'))){
        throw 'Use a review runner in a clean build directory'
    }
    $run=(New-Item -ItemType Directory -Path "$work/run-$([Guid]::NewGuid())").FullName
    $restore=$env:DRIFT_REVIEW_MONITORS
    try {
        $env:DRIFT_REVIEW_MONITORS='1'
        $proc=Start-Process -FilePath $exe -ArgumentList '--dock-review 5' -WorkingDirectory $run -WindowStyle Hidden -PassThru
        if(!$proc.WaitForExit(90000) -or $proc.ExitCode){throw "Monitor regression failed in $run ($($proc.ExitCode))"}
    } finally {$env:DRIFT_REVIEW_MONITORS=$restore}
    foreach($name in 'start-monitor.txt','dock-regression.txt'){
        $report=Get-Content -LiteralPath "$run/$name" -Raw
        if($report -notmatch '^PASS '){throw "Missing proof in $run/$name"}
        $report.Trim()
    }
} finally {Pop-Location}
