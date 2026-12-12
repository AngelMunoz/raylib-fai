# Shared by the native build scripts: the host target, and how to run commands
# inside the Visual Studio environment for it (Windows only for now).
#
# `fai build` drives the MSVC linker and `tools\build-shim.ps1` the MSVC compiler;
# both need the environment a Developer Command Prompt provides.

function Get-HostTarget {
  Push-Location (Split-Path $PSScriptRoot -Parent)
  try {
    (& fai build-info | Out-String | ConvertFrom-Json).target
  } finally {
    Pop-Location
  }
}

function Get-VcVars([string] $Target) {
  switch ($Target) {
    'aarch64-pc-windows-msvc' { 'vcvarsamd64_arm64.bat' }
    'x86_64-pc-windows-msvc'  { 'vcvars64.bat' }
    default { throw "target '$Target' needs a compiler environment this project does not set up yet (see SPEC.md)" }
  }
}

# Runs the command lines in a batch file, inside the Visual Studio environment
# for $VcVars, with $Directory as the working directory. Returns the output.
function Invoke-InVcVars([string] $VcVars, [string] $Directory, [string[]] $CommandLines) {
  $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
  if (-not (Test-Path $vswhere)) { throw 'vswhere.exe not found: Visual Studio or its Build Tools are required' }
  $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
  if (-not $vs) { throw 'no Visual Studio installation with the C++ toolchain was found' }
  $batch = Join-Path $Directory 'vsenv.cmd'
  $lines = @('@echo off', ('call "' + $vs + '\VC\Auxiliary\Build\' + $VcVars + '" >nul'), 'if errorlevel 1 exit /b 91') + $CommandLines
  Set-Content -Path $batch -Value ($lines -join "`r`n") -Encoding ascii
  Push-Location $Directory
  try {
    $output = (& cmd /c $batch 2>&1 | Out-String)
    $code = $LASTEXITCODE
  } finally {
    Pop-Location
  }
  Remove-Item -Force $batch -ErrorAction SilentlyContinue
  if ($code -ne 0) { throw "command failed with exit code $code (run in $Directory):`n$output" }
  $output
}
