# xiwide: guide for AI coding assistants

The guide for people is [CONTRIBUTING.md](CONTRIBUTING.md).

## What it is

An [Ashita v4](https://www.ashitaxi.com/) and [Windower 4](https://www.windower.net/) addon for FINAL FANTASY XI: the 3D
picture in the shape of the screen. It points the game's perspective builder at its own, which passes the screen's shape,
sets the camera's own aspect value to match, and corrects any perspective projection still made for another shape as it
reaches the graphics card. A Lua addon loads a 32-bit DLL. **No game file is changed.** Details: [TECHNICAL.md](TECHNICAL.md).
One of a suite of seven that work alone or together: xihdui, ximap, xirange, xiperf, xiwide, imguiscale, xikeys.

| Folder | Contents |
|---|---|
| `addon/` | Ashita's addon: `xiwide.lua` (the DLL through ffi, the commands, `xiwide.cfg`); `xireport.lua` and `xiupdate.lua`, the suite's shared bug report and update check |
| `windower/` | Windower 4's entry (`xiwide/xiwide.lua`, plain Lua 5.1, the DLL as a Lua module) and `MANIFEST`, the files its zip takes |
| `src/` | `xiwide.c` the fix; `xi_chain.c` the hook chain and `xi_find.h` the finder of the game's code and device (the suite's shared copies: synced from xihdui, never edited here); `windower/` the Lua module the Windower DLL adds, and `luacore.def` for its import library |
| `tests/` | `test.c` the device and code test, `run.sh` the Lua checks (`lua51_check.lua`, `test_xireport.lua`) |
| `tools/` | `unpack.py` the game's code unpacked for the test, `release.sh` the zips, `cut.py` the release step |

## Making a change

1. Work on a branch. Check `git status` first, and leave uncommitted work that is not yours alone.
2. Follow the style of the code around it (comment density, names, idiom). Comments say why.
3. Check it (below), and in the game where it can be seen. State what was checked and what could not be.
4. Add the change's lines at the end of `## Unreleased` in `CHANGELOG.md` (what it does for a player; `- For contributors:`
   for the rest), and raise the build number: the last number of the version in `addon/xiwide.lua` and
   `windower/xiwide/xiwide.lua` (0.3.4.1 to 0.3.4.2; after release 0.4.0, 0.4.0.1). Releases are made only when the
   maintainer asks (`tools/cut.py`, TECHNICAL.md "Releases").

## Checks

| Check | Command | Who |
|---|---|---|
| Lua checks | `bash tests/run.sh` (needs luajit; WSL on Windows) | anyone |
| The DLLs compile | `bash build.sh --no-test` (needs gcc-mingw-w64-i686, python3, luajit) | anyone |
| The DLLs and the device test against the game's code, on Windows' d3d8 and the game's DXVK | `bash build.sh` (`XIWIDE_GAME` in `local.env`) | anyone with the game |

GitHub runs the checks marked anyone, and refuses game files and built files. Installing: `install.ps1`
builds and tests (unless `-SkipBuild`), then installs into Ashita's `addons\xiwide`; it stops without an Ashita folder
(`-Ashita <folder>` or `XIWIDE_ASHITA`). `-Windower <folder>` installs Windower's copy as well, never instead.

## Rules specific to xiwide

- **Code is found by its bytes** (`xi_find`), never by a fixed address: exactly one match, or that part stays off and
  nothing is written. Off points the game's calls back to its own builder; the test checks it.
- Only perspective projections into a target of the screen's shape with a depth buffer are changed: the shadows' square
  projection and the 2D stay as they are. A change to which draws are corrected is checked with captures of the scenes
  it touches (the world, the character creator, the shadows).
- What xihdui reshapes itself is left to it (the two talk through `xw_aspect` and `xw_shapes`; xihdui's `docs/PROTOCOL.md`).
- One addon on two loaders: the Ashita entry and the Windower entry stay alike; a function the DLL gives the Lua is in
  both `addon/xiwide.lua`'s ffi declarations and `src/windower/lua_module.c`. What Windower gets is plain Lua 5.1.
- An image of the game's code (`unpack.py` makes one) is never committed, uploaded or pasted.

## Never

- Commit or share anything of Square Enix's, a capture, or a built file.
- Write to the game's files, or automate play on the live servers. Game input is for a private test server only.
- Put anyone's name, e-mail, path or chat in the repo. `/xw report` strips them.
- Rewrite history, push or publish; make a release only when the maintainer asks for one.
- Say something works that was not run.

## Pitfalls

- Backslashes in shell heredocs get eaten. Write scripts to a file.
- Line endings are mixed: keep each file's own (`.gitattributes` keeps shell scripts LF). Windows PowerShell 5.1's
  `Get-Content`/`Set-Content` corrupt UTF-8.
- A running game keeps a DLL of the same name loaded: every build has its own version, so its own DLL name.

## Committing

Use your own name, and say in the pull request if AI wrote the code and that it was run. A commit made by an assistant
names the assistant as author and committer.
