# Run from the workspace root with the two matching release executables.
# Uses the WebView2 SDK archive and the Microsoft .NET Framework C# compiler.
param([string]$X64='Drift-x64.exe',[string]$Arm64='Drift-arm64.exe',
      [string]$Output='Drift-Setup.exe',[string]$Work='build/setup')
$ErrorActionPreference='Stop'
if(!(Test-Path 'source/Drift.rc')){throw 'Run from the Drift workspace root'}
$Work=(New-Item -ItemType Directory -Force $Work).FullName
$Output=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
tar -xf webview2.zip -C "$Work" runtimes/win-x64/native/WebView2Loader.dll runtimes/win-arm64/native/WebView2Loader.dll
if($LASTEXITCODE){throw 'Missing WebView2 redistributables'}
$archive="$Work/release-$([Guid]::NewGuid()).zip"
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -AssemblyName System.Drawing
foreach($size in 44,50,150){
 $icon=[Drawing.Icon]::new((Resolve-Path 'source/Drift.ico').Path,$size,$size)
 $bitmap=$icon.ToBitmap()
 $result=[Drawing.Bitmap]::new($bitmap,$size,$size)
 $result.Save("$Work/$size.png",[Drawing.Imaging.ImageFormat]::Png)
 $result.Dispose();$bitmap.Dispose();$icon.Dispose()
}
$zip=[IO.Compression.ZipFile]::Open($archive,'Create')
try{foreach($cpu in 'x64','arm64'){
 $exe=if($cpu -eq 'x64'){$X64}else{$Arm64}
 if((Get-Item $exe).VersionInfo.ProductVersion -ne '0.11.6'){throw "Wrong Drift build for $cpu"}
 $manifest=(Get-Content installer/AppxManifest.xml -Raw).Replace('ARCHITECTURE',$cpu)
 [IO.File]::WriteAllText("$Work/AppxManifest.xml",$manifest)
 foreach($file in 'AppxManifest.xml','44.png','50.png','150.png'){
   [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,(Resolve-Path "$Work/$file").Path,"$cpu/$file")|Select-Object FullName
 }
 foreach($file in 'DriftCapture.exe','Capture-notices.zip'){
   [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,(Resolve-Path "build/capture/$cpu/$file").Path,"$cpu/$file")|Select-Object FullName
 }
 foreach($item in @(@($exe,'Drift.exe'),@("$Work/runtimes/win-$cpu/native/WebView2Loader.dll",'WebView2Loader.dll'),@('WebView2-LICENSE.txt','WebView2-LICENSE.txt'))){
 [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,(Resolve-Path $item[0]).Path,"$cpu/$($item[1])")|Select-Object FullName
 }
}}finally{$zip.Dispose()}
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /codepage:65001 /target:winexe /platform:anycpu /optimize+ /win32icon:source\Drift.ico /r:System.IO.Compression.dll "/resource:$($archive.Replace('/','\')),payload" "/out:$Output" installer\Setup.cs
if($LASTEXITCODE){throw 'compile'}
$result=Start-Process -FilePath $Output -WindowStyle Hidden -Wait -PassThru -ArgumentList '/check'
if($result.ExitCode){throw "Upgrade smoke test failed ($($result.ExitCode))"}
Get-FileHash $Output|Select-Object -ExpandProperty Hash
