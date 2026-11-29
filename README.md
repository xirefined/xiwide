# xiwide

The 3D picture in the shape of your screen, for FINAL FANTASY XI on [Ashita v4](https://www.ashitaxi.com/). The game
draws some scenes for another screen shape and stretches them to fit: on a widescreen monitor the character creator is
drawn for an old 4:3 screen, a third too wide, and the world is about 5% too wide. xiwide draws them in your screen's
shape. Nothing on disk is changed, and it can be switched off.

## What you get

- Characters, NPCs and buildings their right width, in the world and in the character creator
- Lamp and lantern glow where the lamps are
- The same picture height as before: only the width across is corrected
- Characters' shadows, the interface and the menus as they were

## Requirements

- [Ashita v4](https://www.ashitaxi.com/)
- The game's own graphics, or DXVK: xiwide is tested on both

## Install

1. Download `xiwide-<version>.zip` from [Releases](https://github.com/petreman/xiwide/releases) (not the green Code
   button).
2. Extract it into your Ashita folder: the one with `ashita-cli.exe`, `addons` and `scripts` in it (on HorizonXI:
   `HorizonXI\Game`). It lands in `addons\xiwide`.
3. In game: `/addon load xiwide`. To load it every time, add that line to your Ashita script.

## Update

Extract the new zip over your `addons\xiwide` folder, then `/addon reload xiwide`. Your setting is kept (in
`addons\xiwide\xiwide.cfg`).

xiwide checks GitHub for a newer release once a day and says so in the chat when there is one (it only reads the
version number; nothing is downloaded). `/xw update off` turns the check off.

## Use

| Command | What it does |
|---|---|
| `/xw` | Says whether it is on, and what it has done |
| `/xw on` or `off` | The 3D picture in your screen's shape (the default) or in the game's own. Remembered |
| `/xw report` | Copies a bug report to the clipboard |
| `/xw update` | Says whether the daily check for a newer release is on. `/xw update on` or `off` switches it; `/xw update now` checks at once |

`/xiwide` works in place of `/xw`.

## Troubleshooting

- **Nothing happens after `/addon load xiwide`:** check the folder is `addons\xiwide` (not `addons\xiwide\xiwide`
  or `addons\xiwide-main`).
- **"xiwide-<version>.dll is missing" (or it won't load):** your antivirus may have removed it. Restore it and add an
  exception for `addons\xiwide`.
- **Things at the very edges of the screen appear late:** the game still decides what to draw for its own, narrower
  view. Report where it happens (below).
- **A problem to report:** type `/xw report`, open a [new issue](https://github.com/petreman/xiwide/issues/new) and
  paste it (it's on the clipboard, and in `addons\xiwide\report.txt`). It holds the versions and your graphics setup,
  and no paths or names.

## Uninstall

`/addon unload xiwide`, delete `addons\xiwide`, and remove the line from your Ashita script.

## Notes

- Most game updates don't stop xiwide: it finds the game code it needs wherever an update moves it. When it can't,
  `/xw` says so, and it still corrects the picture as it reaches the graphics card.
- **You don't need Ashita's `aspect` addon with xiwide.** It sets one of the camera's values from your window size,
  and the picture can still come out the wrong shape. xiwide sets the same value, and the projection itself, from the
  screen's real shape. If your Ashita script loads `aspect`, you can take that line out.
- With xihdui loaded, xiwide leaves to it what xihdui reshapes itself in its HD drawing, and corrects everything else.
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

  On Windower, add `lua load xiperf`, `lua load xiwide`, `lua load xirange`, `lua load ximap` and `lua load xikeys`
  to `Windower\scripts\init.txt`. xihdui and imguiscale are Ashita only.
<!-- /xirefined:load -->
- Like every addon that changes the game, it's outside Square Enix's terms of service. Use at your own risk.
- Linux/Wine: untested.

## Credits and licence

MIT ([LICENSE](LICENSE)). The code is written with AI (Claude, by Anthropic) and tested in game. No third-party code.
How it works: [TECHNICAL.md](TECHNICAL.md). Changes: [CHANGELOG.md](CHANGELOG.md).
