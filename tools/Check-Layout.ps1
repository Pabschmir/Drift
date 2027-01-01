param([string]$Toolchain='Drift-build')
$ErrorActionPreference='Stop'
Push-Location (Split-Path $PSScriptRoot)
try {
    $machine=if([Runtime.InteropServices.RuntimeInformation]::OSArchitecture -eq 'Arm64'){'aarch64'}else{'x86_64'}
    $compiler="$Toolchain/llvm-mingw-20261215-ucrt-$machine/bin/$machine-w64-mingw32-clang++.exe"
    $out=(New-Item -ItemType Directory -Force build/layout).FullName
    & rustc --edition=2021 --crate-type=lib --emit=obj --target "$machine-pc-windows-msvc" -C panic=abort -O source/rust/layout.rs -o "$out/layout.o"
    if($LASTEXITCODE){throw 'Rust compilation failed'}
    & $compiler -std=c++20 -O2 -static tools/Check-Layout.cpp "$out/layout.o" -o "$out/check-layout.exe"
    if($LASTEXITCODE){throw 'C++ test link failed'}
    & "$out/check-layout.exe"
    if($LASTEXITCODE){throw "Layout comparison failed ($LASTEXITCODE)"}
}finally{Pop-Location}
