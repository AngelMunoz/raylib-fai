# Downloads the official prebuilt raylib package for the host target into
# native/<target>/raylib (include/ and lib/). Idempotent: an existing download of
# the same version is kept.
[CmdletBinding()]
param(
  [string] $Version = '6.2'
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
Push-Location $root
try {
  $info = (& fai build-info | Out-String | ConvertFrom-Json)
} finally {
  Pop-Location
}
$target = $info.target

$assets = @{
  'aarch64-pc-windows-msvc'   = 'winarm64_msvc16.zip'
  'x86_64-pc-windows-msvc'    = 'win64_msvc16.zip'
  'i686-pc-windows-msvc'      = 'win32_msvc16.zip'
  'aarch64-apple-darwin'      = 'macos.tar.gz'
  'x86_64-apple-darwin'       = 'macos.tar.gz'
  'aarch64-unknown-linux-gnu' = 'linux_arm64.tar.gz'
  'x86_64-unknown-linux-gnu'  = 'linux_amd64.tar.gz'
}
if (-not $assets.ContainsKey($target)) {
  throw "no prebuilt raylib package is mapped for target '$target'; add one to tools/fetch-raylib.ps1"
}
$asset = $assets[$target]

# SHA-256 of each archive that has been verified once, recorded from the
# official release download. An archive without a pinned hash is accepted
# with a warning that prints the hash to pin.
$checksums = @{
  'raylib-6.2_winarm64_msvc16.zip' = '027454A16018793C173FE20005100487C246235E61D2A096EC2E31357BAD4AC6'
}
$dest = Join-Path $root (Join-Path "native\$target" 'raylib')
$stamp = Join-Path $dest '.raylib-version'
if ((Test-Path $stamp) -and ((Get-Content $stamp -Raw).Trim() -eq $Version)) {
  Write-Output "raylib $Version is already present under $dest"
  return
}

$name = "raylib-" + $Version + "_" + $asset
$url = "https://github.com/raysan5/raylib/releases/download/$Version/$name"
$tmp = Join-Path ([IO.Path]::GetTempPath()) ("raylib-fai-fetch-" + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force $tmp | Out-Null
try {
  Write-Output "downloading $url"
  $ProgressPreference = 'SilentlyContinue'
  $archive = Join-Path $tmp $asset
  Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $archive -TimeoutSec 300
  $hash = (Get-FileHash $archive -Algorithm SHA256).Hash
  if ($checksums.ContainsKey($name)) {
    if ($hash -ne $checksums[$name]) { throw "checksum mismatch for ${name}: expected $($checksums[$name]), got $hash" }
  } else {
    Write-Warning "no pinned checksum for $name; its SHA-256 is $hash"
  }
  if ($asset.EndsWith('.zip')) {
    Expand-Archive -Path $archive -DestinationPath (Join-Path $tmp 'x') -Force
  } else {
    & tar -xzf $archive -C $tmp
    if ($LASTEXITCODE -ne 0) { throw "tar failed with exit code $LASTEXITCODE" }
    Move-Item $archive (Join-Path $tmp 'asset.bin')
  }
  $x = Join-Path $tmp 'x'
  if (-not (Test-Path $x)) { New-Item -ItemType Directory -Force $x | Out-Null; Get-ChildItem $tmp -Exclude 'x','asset.bin' | Move-Item -Destination $x }
  $dirs = @(Get-ChildItem $x -Directory)
  $leaf = @(Get-ChildItem $x -File)
  $src = if ($dirs.Count -eq 1 -and $leaf.Count -eq 0) { $dirs[0].FullName } else { $x }
  if (-not (Test-Path (Join-Path $src 'include/raylib.h'))) { throw "the archive does not contain include/raylib.h" }
  if (Test-Path $dest) { Remove-Item -Recurse -Force $dest }
  New-Item -ItemType Directory -Force (Split-Path $dest -Parent) | Out-Null
  Move-Item -Path $src -Destination $dest
  Set-Content -Path $stamp -Value $Version
  Write-Output "raylib $Version installed under $dest"
} finally {
  Remove-Item -Recurse -Force $tmp -ErrorAction SilentlyContinue
}