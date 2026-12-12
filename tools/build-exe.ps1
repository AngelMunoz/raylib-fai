# Builds one package executable with `fai build` and places it beside the shim
# DLL, where the loader finds the DLL at run time. `fai build` drives the MSVC
# linker, so it runs inside the Visual Studio environment.
[CmdletBinding()]
param(
  [string] $Bin = 'hello-world'
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'vsenv.ps1')

$root = Split-Path $PSScriptRoot -Parent
$target = Get-HostTarget
$native = Join-Path $root "native\\$target"
if (-not (Test-Path (Join-Path $native 'raylib_fai_shim.dll'))) {
  throw 'the shim DLL is missing; run tools\fetch-raylib.ps1 and tools\build-shim.ps1 first'
}
$exe = Join-Path $native "$Bin.exe"
Remove-Item -Force $exe -ErrorAction SilentlyContinue
$null = Invoke-InVcVars (Get-VcVars $target) $native @(
  "fai build -C `"$root`" --no-daemon --bin $Bin --out `"$exe`""
)
Write-Output "built $exe (it needs raylib_fai_shim.dll beside it at run time)"
