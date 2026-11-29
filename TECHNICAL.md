# xiwide: how it works

`src/xiwide.c`. The game's perspective projections do not always match the viewport they draw into. Measured
from captures on a 2560x1440 (16:9) screen: the character creator's scene (about 1040 draws) is projected for 4:3
(m22/m11 = 1.333, so everything is drawn a third too wide), and the world for 1.686 (about 5% too wide).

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
- **Placement:** the hooks go in with `xi_place` (`src/chain.c`), as xihdui's do: under hooks that say they must be
  first (`xi_chain_first`), and never where xiwide's hook is in the chain already.

The game decides what to draw by its own field of view. With a wider view across (the creator: about a third wider),
things just past the edges it drew for can be missing at the sides.

The device test sets a square perspective projection on a 320x240 (4:3) device and checks: the device holds
m11 = m22 x 240 / 320, the rest as set; `GetTransform` returns the original; an orthographic projection is left as
it is; a square viewport and back set the projection again; off restores the original and takes the hooks out; and
on and off again. It runs on Windows' d3d8, the game's DXVK, d3d8to9 and dgVoodoo2.

## Build and test

- `bash build.sh` (in WSL, with mingw-w64's `i686-w64-mingw32-gcc`) builds `build/xiwide-<version>.dll` and the
  test, unpacks the installed `FFXiMain.dll` (`tools/unpack.py`: its code is LZSS-packed in the file) and runs the
  test on Windows' Direct3D 8 and on the game's DXVK. `local.env` (not committed) says where the game is
  (`XIWIDE_GAME`) and Ashita (`XIWIDE_ASHITA`).
- `.\install.ps1` builds, tests and copies the addon into Ashita's `addons\xiwide`.
- The test maps the game's code at its own address (0x10000000), so the game's own perspective builder runs in it.

## The hook chain

xiwide's hooks follow the suite's protocol (`src/chain.c`, the same in xihdui, ximap and xiperf): each DLL answers
`xi_chain_next` and `xi_chain_relink` for its hooks, so any of them can leave a chain it is not on top of. xiwide goes
in under hooks that say `xi_chain_first`, and never where its hook is in the chain already.
