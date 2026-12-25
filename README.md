# Streets of Rage 4 High-Hz Proxy (Experimental)

Unlocks rendering to 240Hz+ during active gameplay (automatic fallback to 60Hz in menus) with sub-frame interpolation for the camera, `AnimatedSprite` entities, and ground blob shadows (`0x00127250`), while keeping 60Hz physics, hitboxes, and frame data intact.

## Warnings & What to Expect
- **Hand-drawn animations (why it can feel subtle or "blurry"):** *Streets of Rage 4* uses hand-drawn artwork at a lower effective pose cadence (~12–15 FPS) plus painted motion/smear streaks on fast foreground props (such as the passing train bridge). Position interpolation smooths quad movement and removes 60Hz positional judder, but it cannot invent missing between-frame drawings—so slow walks can still feel softer than pixel-art titles.
- **Steam x64 offset lock:** Hooks target specific `SOR4.exe` offsets (`FramePacer` at `0x005788ED`, `GameDrawer.begin_cam` at `0x003B71B0`, `AnimatedSprite.draw` at `0x00123A30`, `GroundBlobShadow` at `0x00127250`). Game updates can break hooks or crash.
- **Remaining unhooked paths:** Secondary quad paths (`0x00131830` and `0x005D0CE0`) are not interpolated.
- **Single-player & hotkey caveats:** Intended for local/single-player testing only. `F7`, `F9`, and `F10` rely on global key polling and can overlap with overlay or capture shortcuts.

## Install & Hotkeys
1. Copy `bcrypt.dll` into `...\Streets of Rage 4\x64\`.
2. Hotkeys: `F9` = High-Hz/60Hz, `F10` = Camera Interp, `F7` = Sprite + Shadow Interp.
3. Optional build command (MinGW `g++`, x64):
   `g++ -shared -O2 -static-libgcc -static-libstdc++ proxy.cpp bcrypt.def -o bcrypt.dll`

## Uninstall
Delete `bcrypt.dll` (and `SOR4_240Hz.log` if generated) from `x64\`, or run **Verify integrity of game files** in Steam.

## Credits & AI Disclosure
Developed and reverse-engineered iteratively with Gemini, then verified locally against the Steam x64 build of *Streets of Rage 4*.
