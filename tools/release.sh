#!/bin/bash
# Checks the Lua and runs the tests (tests/run.sh), builds both DLLs and runs their test against the game's code
# (build.sh: MinGW, in WSL), then packs two zips for a GitHub release, in build/release/:
#   xiwide-<version>.zip           Ashita v4's: addons/xiwide/ xiwide.lua, xiupdate.lua, xireport.lua, xiwide-<version>.dll
#   xiwide-<version>-windower.zip  Windower 4's: addons/xiwide/ the files windower/MANIFEST lists (its DLL among them)
# each with LICENSE, README.md, TECHNICAL.md, CHANGELOG.md (every relative link in them to a file in the zip, or the
# packing stops). Extracted into an Ashita v4 folder or a Windower folder, each lands in addons\xiwide. Publishes
# nothing.
#   bash tools/release.sh            (in WSL, as build.sh is)
set -e
root="$(cd "$(dirname "$0")/.." && pwd)"
ver="$(sed -n "s/^addon.version *= *'\([^']*\)'.*/\1/p" "$root/addon/xiwide.lua")"
[ -n "$ver" ] || { echo "no addon.version in addon/xiwide.lua"; exit 1; }
wver="$(sed -n "s/^_addon.version *= *'\([^']*\)'.*/\1/p" "$root/windower/xiwide/xiwide.lua")"
[ "$ver" = "$wver" ] || { echo "the versions differ: Ashita's $ver, Windower's $wver"; exit 1; }
[[ "$ver" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "$ver is a build, not a release: make one with py -3 tools/cut.py"; exit 1; }
grep -q "^## $ver " "$root/CHANGELOG.md" || { echo "CHANGELOG.md has no section for $ver"; exit 1; }
if awk '/^## Unreleased/{u=1; next} /^## /{u=0} u && NF' "$root/CHANGELOG.md" | grep -q .; then
    echo "CHANGELOG.md has lines under ## Unreleased: release them first (py -3 tools/cut.py)"; exit 1
fi
(cd "$root" && bash tests/run.sh) || { echo "the Lua tests failed (tests/run.sh)"; exit 1; }
(cd "$root" && bash build.sh) || { echo "the build or its test failed (build.sh)"; exit 1; }
mkdir -p "$root/build/release"
python3 - "$root" "$ver" <<'EOF'
import os, re, sys, zipfile
root, ver = sys.argv[1:]
docs = [('LICENSE', 'LICENSE'), ('README.md', 'README.md'), ('TECHNICAL.md', 'TECHNICAL.md'), ('CHANGELOG.md', 'CHANGELOG.md')]
ashita = [('addon/xiwide.lua', 'xiwide.lua'), ('addon/xiupdate.lua', 'xiupdate.lua'), ('addon/xireport.lua', 'xireport.lua'),
          (f'build/xiwide-{ver}.dll', f'xiwide-{ver}.dll')]
windower = []
for line in open(os.path.join(root, 'windower', 'MANIFEST'), encoding='utf-8'):
    p = line.strip().replace('{ver}', ver)
    if p: windower.append((p, p.rsplit('/', 1)[-1]))
for name, own in ((f'xiwide-{ver}.zip', ashita), (f'xiwide-{ver}-windower.zip', windower)):
    files = own + docs
    for src, _ in files:
        if not os.path.exists(os.path.join(root, src)): sys.exit(f'{name}: {src} is missing')
    names = {n for _, n in files}
    for src, n in docs:   # (every relative link in the packed Markdown to a packed file)
        if not n.endswith('.md'): continue
        for link in re.findall(r'\]\(([^)#\s]+)', open(os.path.join(root, src), encoding='utf-8').read()):
            if re.match(r'[a-z]+:', link): continue
            if os.path.normpath(link).replace(os.sep, '/') not in names: sys.exit(f'{name}: {n} links {link}, which is not in the zip')
    with zipfile.ZipFile(os.path.join(root, 'build', 'release', name), 'w', zipfile.ZIP_DEFLATED) as z:
        for src, n in files:
            z.write(os.path.join(root, src), 'addons/xiwide/' + n)
    print(f'{name}: {len(files)} files')
EOF
echo "packed build/release/xiwide-$ver.zip and xiwide-$ver-windower.zip"
