# xiwide

The 3D picture in the shape of your screen, for FINAL FANTASY XI on [Ashita v4](https://www.ashitaxi.com/) or
[Windower 4](https://www.windower.net/): the game draws some scenes for another screen shape and stretches them to fit,
and xiwide draws them in your screen's shape. Nothing on disk is changed, and it can be switched off.

<!-- screenshots: the maintainer adds them here (taken by hand; none generated) -->

## What you get

- Characters, NPCs and buildings their right width, in the world, on the character select screen and in the character
  creator (on a widescreen monitor the game draws the character creator for an old 4:3 screen, a third too wide, and
  the world and character select about 5% too wide)
- Lamp and lantern glow where the lamps are
- The same picture height as before: only the width across is corrected
- Characters' shadows, the interface and the menus as they were

## Requirements

- [Ashita v4](https://www.ashitaxi.com/) or [Windower 4](https://www.windower.net/)
- The game's own graphics, or DXVK: xiwide is tested on both

## Install

### Ashita

1. Download `xiwide-<version>.zip` from [Releases](https://github.com/xirefined/xiwide/releases) (not the green Code
   button).
2. Extract it into your Ashita folder: the one with `ashita-cli.exe`, `addons` and `scripts` in it (on HorizonXI:
   `HorizonXI\Game`). It lands in `addons\xiwide`.
3. In game: `/addon load xiwide`. To load it every time, add that line to your Ashita script.

### Windower

1. Download `xiwide-<version>-windower.zip` from [Releases](https://github.com/xirefined/xiwide/releases).
2. Extract it into your Windower folder: the one with `Windower.exe` and `addons` in it. It lands in
   `addons\xiwide`.
3. In game: `//lua load xiwide`. To load it every time, add `lua load xiwide` to `Windower\scripts\init.txt`.

## Update

On Ashita, xiwide checks GitHub for a newer release once a day and says so in the chat when there is one (it only
reads the version number; nothing is downloaded). `/xw update off` turns the check off.

To update, extract the new zip over your `addons\xiwide` folder, then `/addon reload xiwide` (or `//lua reload xiwide`
on Windower). Your setting is kept.

## Commands

| Command | What it does |
|---|---|
| `/xiwide` or `/xw` (or `/xw status`) | Says whether it is on, and what it has done |
| `/xw on` or `off` | The 3D picture in your screen's shape (the default) or in the game's own. Remembered |
| `/xw report` | Copies a bug report to the clipboard |
| `/xw update` | Says whether the daily check for a newer release is on. `/xw update on` or `off` switches it; `/xw update now` checks at once |

On Windower, type `//xiwide` or `//xw` in place of `/xw`: `//xw`, `//xw status`, `//xw on` and `//xw off` work there;
there is no bug report or update check.

## Settings

- **Kept in** `addons\xiwide\xiwide.cfg`: whether xiwide is on (on by default). There is nothing else to set.

## Works with

<!-- xirefined:load (the same in every xirefined README; xihdui's tools/suite.py checks it) -->
- Works on its own, and with the rest of the suite: xihdui, ximap, xirange, xiperf, xiwide, imguiscale, xikeys. To load
  them all on Ashita, put these lines in your Ashita script in this order, xihdui first, right after `/load addons`
  (so the title screen never flickers):

  ```
  /addon load xihdui
  /addon load imguiscale
  /addon load xiperf
  /addon load xiwide
  /addon load xirange
  /addon load ximap
  /addon load xikeys
  ```

  On Windower, add `lua load xihdui`, `lua load xiperf`, `lua load xiwide`, `lua load xirange`, `lua load ximap` and
  `lua load xikeys` to `Windower\scripts\init.txt`, in that order. imguiscale is Ashita only.
<!-- /xirefined:load -->

Other addons and plugins:

- **xiwide replaces Ashita's `aspect` addon:** take its line out of your Ashita script. `aspect` sets one of the
  camera's values from your window size, and the picture can still come out the wrong shape; xiwide sets the same
  value, and the projection itself, from the screen's real shape.
- **xihdui:** xiwide leaves to it what xihdui reshapes itself in its HD drawing, and corrects everything else.
- **Windower's Config plugin** has an aspect ratio setting of its own (AdjustAspectRatio). xiwide corrects the picture
  whatever Config left the game asking for; `//xw` says what that was.

## Troubleshooting

- **Nothing happens after `/addon load xiwide`:** check the folder is `addons\xiwide` (not `addons\xiwide\xiwide`
  or `addons\xiwide-main`).
- **"xiwide-<version>.dll is missing" (on Windower "xiwide-<version>-windower.dll is missing"), or it won't load:** your antivirus may have removed it. Restore it and add an
  exception for `addons\xiwide`.
- **Things at the very edges of the screen appear late:** the game still decides what to draw for its own, narrower
  view. Report where it happens (below).
- **After a game update:** most updates don't stop xiwide, since it finds the game code it needs wherever an update
  moves it. When it can't, `/xw` says so, and it still corrects the picture as it reaches the graphics card.
- **Linux/Wine:** untested.
- **A problem to report:** type `/xw report`, open a [new issue](https://github.com/xirefined/xiwide/issues/new/choose) and
  paste it (it's on the clipboard, and in `addons\xiwide\report.txt`). It holds the versions and your graphics setup,
  and no paths or names. The report needs the DLL loaded: if `/xw` says the DLL is not loaded, fix that first (above),
  or describe the problem in the issue and copy in the message xiwide gave.

## Uninstall

`/addon unload xiwide`, delete `addons\xiwide`, and remove the line from your Ashita script (on Windower:
`//lua unload xiwide`, delete `Windower\addons\xiwide`, and remove its line from `init.txt`).

## Build it yourself

In Linux or WSL (Ubuntu: `sudo apt install gcc-mingw-w64-i686 luajit python3`), from a clone at a release tag (main
carries a build number between releases, and the packer refuses it):

```bash
git checkout v<version>
XIREFINED_CI=1 bash tools/release.sh   # builds, packs build/release/xiwide-<version>.zip and -windower.zip
```

`bash tests/run.sh` runs the Lua tests, which need no game. The device test runs the game's own code, so it needs the
game: set `XIWIDE_GAME` (its folder, a WSL path) in `local.env`. Without it the build fails rather than passing untested;
`XIREFINED_CI=1` skips that test on purpose (GitHub's runner has no game), and `bash build.sh --no-test` builds the
DLLs alone. GitHub builds each release's zips the same way from its tag (`.github/workflows/release.yml`). More:
[TECHNICAL.md](TECHNICAL.md#build-and-test).

## Contributing

Reports, ideas and fixes are welcome: see CONTRIBUTING.md in the
[repository](https://github.com/xirefined/xiwide/blob/main/CONTRIBUTING.md).

## Credits and licence

MIT ([LICENSE](LICENSE)). The code is written with AI (Claude, by Anthropic) and tested in game. No third-party code.
Like every addon that changes the game, it's outside Square Enix's terms of service; use at your own risk. How it
works and how to build it: [TECHNICAL.md](TECHNICAL.md). Changes: [CHANGELOG.md](CHANGELOG.md).
