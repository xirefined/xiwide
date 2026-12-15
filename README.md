<div align="center">

# <img src="https://raw.githubusercontent.com/xirefined/xirefined-site/main/site/art/readme/name-xiwide.png" alt="xiwide" height="84">

**Fixes FINAL FANTASY XI's stretched 3D picture on wide screens.**

<a href="https://www.playonline.com/ff11us/"><img src="https://raw.githubusercontent.com/xirefined/xirefined-site/main/site/art/readme/badge-ffxi.svg" alt="FINAL FANTASY XI"></a>
<a href="https://www.ashitaxi.com/"><img src="https://raw.githubusercontent.com/xirefined/xirefined-site/main/site/art/readme/badge-ashita.svg" alt="Ashita v4"></a>
<a href="https://www.windower.net/"><img src="https://raw.githubusercontent.com/xirefined/xirefined-site/main/site/art/readme/badge-windower.svg" alt="Windower 4"></a>
<a href="LICENSE"><img src="https://raw.githubusercontent.com/xirefined/xirefined-site/main/site/art/readme/badge-mit.svg" alt="License: MIT"></a>

<a href="https://github.com/xirefined/xiwide/releases/latest"><img src="https://raw.githubusercontent.com/xirefined/xirefined-site/main/site/art/readme/button-download.svg" alt="Download"></a>
<a href="https://xirefined.com/#mod-xiwide"><img src="https://raw.githubusercontent.com/xirefined/xirefined-site/main/site/art/readme/button-website.svg" alt="Website"></a>
<a href="CHANGELOG.md"><img src="https://raw.githubusercontent.com/xirefined/xirefined-site/main/site/art/readme/button-changelog.svg" alt="Changelog"></a>
<a href="https://github.com/xirefined/xiwide/issues/new/choose"><img src="https://raw.githubusercontent.com/xirefined/xirefined-site/main/site/art/readme/button-bug.svg" alt="Report a bug"></a>

</div>

---

| | Before | After |
|---|---|---|
| Character creator | ![Screenshot of the character creator without xiwide: the Mithra and the hills are a third too wide](https://raw.githubusercontent.com/xirefined/xiwide/main/docs/images/creator-before.jpg) | ![Screenshot of the character creator with xiwide: the Mithra at her right width, with more of the hills showing at the sides](https://raw.githubusercontent.com/xirefined/xiwide/main/docs/images/creator-after.jpg) |
| Character select | ![Screenshot of the character select screen without xiwide: the character and the mountains are about 5% too wide](https://raw.githubusercontent.com/xirefined/xiwide/main/docs/images/select-before.jpg) | ![Screenshot of the character select screen with xiwide: the character at her right width](https://raw.githubusercontent.com/xirefined/xiwide/main/docs/images/select-after.jpg) |
| The world | ![Screenshot of Bastok Markets without xiwide: the square and the people in it are about 5% too wide](https://raw.githubusercontent.com/xirefined/xiwide/main/docs/images/world-before.jpg) | ![Screenshot of Bastok Markets with xiwide: the same view at its right width, a little more showing at each side](https://raw.githubusercontent.com/xirefined/xiwide/main/docs/images/world-after.jpg) |

All on a 16:9 screen.

The game's 3D picture doesn't match a wide screen. The character creator is drawn for a 4:3 screen, so on a 16:9 screen everything in it is a third too wide. The world and the character select screen do follow your screen's shape, but not exactly: on a 16:9 screen they come out about 5% too wide. xiwide corrects the width for any screen shape and leaves the height alone, so nothing is cut off. The interface, the menus and characters' shadows aren't touched.

It has been tested on Windows, in a window, at 16:9, 4:3 and 21:9, with Ashita and with Windower. 16:9 was tested with both the game's Direct3D 8 and DXVK, the other two shapes with DXVK only. Not tested yet: 16:10 and 32:9, full screen at any shape but 16:9, a real ultrawide monitor, and Linux or Wine.

The code is written by AI (Claude, by Anthropic). The maintainer decides what gets made and what ships. Changes are tested before they ship, and what hasn't been tested yet is listed above. [How AI is used and tested](docs/ai.md)

## Requirements

- [Ashita v4](https://www.ashitaxi.com/) or [Windower 4](https://www.windower.net/).
- Not needed with [VanaCore](https://github.com/CatsAndBoats/VanaCore) 0.9.48 or later: with its `aspect` setting at `auto`, VanaCore makes the same fix itself, in the world and in the character creator.
- Like every addon that changes the game, it's outside Square Enix's terms of service: use it at your own risk. Private servers have their own rules for addons, so check yours first.

## Install

### Ashita

1. Download `xiwide-<version>.zip` from [Releases](https://github.com/xirefined/xiwide/releases). Take the zip under Assets, not the green Code button.
2. Extract it into your Ashita folder, the one with `ashita-cli.exe` in it (on HorizonXI: `HorizonXI\Game`). The files land in `addons\xiwide`.
3. Add `/addon load xiwide` to your Ashita script, so it loads every time. That's the `.txt` file in Ashita's `scripts` folder that your launcher profile runs (often `default.txt`). If the game is already running, also type `/addon load xiwide`.
4. Check it works: `/xw` says the version and **"On"**.

If you use Ashita's `aspect` addon, take its line out of your Ashita script. xiwide replaces it: `aspect` sets only one of the camera's values, so the picture can still come out the wrong shape.

### Windower

1. Download `xiwide-<version>-windower.zip` from [Releases](https://github.com/xirefined/xiwide/releases).
2. Extract it into your Windower folder, the one with `Windower.exe` in it. The files land in `addons\xiwide`.
3. Add `lua load xiwide` to `Windower\scripts\init.txt`, so it loads every time. If the game is already running, also type `//lua load xiwide`.
4. Check it works: `//xw` says the version and **"On"**.

Windower's Config plugin has its own aspect ratio setting (AdjustAspectRatio). You can leave it as it is: xiwide corrects the picture either way.

## Update

1. Download the new zip.
2. Extract it where you extracted the first one, over the old files.
3. If the game is running, type `/addon reload xiwide` (Windower: `//lua reload xiwide`). Otherwise the new version loads the next time you start the game.

Your setting is kept. On Ashita, xiwide tells you in the chat log when a newer release is out. It checks GitHub at most once a day and reads only the version number. `/xw update off` turns the check off. Windower has no update check.

## Commands

Type `/xiwide` or `/xw` on Ashita, `//xiwide` or `//xw` on Windower.

| Command | What it does |
|---|---|
| `/xw` | The version, when it loaded, and whether xiwide is on |
| `/xw status all` (or `/xw all`) | The same, plus your screen's shape and the shape the game asked for (for bug reports) |
| `/xw on` / `off` | Turns xiwide on (the default) or off. Remembered |
| `/xw report` | Makes a bug report (see [Troubleshooting](#troubleshooting)) |
| `/xw update on` / `off` / `now` | Turns the daily update check on or off, or checks now. Ashita only |

## Settings

xiwide has one setting, on or off (on by default), kept in `addons\xiwide\xiwide.cfg`.

## Works with

xiwide is part of [xirefined](https://github.com/xirefined), a set of FFXI addons.

<!-- xirefined:load (the same in every xirefined README; xihdui's tools/suite.py checks it) -->
The xirefined addons all work together. If you use several, load them in this order.

On Ashita, in your Ashita script, right after `/load addons` (xihdui first, so the title screen doesn't flicker):

```
/addon load xihdui
/addon load imguiscale
/addon load xiperf
/addon load xiwide
/addon load xirange
/addon load ximap
/addon load xikeys
```

On Windower, in `Windower\scripts\init.txt` (imguiscale is Ashita only):

```
lua load xihdui
lua load xiperf
lua load xiwide
lua load xirange
lua load ximap
lua load xikeys
```
<!-- /xirefined:load -->

## Troubleshooting

| What you see | What to do |
|---|---|
| Nothing happens after loading it | The folder must be `addons\xiwide`, not `addons\xiwide\xiwide` or `addons\xiwide-main`. Move the files so `xiwide.lua` is directly in `addons\xiwide`. |
| **"`xiwide-<version>.dll` is missing"** | Extract the whole zip into your Ashita or Windower folder again: it was only partly extracted, or your antivirus removed the DLL. Then reload. |
| **"Couldn't load `xiwide-<version>.dll`"** | Your antivirus probably blocked the DLL. Restore it, add an exception for `addons\xiwide`, then reload. |
| Things at the far left and right edges appear a moment late | The game still decides what to draw for its narrower view. Report where it happens. |
| `/xw` says **"Partly on"** after a game update | xiwide still corrects the picture. Report it, so the update can be handled. |

To report a problem, type `/xw report` and open a [new issue](https://github.com/xirefined/xiwide/issues/new/choose). On Ashita the report is on your clipboard, so paste it in. On Windower, attach `addons\xiwide\report.txt`. On Ashita the report holds the versions, your graphics setup and xiwide's status; on Windower, xiwide's version and status. Neither holds paths or names.

## Uninstall

1. With the game closed, delete `addons\xiwide`. Your setting goes with it.
2. Remove its line from your Ashita script (Windower: `scripts\init.txt`).
3. Optional, on Ashita: delete `config\addons\xiwide` too. It holds the update check setting.

## Build it yourself

In Linux or WSL (Ubuntu: `sudo apt install gcc-mingw-w64-i686 luajit python3`), from a clone at a release tag:

```bash
git checkout v<version>
XIREFINED_CI=1 bash tools/release.sh   # builds, packs build/release/xiwide-<version>.zip and -windower.zip
```

`bash tests/run.sh` runs the Lua tests, which need no game. The device test needs the game: set `XIWIDE_GAME` to its folder (a WSL path) in `local.env`. `XIREFINED_CI=1` skips that test, as GitHub's runner has no game. More in [TECHNICAL.md](TECHNICAL.md#build-and-test).

## Contributing

Bug reports and pull requests go to the [repository](https://github.com/xirefined/xiwide). How to set up and send a change is in [CONTRIBUTING.md](https://github.com/xirefined/xiwide/blob/main/CONTRIBUTING.md).

## Credits and licence

MIT ([LICENSE](LICENSE)). The code is written by AI (Claude, by Anthropic). No third-party code. How it works: [TECHNICAL.md](TECHNICAL.md). Changes: [CHANGELOG.md](CHANGELOG.md).
