param([string]$OutFile,[int]$Seconds=60,[int]$ProcessId=0)
$ErrorActionPreference='Stop'
if(!$ProcessId){$ProcessId=(Get-Process Drift|Sort-Object WorkingSet64 -Descending|Select-Object -First 1).Id}
$p=Get-Process -Id $ProcessId
Add-Type 'using System;using System.Runtime.InteropServices;public class DriftCounts {[DllImport("user32.dll")] public static extern int GetGuiResources(IntPtr p,int flag);}'
$timer=[Diagnostics.Stopwatch]::StartNew()
$last=$p.CPU;$time=0
$rows=while($timer.Elapsed.TotalSeconds -lt $Seconds){
 Start-Sleep -Milliseconds 900
 $p.Refresh();if($p.HasExited){break}
 $now=$timer.Elapsed.TotalSeconds;$cpu=$p.CPU
 $gpu=$null;$video=$null
 try{
  $filter="Name LIKE 'pid_$($p.Id)_%'"
  $gpu=(Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUEngine -Filter $filter|Where-Object {$_.Name.StartsWith("pid_$($p.Id)_")}|Measure-Object UtilizationPercentage -Maximum).Maximum
  $video=(Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUProcessMemory -Filter $filter|Where-Object {$_.Name.StartsWith("pid_$($p.Id)_")}|Measure-Object TotalCommitted -Sum).Sum
 }catch{}
 if(!$children -or $now-$treeTime -ge 10){
  $treeTime=$now;$all=Get-CimInstance Win32_Process -Property Name,ParentProcessId,ProcessId,PrivatePageCount,CreationDate
  # Windows recycles PIDs. A child cannot predate the process that launched it.
  $born=@{}
  $root=$all | Where-Object ProcessId -eq $p.Id
  if(!$root -or $p.HasExited){break}
  $born[$p.Id]=$root.CreationDate
  do {
   $more=@($all | Where-Object {
    $parent=[int]$_.ParentProcessId
    $born.ContainsKey($parent) -and !$born.ContainsKey([int]$_.ProcessId) -and $_.CreationDate -ge $born[$parent]
   })
   foreach($item in $more){$born[[int]$item.ProcessId]=$item.CreationDate}
  } while($more.Count)
  $children=@($all|Where-Object {$born.ContainsKey([int]$_.ProcessId) -and $_.ProcessId -ne $p.Id})
  $web=@($children|Where-Object Name -eq 'msedgewebview2.exe')
 }
 [pscustomobject]@{seconds=$now;cpu=100*($cpu-$last)/($now-$time)/[Environment]::ProcessorCount;privateMiB=$p.PrivateMemorySize64/1MB;workingMiB=$p.WorkingSet64/1MB;threads=$p.Threads.Count;handles=$p.HandleCount;gdi=[DriftCounts]::GetGuiResources($p.Handle,0);user=[DriftCounts]::GetGuiResources($p.Handle,1);gpu=$gpu;gpuMiB=if($null -ne $video){$video/1MB};children=$children.Count;web=$web.Count;webMiB=if($web.Count){($web|Measure-Object PrivatePageCount -Sum).Sum/1MB}else{0}}
 $time=$now;$last=$cpu
}
$rows|Export-Csv $OutFile
foreach($key in $rows[0].PSObject.Properties.Name){$m=$rows|Measure-Object $key -Average -Maximum; "$key avg $([math]::Round($m.Average,3)) peak $([math]::Round($m.Maximum,3))"}
"Samples above 1% CPU $(@($rows|Where-Object cpu -gt 1).Count) of $($rows.Count)"
