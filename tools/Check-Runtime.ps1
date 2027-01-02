# Review-only compiler overlay. Requires matching review objects. No edits to the installed app.
param([Parameter(Mandatory)][string]$Toolchain,[string]$Objects='build/live-review/candidate',[switch]$Run,[switch]$SkipBuild)
$ErrorActionPreference='Stop'
$toolsDir=(Resolve-Path -LiteralPath $Toolchain).Path
$bin=(Get-Item "$toolsDir/llvm-mingw-*/bin" | Sort-Object FullName -Descending | Select-Object -First 1).FullName
$cc="$bin/x86_64-w64-mingw32-clang++.exe"
Push-Location (Split-Path $PSScriptRoot)
$oldProfile=$env:DRIFT_REVIEW_PROFILE
try{
    $lab=(New-Item -ItemType Directory -Force build/runtime-10/probe).FullName
    $o=(Resolve-Path -LiteralPath $Objects).Path
    $target='RuntimeProbe'
    if(!$SkipBuild){
        $roots=@()
        function Add-RuntimeOverlay([string]$Source,[string]$Replacement){
            @{type='file';name=(Resolve-Path $Source).Path.Replace('\','/');'external-contents'=(Resolve-Path $Replacement).Path.Replace('\','/')}
        }
        function Edit-RuntimeOverlay([string]$Source,[string]$Match,[string]$Replacement){
            $text=Get-Content -LiteralPath "source/$Source" -Raw
            if($text.Split([string[]]@($Match),[StringSplitOptions]::None).Length -ne 2){throw "Check trace anchor in $Source"}
            $text.Replace($Match,$Replacement) | Set-Content -LiteralPath "$lab/$Source" -Encoding utf8
            Add-RuntimeOverlay "source/$Source" "$lab/$Source"
        }
        $roots+=Add-RuntimeOverlay tests/ReviewProfile.h tests/RuntimeChecks.h
        $roots+=Edit-RuntimeOverlay Preferences.h 'void background(std::function<void()>);' @"
#include "RuntimeTrace.h"
void background(std::function<void()>,const char* site=__builtin_FILE(),unsigned line=__builtin_LINE());
"@
        $roots+=Edit-RuntimeOverlay Services.h 'void background(Action action){' @"
void backgroundWork(Action);
void background(Action action,const char* site,unsigned line){
    backgroundWork([site,line,task=std::move(action)]{
        runtimeTrace::Scope trace{site,line};
        task();
    });
}
void backgroundWork(Action action){
"@
        $roots+=Edit-RuntimeOverlay Host.h '    switch(msg){' @"
    std::optional<runtimeTrace::Scope> trace;
    if(msg==WM_TIMER)trace.emplace("timer",UINT(wp));
    if(msg==FINISHED)trace.emplace("callback",0u);
    switch(msg){
"@
        @{version=0;roots=$roots}|ConvertTo-Json -Depth 6|Set-Content -LiteralPath "$lab/overlay.json" -Encoding utf8
        $buildExtra=@('-ivfsoverlay',"$lab/overlay.json")
        & $cc "-ffile-prefix-map=$env:USERPROFILE=build" @buildExtra -DDRIFT_RUST_LAYOUT "$o/layout.o" -std=c++20 -fms-extensions -I source -I tests -isystem "$toolsDir/gen" -O2 -DUNICODE -D_UNICODE -static -municode -mwindows -s source/Drift.cpp source/qr/qrcodegen.cpp "$o/qr.o" "$o/res.o" -o "$lab/$target.exe" -ldcomp -ld3dcompiler_47 -ld3d11 -ld2d1 -ldwrite -ldxgi -ldwmapi -lwindowscodecs -lole32 -luuid -lshell32 -lcomdlg32 -lshlwapi -luser32 -lgdi32 -loleaut32 -lruntimeobject -ladvapi32 -lpropsys -lwlanapi -liphlpapi -lpdh -lwinhttp -lsetupapi -lhid -lcrypt32 -lcfgmgr32 -lpsapi -lws2_32
        if($LASTEXITCODE){throw 'Runtime check compilation failed'}
        Copy-Item "$o/WebView2Loader.dll" $lab -Force
    }
    if($Run){
        $env:DRIFT_REVIEW_PROFILE='1'
        foreach($mode in 0,5){
            $work=(New-Item -ItemType Directory -Path "$lab/mode$mode-$([guid]::NewGuid().ToString('N'))").FullName
            [IO.File]::WriteAllText("$lab/Drift.shell.trace",'')
            $p=Start-Process -FilePath "$lab/$target.exe" -ArgumentList "--dock-review $mode" -WorkingDirectory $work -WindowStyle Hidden -PassThru
            if(!$p.WaitForExit(60000) -or $p.ExitCode){throw "Check failed. See $work/review-failure.txt"}
            Copy-Item "$lab/Drift.shell.trace" "$work/worker.trace"
            Get-Content -LiteralPath "$work/runtime-check.txt"
            if($mode -eq 5){Get-Content -LiteralPath "$work/dock-regression.txt"}
        }
    }
}finally{
    $env:DRIFT_REVIEW_PROFILE=$oldProfile
    Pop-Location
}
