[CmdletBinding()]
param([Parameter(Mandatory)][string]$Runner,[int]$Rounds=1)
$ErrorActionPreference='Stop'
$exe=(Resolve-Path -LiteralPath $Runner).Path
$dir=Split-Path $exe
if(!(Test-Path "$dir/WebView2Loader.dll") -or (Test-Path "$dir/Drift.ini")){throw 'Use an isolated test directory with the WebView2 loader.'}
$marker=[Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($exe))
if(!$marker.Contains('--dock-review ')){throw 'Expected the review runner.'}
$report=foreach($pass in 1..$Rounds){
 foreach($mode in 0..5){
    $process=Start-Process -FilePath $exe -ArgumentList @('--dock-review',$mode) -WorkingDirectory $dir -WindowStyle Hidden -PassThru
    $timer=[Diagnostics.Stopwatch]::StartNew()
    while(!$process.HasExited -and $timer.Elapsed.TotalSeconds -lt 16 -and !(Test-Path "$dir/idle.flag")){Start-Sleep -Milliseconds 100}
    $sample=$null
    if(!$process.HasExited){
        try{
            $counter="\GPU Engine(pid_$($process.Id)_*)\Utilization Percentage"
            $values=Get-Counter -Counter $counter -SampleInterval 1 -MaxSamples 2 -ErrorAction Stop
            $sample=($values.CounterSamples|Where-Object Status -eq 0|Measure-Object CookedValue -Maximum).Maximum
        }catch{Write-Verbose 'GPU counters unavailable'}
    }
    if(!$process.WaitForExit(30000)){throw "Review runner still active for $mode"}
    if($process.ExitCode){throw "Review scenario $mode failed, exit $($process.ExitCode)"}
    $record=Import-Csv "$dir/measure-$mode.csv"
    $record|Add-Member NoteProperty GPU_max_engine_pct $sample
    $record|Add-Member NoteProperty pass $pass
    $record
 }
}
$report|Export-Csv "$dir/measurements.csv" -NoTypeInformation
$report|ConvertTo-Csv -NoTypeInformation
