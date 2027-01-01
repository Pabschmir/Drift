param([string]$Toolchain)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if(!$Toolchain){$Toolchain=Join-Path $root "Drift-build"}
$bin = Get-Item "$Toolchain/llvm-mingw-*/bin" | Sort-Object FullName -Descending | Select-Object -First 1
if (!$bin) { throw 'Build Drift x64 first to install LLVM-MinGW.' }
$out = New-Item -ItemType Directory -Force -Path "$root/Drift-build/icon-check"
& "$($bin.FullName)/x86_64-w64-mingw32-windres.exe" "$root/source/IconAccount.rc" -O coff -o "$out/test.o"
if ($LASTEXITCODE) { throw 'Dialog resource compilation failed.' }
& "$($bin.FullName)/x86_64-w64-mingw32-clang++.exe" -std=c++20 -DUNICODE -D_UNICODE -fms-extensions -isystem "$Toolchain/gen" -static "$root/tests/icon-account.cpp" "$out/test.o" -o "$out/test.exe" -lwinhttp -lshell32 -luser32 -lruntimeobject -lole32 -lcrypt32 -lwindowscodecs -luuid
if ($LASTEXITCODE) { throw 'Test compilation failed.' }
& "$out/test.exe"
if ($LASTEXITCODE) { throw "Account checks failed ($LASTEXITCODE)." }
Write-Output 'Icon account checks passed.'
& "$($bin.FullName)/x86_64-w64-mingw32-clang++.exe" -std=c++20 -static "$root/tests/dock-outline.cpp" -o "$out/outline.exe"
if ($LASTEXITCODE) { throw 'Outline test compilation failed.' }
& "$out/outline.exe"
if ($LASTEXITCODE) { throw "Outline checks failed ($LASTEXITCODE)." }
Write-Output 'Dock outline checks passed.'
