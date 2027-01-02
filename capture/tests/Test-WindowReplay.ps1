# Run explicitly in a desktop session. This test displays a generated animation.
# It can target only the test program's own window. Mouse, speaker and microphone are off.
param([Parameter(Mandatory)][string]$Toolchain,
      [Parameter(Mandatory)][string]$Helper,
      [Parameter(Mandatory)][string]$Decoder,
      [string]$Output='build/live-review/wgc')
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$true
$helperPath=(Resolve-Path -LiteralPath $Helper).Path
$decoderPath=(Resolve-Path -LiteralPath $Decoder).Path
$bin=(Get-Item "$Toolchain/llvm-mingw-*/bin" | Sort-Object FullName -Descending | Select-Object -First 1).FullName
if(Test-Path -LiteralPath $Output){throw 'Use an empty, new fixture directory.'}
$lab=(New-Item -ItemType Directory -Path $Output).FullName
& "$bin/x86_64-w64-mingw32-clang++.exe" -std=c++20 -O1 -static "$PSScriptRoot/WindowReplay.cpp" -o "$lab/Drift.exe" -luser32 -lgdi32 -lole32
Copy-Item -LiteralPath $helperPath -Destination "$lab/DriftCapture.exe"
if((Get-FileHash $helperPath).Hash -ne (Get-FileHash "$lab/DriftCapture.exe").Hash){throw 'Helper mismatch.'}
$p=Start-Process -FilePath "$lab/Drift.exe" -WorkingDirectory $lab -WindowStyle Hidden -RedirectStandardOutput "$lab/events.txt" -PassThru -Wait
Get-Content "$lab/events.txt"
if($p.ExitCode){throw "Window replay test failed. Exit code $($p.ExitCode)"}
$media=@(Get-ChildItem -LiteralPath $lab -File -Recurse -Filter '*.mp4')
if($media.Count -ne 2){throw 'Expected one clip for each simulated close.'}
$summary=foreach($item in $media){
    $result=& $decoderPath $item.FullName
    if($result -notmatch 'video_frames=[1-9]'){throw 'No decoded frames.'}
    $result
}
$summary | Set-Content -Encoding utf8 "$lab/decode.txt"
$summary
