param(
    [ValidateRange(5,86400)][int]$Seconds=300,
    [ValidateRange(1,60)][int]$Interval=2,
    [int]$ProcessId
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$apps=@(Get-Process -Name Drift,Drift-x64,Drift-arm64 -ErrorAction SilentlyContinue |
    Where-Object { !$ProcessId -or $_.Id -eq $ProcessId })
if(!$apps.Count){throw 'No matching Drift process in this session.'}
$folder=New-Item -ItemType Directory -Force "$root/build/health"
$path=Join-Path $folder ("drift-{0:yyyyMMdd-HHmmss}-{1}.csv" -f (Get-Date),$PID)
$timer=[Diagnostics.Stopwatch]::StartNew()
$previous=@{}
$summary=@{}
do {
    $active=0
    foreach($app in $apps){
        $app.Refresh()
        if($app.HasExited){continue}
        $active++
        $id=$app.Id
        $time=$timer.Elapsed.TotalSeconds
        $cpu=$app.TotalProcessorTime.TotalSeconds
        $mib=[Math]::Round($app.PrivateMemorySize64/1MB,1)
        $handles=$app.HandleCount
        $percent=$null
        if($previous.ContainsKey($id)){
            $percent=[Math]::Round(100*($cpu-$previous[$id].cpu)/($time-$previous[$id].time),1)
        }else{
            $summary[$id]=[pscustomobject]@{ProcessId=$id;StartMiB=$mib;PeakMiB=$mib;EndMiB=$mib;PeakCorePercent=0.0;StartHandles=$handles;EndHandles=$handles}
        }
        $previous[$id]=@{time=$time;cpu=$cpu}
        $row=$summary[$id]
        $row.PeakMiB=[Math]::Max($row.PeakMiB,$mib)
        $row.EndMiB=$mib
        $row.EndHandles=$handles
        if($percent -gt $row.PeakCorePercent){$row.PeakCorePercent=$percent}
        [pscustomobject]@{ProcessId=$id;ElapsedSeconds=[Math]::Round($time,2);CorePercent=$percent;PrivateMiB=$mib;Handles=$handles;Threads=$app.Threads.Count} |
            Export-Csv -Path $path -Append -Encoding UTF8
    }
    $remaining=$Seconds-$timer.Elapsed.TotalSeconds
    if(!$active -or $remaining -le 0){break}
    Start-Sleep -Milliseconds ([int][Math]::Ceiling(1000*[Math]::Min([double]$Interval,$remaining)))
}while($true)
$summary.Values
Write-Output "Samples saved to $path"
