# Run from the workspace root with the two matching release executables.
# Uses the WebView2 SDK archive and the Microsoft .NET Framework C# compiler.
param([string]$X64='Drift-x64.exe',[string]$Arm64='Drift-arm64.exe')
$ErrorActionPreference='Stop'
if(!(Test-Path 'source/Drift.rc')){throw 'Run from the Drift workspace root'}
New-Item -ItemType Directory -Force build/setup | Out-Null
tar -xf webview2.zip -C build/setup runtimes/win-x64/native/WebView2Loader.dll runtimes/win-arm64/native/WebView2Loader.dll
if($LASTEXITCODE){throw 'Missing WebView2 redistributables'}
$archive="build/setup/release-$([Guid]::NewGuid()).zip"
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -AssemblyName System.Drawing
foreach($size in 44,50,150){
 $icon=[Drawing.Icon]::new((Resolve-Path 'source/Drift.ico').Path,$size,$size)
 $bitmap=$icon.ToBitmap()
 $result=[Drawing.Bitmap]::new($bitmap,$size,$size)
 $result.Save((Join-Path (Get-Location) "build/setup/$size.png"),[Drawing.Imaging.ImageFormat]::Png)
 $result.Dispose();$bitmap.Dispose();$icon.Dispose()
}
$zip=[IO.Compression.ZipFile]::Open((Join-Path (Get-Location) $archive),'Create')
try{foreach($cpu in 'x64','arm64'){
 $exe=if($cpu -eq 'x64'){$X64}else{$Arm64}
 if((Get-Item $exe).VersionInfo.ProductVersion -ne '0.11.0-beta.1'){throw "Wrong Drift build for $cpu"}
 $manifest=(Get-Content installer/AppxManifest.xml -Raw).Replace('ARCHITECTURE',$cpu)
 [IO.File]::WriteAllText((Join-Path (Get-Location) 'build/setup/AppxManifest.xml'),$manifest)
 foreach($file in 'AppxManifest.xml','44.png','50.png','150.png'){
   [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,(Resolve-Path "build/setup/$file").Path,"$cpu/$file")|Select-Object FullName
 }
 foreach($item in @(@($exe,'Drift.exe'),@("build/setup/runtimes/win-$cpu/native/WebView2Loader.dll",'WebView2Loader.dll'),@('WebView2-LICENSE.txt','WebView2-LICENSE.txt'))){
 [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,(Resolve-Path $item[0]).Path,"$cpu/$($item[1])")|Select-Object FullName
 }
}}finally{$zip.Dispose()}
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /codepage:65001 /target:winexe /platform:anycpu /optimize+ /win32icon:source\Drift.ico /r:System.IO.Compression.dll "/resource:$($archive.Replace('/','\')),payload" /out:Drift-Setup.exe installer\Setup.cs
if($LASTEXITCODE){throw 'compile'}
& .\Drift-Setup.exe /check |Out-Null; if($LASTEXITCODE){throw "Upgrade smoke test failed"};Get-FileHash Drift-Setup.exe|Select-Object -ExpandProperty Hash
