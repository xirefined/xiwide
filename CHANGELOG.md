# Changelog

## 0.1.0 (2026-11-29)

- The 3D picture in the shape of the screen. The game projects some scenes for another screen shape: on a 16:9
  screen the character creator's scene is projected for 4:3 (a third too wide), and the world for 1.686 (about 5% too
  wide). xiwide gives the game's perspective builder the screen's shape, so the game's own copy of the projection,
  and what the game places by it (the glow of lamps and lanterns), match the picture; and corrects any perspective
  projection still made for another shape as it reaches the graphics card. The game's 2D and the characters'
  shadows are left as they are.
- `/xw on|off` (remembered, on by default), `/xw` (what it has done), `/xw report`, `/xw update`.
- Tested on Windows' Direct3D 8 and DXVK, with the game's own code (`FFXiMain.dll` of 2026-11-02).
