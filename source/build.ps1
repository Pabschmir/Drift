param([ValidateSet('both','arm64','x64')][string]$Arch='both')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
foreach($target in 'x64','arm64'){
    if($Arch -ne 'both' -and $Arch -ne $target){continue}
    & (Join-Path $root 'Start-Drift.cmd') --build $target
    if($LASTEXITCODE -ne 0){throw "Drift $target build failed. See build.log in the project folder."}
}
