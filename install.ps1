# Builds and tests xiwide (build.sh, through WSL), then copies the addon and its DLL into Ashita's addons\xiwide.
# The version is this checkout's build (tools\xiver.py build: the release, or between releases the release and a fourth
# number from git, 0.4.0.3): it names the DLLs and is written into the copies installed, never committed.
# Load or reload it in game afterwards: /addon reload xiwide
#   .\install.ps1 [-Ashita <ashita folder>] [-Windower <Windower folder>] [-SkipBuild]
# The Ashita folder defaults to XIWIDE_ASHITA, from the environment or local.env (not committed).
param([string]$Ashita = $env:XIWIDE_ASHITA, [string]$Windower = '', [switch]$SkipBuild)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$local = Join-Path $here 'local.env'
if (-not $Ashita -and (Test-Path $local)) {
    $m = Select-String -Path $local -Pattern '^XIWIDE_ASHITA=(.+)$'
    if ($m) { $Ashita = $m.Matches[0].Groups[1].Value.Trim() }
}
if (-not $Ashita) { throw 'no Ashita folder: pass -Ashita <folder>, or set XIWIDE_ASHITA (in local.env or the environment)' }
$lua = Join-Path $here 'addon\xiwide.lua'
$xiver = Join-Path $here 'tools\xiver.py'
$ver = "$(python -I $xiver build)".Trim()
if ($LASTEXITCODE -or -not $ver) { throw 'tools\xiver.py build failed' }
if (-not $SkipBuild) {
    $wsl = '/mnt/' + $here.Substring(0, 1).ToLower() + ($here.Substring(2) -replace '\\', '/')
    wsl.exe bash "$wsl/build.sh" $ver
    if ($LASTEXITCODE -ne 0) { throw 'build or tests failed: nothing installed' }
}
$dll = Join-Path $here "build\xiwide-$ver.dll"
if (-not (Test-Path $dll)) { throw "no $dll (build first)" }
$dest = Join-Path $Ashita 'addons\xiwide'
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item $lua, (Join-Path $here 'addon\xiupdate.lua'), (Join-Path $here 'addon\xireport.lua'), $dll $dest
python -I $xiver stamp $ver (Join-Path $dest 'xiwide.lua')   # (the copy's version: this build's, as the DLL's name)
if ($LASTEXITCODE) { throw 'tools\xiver.py stamp failed' }
"installed xiwide $ver in $dest"
if ($Windower) {   # (Windower 4: its front file and the Lua-module DLL, in Windower\addons\xiwide)
    $wdest = Join-Path $Windower 'addons\xiwide'
    New-Item -ItemType Directory -Force $wdest | Out-Null
    Copy-Item (Join-Path $here 'windower\xiwide\xiwide.lua'), (Join-Path $here "build\xiwide-$ver-windower.dll") $wdest
    python -I $xiver stamp $ver (Join-Path $wdest 'xiwide.lua')
    if ($LASTEXITCODE) { throw 'tools\xiver.py stamp failed' }
    "installed xiwide $ver for Windower in $wdest"
}
