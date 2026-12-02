#!/bin/bash
# What can be checked without the game, on Linux or in WSL (gcc-mingw-w64-i686, luajit, python3): both DLLs and the
# test compile, the Lua checks pass, the Python parses, and nothing that must not be shared was added.
# .github/workflows/checks.yml runs it on every push and pull request, and "prepare release" on the release it makes.
# The device test needs the game's code: bash build.sh on a PC with the game runs it.
#   bash tools/ci.sh
set -e
cd "$(dirname "$0")/.."
step() { echo "== $1"; }
step 'The DLLs compile'; bash build.sh --no-test
step 'Lua tests'; bash tests/run.sh
step 'Python parses'; python3 -m compileall -q tools tests
step 'The docs agree with the repo'; python3 -I tools/docscheck.py
step 'Nothing that must not be shared'
# (git can't read a worktree made on Windows from WSL: its .git names a Windows path. Then this check is skipped and
# says so, never passed unchecked; on GitHub, where it must run, that fails.)
skipped=''
if files=$(git ls-files 2>/dev/null); then
    bad=$(echo "$files" | grep -iE '\.(tex|bin|dat|dll|exe|npz|bmp|log|ttf|otf|ttc)$' || true)
    if [ -n "$bad" ]; then echo "$bad"; exit 1; fi
else
    echo "ci: SKIPPED: git can't read this checkout (a worktree made on Windows, run from WSL?): run it from a clone, or on GitHub"
    if [ -n "$GITHUB_ACTIONS" ]; then exit 1; fi
    skipped=' but one (above)'
fi
echo "ci: every check passed$skipped"
