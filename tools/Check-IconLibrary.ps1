param([string]$Toolchain)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if(!$Toolchain){$Toolchain=Join-Path $root "Drift-build"}
$bin=Get-Item "$Toolchain/llvm-mingw-*/bin" | Sort-Object FullName -Descending | Select-Object -First 1
$out=New-Item -ItemType Directory -Force "$root/Drift-build/icon-check"
$fixtures=New-Item -ItemType Directory "$out/$([guid]::NewGuid())"
Add-Type -AssemblyName System.Drawing
foreach($name in 'Alpha','Beta'){
    $image=[System.Drawing.Bitmap]::new(512,512)
    $g=[System.Drawing.Graphics]::FromImage($image)
    $color=if($name -eq 'Alpha'){[System.Drawing.Brushes]::SkyBlue}else{[System.Drawing.Brushes]::Gold}
    $g.FillEllipse($color,32,32,448,448)
    $image.Save("$fixtures/$name.png",[System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose()
    $image.Dispose()
}
& "$bin/x86_64-w64-mingw32-windres.exe" "$root/source/IconAccount.rc" -O coff -o "$out/library.o"
if($LASTEXITCODE){throw 'Resources failed'}
& "$bin/x86_64-w64-mingw32-clang++.exe" -std=c++20 -DUNICODE -D_UNICODE -fms-extensions -isystem "$Toolchain/gen" -static -municode "$root/tests/icon-library.cpp" "$out/library.o" -o "$out/library.exe" -lwinhttp -lshell32 -luser32 -lruntimeobject -lole32 -lcrypt32 -lwindowscodecs -luuid -lshlwapi -lgdi32 -lcomdlg32 -lpsapi -loleaut32
if($LASTEXITCODE){throw 'Compilation failed'}
& "$out/library.exe" "$fixtures"
if($LASTEXITCODE){throw "Library checks failed ($LASTEXITCODE)"}
& "$out/library.exe" "$fixtures"
if($LASTEXITCODE){throw "Offline restart failed ($LASTEXITCODE)"}
