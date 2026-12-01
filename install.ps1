# Builds and tests xiwide (build.sh, through WSL), then copies the addon and its DLL into Ashita's addons\xiwide.
# The version is this checkout's build (tools\xiver.py build: the release, or between releases the release and a fourth
# number from git, 0.4.0.3): it names the DLLs and is written into the copies installed, never committed.
# Load or reload it in game afterwards: /addon reload xiwide (Windower: //lua reload xiwide)
#   .\install.ps1 [-Ashita <ashita folder>] [-Windower <Windower folder>] [-SkipBuild] [-AshitaOnly]
# -Windower installs Windower's copy as well, never instead. With XIWIDE_WINDOWER set (local.env), a plain run does
# both; -AshitaOnly for Ashita's alone. Both loaders come from one run, with one build and one version: the version
# comes from git, and two runs with a commit in between name the second's files with another (ximap's, 2026-12-01).
# The folders default to XIWIDE_ASHITA and XIWIDE_WINDOWER, from the environment or local.env (not committed).
param([string]$Ashita = '', [string]$Windower = '', [switch]$SkipBuild, [switch]$AshitaOnly)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$local = Join-Path $here 'local.env'
if (Test-Path $local) {   # (KEY=value lines; the environment wins)
    foreach ($m in (Select-String -Path $local -Pattern '^(XIWIDE_[A-Z_]+)=(.+)$')) {
        $k = $m.Matches[0].Groups[1].Value
        if (-not [Environment]::GetEnvironmentVariable($k)) { Set-Item "env:$k" $m.Matches[0].Groups[2].Value.Trim() }
    }
}
if (-not $Ashita) { $Ashita = $env:XIWIDE_ASHITA }
if (-not $Ashita) { throw 'no Ashita folder: pass -Ashita <folder>, or set XIWIDE_ASHITA (in local.env or the environment)' }
if ($AshitaOnly -and $Windower) { throw '-AshitaOnly and -Windower: pick one' }
if (-not $Windower -and -not $AshitaOnly -and $env:XIWIDE_WINDOWER) { $Windower = $env:XIWIDE_WINDOWER }
$lua = Join-Path $here 'addon\xiwide.lua'
$xiver = Join-Path $here 'tools\xiver.py'
$ver = "$(python -I $xiver build)".Trim()   # (once: every file this run installs is named and stamped with it)
if ($LASTEXITCODE -or -not $ver) { throw 'tools\xiver.py build failed' }
if (-not $SkipBuild) {
    $wsl = '/mnt/' + $here.Substring(0, 1).ToLower() + ($here.Substring(2) -replace '\\', '/')
    wsl.exe bash "$wsl/build.sh" $ver
    if ($LASTEXITCODE -ne 0) { throw 'build or tests failed: nothing installed' }
}
$dll = Join-Path $here "build\xiwide-$ver.dll"
$wdll = Join-Path $here "build\xiwide-$ver-windower.dll"
# (both DLLs there before anything is copied: never one loader on this build and the other on an older one)
if (-not (Test-Path $dll)) { throw "no $dll (build first): nothing installed" }
if ($Windower -and -not (Test-Path $wdll)) { throw "no $wdll (build first): nothing installed" }
$dest = Join-Path $Ashita 'addons\xiwide'
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item $lua, (Join-Path $here 'addon\xiupdate.lua'), (Join-Path $here 'addon\xireport.lua'), $dll $dest
python -I $xiver stamp $ver (Join-Path $dest 'xiwide.lua')   # (the copy's version: this build's, as the DLL's name)
if ($LASTEXITCODE) { throw 'tools\xiver.py stamp failed' }
"installed xiwide $ver in $dest"
if ($Windower) {   # (Windower 4: its front file and the Lua-module DLL, in Windower\addons\xiwide)
    $wdest = Join-Path $Windower 'addons\xiwide'
    New-Item -ItemType Directory -Force $wdest | Out-Null
    Copy-Item (Join-Path $here 'windower\xiwide\xiwide.lua'), $wdll $wdest
    python -I $xiver stamp $ver (Join-Path $wdest 'xiwide.lua')
    if ($LASTEXITCODE) { throw 'tools\xiver.py stamp failed' }
    "installed xiwide $ver for Windower in $wdest"
}
