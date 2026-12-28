# RemyMaster 1.0 - Installation guide

**Short version:** download **`RemyMaster-1.0-Core.rar`**, extract it into your
Ratatouille game folder, run **`install.bat`** once, then start the game with
**`RemyMaster.exe`**. That's the whole install. Everything below is detail.

---

## 1. What you need

- **Ratatouille for PC (2007)** - the release that has `Rat\overlay.exe`
  (4,339,232 bytes, SHA-256
  `93B29AC6DF5F12A1C2AF894CB2B44FE037D39E26C7FA08A50137410D4D943A47`).
- **Windows 10 or 11** (64-bit) with any DirectX 9 capable GPU from the last
  decade (a modern GPU is recommended for 4K UHD).
- **Disk space:** about 0.5 GB for the core mod. Only if you also want the
  optional HD cutscenes: about 7.6 GB once extracted, and keep about 15.5 GB
  free during extraction (the four `.rar` parts and the extracted frames
  coexist until you delete the parts afterwards).
- **WinRAR, 7-Zip or PeaZip** to open the `.rar` downloads.

> **Which PC version?** 1.0 is built and tested for the 2007 retail PC
> `overlay.exe` with the size/hash above. Other PC builds (localized
> re-releases, demos, differently compiled exes) are **not verified**: every
> patch checks its expected bytes first and simply skips on a different build,
> so the game still starts unmodified (vanilla) and the log shows `FAIL`
> lines - nothing breaks. If your build is different, please report it (see
> the last section) so it can be added in a future update.

## 2. What to download

| File | Size | Do I need it? |
|---|---|---|
| **`RemyMaster-1.0-Core.rar`** | ~111 MB | **Yes.** The whole remaster: launcher, HD textures, HD 2D/UI plates, remastered music & dialogue, cutscene proxy, `install.bat`. |
| `RemyMaster-1.0-HD-Cutscenes.part1.rar` ... `part4.rar` | ~7.6 GB total | **Optional.** 4x AI-upscaled cutscene frames (2048 px). Download all 4 parts into the same folder. Without them the game simply plays its original cutscene video. |

The Core download is the complete remaster on its own. The big HD-cutscene
pack is a bonus for people who want the movies upgraded too.

## 3. Install in 3 steps

### Step 1 - Find your game folder
It is the folder that contains `Rat\overlay.exe`. Common places:

- A retail DVD install, usually under `C:\Program Files (x86)\THQ\...` or
  `C:\Program Files (x86)\...` (yours may differ)
- A custom folder, e.g. `G:\Games\Ratatouille`

Inside you should see the `Rat\` and `LIBPC_Common\` folders.

### Step 2 - Extract Core into it
Right-click `RemyMaster-1.0-Core.rar` -> **Extract to...** -> pick your game
folder (or open the RAR, select everything, drag it into the game folder).
Click **Yes** when Windows asks to merge folders.

When you are done the folder looks like this:

```
Ratatouille\
  RemyMaster.exe        <- double-click this from now on
  remymaster.dll
  remymaster.ini
  install.bat
  README.md  INSTALL.txt  MANUAL.md
  _hd\                   HD 3D textures (326 DDS)
  _hd_2d\                HD 2D/UI plates (6 DDS)
  _extras\audio_hq\      remastered music & dialogue
  _bink_proxy\           HD cutscene proxy (installed by install.bat)
  Rat\                   your game (not touched by the extraction)
  LIBPC_Common\          your game (not touched by the extraction)
```

### Step 3 - Run `install.bat` once
Double-click **`install.bat`** in the game folder. It keeps your original Bink
decoder as `Rat\binkw32_orig.dll` and copies the RemyMaster proxy to
`Rat\binkw32.dll`. You should see `[RemyMaster] Done.` - press any key to close.

If your game folder is under `C:\Program Files (x86)`, right-click
`install.bat` -> **Run as administrator**.

## 4. Play

Double-click **`RemyMaster.exe`** and press **Play Ratatouille**.

- First start writes `remymaster.log` next to `RemyMaster.exe`. A healthy run
  ends with `done: 34 ok, 0 failed` and `READY`.
- First launch defaults (safe on any monitor): **borderless at your desktop
  resolution**, FOV **100** (16:9), 165 fps cap, HD textures, HD 2D/UI pack,
  HQ audio, FPS counter.
- **4K (3840 x 2160) owners:** the launcher now has a dedicated
  `3840 x 2160 (4K)` resolution preset. Pick it before pressing Play if
  `Desktop (auto)` does not fill your 4K screen - Windows display scaling
  (125-200%) often makes auto pick a smaller size. Keep FOV at `100` (4K is
  16:9). If your 4K panel is 60 Hz, tick **VSync** or pick a 60 fps cap.
- **21:9 ultrawide owners:** before pressing Play, set Resolution to
  `3440 x 1440` and FOV to `112` in the launcher.
- On a normal 16:9 screen (1080p, 1440p or 4K) the defaults are already set up
  for you; any resolution and FOV 95/100/112 can be changed at any time in the
  launcher.
- **Do not** start `Rat\overlay.exe` directly - it runs without the remaster.

## 5. Optional: HD cutscenes (7.6 GB)

1. Put all four files `RemyMaster-1.0-HD-Cutscenes.part1.rar` ...
   `part4.rar` into one folder.
2. Right-click `part1.rar` -> **Extract to...** -> your game folder (the same
   folder from Step 2). WinRAR / 7-Zip picks up the other three parts
   automatically.
3. You now have `_cutscenes\` next to `Rat\` with 26 clip folders inside.
4. Nothing else to configure - the next launch uses the HD frames.

Good to know:

- The real movie files must exist in `Rat\VIDEOS\NTSC\*.bik`. The 2007 DVD
  release keeps some of them on disc 2 only. They are original game data and
  are **not** part of this download.
- If a movie file is missing, that cutscene just plays with its native frames.
  Nothing breaks.
- Don't want 7.6 GB of cutscenes? Skip this section - the game is complete
  without it.

## 6. First-launch checklist

- [ ] The launcher opens with the Remy artwork and the option cards.
- [ ] Press Play -> the game starts borderless at your desktop resolution
      (4K owners: pick 3840x2160 + FOV 100 if it does not fill the screen;
      21:9 owners: pick 3440x1440 + FOV 112 first).
- [ ] Textures / 2D plates / music sound upgraded.
- [ ] (If installed) the intro movies look sharp at 2048 px.
- [ ] `remymaster.log` ends with `done: 34 ok, 0 failed` and `READY`.

## 7. Something looks off? Quick fixes

| Problem | Fix |
|---|---|
| Textures still look original | Make sure `_hd\` and `_hd_2d\` sit next to `RemyMaster.exe`, and the launcher's "HD textures" box is ticked. |
| Text looks small or soft | That is the game's original font at its original size - intended in 1.0. Keep `text_scale=1.00`; larger values clip menu text. Crisp HD text is on the roadmap. |
| Cutscenes look original | The HD-cutscene pack is missing or incomplete (`_cutscenes\` must sit next to `Rat\`), or the real `.bik` files are not in `Rat\VIDEOS\NTSC\`. |
| "Insert the game disc" / disc error | Start the game through `RemyMaster.exe` - the suite makes it disc-free. |
| `remymaster.log` shows `FAIL` | Your `overlay.exe` is a different PC build. 1.0 targets the 2007 4,339,232-byte `overlay.exe` (SHA-256 `93B29AC6...D943A47`); on other builds patches are skipped safely and the game runs vanilla. Tell us your build (last section). |
| Game does not fill a 4K screen (blurry or boxed) | Pick `3840 x 2160 (4K)` and FOV `100` in the launcher; Windows display scaling can make `Desktop (auto)` choose a smaller resolution. |
| Game does not appear / crashes | Try Windowed mode in the launcher; update your GPU driver; check the last lines of `remymaster.log`. |
| "File corrupted" when saving | `Rat\thumb.png` is missing - copy it back from your original game files. |
| After alt-tab the game dies | Fixed in 1.0. If it still happens, keep `remymaster.log` and open an issue. |

## 8. Uninstall / back to vanilla

- **HD art only:** untick "HD textures" in the launcher, or delete `_hd\` and
  `_hd_2d\`.
- **Cutscene proxy only:** delete `Rat\binkw32.dll`, then rename
  `Rat\binkw32_orig.dll` back to `Rat\binkw32.dll`.
- **Everything:** delete the files and folders added by Core (and `_cutscenes\`
  if you installed it). `Rat\` and `LIBPC_Common\` are never modified.
- **Saves:** the remaster does not change the save format or save location.
  Saves keep working and vanilla can read them too.

## 9. FAQ

- **Is this official?** No. It is a free, non-commercial fan project, not
  affiliated with Pixar, Disney, THQ or Asobo Studio. You need to own the game.
- **What is in the download?** Only our own code and our own generated packs
  (AI-upscaled textures, remastered audio, cutscene frames). No game
  executables, levels or movie files.
- **Will it work on my version?** Only the 2007 retail PC release with the
  4.34 MB `overlay.exe` listed in section 1 is verified. Other PC builds are
  detected and skipped safely (patches verify their bytes first), so the game
  still runs vanilla - nothing is corrupted. See the last section to report
  your build.
- **Is it safe?** Yes. Open source in the GitHub repo, no online features, no
  telemetry, no install outside your game folder.
- **4K / 2160p monitor or TV?** Yes - pick `3840 x 2160 (4K)` and FOV `100`
  in the launcher. Use the preset if `Desktop (auto)` picks a smaller size
  because of Windows display scaling.
- **16:9 or 1080p screen?** Works straight away - the default is desktop
  resolution with FOV 100. Prefer a fixed size? Pick 1920x1080 or 2560x1440.
- **21:9 ultrawide?** Pick 3440x1440 and FOV 112 in the launcher.
- **Can I use a controller?** Yes - gamepad A confirms at boot and jumps in
  game; everything else uses the game's native pad mapping.
- **Where is the full technical manual?** `MANUAL.md` in this package
  (`docs/MANUAL.md` in the GitHub repository; the developer suite also calls
  it `REMYMASTER_README.md`). Development/build info and the post-1.0 roadmap
  are in the GitHub repository.

## 10. Help us support your PC build

If `remymaster.log` shows `FAIL` lines, your version is not supported yet.
To get it added in a future update, open an issue on the GitHub repository
with:

1. the SHA-256 of your `Rat\overlay.exe` (right-click it -> Properties, or
   `certutil -hashfile Rat\overlay.exe SHA256`),
2. the `remymaster.log` from one launch,
3. where your copy came from (region / release, e.g. "EU retail DVD",
   "Russian localization", "demo").

Please do not upload the game executable itself - the hash and log are enough
to identify the build.
