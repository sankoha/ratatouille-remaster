# RemyMaster - Ratatouille PC Remaster Suite

A free, fan-made remaster of the 2007 PC release of **Ratatouille** (`overlay.exe`).
Launcher **v0.6b** + runtime hook **v0.9**. Brings the game to **4K UHD (3840x2160),
3440x1440 ultrawide and 165 fps** with 4x AI HD textures, HD 2D/UI plates,
optional 4x AI cutscenes, remastered audio and a stack of modern-Windows and
controller fixes - while keeping the charm of the original.

> Not affiliated with Pixar, Disney, THQ or Asobo Studio. You need to own the
> game. No original game files are distributed here.

## Download

| File | Size | Needed? | What it is |
|---|---|---|---|
| **`RemyMaster-1.0-Core.rar`** (Releases page) | ~111 MB | **Yes** | The whole mod: launcher, hook DLL, HD textures (`_hd\`), HD 2D/UI plates (`_hd_2d\`), remastered audio (`_extras\audio_hq\`), cutscene proxy, `install.bat`. |
| `RemyMaster-1.0-HD-Cutscenes.part1.rar` ... `part4.rar` | ~7.6 GB | **Optional** | 38,197 AI-upscaled cutscene frames (2048 px). Needs all 4 parts. Skip it and the game plays the original cutscene video. |

Grab everything from the **Releases** page of this repository.

## Install in 3 steps

1. **Extract `RemyMaster-1.0-Core.rar`** into your Ratatouille game folder
   (the one with `Rat\overlay.exe` inside).
2. **Double-click `install.bat`** once (installs the cutscene proxy; keeps your
   original Bink DLL as `Rat\binkw32_orig.dll`).
3. **Double-click `RemyMaster.exe`** and press **Play Ratatouille**.

That's it - the HD-cutscene pack is purely optional, and installing it is just
extracting `part1.rar` into the same folder.

**First launch is safe on any monitor:** the shipped config starts borderless
at your **desktop resolution** with **FOV 100** (16:9) and a 165 fps cap. On a
**4K (3840 x 2160)** display, pick `3840 x 2160 (4K)` in the launcher if
Desktop (auto) does not fill the screen (common with Windows display scaling);
keep FOV `100`. On a **21:9 ultrawide**, pick `3440 x 1440` and FOV `112` before
pressing Play.

**New here? Read the friendly [INSTALL.md](INSTALL.md) guide** - it has the
folder layout, an optional-cutscenes walkthrough, a first-launch checklist,
quick fixes, FAQ and uninstall steps.

### Supported PC build

Built and tested on the **2007 retail PC release**: `Rat\overlay.exe`,
4,339,232 bytes, SHA-256
`93B29AC6DF5F12A1C2AF894CB2B44FE037D39E26C7FA08A50137410D4D943A47`.
On any other PC build every patch verifies its bytes first and skips safely
(the log shows `FAIL` lines, the game runs vanilla, nothing is corrupted).
Got a different build? Please open an issue with your `overlay.exe` SHA-256
and `remymaster.log` - multi-build support is on the roadmap.

## What is in 1.0

- **Display & speed:** 4K UHD (3840x2160), 3440x1440 (21:9), 2560x1440,
  1920x1080 or desktop size, borderless or windowed, FOV 95 / 100 / 112,
  uncapped frame rate + limiter (default 165), 16x anisotropic filtering, far
  view distance, max LOD, device-loss recovery.
- **HD art:** 326 pure-AI 4x 3D textures (`_hd\`), 6 AI-upscaled 2D/UI plates
  (`_hd_2d\`: legal notice, title logos, gold menu frame, chef hat, loading
  painting) with a dialog-gated override so HD bitmaps never leak into the
  wrong screen.
- **Optional HD cutscenes:** Bink proxy v0.7 with prefetch ring; 26 clips
  restored and AI-upscaled (38,197 frames at 2048 px, JPEG q92).
- **HQ audio:** classical-DSP remaster (no AI) of 18 music tracks + 270
  dialogue lines to 48 kHz / 16-bit, served in-game by block-hash lookup.
- **Input & stability fixes:** gamepad A confirm/jump mirror, tutorial popup
  dismissable with Enter/Space/click, alt-tab device-loss crash fix,
  "File corrupted" / profile-creation fix (`Rat\thumb.png`), disc-free launch,
  shadow draw-order bugfix, borderless fixes.
- **Launcher:** custom Paris-bistro / cookbook GUI, live log, 14 toggles,
  Play button. Text stays at the engine's original 1.00 layout.

## Documentation

| Doc | What it covers |
|---|---|
| [INSTALL.md](INSTALL.md) | Player install guide: download, 3 steps, optional HD cutscenes, checklist, FAQ, uninstall, report-your-build. |
| [docs/MANUAL.md](docs/MANUAL.md) | Full technical manual: every fix, patch site, texture pipeline, 2D gate, audio, cutscene pipeline, rollback, file layout. |
| [CHANGELOG.md](CHANGELOG.md) | What changed in 1.0. |
| [ROADMAP.md](ROADMAP.md) | Post-1.0 work list (multi-build support, HD text, remaining HUD/UI art, 21:9 HUD, PS2 repaint v2, ...). |
| [LICENSE](LICENSE) | MIT for our code; fan-asset note for the generated packs. |

## Repository layout

```
src/launcher/main.cpp     RemyMaster.exe: settings GUI + injector
src/hook/hook.cpp         remymaster.dll: patches + D3D9 limiter + HD texture/2D overrides
src/binkw32/              HD cutscene proxy (v0.7)
tools/                    DDS/DXT tools, AI pack builder, cutscene pipeline, audio remaster scripts
remymaster.ini            developer's tuned config (3440x1440, FOV 112, 165 fps cap)
packaging/                player release files: INSTALL.txt/.md, README, MANUAL, install.bat
                          and the public default remymaster.ini (desktop resolution, FOV 100)
_hd/                      326 AI HD 3D textures       (also in Core.rar)
_hd_2d/                   6 AI HD 2D/UI bitmaps        (also in Core.rar)
build/                    RemyMaster.exe (v0.6b), remymaster.dll (v0.9)
docs/MANUAL.md            full technical manual
```

Dev-only folders (original-game backup, source art, experiments, 7.6 GB
cutscene frames) stay out of git - see `.gitignore`.
