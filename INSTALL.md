# RemyMaster — Installation Guide (1.5 development build)

**Short version:** download the Core archive from the [Releases page](https://github.com/sankoha/ratatouille-remaster/releases/latest), extract it into your Ratatouille game folder, run **`install.bat`** once, then start the game with **`RemyMaster.exe`**. That's the whole install. Everything below is extra detail.

> **Which version is this?** The public download is **1.2 "Verified Builds"** (`RemyMaster-1.2-Core.rar`, launcher v0.8, hook v0.11, Doctor v1.2). **1.5 is in development** (launcher v1.0, hook v0.14, Doctor v1.5; it folds in the 1.3 launcher/hook polish, the 1.4 HD text work and the hook v0.14 coloured key-prompt/gamepad fixes) and is not published yet; this guide describes the 1.5 build in the repository branch. Until 1.5 is released, the 1.2 package and its in-archive guide are what you get from the Releases page — differences are marked below.

---

## 1. What you need

- **Ratatouille for PC (2007)** — two PC executables are verified: the common no-CD 2007 PC file and the original disc executable (see below).
- **Windows 10 or 11 (64-bit)** with a DirectX 9 graphics card.
- **Disk space:** about 0.5 GB for the core remaster. Only if you also want the optional HD cutscenes: about 7.6 GB once extracted, and keep about 15.5 GB free while extracting them.
- **WinRAR, 7-Zip or PeaZip** to open the `.rar` downloads.

### Will it work with my copy of the game?

RemyMaster checks your `Rat\overlay.exe` before changing anything:

- **2007 PC executable, no-CD variant — SHA-256 `93B29AC6…D943A47`** → everything works. The launcher shows a green **“Build verified: 2007 PC no-CD variant (50/50 sites)”** card. (This is the file 1.1 called “Retail 2007 PC”; it carries a `TNT Forever!` header marker and modified disc-check code. In 1.2 the card read 49/49.)
- **Original 2007 PC disc executable — SHA-256 `62488A01…37CA73`** (the unmodified file that asks for the game disc) → everything works too. The launcher shows a green **“Build verified: 2007 PC original disc (49/50 sites)”** card. The one differing site, `disc.bypass3`, is already patched in this file, so the log says `already applied (no change needed)` and the game starts without the disc prompt. Tested at 1080p, 1440p, 3440×1440 and 4K. (In 1.2 the card read 48/49.)
- **Any other PC build** (other localisation, demo, repack) → the game starts in **vanilla safe mode**: nothing is patched, so it runs like the unmodified game. Compatibility mode is experimental and not guaranteed to work. Please [report the build](#10-help-us-support-your-copy) so it can be tested.

Nothing is ever written over unexpected bytes: untested builds fall back to vanilla instead of being patched blind. **Full support is verified for the two executables above, not for every copy.** For test details, see [docs/TESTED-BUILDS.md](docs/TESTED-BUILDS.md).

## 2. What to download

| File | Size | Do I need it? | What is in it |
|---|---|---|---|
| **`RemyMaster-1.2-Core.rar`** (public 1.2 release; the 1.5 archive name and size will be announced with its release; the repo's `tools\make_release.ps1 -WithCutscenes` can also add the optional generated HD cutscene frames) | ~111 MB | **Yes** | Launcher, runtime hook, Doctor tool, HD textures, HD 2D/UI images, remastered music and dialogue, cutscene support, and the install/repair/uninstall helpers. |
| **`RemyMaster-1.0-HD-Cutscenes.part1.rar` … `part4.rar`** | ~7.1 GB total | **Optional** | All 26 cutscenes upscaled to 2048 px. Unchanged since 1.0 — download from the [v1.0 release page](https://github.com/sankoha/ratatouille-remaster/releases/tag/v1.0). |

The Core download is a complete remaster on its own. The HD-cutscene pack is a bonus for people who want sharper movies. Skip it and the game plays its original cutscene videos.

## 3. Install in 3 steps

### Step 1 — Find your game folder

This is the folder that contains `Rat\overlay.exe`. Common places:

- A retail DVD install, usually under `C:\Program Files (x86)\...` (yours may differ)
- A custom folder, for example `G:\Games\Ratatouille`

Inside it you should see the `Rat\` and `LIBPC_Common\` folders.

### Step 2 — Extract Core into it

Right-click the Core archive (`RemyMaster-1.2-Core.rar` today, `RemyMaster-1.5-Core.rar` once 1.5 is released) → **Extract to...** → pick your game folder. Click **Yes** when Windows asks to merge folders.

When you are done, the folder looks like this:

```
Ratatouille\
  RemyMaster.exe        <- double-click this from now on
  RemyMaster-Doctor.exe build check + diagnostics
  remymaster.dll
  remymaster.ini
  install.bat           install / repair helper
  cutscenes.bat         HD cutscene helper (/on, /off, /status)
  uninstall.bat         clean removal helper
  README.md  INSTALL.txt  MANUAL.md  TESTED-BUILDS.md
  _hd\                   HD 3D textures (326 files)
  _hd_2d\                HD menu and UI images
  _extras\audio_hq\      remastered music and dialogue
  _bink_proxy\           HD cutscene support (set up by install.bat)
  Rat\                   your game (not modified by extraction)
  LIBPC_Common\          your game (not modified by extraction)
```

### Step 3 — Run `install.bat` once

Double-click **`install.bat`** in the game folder. It checks the files, saves your original Bink decoder as `Rat\binkw32_orig.dll`, and sets up the HD-cutscene proxy. You should see `[RemyMaster] Done.` — press any key to close.

- Running it again is harmless. It never overwrites your original backup.
- If the game is in `C:\Program Files (x86)`, right-click `install.bat` → **Run as administrator**.
- `install.bat /repair` re-checks everything and reinstalls the cutscene proxy.
- `install.bat /nocutscenes` leaves your Bink decoder alone.

## 4. Play

Double-click **`RemyMaster.exe`** and press **Play Ratatouille**.

- The first start writes `remymaster.log` next to `RemyMaster.exe`. On either verified 2007 PC executable, a healthy launch ends with `done: 35 ok, 0 failed` and `READY` in 1.5/1.3 (34 ok in 1.2, which had 49 sites).
- The status card in the launcher shows your build result:
  - **Green** — verified build: `2007 PC no-CD variant (50/50 sites)` or `2007 PC original disc (49/50 sites)` in 1.5/1.3 (49/49 and 48/49 in 1.2). Full remaster.
  - **Amber** — unknown file with the same 50-site layout; normal mode. Not yet seen on a real file.
  - **Red** — unknown layout; the game runs in vanilla safe mode until you try Compatibility mode or report the build.
  - **Used 1.1 before?** 1.1 called the no-CD file “Retail 2007 PC” and showed the original disc executable as red/unknown. 1.2 names both verified builds accurately and supports both.
- Shipped defaults are safe on any monitor: **borderless at your desktop resolution**, FOV **100**, 165 FPS cap, HD textures, HD 2D/UI, remastered audio, FPS counter. This matches the **Balanced** quick preset.
- **Quick presets (1.3+, in 1.5):** the strip above Play sets **Performance** (HD textures, far view and anisotropic off; uncapped, no FPS limit, VSync off), **Balanced** (the defaults above) or **Quality** (HD textures, far view and anisotropic on; uncapped, no FPS limit, VSync on). The active preset is highlighted; press Play or Save settings to keep it.
- **Reset profile (1.3+):** restores every launcher option to the shipped defaults and saves `remymaster.ini`.
- **4K (3840 × 2160) owners:** if `Desktop (auto)` does not fill the screen, the Display card shows a red **Windows display scaling** warning with the real panel size — click it to switch to the full panel. You can also pick the **3840 × 2160 (4K)** preset. Keep FOV at 100. If your panel is 60 Hz, tick **VSync** or choose a 60 FPS cap.
- **21:9 ultrawide owners:** set Resolution to **3440 × 1440** and FOV to **112**.
- **Cursor (1.3+):** **Cursor fixes (clip + auto-hide)** keeps the OS pointer inside the game window and hides it while you play (the game draws its own pointer in menus). If a screen ever needs the normal Windows arrow, untick this row.
- **Untested PC build?** If the status card is red, tick **Compatibility mode (untested builds)** and press Play. The log will show which parts could be applied. If anything looks wrong, untick it again — the game still runs normally in vanilla mode.
- **Important:** always start the game with **`RemyMaster.exe`**, not `Rat\overlay.exe`. Starting `overlay.exe` directly runs the game without the remaster.

## 5. Optional: HD cutscenes (7.1 GB)

The HD cutscene pack is optional and unchanged since 1.0.

1. Download all four files **`RemyMaster-1.0-HD-Cutscenes.part1.rar` … `part4.rar`** from the [v1.0 release page](https://github.com/sankoha/ratatouille-remaster/releases/tag/v1.0) into one folder.
2. Right-click **`part1.rar`** → **Extract to...** → your game folder (the same folder from Step 2). WinRAR and 7-Zip pick up the other three parts automatically.
3. You now have a `_cutscenes\` folder next to `Rat\` with 26 clip folders inside.
4. Nothing else to configure — the next launch uses the HD frames.

Good to know:

- The original movie files must exist in `Rat\VIDEOS\NTSC\*.bik`. Some of these are on disc 2 of the 2007 DVD release. They are original game data and are **not** included in the download. For other releases, see **[docs/CUTSCENE-SUPPLY.md](docs/CUTSCENE-SUPPLY.md)** (in the repository) for how to check which files you have and how to supply them from your own copy.
- If a movie file is missing, that cutscene simply plays with its native frames. Nothing breaks.
- `cutscenes.bat /status` shows whether the HD cutscenes are active.
- `cutscenes.bat /off` restores your original Bink decoder (HD frames are ignored). Run `cutscenes.bat` to turn them back on.
- Don't want the extra 7.1 GB? Just skip this section — the game is complete without it.

## 6. Check that everything worked

- [ ] The launcher opens with the Remy artwork and the option cards.
- [ ] The status card shows a green build message (either verified 2007 PC executable).
- [ ] Pressing Play starts the game borderless at your desktop resolution (or your chosen resolution).
- [ ] Textures, menu images and music sound upgraded.
- [ ] (If installed) the intro movies look sharp.
- [ ] `remymaster.log` ends with `done: 35 ok, 0 failed` and `READY` (1.5/1.3; `34 ok` in 1.2).

## 7. Something looks off? Quick fixes

| Problem | Try this |
|---|---|
| Textures still look original | Make sure `_hd\` and `_hd_2d\` sit next to `RemyMaster.exe`, and that **HD texture pack** is ticked in the launcher. |
| Text looks small or soft | The font keeps the game's original size and layout (`text_scale=1.00`); there is no large-text mode. The 1.5 development build adds HD text Path A for the two main font pages (uncompressed 1024x1024 A8R8G8B8 atlases with an 11-level mip chain and forced trilinear sampling on the font stage; check the log for `ok font.hd ... levels=11`). The public 1.2 package still uses the original font pages. Blur/softness at 1440p+ is worth a by-eye check and a bug report. |
| Launcher says “Build: unknown layout” | Your `overlay.exe` is not one of the two verified 2007 PC files, so the game runs in vanilla safe mode. Tick **Compatibility mode (untested builds)** to try signature relocation, and share a build report. |
| “Please insert the Disney/Pixar Ratatouille Game Disc” | You are running unpatched vanilla: either the game was started directly (`Rat\overlay.exe`), or your `overlay.exe` is an unknown build in safe mode. Start with **RemyMaster.exe**; if the status card is red, tick **Compatibility mode (untested builds)** or share a build report. |
| Log says `WARNING unknown build layout` | Same as above — vanilla safe mode, nothing was changed. |
| Compatibility mode skips some patches | Those parts could not be matched safely on your build; the rest still apply. Share a build report so they can be mapped. |
| Cutscenes look original | Run `cutscenes.bat /status`. HD cutscenes need `_cutscenes\` next to `Rat\`, the proxy enabled, and the original `.bik` movies in `Rat\VIDEOS\NTSC\`. |
| “Insert the game disc” / disc error | Start the game through `RemyMaster.exe` — it removes the disc check. |
| `remymaster.log` shows `FAIL` on a verified build | Run `RemyMaster-Doctor.exe` (or click **Save build report**) and attach the report to a GitHub issue. If `Rat\overlay.exe` was modified, restore it from your original game copy. |
| Game does not fill a 4K screen (blurry or boxed) | Click the red **Windows display scaling** warning in the Display card (1.3+), or pick **3840 × 2160 (4K)** and FOV **100**. Windows display scaling can make `Desktop (auto)` choose a smaller size. |
| Launcher shows “Windows display scaling N%” | Your desktop is scaled in Windows Settings, so the game's DPI-unaware window gets a smaller size than the panel. Click the warning line to use the full panel resolution. |
| No mouse arrow on screen (1.3+) | The game hides the OS cursor and draws its own pointer in menus. If you need the Windows arrow, untick **Cursor fixes (clip + auto-hide)** and press Play again. |
| I changed options and want the defaults back | Click **Reset profile** in the launcher (1.3+) — it restores the shipped defaults and saves them. |
| A preset changed options I had tuned by hand | Presets overwrite the HD/far-view/anisotropic, uncapped, FPS-limit and VSync options; press Play or Save settings to keep them, or tune them back and save. |
| Game does not appear or crashes | Try **Windowed** mode in the launcher, update your GPU driver, and check the last lines of `remymaster.log`. If Compatibility mode is on, turn it off — vanilla safe mode is the fallback. |
| “File corrupted” when saving | `Rat\thumb.png` is missing. Copy it back from your original game files. |
| The game stops after alt-tab | Fixed in 1.0. If it still happens, keep `remymaster.log` and open an issue. |

## 8. Repair, cutscene helper and uninstall

- **Repair:** run `install.bat /repair` (or simply `install.bat` again). It re-checks the Core files, the optional packs and the cutscene proxy.
- **Cutscene helper:** `cutscenes.bat /status`, `cutscenes.bat /on` (default) and `cutscenes.bat /off` (restore original Bink decoder).
- **Uninstall:** close the launcher and game, then double-click `uninstall.bat`. It restores `Rat\binkw32.dll` from `Rat\binkw32_orig.dll`, removes the RemyMaster files, docs, diagnostics, `_hd\`, `_hd_2d\`, `_extras\` and `_bink_proxy\`, and asks whether to also delete `_cutscenes\`. It never touches other files in `Rat\` or `LIBPC_Common\`. Delete `uninstall.bat` itself by hand afterwards. For a non-interactive uninstall, run `uninstall.bat /yes` (this keeps `_cutscenes\`).
- **Manual options:** untick **HD texture pack** in the launcher to disable `_hd\` and `_hd_2d\` without deleting anything. Use `cutscenes.bat /off` to disable only the cutscene proxy.
- **Saves:** the remaster does not change the save format or location. Your saves keep working, and vanilla can read them too.

## 9. FAQ

- **Is this official?** No. RemyMaster is a free, non-commercial fan project, not affiliated with Pixar, Disney, THQ or Asobo Studio. You need to own the game.
- **What is in the download?** Only our own code and generated packs (AI-upscaled textures, remastered audio, cutscene frames). No game executables, levels or original movie files.
- **I have a different PC build — will it work?** Not guaranteed. Two 2007 PC executables are fully verified: the no-CD variant (SHA-256 starting `93B29AC6…`) and the original disc executable (SHA-256 starting `62488A01…`). Both pass the same tests at 1080p, 1440p, 3440×1440 and 4K. Any other build starts in vanilla safe mode; Compatibility mode is experimental. See sections 1 and 10.
- **What does the build report contain?** Only hashes, file sizes and compatibility check results. No game files and no personal data. It is a plain text file you can read before sharing.
- **Is it safe?** Yes. Open source on GitHub, no online features, no telemetry, and nothing is installed outside your game folder.
- **4K / 2160p monitor or TV?** Yes — pick **3840 × 2160 (4K)** and FOV **100** in the launcher if `Desktop (auto)` picks a smaller size.
- **16:9 or 1080p screen?** Works straight away. The default is your desktop resolution with FOV 100; you can also pick 1920×1080 or 2560×1440.
- **21:9 ultrawide?** Pick 3440×1440 and FOV 112 in the launcher.
- **Can I use a controller?** Yes — gamepad A confirms at boot and jumps in game, and the rest uses the game's native controller mapping. In the 1.5 development build the cooking-minigame prompts show A/B/X/Y logos when a pad is connected at startup, and the right-stick camera turns the right way at the boosted `pad_cam_speed=3` rate (`pad_cam_invert_x=1`); the public 1.2 release still has the stock camera and arrow prompts.
- **Is the text HD / can I make the text bigger?** In 1.5 development the two main bitmap-font pages are replaced by uncompressed 1024x1024 A8R8G8B8 atlases with a full 11-level mip chain (HD text Path A), with trilinear/anisotropic sampling forced on the font stage; the icon page keeps the original dark arrow-key artwork (not white-washed) and a gamepad variant with A/B/X/Y prompt badges loads when a pad is connected at startup; size and layout stay exactly original (the public 1.2 package still has the original pages). There is still no large-text mode that reflows menu boxes, and `text_scale` must stay `1.00` — values above 1 scale glyphs without reflowing and menus clip. Remaining small 2D/UI art is listed in `ROADMAP.md`.
- **Does it work with a non-English copy?** Only the two verified 2007 PC executables are fully verified. Other localisations start in vanilla safe mode; see [docs/LOCALISATION.md](docs/LOCALISATION.md) for what is known and how to report one.
- **Where can I see screenshots?** [docs/GALLERY.md](docs/GALLERY.md) in the repository.
- **Where is the full technical manual?** `MANUAL.md` is in this package (`docs/MANUAL.md` in the GitHub repository). The tested-builds table is in `docs/TESTED-BUILDS.md`.

## 10. Help us support your copy

Run **`RemyMaster-Doctor.exe`** (double-click it in the suite folder) or click **Save build report** in the launcher. Both write `RemyMaster-diagnostics.txt` next to the suite. It contains your `Rat\overlay.exe` hash and size, the compatibility check results and your installed files.

If your build is not one of the two verified ones, or something is not working, [open an issue](https://github.com/sankoha/ratatouille-remaster/issues/new?template=build-report.yml) (the **Build report / unsupported copy** form) and include:

1. `RemyMaster-diagnostics.txt`
2. `remymaster.log` from one launch (and, if you tried it, one launch with Compatibility mode ticked)
3. Where your copy came from (for example “EU retail DVD”, “Russian localisation”, “demo”)

If you have Python, `python tools\check_build_report.py RemyMaster-diagnostics.txt remymaster.log` (from the GitHub repository) prints a quick summary and tells you whether the hash is already verified. Please do **not** upload the game executable itself — the report and log are enough to identify the build. Verified builds are listed in [docs/TESTED-BUILDS.md](docs/TESTED-BUILDS.md).
