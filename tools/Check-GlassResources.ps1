param([Parameter(Mandatory=$true)][string]$Executable)
$ErrorActionPreference = 'Stop'
if (-not ('GlassResources' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class GlassResources {
    [DllImport("kernel32", CharSet=CharSet.Unicode)]
    public static extern IntPtr LoadLibraryExW(string path, IntPtr file, uint flags);
    [DllImport("kernel32")]
    public static extern bool FreeLibrary(IntPtr module);
    [DllImport("kernel32")]
    static extern IntPtr FindResourceW(IntPtr module, IntPtr id, IntPtr type);
    [DllImport("kernel32")]
    static extern uint SizeofResource(IntPtr module, IntPtr info);
    [DllImport("kernel32")]
    static extern IntPtr LoadResource(IntPtr module, IntPtr info);
    [DllImport("kernel32")]
    static extern IntPtr LockResource(IntPtr data);
    public static byte[] Read(IntPtr module,int id) {
        IntPtr info=FindResourceW(module,(IntPtr)id,(IntPtr)10);
        if(info==IntPtr.Zero)throw new Exception("Missing RCDATA "+id);
        byte[] result=new byte[SizeofResource(module,info)];
        Marshal.Copy(LockResource(LoadResource(module,info)),result,0,result.Length);
        return result;
    }
}
'@
}
$dir = Join-Path $PSScriptRoot '../source/chimes'
$manifest = Get-Content (Join-Path $dir 'Originals.sha256')
if ($manifest.Count -ne 12) { throw 'Expected twelve WAV entries' }
# Map as a data file, including for cross-built ARM64 executables. Never run it.
$module = [GlassResources]::LoadLibraryExW((Resolve-Path $Executable).Path,[IntPtr]::Zero,0x22)
if ($module -eq [IntPtr]::Zero) { throw "Cannot map $Executable" }
$sha = [Security.Cryptography.SHA256]::Create()
try {
    $id=7600
    $total=0
    foreach ($line in $manifest) {
        $hash,$name=$line -split '  ',2
        $data=[GlassResources]::Read($module,$id)
        $actual=[BitConverter]::ToString($sha.ComputeHash($data)).Replace('-','')
        if ($actual -ne $hash -or (Get-FileHash (Join-Path $dir $name)).Hash -ne $hash) {
            throw "Wrong audio for $name at $id"
        }
        $total+=$data.Length
        ++$id
    }
    "Verified all 12 original WAV resources ($total bytes) in $Executable"
} finally {
    $sha.Dispose()
    [void][GlassResources]::FreeLibrary($module)
}
