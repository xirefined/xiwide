# xiwide

Fixes FINAL FANTASY XI's stretched 3D picture on wide screens, so characters and buildings are their right width.

Ashita v4 and Windower 4 · pre-release · MIT · changes no game files, and can be switched off · on Ashita, checks
GitHub once a day for a newer version

<!-- screenshots: the maintainer adds them here (taken by hand; none generated) -->

The game draws some scenes for a different screen shape and stretches them to fit yours. On a widescreen monitor, the
character creator is drawn for an old 4:3 screen, a third too wide. The world and the character select screen are
about 5% too wide (on a 16:9 screen). xiwide draws them in your screen's shape instead.

## What you get

- **Characters, NPCs and buildings at their right width**, in the world, on the character select screen and in the
  character creator.
- **Lamp and lantern glow** where the lamps are.
- **Nothing cut off:** the picture keeps its height, and only its width is corrected.
- **The rest as it was:** characters' shadows, the interface and the menus are untouched.

## Requirements

- [Ashita v4](https://www.ashitaxi.com/) or [Windower 4](https://www.windower.net/). Nothing else.
- Tested with the game's own graphics (Direct3D 8) and with DXVK, a replacement for it that players use.
- Measured on 16:9 screens. Other shapes (ultrawide, 16:10, 4:3) and a background resolution of another shape than
  your window are untested: reports welcome.
- Windows. Linux and Wine: untested.
- Like every addon that changes the game, it's outside Square Enix's terms of service: use it at your own risk.
  Private servers have their own rules for addons, so check yours first.

## Install

### Ashita

1. Download `xiwide-<version>.zip` from [Releases](https://github.com/xirefined/xiwide/releases). Take the zip under
   Assets, not the green Code button.
2. Extract it into your Ashita folder, the one with `ashita-cli.exe` in it (on HorizonXI: `HorizonXI\Game`). The files
   land in `addons\xiwide`.
3. In game, type `/addon load xiwide`. It says its version and whether it's on.
4. Check it works: `/xw` says the version running and when it loaded, whether xiwide is on, and anything that isn't
   working.

Optional: to load it every time, add `/addon load xiwide` to your Ashita script. That's the `.txt` file in Ashita's
`scripts` folder that your launcher profile runs (often `default.txt`). To load the whole suite, see
[Works with](#works-with).

### Windower

1. Download `xiwide-<version>-windower.zip` from [Releases](https://github.com/xirefined/xiwide/releases).
2. Extract it into your Windower folder, the one with `Windower.exe` in it. The files land in `addons\xiwide`.
3. In game, type `//lua load xiwide`. It says its version and whether it's on.
4. Check it works: `//xw` says the version running and when it loaded, whether xiwide is on, and anything that isn't
   working.

Optional: to load it every time, add `lua load xiwide` to `Windower\scripts\init.txt`.

## Update

1. Download the new zip.
2. Extract it where you extracted the first one, over the old files.
3. Type `/addon reload xiwide` (Windower: `//lua reload xiwide`).

Your setting is kept. On Ashita, xiwide says in the chat log when a newer release is out. It checks GitHub at most
once a day and reads only the version number. `/xw update off` turns the check off. Windower has no update check.

## Commands

Type `/xiwide` or `/xw` on Ashita, `//xiwide` or `//xw` on Windower.

| Command | What it does |
|---|---|
| `/xw` or `/xw status` | Says the version running and when it loaded (`xiwide 0.4.0 running, loaded at 10:41:07.`), then whether xiwide is on, and anything that isn't working |
| `/xw status all` | The same, then what a bug report needs: your screen's shape and the shape the game asked for, and how many projections it has rebuilt and corrected |
| `/xw on` / `off` | Turns the correction on (the default) or off. Remembered |
| `/xw report` | Makes a bug report (see [Troubleshooting](#troubleshooting)) |
| `/xw update on` / `off` / `now` | Turns the daily check for a newer release on or off, or checks at once. `/xw update` says whether it's on |

On Windower, `//xw`, `//xw status`, `//xw status all`, `//xw on`, `//xw off` and `//xw report` work. There's no update
check there.

## Settings

xiwide has one setting, on or off (on by default), kept in `addons\xiwide\xiwide.cfg`.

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
- **Ashita's `aspect` addon:** xiwide replaces it, so take its line out of your Ashita script. `aspect` sets one of
  the camera's values from your window size, and the picture can still come out the wrong shape. xiwide sets that
  value and the rest of the picture's shape from the screen's real shape.
- **xihdui:** works together. xiwide changes only the 3D picture, so xihdui's HD interface is untouched.
- **Windower's Config plugin** has its own aspect ratio setting (AdjustAspectRatio). xiwide corrects the picture
  whatever that setting is; `//xw status all` says what Config left the game asking for.

## Troubleshooting

- **Nothing happens after loading it:** the folder must be `addons\xiwide`, not `addons\xiwide\xiwide` or
  `addons\xiwide-main`. Move the files so `xiwide.lua` is directly in `addons\xiwide`.
- **"`xiwide-<version>.dll` is missing"** (on Windower, `xiwide-<version>-windower.dll`): the zip was only partly
  extracted, or your antivirus removed the DLL. Extract the whole zip into your Ashita or Windower folder again. It puts
  the DLL in `addons\xiwide`, beside `xiwide.lua`. Then reload.
- **"Couldn't load `xiwide-<version>.dll`":** your antivirus may have quarantined or blocked the DLL. Restore it, add an exception
  for `addons\xiwide`, then reload.
- **Things at the very edges of the screen appear late:** the game still decides what to draw for its own, narrower
  view. Report where it happens (below).
- **After a game update:** most updates don't stop xiwide, since it finds the code it needs wherever an update moves
  it. When it can't, `/xw` says "Partly on" and what wasn't found, and it still corrects the picture on its way to the
  graphics card.
- **To report a problem:** type `/xw report`, open a [new issue](https://github.com/xirefined/xiwide/issues/new/choose)
  and paste it: on Ashita it's on the clipboard. On Windower, type `//xw report` and attach `addons\xiwide\report.txt`
  instead. On Ashita the report
  holds the versions, your graphics setup and what xiwide has done; on Windower, xiwide's version and what it has done.
  Neither holds paths or names. It needs the DLL: if `/xw` says **"Couldn't run that: `xiwide-<version>.dll` is not loaded"**, fix that
  first (above), or describe the problem in the issue with xiwide's message.

## Uninstall

1. Type `/addon unload xiwide` (Windower: `//lua unload xiwide`).
2. Close the game, then delete `addons\xiwide`: its DLL stays in use until the game closes. Your setting goes with it.
3. Remove its line from your Ashita script (Windower: `scripts\init.txt`).
4. Optional, on Ashita: delete `config\addons\xiwide` too. It holds the update check's on/off and its last answer.

## Build it yourself

In Linux or WSL (Ubuntu: `sudo apt install gcc-mingw-w64-i686 luajit python3`), from a clone at a release tag (main
holds changes waiting for the next release, and the packer refuses it):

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
How it works and how to build it: [TECHNICAL.md](TECHNICAL.md). Changes: [CHANGELOG.md](CHANGELOG.md).
