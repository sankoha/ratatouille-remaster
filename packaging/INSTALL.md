# RemyMaster 1.1 "Works Everywhere" - Installation guide

**Short version:** download **`RemyMaster-1.1-Core.rar`**, extract it into your
Ratatouille game folder, run **`install.bat`** once, then start the game with
**`RemyMaster.exe`**. That's the whole install. Everything below is detail.

---

## 1. What you need

- **Ratatouille for PC (2007)** - the verified release has `Rat\overlay.exe`
  (4,339,232 bytes, SHA-256
  `93B29AC6DF5F12A1C2AF894CB2B44FE037D39E26C7FA08A50137410D4D943A47`).
- **Windows 10 or 11** (64-bit) with any DirectX 9 capable GPU from the last
  decade (a modern GPU is recommended for 4K UHD).
- **Disk space:** about 0.5 GB for the core mod. Only if you also want the
  optional HD cutscenes: about 7.6 GB once extracted, and keep about 15.5 GB
  free during extraction (the four `.rar` parts and the extracted frames
  coexist until you delete the parts afterwards).
- **WinRAR, 7-Zip or PeaZip** to open the `.rar` downloads.

> **Which PC version?** 1.1 verifies the 2007 retail PC `overlay.exe` above.
> Other PC builds (localized re-releases, demos, differently compiled exes) are
> handled safely: the hook fingerprints your `overlay.exe` and checks all 49
> patch-site signatures in memory.
>
> - **Same patch-site layout as retail (hash differs):** all patches run
>   normally; the log says `same patch-site layout as retail -> normal mode`.
> - **Unknown layout:** **vanilla safe mode** - nothing is patched, the game
>   still starts, and the log says
>   `WARNING unknown build layout - all patches skipped, game runs vanilla`.
>   The launcher shows the verdict in its status card.
> - **Compatibility mode (optional, experimental):** tick **Compatibility mode
>   (untested builds)** in the launcher to relocate patch sites by unique
>   signatures. Sites without a unique signature are skipped and logged.
>
> Please report untested builds (see section 10) so they can be added to the
> tested-builds table. Nothing is ever written over unexpected bytes.

## 2. What to download

| File | Size | Do I need it? | What is in it |
|---|---|---|---|
| **`RemyMaster-1.1-Core.rar`** (v1.1 release) | ~112 MB | **Yes.** | Launcher v0.7, hook v0.10, `RemyMaster-Doctor.exe`, HD textures, HD 2D/UI plates, remastered music & dialogue, cutscene proxy, `install.bat`, `cutscenes.bat`, `uninstall.bat`. |
| `RemyMaster-1.0-HD-Cutscenes.part1.rar` ... `part4.rar` (on the [v1.0 release page](https://github.com/sankoha/ratatouille-remaster/releases/tag/v1.0)) | ~7.6 GB total | **Optional.** | 4x AI-upscaled cutscene frames (2048 px), unchanged since 1.0. Download all 4 parts into the same folder. Without them the game simply plays its original cutscene video. |

The Core download is the complete remaster on its own. The big HD-cutscene
pack is unchanged since 1.0 and lives on the v1.0 release page; it is a bonus
for people who want the movies upgraded too.

## 3. Install in 3 steps

### Step 1 - Find your game folder
It is the folder that contains `Rat\overlay.exe`. Common places:

- A retail DVD install, usually under `C:\Program Files (x86)\THQ\...` or
  `C:\Program Files (x86)\...` (yours may differ)
- A custom folder, e.g. `G:\Games\Ratatouille`

Inside you should see the `Rat\` and `LIBPC_Common\` folders.

### Step 2 - Extract Core into it
Right-click `RemyMaster-1.1-Core.rar` -> **Extract to...** -> pick your game
folder (or open the RAR, select everything, drag it into the game folder).
Click **Yes** when Windows asks to merge folders.

When you are done the folder looks like this:

```
Ratatouille\
  RemyMaster.exe        <- double-click this from now on
  RemyMaster-Doctor.exe build fingerprint + diagnostics tool
  remymaster.dll
  remymaster.ini
  install.bat           install / repair helper
  cutscenes.bat         HD cutscene helper (/on, /off, /status)
  uninstall.bat         clean removal helper
  README.md  INSTALL.txt  MANUAL.md
  _hd\                   HD 3D textures (326 DDS)
  _hd_2d\                HD 2D/UI plates (6 DDS)
  _extras\audio_hq\      remastered music & dialogue
  _bink_proxy\           HD cutscene proxy (installed by install.bat)
  Rat\                   your game (not modified by the extraction)
  LIBPC_Common\          your game (not modified by the extraction)
```

### Step 3 - Run `install.bat` once
Double-click **`install.bat`** in the game folder. It checks the Core files and
optional packs, keeps your original Bink decoder as `Rat\binkw32_orig.dll`, and
copies the RemyMaster proxy to `Rat\binkw32.dll`. You should see
`[RemyMaster] Done.` - press any key to close.

- Running it again is harmless (it never overwrites the original backup).
- `install.bat /repair` re-checks files and reinstalls the cutscene proxy.
- `install.bat /nocutscenes` leaves `Rat\binkw32.dll` untouched.
- If your game folder is under `C:\Program Files (x86)`, right-click
  `install.bat` -> **Run as administrator**.

## 4. Play

Double-click **`RemyMaster.exe`** and press **Play Ratatouille**.

- First start writes `remymaster.log` next to `RemyMaster.exe`. A healthy run
  on the verified retail build ends with `done: 34 ok, 0 failed` and `READY`.
- The status card at the bottom right shows the build verdict:
  - **green** `Build verified: retail 2007 PC (49/49 sites)` - fully supported;
  - **amber** `Build: retail layout, untested file hash` - all patches enabled;
  - **red** `Build: unknown layout (N/49) - vanilla safe mode` - nothing is
    patched until you try Compatibility mode or report the build.
- First launch defaults (safe on any monitor): **borderless at your desktop
  resolution**, FOV **100** (16:9), 165 fps cap, HD textures, HD 2D/UI pack,
  HQ audio, FPS counter.
- **4K (3840 x 2160) owners:** pick the `3840 x 2160 (4K)` preset if
  `Desktop (auto)` does not fill your 4K screen - Windows display scaling
  (125-200%) often makes auto pick a smaller size. Keep FOV at `100`. If your
  4K panel is 60 Hz, tick **VSync** or pick a 60 fps cap.
- **21:9 ultrawide owners:** set Resolution to `3440 x 1440` and FOV to `112`.
- **Untested PC build?** If the verdict is red, tick **Compatibility mode
  (untested builds)** and press Play; check `remymaster.log` for `reloc`,
  `skip` and `compat_mode` lines. If it does not work, untick it again - the
  game still runs vanilla. Then press **Save build report** (bottom-left of
  the LOG panel) and report the build.
- **Do not** start `Rat\overlay.exe` directly - it runs without the remaster.

## 5. Optional: HD cutscenes (7.6 GB)

1. Put all four files `RemyMaster-1.0-HD-Cutscenes.part1.rar` ...
   `part4.rar` (from the [v1.0 release page](https://github.com/sankoha/ratatouille-remaster/releases/tag/v1.0)) into one folder.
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
- `cutscenes.bat /status` shows proxy + frame-pack status; `cutscenes.bat /off`
  restores the original Bink decoder (HD frames ignored); `cutscenes.bat`
  enables the proxy again.
- Don't want 7.6 GB of cutscenes? Skip this section - the game is complete
  without it.

## 6. First-launch checklist

- [ ] The launcher opens with the Remy artwork and the option cards.
- [ ] The status card shows the build verdict (green on the verified retail
      build).
- [ ] Press Play -> the game starts borderless at your desktop resolution
      (4K owners: pick 3840x2160 + FOV 100 if it does not fill the screen;
      21:9 owners: pick 3440x1440 + FOV 112 first).
- [ ] Textures / 2D plates / music sound upgraded.
- [ ] (If installed) the intro movies look sharp at 2048 px.
- [ ] `remymaster.log` ends with `done: 34 ok, 0 failed` and `READY`.

## 7. Something looks off? Quick fixes

| Problem | Fix |
|---|---|
| Textures still look original | Make sure `_hd\` and `_hd_2d\` sit next to `RemyMaster.exe`, and the launcher's "HD texture pack" box is ticked. |
| Text looks small or soft | That is the game's original font at its original size - intended in 1.0/1.1. Keep `text_scale=1.00`; larger values clip menu text. Crisp HD text is on the roadmap. |
| Launcher says "Build: unknown layout" | Your `overlay.exe` is not the retail build. The game runs vanilla. Try ticking **Compatibility mode (untested builds)**, and press **Save build report** to send us `RemyMaster-diagnostics.txt`. |
| Log shows `WARNING unknown build layout` | Same as above: safe vanilla mode, nothing was patched. |
| Compatibility mode skips some sites | Those signatures were not unique on your build; the log lists them as `FAIL ... skipped`. The remaining patches still apply. Report the build report so they can be mapped. |
| Cutscenes look original | Run `cutscenes.bat /status`. The HD pack needs `_cutscenes\` next to `Rat\`, the proxy active (`cutscenes.bat /on`) and the real `.bik` files in `Rat\VIDEOS\NTSC\`. |
| "Insert the game disc" / disc error | Start the game through `RemyMaster.exe` - the suite makes it disc-free. |
| `remymaster.log` shows `FAIL` on the verified retail build | Run `RemyMaster-Doctor.exe` (or **Save build report**) and attach the report to an issue. Restore `Rat\overlay.exe` from your game copy if it was modified. |
| Game does not fill a 4K screen (blurry or boxed) | Pick `3840 x 2160 (4K)` and FOV `100` in the launcher; Windows display scaling can make `Desktop (auto)` choose a smaller resolution. |
| Game does not appear / crashes | Try Windowed mode in the launcher; update your GPU driver; check the last lines of `remymaster.log`. If you had Compatibility mode on, turn it off - vanilla mode is the safe fallback. |
| "File corrupted" when saving | `Rat\thumb.png` is missing - copy it back from your original game files. |
| After alt-tab the game dies | Fixed in 1.0. If it still happens, keep `remymaster.log` and open an issue. |

## 8. Repair, cutscene helper and uninstall

- **Repair:** run `install.bat /repair` (or just `install.bat` again). It
  re-checks the Core files, optional packs and reinstalls the cutscene proxy.
  It never overwrites `Rat\binkw32_orig.dll` once it exists.
- **Cutscene helper:** `cutscenes.bat /status`, `cutscenes.bat /on` (default),
  `cutscenes.bat /off` (restores the original Bink decoder).
- **Uninstall:** close the launcher and game, then double-click
  `uninstall.bat`. It restores `Rat\binkw32.dll` from `Rat\binkw32_orig.dll`,
  deletes the RemyMaster files, docs, diagnostics, `_hd\`, `_hd_2d\`,
  `_extras\` and `_bink_proxy\`, and asks whether to delete the optional
  `_cutscenes\` (7.6 GB). It never touches other files in `Rat\` or
  `LIBPC_Common\`. Delete `uninstall.bat` itself by hand afterwards.
  Non-interactive: `uninstall.bat /yes` (keeps `_cutscenes\`).
- **Manual / partial:** untick "HD texture pack" to disable `_hd\` + `_hd_2d\`
  without deleting anything; to disable only the cutscene proxy run
  `cutscenes.bat /off`.
- **Saves:** the remaster does not change the save format or save location.
  Saves keep working and vanilla can read them too.

## 9. FAQ

- **Is this official?** No. It is a free, non-commercial fan project, not
  affiliated with Pixar, Disney, THQ or Asobo Studio. You need to own the game.
- **What is in the download?** Only our own code and our own generated packs
  (AI-upscaled textures, remastered audio, cutscene frames). No game
  executables, levels or movie files.
- **I have a different PC build - will it work?** The retail 2007 build is
  verified. A build with the same patch-site layout works fully. Any other
  build runs vanilla by default; Compatibility mode can try signature-based
  relocation. See section 1 and 10.
- **What does the Doctor / build report upload?** Only hashes, file sizes and
  patch-site check results (no game files, no personal data). It is a plain
  text file you can read before posting.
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
  (`docs/MANUAL.md` in the GitHub repository). The tested-builds table is in
  `docs/TESTED-BUILDS.md`; development/build info and the roadmap are in the
  GitHub repository.

## 10. Help us support your PC build

Run `RemyMaster-Doctor.exe` (double-click it in the suite folder) or press
**Save build report** in the launcher. Both write
`RemyMaster-diagnostics.txt` next to the suite. Then open an issue on the
GitHub repository with:

1. `RemyMaster-diagnostics.txt` (it includes the SHA-256 and size of your
   `Rat\overlay.exe`, the site-match table and your installed files),
2. the `remymaster.log` from one launch (vanilla mode, and if you tried it,
   one run with Compatibility mode on),
3. where your copy came from (region / release, e.g. "EU retail DVD",
   "Russian localization", "demo").

Please do not upload the game executable itself - the hash, site table and log
are enough to identify the build. Verified builds are listed in
`docs/TESTED-BUILDS.md`.
