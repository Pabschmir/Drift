# Build the optional sibling. Requires the matching Rust targets and Windows linker.
param([ValidateSet('x64','arm64')][string[]]$Architectures=@('x64','arm64'),
      [string]$ArmClang,[switch]$Offline)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$oldLinker=$env:CARGO_TARGET_AARCH64_PC_WINDOWS_GNULLVM_LINKER
$oldFlags=$env:CARGO_ENCODED_RUSTFLAGS
Push-Location $PSScriptRoot
try {
    # Scrub local source and registry prefixes from Rust panic locations in every crate.
    $sep=[char]31
    $prefix=if($oldFlags){$oldFlags+$sep}elseif($env:RUSTFLAGS){($env:RUSTFLAGS.Split(' ')-join $sep)+$sep}else{''}
    $env:CARGO_ENCODED_RUSTFLAGS=$prefix+"--remap-path-prefix=$env:USERPROFILE=build"+$sep+"--remap-path-prefix=$PSScriptRoot=capture"
    $target=if($env:CARGO_TARGET_DIR){[IO.Path]::GetFullPath($env:CARGO_TARGET_DIR)}else{Join-Path $PSScriptRoot '../build/cargo'}
    $output=(New-Item -Force -ItemType Directory ../build/capture).FullName
    $flags=@('--release','--locked','--features','live','--target-dir',$target)
    if($Offline){$flags+='--offline'}
    $archive="$output/notices-$([guid]::NewGuid()).zip"
    $z=[IO.Compression.ZipFile]::Open($archive,'Create')
    try{
        foreach($name in 'Cargo.lock','UPSTREAM.md'){
            $null=[IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z,"$PSScriptRoot/$name",$name)
        }
        foreach($file in Get-ChildItem notices -File){
            $null=[IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z,$file.FullName,"notices/$($file.Name)")
        }
    }finally{$z.Dispose()}
    foreach($cpu in $Architectures){
        $triple=if($cpu -eq 'x64'){'x86_64-pc-windows-msvc'}elseif($ArmClang){'aarch64-pc-windows-gnullvm'}else{'aarch64-pc-windows-msvc'}
        if($ArmClang){$env:CARGO_TARGET_AARCH64_PC_WINDOWS_GNULLVM_LINKER=(Resolve-Path -LiteralPath $ArmClang).Path}
        if($triple -eq (& rustc -vV|Where-Object {$_ -like 'host: *'}).Substring(6)){
            cargo build @flags
            $source="$target/release"
        }else{
            if($triple -like '*gnullvm'){
                # Use the toolchain's static unwind library, so no libunwind.dll is required.
                cargo rustc @flags --target $triple -- -C target-feature=+crt-static -C link-arg=-static
            }else{cargo build @flags --target $triple}
            $source="$target/$triple/release"
        }
        if($LASTEXITCODE){throw "Failed to build $triple"}
        $dir=New-Item -Force -ItemType Directory "$output/$cpu"
        Copy-Item "$source/drift-capture.exe" "$dir/DriftCapture.exe" -Force
        Copy-Item $archive "$dir/Capture-notices.zip" -Force
        Get-FileHash "$dir/DriftCapture.exe" | Select-Object Hash,Path
    }
    [IO.File]::Delete($archive)
}finally{
    if($null -eq $oldFlags){Remove-Item Env:CARGO_ENCODED_RUSTFLAGS -ErrorAction SilentlyContinue}
    else{$env:CARGO_ENCODED_RUSTFLAGS=$oldFlags}
    $env:CARGO_TARGET_AARCH64_PC_WINDOWS_GNULLVM_LINKER=$oldLinker
    Pop-Location
}
