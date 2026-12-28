# From the checkout root, after building both executables and running Build-Setup.ps1.
param([Parameter(Mandatory)][ValidatePattern('^[a-fA-F0-9]{40}$')][string]$Thumbprint)
$ErrorActionPreference='Stop'
$sdk=Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\*\x64\makeappx.exe" |
    Sort-Object { [version]$_.Directory.Parent.Name } -Descending | Select-Object -First 1
if(!$sdk){throw 'Install the Windows SDK packaging tools.'}
$sign=Join-Path $sdk.DirectoryName signtool.exe
$cert=Get-Item "Cert:\CurrentUser\My\$Thumbprint"
if(!$cert.HasPrivateKey -or $cert.Subject -ne 'CN=Drift' -or $cert.NotAfter -lt (Get-Date)){throw 'Expected a current Drift signing certificate.'}
$work=New-Item -ItemType Directory -Path "build/msix-$([Guid]::NewGuid())"
$packages=New-Item -ItemType Directory -Path "$work/packages"
foreach($cpu in 'x64','arm64'){
    $stage=New-Item -ItemType Directory -Path "$work/$cpu"
    $exe="Drift-$cpu.exe"
    $version=(Get-Item $exe).VersionInfo.FileVersion
    if($version -ne '0.9.8.0'){throw "Unexpected version for $cpu"}
    $manifest=(Get-Content installer/AppxManifest.xml -Raw).Replace('ARCHITECTURE',$cpu).Replace('0.9.8.0',$version)
    [IO.File]::WriteAllText("$stage/AppxManifest.xml",$manifest)
    Copy-Item $exe "$stage/Drift.exe"
    Copy-Item build/setup/44.png,build/setup/50.png,build/setup/150.png,WebView2-LICENSE.txt,"build/setup/runtimes/win-$cpu/native/WebView2Loader.dll" -Destination $stage.FullName
    Set-Content "$stage/Drift.msix.txt" 'Installed by Windows App Installer' -Encoding ascii
    & $sdk.FullName pack /o /d $stage.FullName /p "$packages/Drift-$cpu.msix"
    if($LASTEXITCODE){throw "Pack failed for $cpu"}
}
$bundle='build/Drift.msixbundle'
& $sdk.FullName bundle /o /d $packages.FullName /p $bundle /bv $version
if($LASTEXITCODE){throw 'Bundle failed'}
& $sign sign /fd SHA256 /sha1 $Thumbprint $bundle
if($LASTEXITCODE){throw 'Signing failed'}
Export-Certificate -Cert $cert -FilePath build/Drift-Friends.cer -Force | Out-Null
Get-FileHash $bundle,build/Drift-Friends.cer
