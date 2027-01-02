param([Parameter(Mandatory)][string]$Setup)
$ErrorActionPreference='Stop'
$local=[Environment]::GetFolderPath('UserProfile')
$markers=@($local,$local.Replace('\','/'),$local.Replace('\','\\'),[Environment]::MachineName,'\RegisteredDrift\Drift.ini','fixture-token','PortraitFixture','PrimaryFixture','fake-shared','Gallery visit','Layout backend %s.')
$root=(Resolve-Path "$PSScriptRoot/..").Path
$markers+=@($root,$root.Replace('\','/'),'OneDrive/Documents/')
function CheckPayload([string]$file){
 $bytes=[IO.File]::ReadAllBytes($file)
 if([IO.Path]::GetFileName($file) -eq "Drift-Setup.exe"){
  $stream=[Reflection.Assembly]::Load($bytes).GetManifestResourceStream("payload")

  $zip=[IO.Compression.ZipArchive]::new($stream,[IO.Compression.ZipArchiveMode]::Read,$true)
  if($zip.Entries.Count -ne 9){throw "Unexpected payload count"}
  foreach($item in $zip.Entries){
    $entry=$item.Open()
    $m=[IO.MemoryStream]::new()
    $entry.CopyTo($m)
    $entry.Dispose()
    Assert-DriftCleanBytes $m.ToArray() $item.FullName
    $m.Dispose()
  }
  $zip.Dispose()
  $stream.Position=0
  $buf=[byte[]]::new([int]$stream.Length)
  $stream.ReadExactly($buf)
  $stream.Dispose()
  $latin=[Text.Encoding]::Latin1
  $pos=$latin.GetString($bytes).IndexOf($latin.GetString($buf),[StringComparison]::Ordinal)
  if($pos -lt 0){throw "Setup payload missing"}
  [Array]::Clear($bytes,$pos,$buf.Length)
 }
 Assert-DriftCleanBytes $bytes $file
}
function Assert-DriftCleanBytes([byte[]]$bytes,[string]$file){
 $strings=@([Text.Encoding]::UTF8.GetString($bytes),[Text.Encoding]::Unicode.GetString($bytes),[Text.Encoding]::Unicode.GetString($bytes,1,$bytes.Length-1))
 foreach($v in $strings){
    # The public upstream repository slug is part of the updater URL in every build.
    $v=$v.Replace('Pabschmir/Drift','public/upstream')
    foreach($marker in $markers){
       if($marker.Length -gt 3 -and $v.IndexOf($marker,[StringComparison]::OrdinalIgnoreCase) -ge 0){throw "Unexpected host or review marker in $([IO.Path]::GetFileName($file))"}
    }
 }
}
$markers+=@('OneDrive\Documents\','C:\Users\','C:/Users/','DRIFT_REVIEW_PROFILE','runtime-check.txt','DRIFT_ICON_SCREEN','DRIFT_REVIEW_PIPE')
CheckPayload (Resolve-Path -LiteralPath $Setup).Path
"PASS classic setup and all nine embedded files"
