# Captain Hope

An enhanced PC launcher for the Mega Drive game *Captain America and the Avengers*, to use with **your own ROM**.
Free, unofficial fan project, not affiliated with Marvel, Data East or SEGA.

> **No ROM is included, and no game code or graphics.** Please do not ask for ROMs here. All launcher art is original.

![The launcher](images/launcher.jpg)

## Install (Windows 10 or 11, 64-bit)
1. Download [**CaptainHope.exe**](../../raw/main/CaptainHope.exe) and put it in its own folder (or get the zip from [**Releases**](../../releases/latest)).
2. Run it: nothing to install.
3. Choose **Add my ROM**, or drop your ROM on the window. You only do this once.

| Game | Version | Size | CRC32 | SHA-1 |
|---|---|---|---|---|
| Captain America and the Avengers | Europe | 1 MB | `43225612` | `66ec647175251d8c109c6c21440d415e13e14001` |

Windows may show a SmartScreen warning because the program is not signed: **More info > Run anyway**.
The launcher starts in French. For English: **OPTIONS > LANGUE**.

**With RecompLauncher:** `recomplauncher.json` is in the zip.

## Features
- Sharp picture up to 4K: outlines redrawn (xBRZ) or original square pixels
- Original 4:3 or stretched 16:9, 60 Hz or 50 Hz
- Rewind and fast forward (2x, 4x or 8x)
- No sprite flicker
- One or two players, gamepads, remappable keyboard
- God mode, infinite credits, level select, one-hit kills
- Save with F8, load with F9
- Your own picture in the launcher: drop an image on the menu
- Launcher in French and English (the game itself is in English)

![Display options](images/options.jpg)

## Default controls
| | Player 1 | Player 2 | Gamepad |
|---|---|---|---|
| Move | Arrows | I J K L | D-pad or stick |
| Attack | A (Q on AZERTY) | G | X |
| Jump | S | H | A |
| Shoot (jump + attack) | D | N | B or Y |
| Start | Enter | Backspace | Start |
| Fast forward | F | | Right trigger |
| Rewind | R | | Left trigger |

Esc: menu and pause. Alt+Enter: full screen.

## How it works
This is not a hand-written decompilation. The program runs the original game code from your ROM with the Musashi 68000 core
and a video engine written for this project.

## Command line
`--rom=FILE`, `--data=FOLDER` (settings and save), `--jouer` (start the game right away).

## Build (developers only)
Players do not need this. On Linux or WSL with mingw-w64 and `SDL2-devel-2.30.9-mingw`:

```sh
cd code-source
SDL=path/SDL2-2.30.9/x86_64-w64-mingw32 sh construire_windows.sh
```

## License
GPLv3 (see `LICENSE`), because of xBRZ. Also used: Musashi (MIT), ymfm (BSD), superzazu's z80 (MIT), stb (public domain), SDL2 (zlib),
and the Bangers and Comic Neue fonts (OFL, see `code-source/res/polices`).

The game, its characters and its images belong to their owners and are not covered by this license.

---
🇫🇷 Notice en français : [LISEZ-MOI.txt](LISEZ-MOI.txt)
