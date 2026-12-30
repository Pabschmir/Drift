param([Parameter(Mandatory)][string]$Folder,[Parameter(Mandatory)][string]$Exe)
$ErrorActionPreference='Stop'
$dest=(Resolve-Path $Folder).Path
$env:DRIFT_BENCH='1'
# Each benchmark should be started in an isolated folder.
$p=Start-Process -FilePath (Resolve-Path $Exe).Path -ArgumentList '--test' -WorkingDirectory $dest -WindowStyle Hidden -PassThru
$watch=[Diagnostics.Stopwatch]::StartNew()
$log=while(!$p.HasExited){
    $p.Refresh()
    if($p.HasExited){break}
    $gpu=$null
    try{$gpu=(Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUEngine -Filter "Name LIKE 'pid_$($p.Id)_%'" -ErrorAction Stop | Where-Object {$_.Name.StartsWith("pid_$($p.Id)_")} | Measure-Object UtilizationPercentage -Maximum).Maximum}catch{}
    if(!$p.HasExited){[pscustomobject]@{seconds=$watch.Elapsed.TotalSeconds;cpu=$p.CPU;privateMiB=$p.PrivateMemorySize64/1MB;handles=$p.HandleCount;gpu=$gpu}}
    Start-Sleep -Milliseconds 175
}
$log | Export-Csv "$dest/perf.csv"
"Exit $($p.ExitCode), CPU $($p.CPU) seconds, elapsed $($watch.Elapsed.TotalSeconds)" | Tee-Object -FilePath "$dest/summary.txt"
Get-Content "$dest/render-ms.txt" -Tail 4
Get-Content "$dest/check.txt" -Tail 1
if($p.ExitCode){throw 'Checks failed'}
