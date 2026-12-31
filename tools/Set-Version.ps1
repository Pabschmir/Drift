[CmdletBinding(SupportsShouldProcess)]
param([ValidatePattern('^(0|[1-9]\d{0,4})\.(0|[1-9]\d{0,4})\.(0|[1-9]\d{0,4})$')][string]$Version)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$old=[regex]::Match([IO.File]::ReadAllText("$root/source/Updater.h"),'release=L"(\d+\.\d+\.\d+)"').Groups[1].Value
if(!$old){throw 'Cannot read release version'}
if(!$Version){$Version=$old}
foreach($number in $Version.Split('.')){if([int]$number -gt 65535){throw 'Version component exceeds 65535'}}
if([version]$Version -lt [version]$old){throw 'Refusing a version downgrade'}
$pending=@{}
$files=@{
 'Start-Drift.cmd'=2;'source/Check.h'=1;'source/Host.h'=1;'source/Data.h'=1;'source/Drift.rc'=2
 'source/Settings.h'=2;'source/Updater.h'=1;'installer/AppxManifest.xml'=1
 'installer/Build-MSIX.ps1'=2;'installer/Build-Setup.ps1'=1;'installer/Setup.cs'=4
}
foreach($file in $files.Keys){
    $path=Join-Path $root $file
    $text=[IO.File]::ReadAllText($path)
    $pattern='(?<!\d)'+[regex]::Escape($old)+'(?!\d)'
    if([regex]::Matches($text,$pattern).Count -ne $files[$file]){throw "Version mismatch in $file"}
    $text=$text -replace $pattern,$Version
    if($file -eq 'source/Drift.rc'){
        $tuple=$old.Replace('.',',')+',0'
        if([regex]::Matches($text,$tuple).Count -ne 2){throw 'Resource version mismatch'}
        $text=$text.Replace($tuple,$Version.Replace('.',',')+',0')
    }
    $pending[$path]=$text
}
if($old -eq $Version){Write-Output "Verified $old across $($files.Count) files";return}
if($PSCmdlet.ShouldProcess($root,"Update Drift $old to $Version")){
    foreach($path in $pending.Keys){[IO.File]::WriteAllText($path,$pending[$path],[Text.UTF8Encoding]::new($false))}
}
