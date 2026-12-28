# Optional source build with the offline English text recognition model.
param([ValidateSet('x64','arm64')][string]$Arch='x64',
      [string]$Cache=(Join-Path (Split-Path -Parent $PSScriptRoot) 'Drift-build'))
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$bin=Join-Path $Cache 'llvm-mingw-20261215-ucrt-x86_64\bin'
$cmake=(Get-Command cmake.exe -CommandType Application).Source
$null=Get-Command ninja.exe -CommandType Application
if(!(Test-Path "$Cache\gen\winrt\Windows.Media.Ocr.h") -or !(Test-Path $bin)){throw 'Run Start-Drift.cmd --build first on an x64 host'}
$work=New-Item -ItemType Directory -Force "$Cache\ocr"
$oldPath=$env:Path
Push-Location $work
try{
$hash=@('230007EE82A9836EBE5D5E4FD282665E753F3D6AE3B7C21949F8D86F38762A28','59D37884ED57988309F8C000519D4024DF51949EA332F7A6FF53A6C29B4E1DB8','7D4322BD2A7749724879683FC3912CB542F19906C83BCC1A52132556427170B2','CFC7749B96F63BD31C3C42B5C471BF756814053E847C10F3EB003417BC523D30')
$i=0
$base='https://codeload.github.com'
foreach($dep in @(@('tess.zip',"$base/tesseract-ocr/tesseract/zip/refs/tags/5.5.0"),@('lept.zip',"$base/DanBloomberg/leptonica/zip/refs/tags/1.85.0"),@('eng.traineddata','https://raw.githubusercontent.com/tesseract-ocr/tessdata_fast/main/eng.traineddata'),@('LICENSE-model','https://raw.githubusercontent.com/tesseract-ocr/tessdata_fast/main/LICENSE'))){
 if(!(Test-Path $dep[0])){Invoke-WebRequest -Uri $dep[1] -OutFile $dep[0] -TimeoutSec 60}
 if((Get-FileHash $dep[0]).Hash -ne $hash[$i++]){throw "Unexpected hash for $($dep[0])"}
}

foreach($file in 'lept.zip','tess.zip'){
    & tar.exe -xf $file
    if($LASTEXITCODE){throw "Extraction failed for $file"}
}
$file='tesseract-5.5.0/src/arch/simddetect.cpp'
$content=Get-Content -Raw $file
$content.Replace('#include <numeric>',"// Drift includes getenv for LLVM-MinGW.$([Environment]::NewLine)#include <cstdlib>$([Environment]::NewLine)#include <numeric>")|Set-Content $file -Encoding utf8
$base='.'
$header=@"
Drift offline OCR

Tesseract 5.5.0 from https://github.com/tesseract-ocr/tesseract
Copyright Google Inc. and contributors.
Drift added the cstdlib include in simddetect.cpp for LLVM-MinGW.
English tessdata_fast model from https://github.com/tesseract-ocr/tessdata_fast
Tesseract and the model are distributed under the Apache License 2.0.

"@
$header + (Get-Content "$base/LICENSE-model" -Raw) + "`r`nLeptonica 1.85.0 https://github.com/DanBloomberg/leptonica`r`n" + (Get-Content "$base/leptonica-1.85.0/leptonica-license.txt" -Raw) |Set-Content "$base/Third-party notices.txt" -Encoding utf8
$cpu=if($arch -eq 'x64'){'x86_64'}else{'aarch64'}
$cc="$bin/$cpu-w64-mingw32".Replace("\","/")
$env:Path="$bin;$env:Path"
$prefix="$PWD\libs-$arch"
$prefixMap=$HOME.Replace('\','/')
$s=@('-G','Ninja',"-DCMAKE_C_COMPILER=$cc-clang.exe","-DCMAKE_CXX_COMPILER=$cc-clang++.exe","-DCMAKE_RC_COMPILER=$cc-windres.exe",'-DCMAKE_SYSTEM_NAME=Windows',"-DCMAKE_SYSTEM_PROCESSOR=$cpu",'-DBUILD_SHARED_LIBS=OFF','-DSW_BUILD=OFF','-DCMAKE_BUILD_TYPE=Release',"-DCMAKE_INSTALL_PREFIX=$prefix","-DCMAKE_C_FLAGS_RELEASE=-O2 -DNDEBUG -ffile-prefix-map=$prefixMap=build","-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG -ffile-prefix-map=$prefixMap=build")
& $cmake @s -S leptonica-1.85.0 -B "l-$arch" -DENABLE_ZLIB=OFF -DENABLE_PNG=OFF -DENABLE_GIF=OFF -DENABLE_JPEG=OFF -DENABLE_TIFF=OFF -DENABLE_WEBP=OFF -DENABLE_OPENJPEG=OFF
if($LASTEXITCODE){throw 'Building OCR failed'}
& $cmake --build "l-$arch" -j 5 --target install
if($LASTEXITCODE){throw 'Building OCR failed'}
& $cmake @s -S tesseract-5.5.0 -B "public-$arch" "-DCMAKE_PREFIX_PATH=$prefix" -DDISABLED_LEGACY_ENGINE=ON -DGRAPHICS_DISABLED=ON -DENABLE_NATIVE=OFF -DBUILD_TRAINING_TOOLS=OFF -DLEPT_TIFF_RESULT=1 -DDISABLE_TIFF=ON -DDISABLE_ARCHIVE=ON -DDISABLE_CURL=ON
if($LASTEXITCODE){throw 'Building OCR failed'}
& $cmake --build "public-$arch" -j 5 --target libtesseract
if($LASTEXITCODE){throw 'Building OCR failed'}
& "$cc-windres.exe" -DDRIFT_LOCAL_OCR -I "$root\source" -I . "$root\source\Drift.rc" -O coff -o "$arch.res.o"
if($LASTEXITCODE){throw 'Resource build failed'}
& "$cc-clang.exe" -O2 -c "$root\source\qr\scanner.c" -o "$arch.qr.o"
if($LASTEXITCODE){throw "QR scanner build failed"}
& "$cc-clang++.exe" "--target=$cpu-w64-mingw32" -std=c++20 -fms-extensions -isystem "$Cache\gen" "-ffile-prefix-map=$cache=Drift-build" "-ffile-prefix-map=$root=Drift" -DDRIFT_LOCAL_OCR -isystem tesseract-5.5.0/include -isystem "public-$arch/include" -O2 -DUNICODE -D_UNICODE -static -municode -mwindows -s "$root\source\Drift.cpp" "$root\source\qr\qrcodegen.cpp" "$arch.qr.o" "$arch.res.o" -o "Drift-$arch.exe" "public-$arch/libtesseract55.a" "libs-$arch/lib/libleptonica.a" -ldcomp -ld3d11 -ld2d1 -ldwrite -ldxgi -ldwmapi -lwindowscodecs -lole32 -luuid -lshell32 -lcomdlg32 -lshlwapi -luser32 -lgdi32 -loleaut32 -lruntimeobject -ladvapi32 -lpropsys -lwlanapi -liphlpapi -lpdh -lwinhttp -lsetupapi -lcfgmgr32 -lpsapi -lws2_32
if($LASTEXITCODE){throw 'Drift build failed'}
if($arch -eq 'x64'){
    $check=Start-Process -FilePath "$PWD\Drift-x64.exe" -WorkingDirectory $PWD -ArgumentList '--test' -Wait -PassThru -WindowStyle Hidden
    if($check.ExitCode){throw 'Drift checks failed'}
}
Write-Output "$PWD\Drift-$arch.exe"
}finally{Pop-Location;$env:Path=$oldPath}
