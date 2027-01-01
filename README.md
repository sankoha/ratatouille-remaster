<div align="center">

<img src="docs/ratatouille-logo.png" width="460" alt="Ratatouille logo">

# RemyMaster

**Ratatouille (2007 PC), remastered — 4K, ultrawide, HD textures, HD cutscenes and modern PC fixes.**

[![Download](https://img.shields.io/github/v/release/sankoha/ratatouille-remaster?style=for-the-badge&label=Download&color=b02a1e)](https://github.com/sankoha/ratatouille-remaster/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/sankoha/ratatouille-remaster/total?style=for-the-badge&color=e08a2e)](https://github.com/sankoha/ratatouille-remaster/releases)
[![Windows](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D6?style=for-the-badge&logo=windows&logoColor=white)](#what-you-need)
[![License](https://img.shields.io/badge/License-MIT-2ea44f?style=for-the-badge)](LICENSE)

<img src="docs/launcher.png" width="560" alt="RemyMaster launcher">

</div>

**RemyMaster** is a free, fan-made remaster of the 2007 PC version of **Ratatouille**. It gives the original game 4K and ultrawide support, HD textures, optional HD cutscenes, remastered music and dialogue, and fixes for modern Windows — all from one simple launcher.

It installs into your own game folder. **No game files are included** — you need your own copy of Ratatouille for PC.

> **1.4 is the current version (tagged in the repository and staged in the live test folder).** It folds in the 1.3 launcher polish (quick presets, profile reset, display-scaling warning, cursor auto-hide, legible FPS counter), the HD text work (uncompressed font atlases with mips, Path A), plus a sampler mip-filter fix, the hook **v0.14** fixes for coloured key prompts, gamepad A/B/X/Y prompt logos and the gamepad camera, and the cutscene proxy **v0.10** (raw-JPEG prefetch ring + WIC decode on 3 workers) for the cutscene stutter (launcher **v1.0**, hook **v0.14**, cutscene proxy **v0.10**, Doctor **v1.4**; 50 patch sites, `35 ok, 0 failed` on both verified builds). **The download below is still the public 1.2 release** — the 1.4 package has not been uploaded yet; the public package stays on hold until the remaining release-gate items in [ROADMAP.md](ROADMAP.md) are done.

## ✨ Features

- 🖥️ **4K and ultrawide** — 3840×2160, 3440×1440, 2560×1440, 1920×1080, or your desktop resolution; borderless, windowed or fullscreen
- ⚡ **Smooth and uncapped** — optional FPS cap (default 165), VSync toggle, wider FOV (95 / 100 / 112), on-screen FPS counter that scales with resolution
- 🎨 **HD art** — 326 AI-upscaled 3D textures plus 6 HD menu and UI images
- 🎬 **Optional HD cutscenes** — all 26 cutscenes upscaled to 2048 px
- 🎵 **Remastered audio** — 18 music tracks and 270 dialogue lines in clean 48 kHz / 16-bit quality
- 🛠️ **Modern PC fixes** — gamepad confirm/jump, alt-tab crash fix, save/profile fix, disc-free launch, tutorial popup fix, cursor clipping + auto-hide
- 🎛️ **Easy launcher** — one-click **Performance / Balanced / Quality** presets, **Reset profile**, a warning when Windows display scaling shrinks Desktop (auto), and a Play button that remembers your last settings. Safe defaults on any monitor.

## 📥 Download

Head to the **[Releases page](https://github.com/sankoha/ratatouille-remaster/releases/latest)** and grab the latest Core file.

| File | Size | What it is |
|---|---|---|
| **`RemyMaster-1.2-Core.rar`** | ~111 MB | **Required.** Everything you need: launcher, HD textures, HD menu art, remastered audio, cutscene support and install/repair tools. |
| **`RemyMaster-1.0-HD-Cutscenes.part1–4.rar`** | ~7.1 GB total | **Optional.** All 26 cutscenes upscaled to 2048 px. Unchanged since 1.0 — get it from the [v1.0 release](https://github.com/sankoha/ratatouille-remaster/releases/tag/v1.0). |

The Core download is a complete remaster on its own. Skip the big cutscene pack if you are happy with the original cutscenes — the game still works normally.

Want to see it first? The **[gallery](docs/GALLERY.md)** shows the launcher, the chef's-seal art before/after and HD samples from the packs.

## ✅ What you need

- **Windows 10 or 11 (64-bit)** with a DirectX 9 graphics card
- Your own copy of **Ratatouille (2007 PC)**
- About **0.5 GB** free for Core (about **8 GB** more with HD cutscenes — keep ~16 GB free while extracting them)
- **WinRAR, 7-Zip or PeaZip**

## 🚀 Install in 3 steps

1. **Extract `RemyMaster-1.2-Core.rar`** into your Ratatouille game folder (the one with `Rat\overlay.exe` inside). Merge folders when Windows asks.
2. **Run `install.bat`** once from that folder. It saves your original Bink decoder and sets up the HD-cutscene support. If the game is in `C:\Program Files (x86)`, right-click `install.bat` → **Run as administrator**.
3. **Start `RemyMaster.exe`** and press **Play Ratatouille**. Use this from now on instead of `Rat\overlay.exe`.

That's it! The first launch opens borderless at your desktop resolution with FOV 100 and a 165 FPS cap.

- **On a 4K screen?** Pick **3840 × 2160 (4K)** in the launcher if the picture does not fill the screen. Keep FOV at 100.
- **On a 21:9 ultrawide?** Pick **3440 × 1440** and FOV **112**.
- **Want HD cutscenes?** Extract all four cutscene parts into the same game folder so `_cutscenes\` sits next to `Rat\`. Details are in [INSTALL.md](INSTALL.md).

The full step-by-step guide, quick fixes and FAQ are in **[INSTALL.md](INSTALL.md)** (also included in the download as `INSTALL.txt`).

## 🎮 Does it work with my copy?

**Two 2007 PC executables are fully verified today — not every copy.** RemyMaster checks your `Rat\overlay.exe` before changing anything and falls back safely when it does not recognise the file:

| Your `Rat\overlay.exe` | What happens |
|---|---|
| **2007 PC executable, no-CD variant**, SHA-256 starts `93B29AC6…` (carries a `TNT Forever!` header marker) | ✅ **Verified** — full remaster, tested at 1080p, 1440p, 3440×1440 and 4K |
| **Original 2007 PC disc executable**, SHA-256 starts `62488A01…` (the unmodified file that asks for the game disc) | ✅ **Verified** — full remaster, tested at 1080p, 1440p, 3440×1440 and 4K. The disc-check patch is already present in this file, so RemyMaster says so in the log instead of rewriting it |
| Any other PC build | 🛡️ **Vanilla safe mode** — nothing is changed and the game runs as normal. **Compatibility mode** is experimental and not guaranteed to work |

So both 2007 executables above get the full remaster; other copies are **safe** (nothing is patched blind) but full support is not promised. The launcher shows the result in its status card. You can also run `RemyMaster-Doctor.exe` or click **Save build report**, then share the report in a GitHub issue. It contains only hashes, file sizes and compatibility checks — no game files and no personal data. See [docs/TESTED-BUILDS.md](docs/TESTED-BUILDS.md) for test details and [CHANGELOG.md](CHANGELOG.md) for what changed from 1.1 (which called the no-CD file “Retail 2007 PC”).

## 🔧 Need help?

- **Read [INSTALL.md](INSTALL.md)** for quick fixes and the FAQ.
- **Something went wrong?** Check `remymaster.log` next to `RemyMaster.exe` — the last lines usually say what happened.
- **Changing your mind?** Run `uninstall.bat`. It restores your original Bink decoder and removes RemyMaster's files. Your saves are never touched.
- **Found a bug, or have an untested game build?** [Open an issue](https://github.com/sankoha/ratatouille-remaster/issues) and attach `RemyMaster-diagnostics.txt` and your `remymaster.log`. Do not upload game files.

## 📚 Documentation

| Doc | What's inside |
|---|---|
| [INSTALL.md](INSTALL.md) | Step-by-step install, optional HD cutscenes, repair, uninstall, troubleshooting, FAQ |
| [docs/GALLERY.md](docs/GALLERY.md) | Launcher, before/after chef's seal, HD pack and cutscene samples |
| [docs/TESTED-BUILDS.md](docs/TESTED-BUILDS.md) | Verified game builds and how build checking works |
| [docs/CUTSCENE-SUPPLY.md](docs/CUTSCENE-SUPPLY.md) | How owners of other releases can supply the original `.bik` movies for HD cutscenes |
| [docs/LOCALISATION.md](docs/LOCALISATION.md) | What is known (and not yet tested) for non-English copies |
| [docs/IDEAS.md](docs/IDEAS.md) | Clear, simple re-enhancements: done in 1.4 and candidates for later |
| [docs/MANUAL.md](docs/MANUAL.md) | Full technical manual: every feature, fix, patch and tool |
| [CHANGELOG.md](CHANGELOG.md) | What changed in each release |
| [ROADMAP.md](ROADMAP.md) | What's planned next |

## ⚖️ Credits & legal

RemyMaster is a free, non-commercial fan project. It is **not affiliated with or endorsed by** Pixar, Disney, THQ or Asobo Studio. Ratatouille and all original game assets belong to their respective owners.

**No original game files are distributed.** You need your own legal copy of Ratatouille for PC. The HD textures, cutscene frames and remastered audio are derivatives of the original game art and audio and remain subject to the original rights holders.

Our own code is released under the MIT License — see [LICENSE](LICENSE).

<details>
<summary><b>Developer notes</b> (repository layout and building)</summary>

- `src/launcher/` — `RemyMaster.exe`: settings GUI and injector
- `src/hook/` — `remymaster.dll`: runtime patches, D3D9 limiter, HD texture and 2D/UI overrides
- `src/common/` — shared build fingerprint, signature table and PE/IAT helpers
- `src/doctor/` — `RemyMaster-Doctor.exe`: build and installation report
- `src/binkw32/` — HD cutscene proxy
- `tools/` — texture/audio/cutscene pipelines, `gen_sites.py`, `stability_matrix.ps1`, `check_build_report.py`, `make_release.ps1`, flow probes
- `docs/` — manual and tested-builds table; `packaging/` — player release files
- `_hd/`, `_hd_2d/`, `build/` — generated HD packs and compiled binaries

Build all three targets with `build.bat` (MSVC 2022 x86, C++17; outputs in `build/`). The technical deep dive is in [docs/MANUAL.md](docs/MANUAL.md).

</details>
