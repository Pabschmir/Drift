# Build an isolated test host. Never replace a launcher or a package in the checkout.
param([string]$Toolchain,[ValidateSet('baseline','candidate','arm64','distribution')][string]$Mode='candidate',
      [string]$Work='build/review-0115')
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$true
Push-Location (Split-Path $PSScriptRoot)
try {
 if(!$Toolchain){$Toolchain=(Resolve-Path Drift-build).Path}
 $bin=(Get-Item "$Toolchain/llvm-mingw-*/bin" | Sort-Object FullName -Descending | Select-Object -First 1).FullName
 $src='source'
 $Toolchain=(Resolve-Path -LiteralPath $Toolchain).Path
 $o=(New-Item -ItemType Directory -Force "$Work/$Mode").FullName
 $arch=if($Mode -eq 'arm64'){'aarch64'}else{'x86_64'}
 $cc="$bin/$arch-w64-mingw32-clang++.exe"
 # Map complete roots before user-specific directories can enter WinRT source locations.
 $flags=@("-ffile-prefix-map=$Toolchain=toolchain","-ffile-prefix-map=$PWD=source-root")
 if($Mode -in 'arm64','distribution'){$flags+='-DDRIFT_DISTRIBUTION'}
 if($Mode -ne 'arm64' -and (!(Test-Path "$o/WebView2Loader.dll") -or (Get-FileHash "$o/WebView2Loader.dll").Hash -ne (Get-FileHash WebView2Loader.dll).Hash)){
  Copy-Item WebView2Loader.dll $o -Force
 }
 $unit="$src/Drift.cpp"
 if($Mode -ne 'baseline'){
  $cpu=if($Mode -eq 'arm64'){'arm64'}else{'x64'}
  foreach($name in 'DriftCapture.exe','Capture-notices.zip'){
   if(!(Test-Path "build/capture/$cpu/$name")){throw "Run capture/Build.ps1 for $cpu first"}
   Copy-Item "build/capture/$cpu/$name" $o -Force
  }
 }
 if($Mode -eq 'baseline'){
  if(!(Select-String -Path source/Updater.h -SimpleMatch 'release=L"0.11.3"' -Quiet)){throw 'Run baseline on the 0.11.3 source only'}
  Copy-Item "$src/Drift.cpp","$src/Host.h" $o
  $unit="$o/Drift.cpp"
  $review=(Get-Content "$src/DockReview.h" -Raw).Replace('void run(int mode){',"#include ""ReviewProfile.h""$([Environment]::NewLine)void run(int mode){").Replace('    measure(mode);','    if(GetEnvironmentVariableW(L"DRIFT_REVIEW_PROFILE",nullptr,0))lab_measure(mode);else measure(mode);')
  Set-Content -LiteralPath "$o/DockReview.h" -Value $review -Encoding utf8
 }
 & "$bin/$arch-w64-mingw32-windres.exe" -I $src "$src/Drift.rc" -O coff -o "$o/res.o"
 rustc --edition=2021 --crate-type=lib --emit=obj --target "$arch-pc-windows-msvc" -C panic=abort -O "$src/rust/layout.rs" -o "$o/layout.o"
 & $cc -x c -O2 -c "$src/qr/scanner.c" -o "$o/qr.o"
 & $cc @flags -DDRIFT_RUST_LAYOUT "$o/layout.o" -std=c++20 -fms-extensions -I $src -I tests -isystem "$Toolchain/gen" -O2 -DUNICODE -D_UNICODE -static -municode -mwindows -s $unit "$src/qr/qrcodegen.cpp" "$o/qr.o" "$o/res.o" -o "$o/Drift.exe" -ldcomp -ld3dcompiler_47 -ld3d11 -ld2d1 -ldwrite -ldxgi -ldwmapi -lwindowscodecs -lole32 -luuid -lshell32 -lcomdlg32 -lshlwapi -luser32 -lgdi32 -loleaut32 -lruntimeobject -ladvapi32 -lpropsys -lwlanapi -liphlpapi -lpdh -lwinhttp -lsetupapi -lhid -lcrypt32 -lcfgmgr32 -lpsapi -lws2_32
 Get-Item "$o/Drift.exe" | Select-Object Name,Length,@{Name='Version';Expression={$_.VersionInfo.FileVersion}}
}finally{Pop-Location}
