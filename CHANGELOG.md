# Changelog

## Unreleased

- The update check costs a frame almost nothing once it is done: whether the release it found is newer than yours
  is worked out once, when it is read or found, not every frame, and whether you are in game is asked only while
  there is something to say (about 2 microseconds less a frame, in each of the suite's addons).
- **Ashita: xiwide turns on and off on the thread that draws**, as on Windower since 0.4.0 (whose note said Ashita
  already did: it did not). Ashita loads, unloads and runs commands on another thread than the one drawing (seen
  2026-11-30: a command on thread 42716, the game drawing on 35420), and on and off hook the graphics device and set
  its projection. xiwide now turns on at the first frame after loading, a command is made at the next frame (its reply
  a frame later), and the unload is handed to the DLL, which turns off at its next frame. A reload settles a waiting
  off first, of this version or another.

## 0.4.0 (2026-11-30)

- **Windower: xiwide turns on and off on the thread that draws.** Windower runs its addons on a thread of their own,
  and xiwide hooked the graphics device, and on turning off set its projection, from there while the game drew,
  which can crash the game in the graphics driver. On and off now wait for the next frame and are made on the game's
  drawing thread, as on Ashita.
- For contributors: releases are made now and then, not with every change. Between releases the version is the last
  release and one more number (0.3.4.1), and each change adds its lines here; `tools/cut.py` makes a release, and
  `tools/release.sh` packs only a release (TECHNICAL.md, Releases).
- For contributors: CONTRIBUTING.md and AGENTS.md (for AI assistants), issue forms and a pull request template, and
  GitHub checks (the DLLs compile, the Lua checks) on every pull request.
- For contributors: a pushed release tag makes the GitHub release (`.github/workflows/release.yml`, the suite's shared
  workflow); on GitHub's runner (`XIREFINED_CI`) build.sh skips the device test, which needs the game.

## 0.3.4 (2026-11-29)

- Links, the update check and the bug report point at the xirefined organisation on GitHub
  (github.com/xirefined/xiwide).

## 0.3.3 (2026-11-29)

- Windower: older versions' DLLs in the addon folder are deleted when xiwide loads, as on Ashita (one a running
  game still holds goes at a later load).

## 0.3.2 (2026-11-29)

- For contributors: `tools/release.sh` packs the release's two zips (Ashita's and Windower's); the DLLs are
  built without a link time stamp, so the same source gives the same bytes; an unused lookup of xihdui's
  `xh_shapes` is gone (xiwide never reshapes what xihdui does). Nothing changes in game.

## 0.3.1 (2026-11-29)

- The suite's shared code in place of xiwide's own copies: the hook chain (`xi_chain.c`) and the game-code and
  device finder (`xi_find.h`), as xihdui keeps them. The same game code is found at the same places; nothing changes
  in game.

## 0.3.0 (2026-11-29)

- **Windower 4**: xiwide runs on Windower too (`//xw`), from its own DLL, a Lua module there (Windower's Lua has no
  ffi), which finds the game's Direct3D device itself in the game's own code, since Windower does not give it.
- `//xw` and `/xw` say what shape the game itself asked for. On Windower that is what its Config plugin's aspect ratio
  setting left it at, so the two can be compared.

## 0.2.0 (2026-11-29)

- The camera's own aspect value is set to match the screen too, so anything the game works out from it agrees with
  the picture. Ashita's `aspect` addon set this value from the window size in its configuration, and the picture still
  came out the wrong shape: it isn't needed with xiwide. Turning xiwide off puts the game's value back.
- xiwide and xihdui talk to each other: xiwide answers `xw_aspect()` (the screen shape it projects for) and
  `xw_shapes(what)` (what it reshapes), and asks xihdui's `xh_shapes(what)` so that it leaves to xihdui what xihdui
  reshapes in its own HD drawing.

## 0.1.0 (2026-11-29)

- The 3D picture in the shape of the screen. The game projects some scenes for another screen shape: on a 16:9
  screen the character creator's scene is projected for 4:3 (a third too wide), and the world for 1.686 (about 5% too
  wide). xiwide gives the game's perspective builder the screen's shape, so the game's own copy of the projection,
  and what the game places by it (the glow of lamps and lanterns), match the picture; and corrects any perspective
  projection still made for another shape as it reaches the graphics card. The game's 2D and the characters'
  shadows are left as they are.
- `/xw on|off` (remembered, on by default), `/xw` (what it has done), `/xw report`, `/xw update`.
- Tested on Windows' Direct3D 8 and DXVK, with the game's own code (`FFXiMain.dll` of 2026-11-02).
