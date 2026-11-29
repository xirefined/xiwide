# Builds and tests xiwide (build.sh, through WSL), then copies the addon and its DLL into Ashita's addons\xiwide.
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
$ver = (Select-String -Path $lua -Pattern "^addon.version\s*=\s*'([^']+)'").Matches[0].Groups[1].Value
if (-not $SkipBuild) {
    $wsl = '/mnt/' + $here.Substring(0, 1).ToLower() + ($here.Substring(2) -replace '\\', '/')
    wsl.exe bash "$wsl/build.sh"
    if ($LASTEXITCODE -ne 0) { throw 'build or tests failed: nothing installed' }
}
$dll = Join-Path $here "build\xiwide-$ver.dll"
if (-not (Test-Path $dll)) { throw "no $dll (build first)" }
$dest = Join-Path $Ashita 'addons\xiwide'
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item $lua, (Join-Path $here 'addon\xiupdate.lua'), (Join-Path $here 'addon\xireport.lua'), $dll $dest
"installed xiwide $ver in $dest"
if ($Windower) {   # (Windower 4: its front file and the Lua-module DLL, in Windower\addons\xiwide)
    $wdest = Join-Path $Windower 'addons\xiwide'
    New-Item -ItemType Directory -Force $wdest | Out-Null
    Copy-Item (Join-Path $here 'windower\xiwide\xiwide.lua'), (Join-Path $here "build\xiwide-$ver-windower.dll") $wdest
    "installed xiwide $ver for Windower in $wdest"
}
