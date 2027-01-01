param([string]$Toolchain)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if(!$Toolchain){$Toolchain=Join-Path $root "Drift-build"}
$bin=Get-Item "$Toolchain/llvm-mingw-*/bin" | Sort-Object FullName -Descending | Select-Object -First 1
$out=New-Item -ItemType Directory -Force "$root/Drift-build/icon-check"
& "$bin/x86_64-w64-mingw32-clang++.exe" -std=c++20 -DUNICODE -D_UNICODE -fms-extensions -isystem "$Toolchain/gen" -static -municode "$root/tests/icon-vault.cpp" -o "$out/vault.exe" -ladvapi32 -lole32 -loleaut32 -lruntimeobject
if($LASTEXITCODE){throw 'Vault test compilation failed'}
& "$out/vault.exe"
if($LASTEXITCODE){throw "Vault checks failed ($LASTEXITCODE)"}
