# Build the classic x64 package only. Never run it here except with /check.
param([switch]$Check,[string]$WorkDir='build/preview')
$ErrorActionPreference='Stop'
Push-Location (Split-Path $PSScriptRoot)
try {
 $work=(Resolve-Path -LiteralPath $WorkDir).Path
 $stage=(Resolve-Path "$work/payload").Path
 $output=(New-Item -ItemType Directory -Force "$work/update").FullName
 $setup="$output/Drift-Setup.exe"
 $exe=Get-Item "$stage/Drift.exe"
 if($exe.VersionInfo.ProductVersion -ne '1.0 Preview' -or !$exe.VersionInfo.IsPreRelease){throw 'Unexpected host'}
 $hostStrings=[Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($exe.FullName))
 if($hostStrings.Contains('DRIFT_REVIEW_PROFILE') -or $hostStrings.Contains('runtime-check.txt')){throw 'Test build cannot be packaged'}
 foreach($f in 'DriftCapture.exe','Capture-notices.zip'){Copy-Item "build/capture/x64/$f" "$stage/$f" -Force}
 Copy-Item WebView2Loader.dll,WebView2-LICENSE.txt $stage -Force
 $xml=(Get-Content installer/AppxManifest.xml -Raw).Replace('ARCHITECTURE','x64').Replace("`r","")
 [IO.File]::WriteAllText("$stage/AppxManifest.xml",$xml)
 if((Get-FileHash "$stage/AppxManifest.xml").Hash -ne 'F9708FBB6F51853C387036ABF6E76FD08E2D2803B1C4B97786B84C630201007F'){throw 'Unexpected classic registration manifest'}
 Add-Type -AssemblyName System.Drawing
 Add-Type -AssemblyName System.IO.Compression.FileSystem
 foreach($size in 44,50,150){
    $icon=[Drawing.Icon]::new((Resolve-Path 'source/Drift.ico').Path,$size,$size)
    $bitmap=$icon.ToBitmap()
    $image=[Drawing.Bitmap]::new($bitmap,$size,$size)
    $image.Save("$stage/$size.png",[Drawing.Imaging.ImageFormat]::Png)
    $image.Dispose();$bitmap.Dispose();$icon.Dispose()
 }
 $files='Drift.exe','DriftCapture.exe','Capture-notices.zip','WebView2Loader.dll','WebView2-LICENSE.txt','AppxManifest.xml','44.png','50.png','150.png'
 $stream=[IO.File]::Create("$work/payload.zip")
 $z=[IO.Compression.ZipArchive]::new($stream,'Create')
 try{foreach($f in $files){
   $null=[IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z,"$stage/$f","x64/$f")
 }}finally{$z.Dispose();$stream.Dispose()}
 & "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /win32icon:source\Drift.ico /r:System.IO.Compression.dll "/resource:$work\payload.zip,payload" "/out:$setup" installer\Setup.cs
 if($LASTEXITCODE){throw 'Setup compile failed'}
 # Compare the actual embedded resource, not the input ZIP.
 $asm=[Reflection.Assembly]::Load([IO.File]::ReadAllBytes($setup))
 $stream=$asm.GetManifestResourceStream('payload')
 $z=[IO.Compression.ZipArchive]::new($stream,'Read')
 try{
   if($z.Entries.Count -ne $files.Count){throw 'Unexpected entry count'}
   $rows=foreach($f in $files){
     $item=$z.GetEntry("x64/$f")
     if(!$item){throw "Missing $f"}
     $s=$item.Open()
     try{$hash=(Get-FileHash -InputStream $s -Algorithm SHA256).Hash}finally{$s.Dispose()}
     if($hash -ne (Get-FileHash "$stage/$f").Hash){throw "Payload mismatch for $f"}
     if($f -in 'DriftCapture.exe','Capture-notices.zip' -and $hash -ne (Get-FileHash "build/capture/x64/$f").Hash){throw "Capture mismatch for $f"}
     "$hash  x64/$f"
   }
 }finally{$z.Dispose();$stream.Dispose()}
 & ./tools/Check-PreviewPrivacy.ps1 -Setup $setup
 $rows+=((Get-FileHash $setup).Hash+'  Drift-Setup.exe')
 $rows|Set-Content -LiteralPath "$output/SHA256SUMS.txt" -Encoding ascii
 $rows
 if($Check){
    $p=Start-Process -FilePath $setup -ArgumentList '/check' -WindowStyle Hidden -Wait -PassThru
    if($p.ExitCode){throw "Check failed $($p.ExitCode)"}
    'PASS isolated /check'
 }
}finally{Pop-Location}
