# Package only the allowlisted x64 payload. No signing, activation or installation.
param([switch]$CaptureRefinement,[string]$ReviewDir='build/review-0115')
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$repo=Split-Path $PSScriptRoot
$work=(Resolve-Path "$repo/$ReviewDir").Path
$bin="$work/candidate"
foreach($exe in 'Drift.exe','DriftCapture.exe'){
    $bytes=[IO.File]::ReadAllBytes("$bin/$exe")
    foreach($image in [Text.Encoding]::ASCII.GetString($bytes),[Text.Encoding]::Unicode.GetString($bytes),[Text.Encoding]::Unicode.GetString($bytes,1,$bytes.Length-1)){
        if($image.Contains($env:USERPROFILE,[StringComparison]::OrdinalIgnoreCase) -or
           $image -match '[A-Za-z]:[\\/]Users[\\/][^%\\/\x00]+[\\/]'){throw "Personal path in $exe"}
    }
}
$version=(Get-Item "$bin/Drift.exe").VersionInfo.ProductVersion
$archive="$work/Drift-$version-Personal-x64.zip"
if($CaptureRefinement){$archive="$work/Drift-Capture-Refinement-x64.zip"}
if($CaptureRefinement -and $ReviewDir -eq 'build/live-review'){$archive="$work/Drift-Capture-Live-Review-x64.zip"}
if(Test-Path $archive){throw 'Existing review candidate. Verify its origin before replacing it.'}
if((Get-FileHash "$bin/DriftCapture.exe").Hash -ne (Get-FileHash "$repo/build/capture/x64/DriftCapture.exe").Hash){throw 'Helper mismatch'}
$files=[ordered]@{'Drift.exe'="$bin/Drift.exe";'DriftCapture.exe'="$bin/DriftCapture.exe";'Capture-notices.zip'="$bin/Capture-notices.zip";'WebView2Loader.dll'="$bin/WebView2Loader.dll";'WebView2-LICENSE.txt'="$repo/WebView2-LICENSE.txt";'READ-ME.md'="$repo/docs/Personal-review-0115.md"}
if($CaptureRefinement){$files['READ-ME.md']="$repo/docs/Capture-Review-Guide.md"}
& "$PSScriptRoot/Check-Integration.ps1" "$bin/Drift.exe"
$z=[IO.Compression.ZipFile]::Open($archive,'Create')
try{
    foreach($entry in $files.GetEnumerator()){
        $null=[IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z,$entry.Value,$entry.Key)
    }
}finally{$z.Dispose()}
$verify="$work/verified"
[IO.Compression.ZipFile]::ExtractToDirectory($archive,$verify)
foreach($entry in $files.GetEnumerator()){
    if((Get-FileHash "$verify/$($entry.Key)").Hash -ne (Get-FileHash $entry.Value).Hash){throw "Changed $($entry.Key)"}
}
& "$PSScriptRoot/Check-Integration.ps1" "$verify/Drift.exe"
$notices=[IO.Compression.ZipFile]::OpenRead("$verify/Capture-notices.zip")
try{
    foreach($file in Get-ChildItem "$repo/capture/notices" -File){
        $entry=$notices.GetEntry("notices/$($file.Name)")
        if(!$entry){throw "Missing $file"}
        $stream=$entry.Open()
        try{if((Get-FileHash -InputStream $stream).Hash -ne (Get-FileHash $file.FullName).Hash){throw "Notice changed $file"}}
        finally{$stream.Dispose()}
    }
}finally{$notices.Dispose()}
Get-ChildItem -File $verify | ForEach-Object {"$((Get-FileHash $_.FullName).Hash)  $($_.Name)"} | Set-Content "$work/contents.sha256" -Encoding ascii
"$((Get-FileHash $archive).Hash)  $(Split-Path $archive -Leaf)"|Set-Content "$archive.sha256" -Encoding ascii
Get-Content "$archive.sha256"
