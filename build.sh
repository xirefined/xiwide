#!/bin/bash
# Builds build/xiwide-<version>.dll and xiwide-<version>-windower.dll (32-bit, for FFXI) and the tests, then runs the
# test against the game's code: the installed FFXiMain.dll unpacked (tools/unpack.py, again when the DLL is newer), on
# Windows' Direct3D 8 and on the game's DXVK (its d3d8.dll/d3d9.dll beside a copy of the test win the DLL search).
# The Lua checks are tests/run.sh: every addon file loads, the Windower files (windower/MANIFEST) are plain Lua 5.1,
# and the suite bug report's test.
#   bash build.sh [--no-test] [version]
# The version names the DLLs: the one given (install.ps1 gives this checkout's build, tools/xiver.py build: 0.4.0.3),
# else the one in the repo (addon/xiwide.lua's, a release's).
# Settings for this machine go in local.env (not committed):
#   XIWIDE_GAME=/path/to/FINAL FANTASY XI      the game: its FFXiMain.dll, and its d3d8.dll/d3d9.dll if DXVK
#   XIWIDE_ASHITA=C:\path\to\ashita            for install.ps1
#   XIWIDE_WINDOWER=C:\path\to\Windower        for install.ps1: both loaders from one run (-AshitaOnly: Ashita's alone)
set -e
here="$(cd "$(dirname "$0")" && pwd)"
if [ -f "$here/local.env" ]; then   # KEY=value lines, read as written (values may hold spaces)
    while IFS='=' read -r k v; do v="${v%$'\r'}"; case "$k" in XIWIDE_*) [ -z "${!k}" ] && export "$k=$v";; esac; done < "$here/local.env"
fi
notest=0; ver=
for a in "$@"; do case "$a" in --no-test) notest=1;; *) ver="$a";; esac; done
cver="$(sed -n "s/^addon.version *= *'\([^']*\)'.*/\1/p" "$here/addon/xiwide.lua")"
[ -n "$cver" ] || { echo "no addon.version in addon/xiwide.lua"; exit 1; }
wver="$(sed -n "s/^_addon.version *= *'\([^']*\)'.*/\1/p" "$here/windower/xiwide/xiwide.lua")"
[ "$wver" = "$cver" ] || { echo "windower/xiwide/xiwide.lua says $wver, addon/xiwide.lua $cver: make them the same"; exit 1; }
ver="${ver:-$cver}"
[[ "$ver" =~ ^[0-9]+(\.[0-9]+)+$ ]] || { echo "$ver is not a version"; exit 1; }
out="$here/build"
mkdir -p "$out"
cc=i686-w64-mingw32-gcc
dll="$out/xiwide-$ver.dll"
$cc -O2 -msse2 -mfpmath=sse -Wall -shared -static-libgcc -s -Wl,--no-insert-timestamp -o "$dll" "$here/src/xiwide.c" -Wl,--kill-at
# Windower 4's: the same code, as a Lua C module (src/windower/lua_module.c, with the device finder) calling Lua through
# Windower's LuaCore.dll, by an import library made from src/windower/luacore.def
wdll="$out/xiwide-$ver-windower.dll"
i686-w64-mingw32-dlltool -d "$here/src/windower/luacore.def" -l "$out/libluacore.a" -D LuaCore.dll
$cc -O2 -msse2 -mfpmath=sse -Wall -shared -static-libgcc -s -Wl,--no-insert-timestamp -o "$wdll" "$here/src/xiwide.c" "$here"/src/windower/*.c "$out/libluacore.a" -Wl,--kill-at
$cc -O2 -Wall -o "$out/test.exe" "$here/tests/test.c" -lm
# the suite's render-thread calls (src/render_call.h) on a vtable of their own: no game, no device
$cc -O1 -Wall -I"$here/src" -o "$out/test_render_call.exe" "$here/tests/test_render_call.c"
echo "built build/xiwide-$ver.dll and xiwide-$ver-windower.dll"
[ $notest = 1 ] && exit 0
win() { if command -v wslpath >/dev/null; then wslpath -w "$1"; else echo "$1"; fi; }   # test.exe is a Windows program
bad=0
if command -v wslpath >/dev/null || [ "$OS" = Windows_NT ]; then   # (a Windows program: WSL or Windows runs it)
    "$out/test_render_call.exe" > "$out/test_render_call.log" 2>&1 || bad=1
    grep -E "FAIL|all passed" "$out/test_render_call.log" || true
else
    echo "not on Windows: the render call test skipped"
fi
game="$XIWIDE_GAME"
img="$out/game/FFXiMain.unpacked.bin"
if [ -n "$game" ] && [ -f "$game/FFXiMain.dll" ]; then
    if [ ! -f "$img" ] || [ "$game/FFXiMain.dll" -nt "$img" ]; then mkdir -p "$out/game"; python3 -I "$here/tools/unpack.py" "$game/FFXiMain.dll" "$img"; fi
    "$out/test.exe" "$(win "$img")" "$(win "$dll")" > "$out/test.log" 2>&1 || true
    grep -E "FAIL|failed|d3d8:" "$out/test.log" || true
    grep -q "^0 failed" "$out/test.log" || bad=1
    if [ -f "$game/d3d8.dll" ] && [ -f "$game/d3d9.dll" ]; then
        mkdir -p "$out/dxvk"
        cp "$game/d3d8.dll" "$game/d3d9.dll" "$out/test.exe" "$dll" "$out/dxvk/"
        DXVK_LOG_LEVEL=none WSLENV=DXVK_LOG_LEVEL "$out/dxvk/test.exe" "$(win "$img")" "$(win "$out/dxvk/xiwide-$ver.dll")" > "$out/test_dxvk.log" 2>&1 || true
        grep -E "FAIL|failed" "$out/test_dxvk.log" | sed 's/^/DXVK: /' || true
        grep -q "^0 failed" "$out/test_dxvk.log" || bad=1
    else
        echo "no DXVK d3d8.dll/d3d9.dll in XIWIDE_GAME: the DXVK run skipped"
    fi
elif [ -n "$XIREFINED_CI" ]; then
    # (on GitHub's runner, for a release: there is no game there; the maintainer's builds, with the game, run it)
    echo "XIREFINED_CI: no game here, the device test skipped (it needs the game)"
else
    echo "no game (XIWIDE_GAME in local.env): the device test skipped"; bad=1
fi
if command -v luajit >/dev/null; then
    bash "$here/tests/run.sh" || bad=1   # (every Lua file loads; Windower's are plain Lua 5.1; the bug report's test)
else
    echo "no luajit: the Lua checks skipped"
fi
[ $bad = 0 ] || { echo "tests FAILED"; exit 1; }
echo "all tests passed"
