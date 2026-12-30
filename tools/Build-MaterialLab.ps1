param([ValidateSet('x64','arm64')][string]$Arch='x64')
$ErrorActionPreference='Stop'
Push-Location (Split-Path $PSScriptRoot)
try{
    $machine=if($Arch -eq 'x64'){'x86_64'}else{'aarch64'}
    $hostMachine=if($env:PROCESSOR_ARCHITECTURE -eq 'ARM64' -or $env:PROCESSOR_ARCHITEW6432 -eq 'ARM64'){'aarch64'}else{'x86_64'}
    $bin="Drift-build/llvm-mingw-20261215-ucrt-$hostMachine/bin"
    $out=New-Item -ItemType Directory -Force build/materials
    if(!(Test-Path "$bin/$machine-w64-mingw32-clang++.exe")){throw 'Run the regular Drift build once to prepare LLVM and WinRT.'}
    & "$bin/$machine-w64-mingw32-windres.exe" -I source -I source/materials source/materials/Lab.rc -O coff -o "$out/Lab-$Arch.o"
    if($LASTEXITCODE){throw 'Resource compilation failed'}
    & "$bin/$machine-w64-mingw32-clang++.exe" -std=c++20 -fms-extensions -isystem Drift-build/gen -O2 -Wall -Wextra -Wno-missing-field-initializers -Wno-unused-const-variable -DUNICODE -D_UNICODE -DDRIFT_MATERIAL_LAB -static -municode -mwindows -s source/Drift.cpp "$out/Lab-$Arch.o" -o "$out/Drift-MaterialLab-$Arch.exe" -ldcomp -ld3d11 -ld3dcompiler_47 -ld2d1 -ldwrite -ldxgi -ldwmapi -lwindowscodecs -lole32 -luuid -lshell32 -lshlwapi -luser32 -lgdi32 -lcomdlg32 -lruntimeobject -ladvapi32 -loleaut32
    if($LASTEXITCODE){throw 'Material lab compilation failed'}
}finally{Pop-Location}
