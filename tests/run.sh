#!/bin/bash
# The Lua checks (Linux and WSL: needs luajit): every addon file loads, Ashita's and Windower's; the Windower files
# (windower/MANIFEST) use only plain Lua 5.1; the suite's bug report (xireport.lua) does what its test says; /xw and
# //xw start with the build running and when it loaded (test_status.lua).
cd "$(dirname "$0")/.."
fail=0
files=$(git ls-files 'addon/*.lua' 'windower/*.lua' 2>/dev/null)
[ -n "$files" ] || files=$(find addon windower -name '*.lua')   # (a copy git cannot read here: a worktree made on Windows)
for f in $files; do luajit -e "assert(loadfile([[$f]]))" || fail=1; done
cd tests && luajit lua51_check.lua && luajit test_xireport.lua && luajit test_status.lua || fail=1
exit $fail
