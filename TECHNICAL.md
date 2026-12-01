# xiwide: how it works

`src/xiwide.c`. The game's perspective projections do not always match the viewport they draw into. Measured
from captures on a 2560x1440 (16:9) screen: the character creator's scene (about 1040 draws) is projected for 4:3
(m22/m11 = 1.333, so everything is drawn a third too wide), and the world for 1.686 (about 5% too wide). The
character select screen's scene is built by the same camera as the world (1.686); with xiwide on it is 1.778 there,
its shadow pass keeps its square projection, and no texture matrix carries a projection.

- **What changes:** `SetTransform` of a perspective projection (`_34` not 0, `_44` 0; the game's 2D uses an
  orthographic one, left alone) has m11 set to m22 x height / width of the current viewport. m22, the vertical field
  of view, is kept, so the picture keeps its height. A projection already within 0.1% of that is passed as it is.
- **Which targets:** only while the render target has the screen's shape and a depth buffer is bound. That is
  the back buffer, and the surface the game draws the world into (2560x1440 with depth) and then copies to the screen.
  The characters' shadows are drawn into a target the screen's size too, but with no depth buffer, and with a square
  projection (m11 = m22 = 10.15) whose stretch the shadows' sampling undoes: they are left alone. A survey of the saved captures found the world
  (m22/m11 = 1.686 on a 16:9 viewport, at 2560x1440 and 3840x2160 alike) and the character creator (1.333) wrong, and
  the shadow pass and the 2D right as they are.
- **When the viewport changes:** `SetViewport` and `SetRenderTarget` (which sets the viewport to the whole target)
  are hooked, and the projection is set again when the new shape changes what it should be. `Reset` reads the back
  buffer's shape again.
- **What the game reads back:** `GetTransform` returns the game's own projection while the device holds the
  corrected one.
- **Off** sets the game's own projection back, and takes the hooks out of their chains.
- **At the source:** the game keeps its own copy of the projection and places some things by it (the lamps'
  and lanterns' glow is drawn as 2D sprites where the game projects each lamp), so correcting only the copy sent to the
  device left the glow about 5% further out than its lamp. The game's perspective builder is D3DX's right-handed
  PerspectiveFov, linked into FFXiMain.dll (`__stdcall`: out, fovy, aspect, zn, zf; found by its bytes, `_34 = -1`
  telling it from the left-handed one). The camera builds with it from fields of its own (aspect = 1 / (+0x2e8 x
  +0x2f0)) and keeps the result at +0x154. Its 6 calls are pointed at xiwide's, which passes the screen's aspect
  (the back buffer's) instead, except an aspect of 1: the shadows' square projection (fovy pi/16, m22 = 10.15). Off
  points them back. The device-side correction above stays for anything built another way. The device test finds the
  builder in the game image, checks its 6 calls point at xiwide's, builds the world's 1.686 (made the screen's shape)
  and the shadows' 1 (left square), and checks off puts the calls back.
- **Placement:** the hooks go in with `xi_chain_place` (`src/xi_chain.c`, the suite's shared copy), as xihdui's do: under hooks that say they must be
  first (`xi_chain_first`), and never where xiwide's hook is in the chain already.
- **On Windower, on the render thread:** Windower runs its addons' Lua on a thread of its own while the game draws,
  and the device is not made for two threads. So the Windower module (`src/windower/lua_module.c`) makes on and off
  at the next `Present`, on the thread that draws, while the Lua waits. A `Present` hook of its own goes on top for
  the call and comes off after it. When another hook went over it meanwhile, it is left in, passing through, and never
  put in twice. With no frame in 300 ms the switch is made on the Lua thread: then nothing is drawing (Windower holds
  the game while it loads or unloads an addon).
- **On Ashita, on the render thread too:** Ashita runs an addon's load, unload and commands on the thread the command
  came on, not the one drawing (2026-11-30: thread 42716 against 35420); only `d3d_present` comes on the drawing
  thread. So `addon/xiwide.lua` turns on at the first `d3d_present` after loading and queues a command for the next
  one. Waiting for the frame, as on Windower, could hold forever (the waiting thread holds the addon's Lua, which
  Ashita's Present runs before the device's), so the unload is handed to the DLL (`xiwide_later`): it stays loaded
  (pinned once on), puts a `Present` hook of its own on the device and turns off there at the next frame, then takes
  the hook out (left in, passing through, under another's; never put in twice). A load settles a waiting off at its
  first frame (`xiwide_settle`), this DLL's and any other `xiwide-*.dll`'s (a reload to another version).

The game decides what to draw by its own field of view. With a wider view across (the creator: about a third wider),
things just past the edges it drew for can be missing at the sides.

The device test sets a square perspective projection on a 320x240 (4:3) device and checks: the device holds
m11 = m22 x 240 / 320, the rest as set; `GetTransform` returns the original; an orthographic projection is left as
it is; a square viewport and back set the projection again; off restores the original and takes the hooks out; and
on and off again. It runs on Windows' d3d8 and on the game's DXVK (when the game folder has its `d3d8.dll` and
`d3d9.dll`).

## The camera's own aspect value (0.2.0)

The camera builds its aspect from two fields of its own, 1 / (+0x2e8 x +0x2f0), and the game may read them elsewhere
(what is at the edges of the view). So +0x2f0 is set to 1 / (+0x2e8 x the screen's aspect) on each perspective
projection the game sets. The camera is found by the game's code that reads its global before building the
projection (`a1 ? ? ? ? 83 ec 0c 8b 15 ? ? ? ? d9 80 e0 02 00 00 8b 88 dc 02 00 00`). A value the game sets again (a
zone change) is kept as the game's, and put back when xiwide is turned off. Ashita's `aspect` addon writes the same
field each frame from the window size in the boot configuration, with a factor that left the world at 1.686 on a
1.778 screen: not needed with xiwide.

## Talking with xihdui (0.2.0)

xihdui reshapes some things itself in its HD drawing (its title screen's pictures, its letters). The two DLLs ask
each other by exports, no file or setting between them:

- xiwide exports `float xw_aspect(void)` (the screen shape it projects for, width / height; 0 when off) and
  `int xw_shapes(const char* what)` (1 for what it reshapes now: `"3d"`).
- xihdui exports `int xh_shapes(const char* what)`: 1 for what it reshapes itself (`"title"`, `"glyphs"`). xiwide
  reshapes only the 3D picture, never those, so it does not ask (until 0.3.2 it had the lookup, never used).

## Build and test

- `bash build.sh` (in WSL, with mingw-w64's `i686-w64-mingw32-gcc`) builds `build/xiwide-<version>.dll` and the
  test, unpacks the installed `FFXiMain.dll` (`tools/unpack.py`: its code is LZSS-packed in the file) and runs the
  test on Windows' Direct3D 8 and on the game's DXVK. `local.env` (not committed) says where the game is
  (`XIWIDE_GAME`, a WSL path) and Ashita (`XIWIDE_ASHITA`). Without the game the build fails, so it never passes
  untested: `XIREFINED_CI=1` skips the device test on purpose (GitHub's runner sets it), and `--no-test` only builds.
- `.\install.ps1` builds, tests and copies the addon into Ashita's `addons\xiwide`.
- `bash tools/release.sh` (in WSL) runs the Lua tests and `build.sh`, then packs `build/release/xiwide-<version>.zip`
  (Ashita's) and `xiwide-<version>-windower.zip` (the files `windower/MANIFEST` lists), each with the docs; it stops
  if the two entries' versions differ, the version is a build (below), CHANGELOG.md has no section for it, or lines
  are left under `## Unreleased`, and, like `build.sh`, without the game unless `XIREFINED_CI=1` is set. The DLLs are
  built without a link time stamp, so the same source gives the same bytes. Nothing is published.
- The test maps the game's code at its own address (0x10000000), so the game's own perspective builder runs in it.

## Releases

Changes land on main one at a time, each tested; players get them in releases, made now and then, so an update notice
means something worth installing.

- **A release** has three numbers: 0.4.0. Only `tools/cut.py` sets one.
- **A build between releases** is the last release and one more number, which each change that lands raises:
  0.3.4.1, 0.3.4.2. It is set in `addon/xiwide.lua` and `windower/xiwide/xiwide.lua`. The DLLs are named by it
  (`xiwide-0.3.4.1.dll`), so every build has its own file name; both loaders' entries remove older ones at load,
  whatever their number of parts. Versions sort as numbers (0.3.4 < 0.3.4.1 < 0.3.5), and the update check compares
  them so.
- **Each change** adds its lines at the end of `## Unreleased`, at the top of `CHANGELOG.md`: what it does for a
  player, or `- For contributors:` for what only contributors see.

Making one: `py -3 tools/cut.py [--minor | --major | --version X] [--dry-run]`. It stops if the tree has changes or
`## Unreleased` is empty; picks the release (0.3.4.x gives 0.3.5; `--minor` 0.4.0; `--major` 1.0.0); renames
`## Unreleased` to `## 0.4.0 (<date>)`; sets the version in both entries; runs the Lua tests and `build.sh` in WSL
(and puts every file back if one fails); commits `0.4.0: release` and tags `v0.4.0` (annotated). It pushes nothing.
(`bash tools/release.sh` in a fresh clone at the tag packs the zips, to look at them locally; without the game set
up, run it as `XIREFINED_CI=1 bash tools/release.sh`.)

Pushing the tag makes the GitHub release: `git push origin v0.4.0`, the tag on its own (GitHub starts no workflow when
more than three tags are pushed at once). The tag runs `.github/workflows/release.yml` (the same file in every
xirefined repo) on GitHub's Ubuntu runner: it runs `tools/release.sh`, checks every zip is that version's, writes
`SHA256SUMS.txt`, and creates the release "xiwide 0.4.0", its notes the `## 0.4.0 (<date>)` section of `CHANGELOG.md`
and the SHA-256s, with the zips and `SHA256SUMS.txt` attached. It is marked a pre-release while the workflow's
`PRERELEASE` is `'true'`. Pushing the tag is the maintainer's.

## The hook chain

xiwide's hooks follow the suite's protocol (`src/xi_chain.c` and `src/xi_find.h`, xihdui's master copies synced by its `tools/suite.py`; the contract is xihdui's `docs/PROTOCOL.md`): each DLL answers
`xi_chain_next` and `xi_chain_relink` for its hooks, so any of them can leave a chain it is not on top of. xiwide goes
in under hooks that say `xi_chain_first`, and never where its hook is in the chain already.
