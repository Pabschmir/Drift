# Hidden review executables only. No real displays or device authorization.
param([Parameter(Mandatory)][string]$Prior,[Parameter(Mandatory)][string]$Candidate,[int]$Rounds=2)
$ErrorActionPreference='Stop'
$paths=@{prior=(Resolve-Path $Prior).Path;candidate=(Resolve-Path $Candidate).Path}
foreach($path in $paths.Values){
    if((Test-Path (Join-Path (Split-Path $path) 'Drift.ini')) -or
       ![Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($path)).Contains('DRIFT_REVIEW_PROFILE')){
        throw 'Choose a clean review build with profiling enabled.'
    }
}
$out=New-Item -ItemType Directory -Path "$PSScriptRoot/../build/bench/host-$([guid]::NewGuid().ToString('N').Substring(0,6))"
$previous=$env:DRIFT_REVIEW_PROFILE
try{
    $env:DRIFT_REVIEW_PROFILE='1'
    $report=foreach($round in 1..$Rounds){
        foreach($mode in 0,5){
            $order=if(($mode+$round)%2){'prior','candidate'}else{'candidate','prior'}
            foreach($kind in $order){
                $dir=New-Item -ItemType Directory -Path "$out/$round-$mode-$kind"
                $watch=[Diagnostics.Stopwatch]::StartNew()
                $p=Start-Process -FilePath $paths[$kind] -ArgumentList @('--dock-review',$mode) -WorkingDirectory $dir.FullName -WindowStyle Hidden -PassThru
                $file="$dir/profile-$mode.csv"
                while(!$p.HasExited -and $watch.ElapsedMilliseconds -lt 20000 -and (!(Test-Path $file) -or (Get-Item $file).Length -lt 60)){Start-Sleep -Milliseconds 5}
                $ready=$watch.ElapsedMilliseconds
                if(!$p.WaitForExit(60000) -or $p.ExitCode){throw "Profile failed for $kind $mode"}
                $rows=Import-Csv $file
                $released=@($rows | Where-Object stage -eq released)
                if($released.Count -ne 3 -or ($released | Where-Object surface -ne '0')){throw 'Settings surface retained'}
                [PSCustomObject]@{round=$round;mode=$mode;build=$kind;ready_ms=$ready;
                    idle_cpu_ms=[Math]::Round(([double]$rows[1].cpu_ms-[double]$rows[0].cpu_ms),2)
                    private_mib=[Math]::Round(([double]$rows[1].private/1MB),2)
                    ws_mib=[Math]::Round(([double]$rows[1].working/1MB),2)
                    after_mib=[Math]::Round(([double]$released[-1].private/1MB),2)
                    releases=$released.Count}
            }
        }
    }
    $report | Export-Csv "$out/summary.csv"
    $report | Format-Table
    Write-Host "$out/summary.csv"
}finally{$env:DRIFT_REVIEW_PROFILE=$previous}
