# Run on each linked or unpacked executable before release. Never launches Drift.
param([Parameter(Mandatory=$true)][string]$Executable)
$ErrorActionPreference = 'Stop'
$path = (Resolve-Path -LiteralPath $Executable).Path
& (Join-Path $PSScriptRoot 'Check-GlassResources.ps1') -Executable $path
# A working key dialog alone also exists in 0.11.3. Check the controller,
# asset parser, Settings actions and event chooser in the actual linked image.
$image = [Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($path))
foreach ($marker in 'MacIconsAutoV1','lowResPngUrl','Refresh icons','Automatic matching',
                     'Drift Harmonic Glass','Drift Classic','Harmonic Glass defaults','Preview sounds',
                     'Instant Replay','Start Instant Replay?','Toggle capture microphone','Save clip','DriftCapture.exe',
                     'Manual recording','Keyboard Start monitor','Widget library','drift:capture',
                     'Pin to Control Center','Pin to dock','LocalWidgets','PromptAtSignIn','Stop all capture',
                     'Clip saved sound','Include microphone','Live meters','Input threshold','Game window only',
                     'When playing games','Hide Windows border','Reset indicator','Automatic game replay','Show replay ready','Manage games','Detected games','Excluded applications','Encoder output','Exact frame rate') {
    if (!$image.Contains($marker)) { throw "Missing compiled integration marker '$marker' in $path" }
}
$catalog=Get-Content -LiteralPath "$PSScriptRoot/../source/WidgetCatalog.h" -Raw
$ids=[regex]::Matches($catalog,'\{L"(drift:[a-z-]+)"')
if($ids.Count -ne 58){throw "Unexpected registry size $($ids.Count)"}
foreach($row in $ids){if(!$image.Contains($row.Groups[1].Value)){throw "Missing compiled widget $($row.Groups[1].Value)"}}
'Verified macOSicons, sounds, Capture, sign-in prompt and all 58 widget identifiers.'
