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
| `src/` | `xiwide.c` the fix; `xi_chain.c` the hook chain, `xi_find.h` the finder of the game's code and device and `render_call.h` the calls made on the thread that draws (the suite's shared copies: synced from xihdui, never edited here); `windower/` the Lua module the Windower DLL adds, and `luacore.def` for its import library |
| `tests/` | `test.c` the device and code test, `test_render_call.c` the suite's render-call test (shared), `run.sh` the Lua checks (`lua51_check.lua`, `test_xireport.lua`, `test_status.lua`) |
| `tools/` | `unpack.py` the game's code unpacked for the test, `ci.sh` the checks that need no game, `release.sh` the zips; `xiver.py` (the version, the change files, the changelog) and `test_xiver.py` are the suite's shared copies, as are the three workflows in `.github/workflows/` (`checks.yml`, `prepare-release.yml`, `release.yml`): synced from xihdui by its `tools/suite.py`, never edited here |
| `changes/` | one file per change waiting for the next release ([README](changes/README.md)) |

## Making a change

1. Work on a branch. Check `git status` first, and leave uncommitted work that is not yours alone.
2. Follow the style of the code around it (comment density, names, idiom). Comments say why.
3. Check it (below), and in the game where it can be seen. State what was checked and what could not be.
   - **Facts about the game come from the game, never a guess:** projection values, the aspect it asks for, which
     targets and draws are which, how a value behaves as you zone or change resolution. Read them from it (`/xw`, a
     capture, a log of the value each frame on the test server, the device test's `build/test.log`) before building
     on them, and say where each came from (the capture, the log, the commit). Not measurable yet? Say so and measure
     first; don't ship a guess as a fact.
   - **A picture or video of a fix is of the build that has it:** `/xw` (`//xw` on Windower) starts with the build
     running and when it loaded. Reload after installing, and check that line before taking it or asking anyone to
     look.
4. Describe it in `changes/<name>.md`: the changelog's lines as they will read (what it does for a player;
   `- For contributors:` for the rest). Never edit `CHANGELOG.md` or the version in `addon/xiwide.lua` and
   `windower/xiwide/xiwide.lua`: a release writes them. A build's version (0.4.0.3) comes from git
   (`tools/xiver.py build`), never a commit. Releases are made on GitHub, only when the maintainer asks (TECHNICAL.md
   "Releases").

## Checks

| Check | Command | Who |
|---|---|---|
| Lua checks | `bash tests/run.sh` (needs luajit; WSL on Windows) | anyone |
| The DLLs compile | `bash build.sh --no-test` (needs gcc-mingw-w64-i686, python3, luajit) | anyone |
| The DLLs and the device test against the game's code, on Windows' d3d8 and the game's DXVK | `bash build.sh` (`XIWIDE_GAME` in `local.env`) | anyone with the game |
| Everything that needs no game (what GitHub runs) | `bash tools/ci.sh` | anyone |
| The version, the change files waiting, this checkout's build | `python tools/xiver.py check` (`pending`, `build`) | anyone |

GitHub runs `tools/ci.sh` and `xiver.py check` on every push and pull request (it refuses game files and built files),
and refuses a pull request that sets a version or edits CHANGELOG.md. Installing: `install.ps1` builds and tests
(unless `-SkipBuild`) as this checkout's build (`xiver.py build`: the DLLs named with it, the installed entries stamped
with it), then installs into Ashita's `addons\xiwide`; it stops without an Ashita folder (`-Ashita <folder>` or
`XIWIDE_ASHITA`). `-Windower <folder>` installs Windower's copy as well, never instead; with `XIWIDE_WINDOWER` in
`local.env`, a plain run installs both (`-AshitaOnly`: Ashita's alone). Install both loaders from one run, never two:
the version comes from git, and a commit in between names the second run's files with another.

## Rules specific to xiwide

- **Code is found by its bytes** (`xi_find`), never by a fixed address: exactly one match, or that part stays off and
  nothing is written. Off points the game's calls back to its own builder; the test checks it.
- Only perspective projections into a target of the screen's shape with a depth buffer are changed: the shadows' square
  projection and the 2D stay as they are. A change to which draws are corrected is checked with captures of the scenes
  it touches (the world, the character creator, the shadows).
- Only perspective projections change, never the 2D, so xihdui's HD interface is left as it is with no call between
  them. `xw_aspect` and `xw_shapes` say what xiwide does, for any addon; none calls them today (TECHNICAL.md, "xihdui
  and other addons").
- One addon on two loaders: the Ashita entry and the Windower entry stay alike; a function the DLL gives the Lua is in
  both `addon/xiwide.lua`'s ffi declarations and `src/windower/lua_module.c`. What Windower gets is plain Lua 5.1.
- An image of the game's code (`unpack.py` makes one) is never committed, uploaded or pasted.

## Docs: part of every change

A change isn't done until every doc that states what it changed says the new thing. The docs are public: short
sentences, "you", plain words, and no one's name, path or PC; "the maintainer" where a role is needed.

| When you change | Also update |
|---|---|
| A command, its arguments or its reply | the README's Commands table; the reply or help text in the code |
| A setting or its default | the README's Settings |
| Anything a player sees or does differently | a `changes/<name>.md` line, and the README section that describes it |
| A message the addon prints | the README's Troubleshooting, if it quotes the message |
| A file, folder, build or test command | TECHNICAL.md (its Map and build section), CONTRIBUTING.md's steps, this file's Checks |
| How it works (threads, hooks, the game's code) | TECHNICAL.md, and its Invariants if one changes |
| Something only on Ashita, or only on Windower | say which, wherever the fact is stated |

Before you finish, search the docs for the old name, value or message (`git grep -n "<old>" -- "*.md"`) and fix every
hit. Then say in your report which docs you changed, or why none needed it.

`python3 tools/docscheck.py` checks what a script can: every relative link and #anchor, every command the code
answers named in the docs and every documented command still in the code. `tools/ci.sh` runs it
on every pull request, and `.claude/settings.json` runs it when Claude Code stops, after a change: it hands back any
fault once. A command left out of the docs on purpose goes in its `undocumented` list, with why.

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
- A running game keeps a DLL of the same name loaded: every build has its own version (one more commit, one more
  number), so its own DLL name. Uncommitted edits build with their commit's number: commit before installing again.

## Committing

Use your own name, and say in the pull request if AI wrote the code and that it was run. A commit made by an assistant
names the assistant as author and committer.
