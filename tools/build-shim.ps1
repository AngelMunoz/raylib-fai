# Compiles the C shim for the host target (Windows only for now) into
# native/<target>/:
#   raylib_fai_shim.dll  the shim with raylib linked into it statically
#   raylib_fai_shim.lib  its import library, which `fai build` links
# `fai run` loads the DLL; a `fai build` executable needs it beside it at run time.
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'vsenv.ps1')

$root = Split-Path $PSScriptRoot -Parent
$target = Get-HostTarget
$vcvars = Get-VcVars $target
$native = Join-Path $root "native\\$target"
$raylib = Join-Path $native 'raylib'
if (-not (Test-Path (Join-Path $raylib 'lib/raylib.lib'))) {
  throw "raylib is not installed under $raylib; run tools\fetch-raylib.ps1 first"
}
New-Item -ItemType Directory -Force $native | Out-Null
$cl = 'cl /nologo /MD /W3 /O2 /I "<RAYLIB>\include" /c "<ROOT>\shim\raylib_fai_shim.c" /Fo"<NATIVE>\raylib_fai_shim.obj"'
$link = 'link /NOLOGO /DLL /OUT:"<NATIVE>\raylib_fai_shim.dll" /IMPLIB:"<NATIVE>\raylib_fai_shim.lib" "<NATIVE>\raylib_fai_shim.obj" "<RAYLIB>\lib\raylib.lib" user32.lib gdi32.lib winmm.lib shell32.lib ucrt.lib vcruntime.lib msvcrt.lib'
function Expand-Paths([string] $Line) {
  $Line.Replace('<RAYLIB>', $raylib).Replace('<ROOT>', $root).Replace('<NATIVE>', $native)
}
$output = Invoke-InVcVars $vcvars $native @(
  (Expand-Paths $cl),
  'if errorlevel 1 exit /b 92',
  (Expand-Paths $link),
  'if errorlevel 1 exit /b 93'
)
Write-Output ($output -split '\r?\n' | Where-Object { $_.Trim() } | Select-Object -Last 3)
Write-Output "built $native\raylib_fai_shim.{dll,lib}"
