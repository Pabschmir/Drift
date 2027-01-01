param([string]$Toolchain='Drift-build')
$ErrorActionPreference='Stop'
Push-Location (Split-Path $PSScriptRoot)
try {
    $work=New-Item -ItemType Directory "build/review-0114/launch-$([guid]::NewGuid())"
    $bin=(Get-Item "$Toolchain/llvm-mingw-*/bin"|Sort-Object FullName -Descending|Select-Object -First 1).FullName
    # Compile the host's actual indexing code with redirected known-folder APIs.
    # Fail closed if the header is reorganized. Never touch a real desktop or Programs tree.
    $start=Get-Content -LiteralPath source/Start.h -Raw -Encoding UTF8
    $entry=$start.IndexOf('struct Entry {')
    $entryEnd=$start.IndexOf('vector<Entry> apps;')
    $begin=$start.IndexOf('void shortcuts(vector<Entry>&')
    $end=$start.IndexOf('Art artwork(const Pidl&')
    if($entry -lt 0 -or $entryEnd -le $entry -or $begin -le $entryEnd -or $end -le $begin){throw 'Start catalog boundaries changed'}
    $slice=$start.Substring($entry,$entryEnd-$entry)+$start.Substring($begin,$end-$begin)
    Set-Content -LiteralPath "$work/StartCatalog.inc" -Value $slice -Encoding utf8
    & "$bin/x86_64-w64-mingw32-clang++.exe" -std=c++20 -O1 -static -municode -DUNICODE -D_UNICODE -s -I "$work" tests/launch.cpp -o "$work/Fixture.exe" -lole32 -lpropsys -lshlwapi -lshell32 -luuid
    if($LASTEXITCODE){throw 'Launch harness compile failed'}
    Set-Location $work.FullName
    & "$work/Fixture.exe"
    if($LASTEXITCODE){throw "Launch harness failed ($LASTEXITCODE)"}
}finally{Pop-Location}
