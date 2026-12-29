param([ValidateSet('x64','arm64')][string]$Arch='x64')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$exe=Join-Path $root "Drift-$Arch.exe"
$stage=New-Item -ItemType Directory -Force -Path "$root/build/screens-$([guid]::NewGuid())"
$test=Start-Process -FilePath $exe -WorkingDirectory $stage.FullName -WindowStyle Hidden -ArgumentList '--test' -Wait -PassThru
if($test.ExitCode -ne 0){throw "Check failed. See $stage/check.txt"}
Add-Type -AssemblyName System.Drawing
$names='appearance','dock','islands','keys','materials','pads','power','preview','settings','studio','themes','tools','widgets'
foreach($name in $names){
    $image=[Drawing.Image]::FromFile("$stage/Drift-$name.png")
    try{if($image.Width -lt 100 -or $image.Height -lt 100){throw "Invalid $name preview"}}
    finally{$image.Dispose()}
}
foreach($name in $names){Copy-Item -LiteralPath "$stage/Drift-$name.png" -Destination "$root/docs/images/$name.png"}
Get-Content "$stage/check.txt"
Write-Output "Updated $($names.Count) previews. Inspect docs/Gallery.md before committing."
