# xiwide: how it works

The game's perspective projections do not always match the viewport they draw into. Measured from captures on a 2560x1440 (16:9) screen: the character creator's scene (about 1040 draws) is projected for 4:3 (m22/m11 = 1.333, so everything is drawn a third too wide), and the world for 1.686 (about 5% too wide). The character select screen's scene is built by the same camera as the world (1.686); with xiwide on it is 1.778 there, its shadow pass keeps its square projection, and no texture matrix carries a projection.

The measurements above are on 16:9 screens (2560x1440 and 3840x2160), with the world drawn into a surface of the screen's shape. 4:3 (1920x1440) and 21:9 (3440x1440) were checked in game too, in a window, on both loaders, with DXVK: the game asked for the screen's shape on Ashita (1.333 and 2.389), and Windower's Config asked for 1.264 and 2.265, which xiwide rebuilt to 1.333 and 2.389; characters came out round. 16:10, 32:9, full screen at those shapes, the game's own Direct3D 8 at them, and a background resolution of another shape than the window (a square one, or twice the window) are untested: whether the device-side correction then applies (it does only for targets of the screen's shape), whether it and the builder's ever both correct one projection, and whether the game's culling follows the wider view are open. The device test runs on a 320x240 (4:3) device with stand-in matrices, not the game's scenes.

## Map

### Contents

- [How it works](#how-it-works) says what xiwide changes, at the game's builder and at the device, and on which thread.
- [The camera's own aspect value](#the-cameras-own-aspect-value) explains the camera field xiwide sets to match the screen.
- [xihdui and other addons](#xihdui-and-other-addons): why xiwide and xihdui need not talk, and the exports that say what xiwide does.
- [Build and test](#build-and-test) gives the commands that build, test, install and pack it.
- [Releases](#releases) explains versions, change files and how a release is made on GitHub.
- [The hook chain](#the-hook-chain) says how xiwide's hooks share the device with the suite's other DLLs.

### Codemap

| Path | What lives there |
|---|---|
| `src/xiwide.c` | The fix itself. It points the game's perspective builder at xiwide's, sets the camera's field, hooks the device, turns off at the next frame after Ashita's unload, and exports `xw_aspect` and `xw_shapes` (what it does, for other addons; none calls them today). |
| `src/windower/lua_module.c`, `src/windower/luacore.def` | Windower's build of the same code, as a Lua C module that runs on and off at the next `Present`. Built only into `xiwide-<version>-windower.dll`. |
| `src/xi_chain.c`, `src/xi_find.h`, `src/render_call.h` | The suite's hook chain, pattern search, and calls made on the thread that draws (xihdui's copies). |
| `addon/xiwide.lua` | Ashita's entry. It loads the DLL, keeps on or off in `xiwide.cfg`, turns on at the first frame and queues commands for the next. |
| `addon/xiupdate.lua`, `addon/xireport.lua` | The suite's update check and bug report. |
| `windower/xiwide/xiwide.lua`, `windower/MANIFEST` | Windower's entry, and the list of files in Windower's zip. |
| `tests/test.c` | The device test, with the game's code mapped at its own address. It runs on Windows' Direct3D 8 and on the game's DXVK. |
| `tests/test_render_call.c` | The suite's test of `render_call.h` on a vtable of its own (xihdui's copy): no loop under another hook, a call with no frame never made, a call taken as its time ran out waited for. `build.sh` runs it on Windows. |
| `tests/run.sh`, `tests/lua51_check.lua`, `tests/test_xireport.lua`, `tests/test_status.lua` | The Lua checks. Every file loads, Windower's files are plain Lua 5.1, the bug report does what its test says, and the messages are short on both loaders: one line at load, `/xw` and `//xw` at most 6 lines starting with the build running and when it loaded, the projection counts and the screen's shape in `status all`, help one line, the author xirefined (and `//xw report` writes the build and the status to `report.txt`). |
| `tools/unpack.py` | Unpacks `FFXiMain.dll`'s LZSS-packed code for the device test. |
| `build.sh` | Builds both DLLs and the test, and runs the test against the game's code. |
| `install.ps1` | Builds, tests and copies the addon into Ashita (and Windower, with `-Windower` or `XIWIDE_WINDOWER`), stamped with this checkout's build. |
| `tools/ci.sh` | The checks that need no game. GitHub runs them on every push and pull request. |
| `tools/release.sh` | Packs a release's two zips into `build/release/`. |
| `tools/xiver.py`, `tools/test_xiver.py` | The version and changelog tool, and its test. |
| `changes/` | One file per change waiting for the next release. `changes/README.md` says how to write one. |
| `.github/workflows/` | `checks.yml` runs on every push and pull request; `prepare-release.yml` and `release.yml` make a release. |

### Invariants

- **Invariant:** the Lua never touches the device, and on and off (`xiwide()` in `src/xiwide.c`) run only on the thread that draws. On Ashita, `addon/xiwide.lua` calls them in `d3d_present`, and hands the unload's off to a `Present` hook of the DLL's own (`xiwide_later`). On Windower, `src/windower/lua_module.c` posts them to the next `Present` (`xiwide_switch`) and the Lua never waits for them, and the unload's off is made at the next frame (`xiwide_later`), as on Ashita. The one exception is an off asked with no device at all.
- **Invariant:** the game's code is found by its bytes, never by an address. The builder and the camera's global come from patterns (`kPersp`, `kCamera`) through `xi_find`, which takes one only when it is in the game's code exactly once. The builder's calls are found by scanning the code for calls to it. If the builder is not found, its calls are left alone and the correction at the device still works.
- **Invariant:** the 2D and the shadows are never reshaped. An orthographic projection passes as it is. The device correction applies only while the target has the screen's shape and a depth buffer. The builder keeps an aspect of 1.
- **Invariant:** off puts back only what is still xiwide's. The builder's calls get their saved targets back. The camera's field and the device's projection go back only while they still hold what xiwide set, so a value the game set since is kept.
- **Invariant:** each build's DLL has a name of its own (`xiwide-<version>.dll`, `xiwide-<version>-windower.dll`). Each entry loads only its own version's DLL, and deletes other versions' at load.
- **Invariant:** the suite's shared files are changed only in xihdui, whose `tools/suite.py` copies them here. They are `src/xi_chain.c`, `src/xi_find.h`, `src/render_call.h`, `tests/test_render_call.c`, `addon/xiupdate.lua`, `addon/xireport.lua`, `tests/lua51_check.lua`, `tests/test_xireport.lua`, `tools/xiver.py`, `tools/test_xiver.py`, `docs/ai.md` and the three workflows.

## How it works

- **What changes:** `SetTransform` of a perspective projection (`_34` not 0, `_44` 0; the game's 2D uses an orthographic one, left alone) has m11 set to m22 x height / width of the current viewport. m22, the vertical field of view, is kept, so the picture keeps its height. A projection already within 0.1% of that is passed as it is.
- **Which targets:** only while the render target has the screen's shape and a depth buffer is bound. That is the back buffer, and the surface the game draws the world into (2560x1440 with depth) and then copies to the screen. The characters' shadows are drawn into a target the screen's size too, but with no depth buffer, and with a square projection (m11 = m22 = 10.15) whose stretch the shadows' sampling undoes: they are left alone. A survey of the saved captures found the world (m22/m11 = 1.686 on a 16:9 viewport, at 2560x1440 and 3840x2160 alike) and the character creator (1.333) wrong, and the shadow pass and the 2D right as they are.
- **When the viewport changes:** `SetViewport` and `SetRenderTarget` (which sets the viewport to the whole target) are hooked, and the projection is set again when the new shape changes what it should be. `Reset` reads the back buffer's shape again.
- **What the game reads back:** `GetTransform` returns the game's own projection while the device holds the corrected one.
- **Off** sets the game's own projection back, and takes the hooks out of their chains.
- **At the source:** the game keeps its own copy of the projection and places some things by it (the lamps' and lanterns' glow is drawn as 2D sprites where the game projects each lamp), so correcting only the copy sent to the device left the glow about 5% further out than its lamp. The game's perspective builder is D3DX's right-handed PerspectiveFov, linked into FFXiMain.dll (`__stdcall`: out, fovy, aspect, zn, zf; found by its bytes, `_34 = -1` telling it from the left-handed one). The camera builds with it from fields of its own (aspect = 1 / (+0x2e8 x +0x2f0)) and keeps the result at +0x154. Its 6 calls are pointed at xiwide's, which passes the screen's aspect (the back buffer's) instead, except an aspect of 1: the shadows' square projection (fovy pi/16, m22 = 10.15). Off points them back. The device-side correction above stays for anything built another way. The device test finds the builder in the game image, checks its 6 calls point at xiwide's, builds the world's 1.686 (made the screen's shape) and the shadows' 1 (left square), and checks off puts the calls back.
- **Placement:** the hooks go in with `xi_chain_place` (`src/xi_chain.c`, the suite's shared copy), as xihdui's do: under hooks that say they must be first (`xi_chain_first`), and never where xiwide's hook is in the chain already.
- **On Windower, on the render thread:** Windower runs its addons' Lua on a thread of its own while the game draws, and the device is not made for two threads. So the Windower module (`src/windower/lua_module.c`) makes on and off at the next `Present`, on the thread that draws (`xiwide_switch`: `render_post` of `src/render_call.h`, the suite's shared copy). A `Present` hook of its own goes on top for the call and comes off after it. When another hook went over it meanwhile, it is left in, passing through, and never put in twice. A switch is never made on the Lua thread, and the Lua never waits for it: Windower's render thread may be waiting, in Windower's own hook, for that thread to take an event, and a wait held both until it ran out (frames of exactly 5 s at zone changes, 2026-12-01). `on()` answers -1 until the switch is made, and `windower/xiwide/xiwide.lua` asks again at each frame, saying a command's reply once it is. The unload hands off to the DLL (`xiwide_later`), as on Ashita: Windower may hold the game while it unloads an addon; a switch posted before it is not made, even one posted just after loading. A switch on settles a waiting off first (`xiwide_settle`, below), as Ashita's first frame does.
- **On Ashita, on the render thread too:** Ashita runs an addon's load, unload and commands on the thread the command came on, not the one drawing (2026-11-30: thread 42716 against 35420); only `d3d_present` comes on the drawing thread. So `addon/xiwide.lua` turns on at the first `d3d_present` after loading and queues a command for the next one. Waiting for the frame, as on Windower, could hold forever (the waiting thread holds the addon's Lua, which Ashita's Present runs before the device's), so the unload is handed to the DLL (`xiwide_later`, `render_later` of `src/render_call.h`): it stays loaded (pinned once on), puts a `Present` hook of its own on the device and turns off there at the next frame, then takes the hook out (left in, passing through, under another's; never put in twice). Should that hand-off fail, off is not made at all rather than beside the game's drawing. A load settles a waiting off at its first frame (`xiwide_settle`), this DLL's and any other `xiwide-*.dll`'s (a reload to another version).

The game decides what to draw by its own field of view. With a wider view across (the creator: about a third wider), things just past the edges it drew for can be missing at the sides.

The device test sets a square perspective projection on a 320x240 (4:3) device and checks: the device holds m11 = m22 x 240 / 320, the rest as set; `GetTransform` returns the original; an orthographic projection is left as it is; a square viewport and back set the projection again; off restores the original and takes the hooks out; and on and off again. It runs on Windows' d3d8 and on the game's DXVK (when the game folder has its `d3d8.dll` and `d3d9.dll`).

## The camera's own aspect value

The camera builds its aspect from two fields of its own, 1 / (+0x2e8 x +0x2f0), and the game may read them elsewhere (what is at the edges of the view). So +0x2f0 is set to 1 / (+0x2e8 x the screen's aspect) on each perspective projection the game sets. The camera is found by the game's code that reads its global before building the projection (`a1 ? ? ? ? 83 ec 0c 8b 15 ? ? ? ? d9 80 e0 02 00 00 8b 88 dc 02 00 00`). A value the game sets again (a zone change) is kept as the game's, and put back when xiwide is turned off. Ashita's `aspect` addon writes the same field each frame from the window size in the boot configuration, with a factor that left the world at 1.686 on a 1.778 screen: not needed with xiwide.

## xihdui and other addons

xiwide changes only perspective projections, never the 2D, so xihdui's HD interface (its title screen's pictures, its letters) is untouched without either asking the other. Nothing passes between them: no call, file or setting.

- xiwide exports `float xw_aspect(void)` (the screen shape it projects for, width / height; 0 when off) and `int xw_shapes(const char* what)` (1 for what it reshapes now: `"3d"`), for any addon that wants to know what it does. No addon calls them today, xihdui included; the device test checks them.
- xihdui exports `int xh_shapes(const char* what)`: 1 for what it reshapes itself (`"title"`, `"glyphs"`). xiwide reshapes only the 3D picture, never those, so it does not ask (until 0.3.2 it had the lookup, never used).

## Build and test

- `bash build.sh [--no-test] [version]` (in WSL, with mingw-w64's `i686-w64-mingw32-gcc`) builds `build/xiwide-<version>.dll`, `build/xiwide-<version>-windower.dll` and the tests (`test.exe`, `test_render_call.exe`), unpacks the installed `FFXiMain.dll` (`tools/unpack.py`: its code is LZSS-packed in the file) and runs the test on Windows' Direct3D 8 and on the game's DXVK. The version is the one given, else the repo's (a release's). `local.env` (not committed) says where the game is (`XIWIDE_GAME`, a WSL path), Ashita (`XIWIDE_ASHITA`) and Windower (`XIWIDE_WINDOWER`, for `install.ps1`). Without the game the build fails, so it never passes untested: `XIREFINED_CI=1` skips the device test on purpose (GitHub's runner sets it), and `--no-test` only builds.
- `bash tools/ci.sh` runs what needs no game: both DLLs compile, the Lua checks, the Python parses, nothing that must not be shared. GitHub runs it on every push and pull request (`.github/workflows/checks.yml`). The last check needs git: where git can't read the checkout (a worktree made on Windows, run from WSL) it says it skipped, and on GitHub that fails.
- `.\install.ps1` builds, tests and copies the addon into Ashita's `addons\xiwide` (`-Windower <folder>`: Windower's build into Windower's as well), as this checkout's build (`python tools\xiver.py build`, below): the DLLs are named with it and the installed entries stamped with it. With `XIWIDE_WINDOWER` (the Windower folder) in `local.env`, a plain `.\install.ps1` installs both; `-AshitaOnly` installs Ashita's alone. Install both loaders from one run, never two: the version comes from git, and a commit between two runs names the second's files with another. `/xw` and `//xw` then say the build running and when it loaded, so a reload can be checked.
- `bash tools/release.sh` (in WSL) runs the Lua tests and `build.sh`, then packs `build/release/xiwide-<version>.zip` (Ashita's) and `xiwide-<version>-windower.zip` (the files `windower/MANIFEST` lists), each with the docs. It packs only a release as made (`tools/xiver.py packable`: nothing waiting in `changes/`, the changelog's newest section this version's), and, like `build.sh`, not without the game unless `XIREFINED_CI=1` is set. The DLLs are built without a link time stamp, so the same source gives the same bytes. Nothing is published.
- The test maps the game's code at its own address (0x10000000), so the game's own perspective builder runs in it.

## Releases

Changes land on main one at a time, each tested; players get them in releases, made now and then, so an update notice means something worth installing.

- **The version in the repo is always a release's** (three numbers: 0.4.0): the last one, until the next is made. Only a release sets it in `addon/xiwide.lua` and `windower/xiwide/xiwide.lua`; no change and no pull request does.
- **A build between releases** is the last release and a fourth number: how many commits it has since that release, merged branches' too (0.4.0.3). It comes from git when you build (`python tools/xiver.py build`), never a commit: `install.ps1` names the DLLs with it (`xiwide-0.4.0.3.dll`) and writes it into the entries it installs, so every build has its own file name; both loaders' entries remove other versions' DLLs at load, whatever their number of parts. Versions sort as numbers (0.4.0 < 0.4.0.3 < 0.4.1), and the update check compares them so.
- **Each change** says what it does for a player in a file of its own, `changes/<name>.md` ([how](https://github.com/xirefined/xiwide/blob/main/changes/README.md)), or `- For contributors:` for what only contributors see. Nobody edits `CHANGELOG.md`. `python tools/xiver.py pending` lists what the next release would hold; `check` says the repo follows these rules.

Making one, on GitHub: **Actions, prepare release, Run workflow** on main: patch (0.4.0 to 0.4.1), minor (0.5.0), major (1.0.0), or an exact version; "dry run" makes and tests it without pushing anything. The workflow (`.github/workflows/prepare-release.yml`) gathers the change files into CHANGELOG.md as `## <version> (<date>)`, in the order they came onto main, and deletes them; sets the version in both entries (`tools/xiver.py release`); runs `tools/ci.sh` and `tools/release.sh` on that; commits `<version>: release`, tags `v<version>` and pushes both at once (nothing, if main moved on meanwhile: run it again). Then `.github/workflows/release.yml` packs the zips again from the tag on GitHub's Ubuntu runner, checks every zip is that version's, writes `SHA256SUMS.txt`, and creates the release "xiwide <version>", its notes that version's `CHANGELOG.md` section and the SHA-256s, with the zips and `SHA256SUMS.txt` attached, marked a pre-release while the workflow's `PRERELEASE` is `'true'`. Pull main afterwards: the release commit is GitHub's.

GitHub has no game, so the release skips the device test (`XIREFINED_CI`): build main with the game (`bash build.sh` or `install.ps1`) before releasing it. To look at a release's zips locally: `bash tools/release.sh` in a fresh clone at its tag (`XIREFINED_CI=1 bash tools/release.sh` without the game set up).

If main is protected so that GitHub Actions may not push to it: a repository secret `RELEASE_TOKEN` (a token that may), or let GitHub Actions bypass the rule. A release run that failed after the tag was pushed: Actions, **release**, Run workflow, with the tag (a tag already released is left as it is).

A fix for a released version that can't wait: a branch from its tag, the fix and its `changes/` file there, then `python tools/xiver.py release <version>`, a commit `<version>: release` and its tag `v<version>`, the tag pushed on its own (which runs `release.yml`); then the branch is merged back into main.

`tools/xiver.py`, `tools/test_xiver.py` and the three workflows are the same files in every xirefined repo, synced from xihdui by its `tools/suite.py`: change them there.

## The hook chain

xiwide's hooks follow the suite's protocol (`src/xi_chain.c` and `src/xi_find.h`, xihdui's master copies synced by its `tools/suite.py`; the contract is xihdui's `docs/PROTOCOL.md`): each DLL answers `xi_chain_next` and `xi_chain_relink` for its hooks, so any of them can leave a chain it is not on top of. xiwide goes in under hooks that say `xi_chain_first`, and never where its hook is in the chain already.
