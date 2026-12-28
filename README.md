# RemyMaster - Ratatouille PC Remaster Suite

A free, fan-made remaster of the 2007 PC release of **Ratatouille** (`overlay.exe`).
Release **1.1 "Works Everywhere"** (2026-12-28) - launcher **v0.7** + runtime hook **v0.10**.
Brings the game to **4K UHD (3840x2160), 3440x1440 ultrawide and 165 fps**
with 4x AI HD textures, HD 2D/UI plates, optional 4x AI cutscenes, remastered
audio and a stack of modern-Windows and controller fixes - while keeping the
charm of the original.

> Not affiliated with Pixar, Disney, THQ or Asobo Studio. You need to own the
> game. No original game files are distributed here.

## Download

| File | Size | Needed? | What it is |
|---|---|---|---|
| **`RemyMaster-1.1-Core.rar`** (Releases page) | ~112 MB | **Yes** | The whole mod: launcher, hook DLL, `RemyMaster-Doctor.exe`, HD textures (`_hd\`), HD 2D/UI plates (`_hd_2d\`), remastered audio (`_extras\audio_hq\`), cutscene proxy, `install.bat`, `cutscenes.bat`, `uninstall.bat`. |
| `RemyMaster-1.0-HD-Cutscenes.part1.rar` ... `part4.rar` (on the [v1.0 release page](https://github.com/sankoha/ratatouille-remaster/releases/tag/v1.0)) | ~7.6 GB | **Optional** | 38,197 AI-upscaled cutscene frames (2048 px). Unchanged since 1.0. Needs all 4 parts. Skip it and the game plays the original cutscene video. |

Download **`RemyMaster-1.1-Core.rar`** from this release; the optional HD-cutscene parts are the unchanged 1.0 assets on the [v1.0 release page](https://github.com/sankoha/ratatouille-remaster/releases/tag/v1.0).

## Install in 3 steps

1. **Extract `RemyMaster-1.1-Core.rar`** into your Ratatouille game folder
   (the one with `Rat\overlay.exe` inside).
2. **Double-click `install.bat`** once (installs the cutscene proxy; keeps your
   original Bink DLL as `Rat\binkw32_orig.dll`). Repair later with
   `install.bat /repair`; the optional HD cutscene pack can be toggled with
   `cutscenes.bat` / `cutscenes.bat /off` / `cutscenes.bat /status`.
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
build compatibility, quick fixes, FAQ and uninstall steps.

### Supported PC builds (v1.1 "Works Everywhere")

- **Verified build:** the **2007 retail PC release** - `Rat\overlay.exe`,
  4,339,232 bytes, SHA-256
  `93B29AC6DF5F12A1C2AF894CB2B44FE037D39E26C7FA08A50137410D4D943A47`
  (49/49 patch sites at the expected RVAs; stability matrix PASS at
  1920x1080, 2560x1440, 3440x1440 and 3840x2160).
- **Different file hash, same patch-site layout:** the hook checks the 49 site
  signatures in memory; if all match, every patch runs normally
  (`same patch-site layout as retail -> normal mode`).
- **Unknown layout:** on an unrecognised `overlay.exe` the hook enters
  **vanilla safe mode** - nothing is patched, the game still starts, and the
  log says `WARNING unknown build layout - all patches skipped, game runs
  vanilla`. The launcher shows the build verdict in its status card.
- **Compatibility mode (opt-in, experimental):** tick **Compatibility mode
  (untested builds)** in the launcher (or set `compat_mode=1` in
  `remymaster.ini` / `REMYMASTER_COMPAT=1`) to relocate each patch site by its
  unique masked signature. Sites without a unique signature are skipped and
  logged; known-risky hooks that depend on fixed addresses stay skipped.
  Report results before relying on it.
- **Help us add your build:** press **Save build report** in the launcher (or
  run `RemyMaster-Doctor.exe`) and attach `RemyMaster-diagnostics.txt` to a
  GitHub issue. It contains hashes, file sizes and site checks only - no game
  files. The tested-builds table lives in [docs/TESTED-BUILDS.md](docs/TESTED-BUILDS.md).

## What is in 1.1

- **Multi-build support:** SHA-256 build fingerprint for retail, in-memory
  49-site layout check, safe vanilla mode on unknown builds, opt-in signature
  relocation with per-site logging, and a tested-builds table.
- **RemyMaster-Doctor.exe:** standalone diagnostics tool - build fingerprint,
  site-by-site match/relocation table, installed-file check, plain-text report
  (`--out`, `--quiet`, `--no-wait`). Never touches the game.
- **Launcher v0.7:** live build verdict in the status card, **Save build
  report** link, **Compatibility mode (untested builds)** toggle (15 toggles),
  and `compat_mode` written to `remymaster.ini`.
- **Installer helpers:** `install.bat` (install / `/repair` / `/nocutscenes` /
  `/silent`), `cutscenes.bat` (`/on` / `/off` / `/status`), `uninstall.bat`
  (restores the original Bink DLL, removes our files, optionally deletes
  `_cutscenes\`; never touches `Rat\` game data or saves).
- **Automated stability matrix:** `tools\stability_matrix.ps1` runs isolated
  copies at 1080p, 1440p, 3440x1440 and 4K, checks build verdict, `done: 34 ok,
  0 failed`, `READY`, D3D9 device size and back-buffer dump size. All four
  profiles PASS with launcher v0.7 + hook v0.10.
- **Everything from 1.0:** 4K UHD, 3440x1440 (21:9), FOV presets, uncapped FPS
  + limiter, 326 AI 3D textures, 6 HD 2D/UI plates, optional 2048 px HD
  cutscenes, HQ audio, gamepad/alt-tab/save fixes, disc-free launch.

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

## Documentation

| Doc | What it covers |
|---|---|
| [INSTALL.md](INSTALL.md) | Player install guide: download, 3 steps, optional HD cutscenes, repair/uninstall helpers, build compatibility, checklist, FAQ, report-your-build. |
| [docs/TESTED-BUILDS.md](docs/TESTED-BUILDS.md) | Which `overlay.exe` builds are verified, how the three build verdicts work, what compatibility mode relocates/skips, how to report a new build. |
| [docs/MANUAL.md](docs/MANUAL.md) | Full technical manual: every fix, patch site, texture pipeline, 2D gate, audio, cutscene pipeline, build fingerprint/relocation, rollback, file layout. |
| [CHANGELOG.md](CHANGELOG.md) | What changed in 1.1 and 1.0. |
| [ROADMAP.md](ROADMAP.md) | Remaining work after 1.1 (HD/crisp text, remaining HUD/UI art, 21:9 HUD, quality presets, PS2 repaint v2, ...). |
| [LICENSE](LICENSE) | MIT for our code; fan-asset note for the generated packs. |

## Repository layout

```
src/launcher/main.cpp     RemyMaster.exe: settings GUI + injector + build verdict/report
src/hook/hook.cpp         remymaster.dll: build check, patches, D3D9 limiter, HD texture/2D overrides
src/common/rm_common.h    shared build fingerprint / signature / IAT helpers (header-only)
src/common/sites_table.h  generated 49-site signature table (tools/gen_sites.py)
src/doctor/main.cpp       RemyMaster-Doctor.exe: build fingerprint + installation report
src/binkw32/              HD cutscene proxy (v0.7)
tools/                    DDS/DXT tools, AI pack builder, cutscene/audio scripts, gen_sites.py, stability_matrix.ps1
remymaster.ini            developer's tuned config (3440x1440, FOV 112, 165 fps cap)
packaging/                player release files: INSTALL.txt/.md, README, MANUAL, remymaster.ini,
                          install.bat, cutscenes.bat, uninstall.bat
_hd/                      326 AI HD 3D textures       (also in Core.rar)
_hd_2d/                   6 AI HD 2D/UI bitmaps        (also in Core.rar)
build/                    RemyMaster.exe (v0.7), remymaster.dll (v0.10), RemyMaster-Doctor.exe
docs/                     MANUAL.md, TESTED-BUILDS.md
```

Dev-only folders (original-game backup, source art, experiments, 7.6 GB
cutscene frames) stay out of git - see `.gitignore`.
