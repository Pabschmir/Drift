param([ValidateSet('checks','gallery','pipe','credential','chimes','measure','launch','widgets')][string[]]$Cases=@('checks','gallery','pipe','launch','widgets'),[int]$Rounds=2,[switch]$Unpacked,[string]$Work='build/review-0115')
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../$Work").Path
function Invoke-ReviewRun([string]$Name,[string]$ArgsLine,[string[]]$Switches,[string]$Build='candidate',[int]$Sample=-1) {
    $bin="$root/$Build"
    if($Build -eq 'baseline'){$bin="$root/../start-monitor/candidate"}
    if($Unpacked -and $Build -eq 'candidate'){$bin="$root/verified";$Name="final-$Name"}
    if(Test-Path "$bin/Drift.ini"){throw "Use a clean test folder"}
    $folder=if(Test-Path "$root/$Name"){"$Name-$([Guid]::NewGuid().ToString('N').Substring(0,6))"}else{$Name}
    $dir=New-Item -ItemType Directory -Path "$root/$folder"
    $null=New-Item -ItemType Directory -Path "$dir/build"
    foreach($s in $Switches){[Environment]::SetEnvironmentVariable("DRIFT_$s","1","Process")}
    try{
        $timer=[Diagnostics.Stopwatch]::StartNew()
        $p=Start-Process -FilePath "$bin/Drift.exe" -ArgumentList $ArgsLine -WorkingDirectory $dir.FullName -WindowStyle Hidden -PassThru
        if($Sample -ge 0){
            $file="$dir/profile-$Sample.csv"
            while(!$p.HasExited -and $timer.Elapsed.TotalSeconds -lt 20 -and (!(Test-Path $file) -or (Get-Item $file).Length -lt 60)){Start-Sleep -Milliseconds 3}
            $ready=$timer.Elapsed.TotalMilliseconds
        }
        if(!$p.WaitForExit(90000) -or $p.ExitCode){throw "$Name failed ($($p.ExitCode)), see $dir"}
        if($Sample -ge 0){Import-Csv $file|Select-Object *,@{n='ready_ms';e={$ready}},@{n='host';e={$Build}}}
        else{
            $testName=$Name -replace '^final-',''
            $proof=@{launch='launch-check.txt';gallery='gallery-check.txt';pipe='capture-check.txt';checks='check.txt';widgets='widget-check.txt';credential='icon-state.txt';chimes='chimes-check.txt'}[$testName]
            if(!(Test-Path "$dir/$proof")){throw "No evidence for $Name"}
            if($testName -eq 'gallery'){
                Copy-Item "$PSScriptRoot/WidgetGallery.html" "$dir/index.html"
                foreach($i in 0,6){Copy-Item "$PSScriptRoot/../docs/images/capture-before-$i.png" "$dir/before-$i.png"}
            }
            if($testName -in 'credential','chimes','launch'){Get-Content "$dir/$proof"}
            Write-Host "PASS $folder"
        }
    }finally{foreach($s in $Switches){Remove-Item -LiteralPath "Env:DRIFT_$s" -ErrorAction SilentlyContinue}}
}
foreach($case in $Cases){
 switch($case){
    'checks' {Invoke-ReviewRun $case '--test' @('CHECK_THEMES','CHECK_SWITCHER','CHECK_GLASS','STABILITY','VIEW_CYCLES')}
    'gallery' {Invoke-ReviewRun $case '--dock-review 1' @('REVIEW_GALLERY')}
    'launch' {Invoke-ReviewRun $case '--test' @('CHECK_LAUNCH')}
    'widgets' {Invoke-ReviewRun $case '--dock-review 5' @('REVIEW_WIDGETS')}
    'pipe' {Invoke-ReviewRun $case '--dock-review 1' @('REVIEW_PIPE')}
    'credential' {Invoke-ReviewRun $case '--test' @('CHECK_ICON_STATE')}
    'chimes' {Invoke-ReviewRun $case '--test' @('CHECK_GLASS_CHIMES')}
    'measure' {
        if($Unpacked){throw 'Measure the isolated baseline and candidate before packaging'}
        foreach($bin in "$root/../start-monitor/candidate","$root/candidate"){& "$PSScriptRoot/Measure-Docks.ps1" -Runner "$bin/Drift.exe"}
        $records=foreach($round in 1..$Rounds){
            foreach($mode in 0,5){
                $order=if(($round+$mode)%2){'baseline','candidate'}else{'candidate','baseline'}
                foreach($build in $order){Invoke-ReviewRun "profile-$round-$build-$mode" "--dock-review $mode" @('REVIEW_PROFILE') $build $mode}
            }
        }
        $records|Export-Csv "$root/profiles.csv" -NoTypeInformation
    }
 }
}
