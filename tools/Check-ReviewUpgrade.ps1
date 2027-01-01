# Only runs the setup file transaction against a fresh, unregistered fixture.
param([string]$Work="$PSScriptRoot/../build/review-0115")
$ErrorActionPreference='Stop'
$build=(Resolve-Path -LiteralPath $Work).Path
$setup="$build/setup/ReviewSetup.exe"
$baseline=(Resolve-Path "$PSScriptRoot/../build/start-monitor/candidate").Path
$old="$baseline/Drift.exe"
if((Get-Item $old).VersionInfo.ProductVersion -ne '0.11.4'){throw 'Expected the original review host'}
$fixture=(New-Item -ItemType Directory "$build/upgrade-$([guid]::NewGuid())").FullName
$before=@{'Drift.ini'="[Capture]
Seconds=90
Resolution=2
[Personal]
Place38=3
SecondPlace38=1
Order=38 9 12 0 2
[DockV1.Test]
Mode=2
Pin0=drift:calendar
PinCount=1
[ControlCenter]
Board0=1 0 2 1 0 ""Home"" 1 1 4635
[Experience]
ChimeVolume=0
[Chimes]
Apps=7
Timer=12
[Personalisation]
MacIconsAutoV1=0";'Drift.ini.appearance.json'='{"name":"Amber"}';'Quick Notes/1.json'='{"title":"Fixture"}';'Icons/local.ico'='custom';'Videos/old.mp4'='preserved'}
foreach($file in $before.Keys){
    $path=Join-Path $fixture $file
    $null=New-Item -ItemType Directory (Split-Path $path) -Force
    [IO.File]::WriteAllText($path,$before[$file])
}
function Assert-UserFiles {
    foreach($file in $before.Keys){
        if([IO.File]::ReadAllText((Join-Path $fixture $file)) -cne $before[$file]){throw "Changed $file"}
    }
}
Copy-Item $old,"$baseline/WebView2Loader.dll","$baseline/DriftCapture.exe","$baseline/Capture-notices.zip" -Destination $fixture
$assembly=[Reflection.Assembly]::Load([IO.File]::ReadAllBytes($setup))
$type=$assembly.GetType('Setup',$true)
$root=$type.GetField('Root',40)
$root.SetValue($null,$fixture)
$type.GetField('Self',40).SetValue($null,$setup)
if($root.GetValue($null) -cne $fixture){throw 'Test root mismatch'}
$install=$type.GetMethod('Install',40)
foreach($arch in 'x64','x64','arm64'){
    $null=$install.Invoke($null,@($arch,$true,$false))
    $folder=if($arch -eq 'x64'){'candidate'}else{'arm64'}
    foreach($name in 'Drift.exe','DriftCapture.exe','Capture-notices.zip'){
        if((Get-FileHash "$fixture/$name").Hash -ne (Get-FileHash "$build/$folder/$name").Hash){throw "$name mismatch"}
    }
    if((Get-FileHash "$fixture/WebView2Loader.dll").Hash -ne (Get-FileHash "$build/setup/runtimes/win-$arch/native/WebView2Loader.dll").Hash){throw 'Runtime mismatch'}
    & "$PSScriptRoot/Check-Integration.ps1" "$fixture/Drift.exe"
    Assert-UserFiles
    Write-Output "PASS $arch extraction and preservation"
}
$null=$type.GetMethod('RemoveFiles',40).Invoke($null,@())
Assert-UserFiles
if(Test-Path "$fixture/DriftCapture.exe"){throw 'Orphaned recorder'}
Copy-Item $old,"$baseline/WebView2Loader.dll","$baseline/DriftCapture.exe","$baseline/Capture-notices.zip" -Destination $fixture
if((Get-FileHash "$fixture/Drift.exe").Hash -ne (Get-FileHash $old).Hash){throw 'Failed to restore original'}
Assert-UserFiles
$null=$type.GetMethod('RemoveFiles',40).Invoke($null,@())
Assert-UserFiles
'PASS removal and restoration of 0.11.4 with preferences, theme, notes, override and clip intact'
