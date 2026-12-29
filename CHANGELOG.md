# Changelog

## 1.3 (development, not released yet)

Launcher **v0.9** + hook DLL **v0.12** + `RemyMaster-Doctor.exe` **v1.3**.
**This version has not been published.** The latest public release is still
1.2 "Verified Builds"; the 1.3 package name, size and SHA-256 will be fixed
when the release gate is met (full play-through on both verified builds and
the open MUST items below). Everything here is in the repository branch.

### Launcher v0.9
- **Quick presets:** a strip with **Performance**, **Balanced** and **Quality**.
  Performance = HD textures off, far view off, anisotropic off, uncapped with
  no FPS limit, VSync off. Balanced = HD textures, far view and anisotropic on,
  uncapped, 165 FPS limit, VSync off. Quality = HD textures, far view and
  anisotropic on, uncapped, no FPS limit, VSync on. The active preset is
  highlighted when the current options match it exactly.
- **Reset profile:** restores every launcher option to the shipped defaults
  (including `text_scale=1.00`) and saves `remymaster.ini` immediately.
- **Windows display scaling check:** when `Desktop (auto)` is selected and
  Windows display scaling is 110% or more, the Display card explains that the
  game (DPI-unaware) will receive the scaled desktop size instead of the full
  panel and offers a one-click switch to the real panel resolution.
- **Cursor fixes row:** the old "Fix cursor clipping (borderless)" checkbox is
  now **"Cursor fixes (clip + auto-hide)"**. It writes both `cursor_fix` and
  `cursor_autohide` and reads either key (older configs keep working).
- Window height grows from 806 to 862 px for the preset strip; Play sits at
  `(24, 650, 260, 54)` and its centre is `(154, 677)` (previously 615). The
  helper scripts and docs were updated for the new click point.
- Windowless UI dump (`REMYMASTER_UI_DUMP`) now loads the log before painting,
  so the dumped launcher image shows the real status panel.
- Version/report strings: `v0.9`, `RemyMaster 1.3`.

### Hook v0.12
- **Cursor auto-hide (`cursor_autohide=1`, default on):** new patch site
  `cursor.auto_hide` at RVA `0x254711` (9 bytes `F6 05 3C F9 7D 00 01 74 44`
  replaced by 9 NOPs, identical bytes in both verified builds). It makes the
  game's `WM_SETCURSOR` handler always hide the OS cursor and return TRUE; the
  game still draws its own menu pointer and Windows still receives mouse
  positions and clicks. Set `cursor_autohide=0` (or untick **Cursor fixes**)
  to keep the OS arrow. This is covered by the boot/first-frame matrix only -
  menus and gameplay with the hidden cursor have not yet been checked by a
  person in a full play-through.
- **50 patch sites:** with `cursor.auto_hide` both verified builds log
  `done: 35 ok, 0 failed` (no-CD: 50/50 sites; original disc: 49/50, with
  `disc.bypass3` logged as `already applied (no change needed)`).
- **FPS counter legibility:** the overlay now scales with render height
  (relative to 1080p, clamped 0.75x-2.4x) and draws a 60% black rectangular
  backdrop behind the text with a scaled drop shadow. Verified in first-frame
  dumps at 1080p, 1440p and 4K; not yet judged in motion by eye.
- The startup `config:` log line now includes `cursor_autohide`.

### Tools and docs
- **`tools\make_release.ps1`:** one command to build, optionally run the
  matrix, stage the player Core package outside the repository, create the
  RAR5 archive, test it with WinRAR and write a SHA-256 manifest. Tested as a
  staging-only run and as a full local archive on a dirty tree: 649 files in
  8 folders (418.6 MB staged; test archive 119,114,303 bytes). The stage is
  the 1.2 list plus a `docs\` mirror (manual, tested builds, gallery images,
  cutscene supply, localisation) so the `docs/...` links in README/INSTALL
  work inside the extracted package. It refuses to package without
  `-AllowDirty` on an uncommitted tree and refuses any stage that contains
  game executables, `.bik` files or logs.
- `tools\stability_matrix.ps1` now writes `cursor_autohide=1`; the focus,
  input and probe scripts click Play at `(154, 677)`.
  `tools\check_build_report.py` labels the verified hashes with the 1.3 counts
  (50/50 and 49/50) and still shows the report's own `sites: N/50` line.
- New `docs\GALLERY.md` (what exists to look at, and how comparison sheets
  are made), `docs\CUTSCENE-SUPPLY.md` (how owners of other releases can
  supply the original movie files), `docs\LOCALISATION.md` (what is known
  and untested for non-English copies).
- `remymaster.ini` comments document `cursor_fix` / `cursor_autohide`; both
  the shipped and developer ini keep the same keys and defaults.
- `README.md`, `INSTALL.md`/`INSTALL.txt`, `docs\MANUAL.md`,
  `docs\TESTED-BUILDS.md` and `ROADMAP.md` updated for the above. Download
  links still point at 1.2 until 1.3 is published.

### Test evidence for this development build (2026-12-29, isolated copies)
- Stability matrix 4/4 PASS on both verified builds with launcher v0.9 +
  hook v0.12: 1080p, 1440p, 3440x1440 (FOV 112), 4K; `35 ok, 0 failed`,
  READY, D3D9 device and back-buffer dump match each profile; original disc
  logs `disc.bypass3 ... already applied (no change needed)`.
- Doctor v1.3: 50/50 sites on the no-CD build (`VERIFIED BUILD - 2007 PC
  no-CD variant`), 49/50 on the original disc (`VERIFIED BUILD - 2007 PC
  original disc`), listing only `disc.bypass3` as differing.
- Launcher dumps checked at simulated 100% scaling (warning hidden, "Pixels ·
  0 = desktop resolution"), at the test machine's real 125% scaling (warning
  shown: `Desktop (auto) = 2752 × 1152`, click line `3440 × 1440`) and at
  simulated 150% scaling (two lines fit inside the Display card).

### Still open before 1.3 can be released
- Full play-through on both verified builds (boot + first frame is automated;
  a person still has to play the game).
- HD / crisp text (uncompressed font atlases with mips - Path A).
- Remaining HD 2D/UI art (PRESS START, HUD counter, radar icon, hint bubble,
  named interface sprites).
- 21:9 HUD / minimap / radar anchoring.
- By-eye confirmation of cursor auto-hide, the FPS counter in motion and
  VSync on a VRR display; real-hardware HiDPI check of the scaling warning.
- More verified builds and a real scripted full play-through test.

## 1.2 "Verified Builds" - 2026-12-28

Launcher **v0.8** + hook DLL **v0.11** + `RemyMaster-Doctor.exe` v1.2.
Published as `RemyMaster-1.2-Core.rar`; the optional HD-cutscene parts are
unchanged from 1.0 and stay on the v1.0 release page. The 1.1 release
(`RemyMaster-1.1-Core.rar`, launcher v0.7, hook v0.10, Doctor v1.1) remains
published unchanged.

### Two verified builds
- **2007 PC no-CD variant** (`93B29AC6...D943A47`, 4,339,232 bytes, 49/49
  sites) - the file 1.1 called "Retail 2007 PC". It carries a `TNT Forever!`
  header marker and modified disc-check code, so the old label was wrong.
- **2007 PC original disc** (`62488A01...37CA73`, 4,339,232 bytes, 48/49
  sites) - the unmodified disc executable, added to `kRmKnownBuilds` as
  `pc-2007-disc`. Its one differing site, `disc.bypass3`, is already patched
  in the file (`EB 7D ...` at RVA `0x255015`), so a verified build now starts
  disc-free with the full remaster.
- **Already-applied patch handling:** a patch site whose bytes already equal
  the target bytes is accepted and logged as `ok <name> rva ... already
  applied (no change needed)` instead of `FAIL`. Unexpected bytes are still
  refused exactly as before.
- **Labels corrected in launcher, hook and Doctor:** "Retail 2007 PC (verified)"
  / "retail layout" / "retail RVA" became "2007 PC no-CD variant" / "2007 PC
  original disc" / "verified layout" / "verified RVA". The launcher status card
  shows e.g. `Build verified: 2007 PC original disc (48/49 sites)`.
- **Doctor v1.2:** prints both verified builds, prints the verified build name
  in the verdict, and for a verified build with fewer than 49 matching sites
  lists the differing site(s) (with `--verbose` bytes at the verified RVA).
- **Stability matrix on both verified builds (2026-12-28, isolated copies):**
  4/4 profiles PASS each - 1920x1080, 2560x1440, 3440x1440 (FOV 112),
  3840x2160 - with 34 ok, 0 failed, READY, D3D9 device and back-buffer dump
  matching the profile. The original disc build logs `disc.bypass3 ...
  already applied (no change needed)` on every run.

### Build reports
- `tools/check_build_report.py`: reads `RemyMaster-diagnostics.txt` (and
  optional `remymaster.log` files) and prints a short summary, whether the
  hash is verified / not verified yet, and the log verdict.
- GitHub issue form **Build report / unsupported copy**
  (`.github/ISSUE_TEMPLATE/build-report.yml`): asks for the report and logs
  and never for the game executable.

### Docs
- `README.md`, `INSTALL.md`/`INSTALL.txt`, `docs/TESTED-BUILDS.md`,
  `docs/MANUAL.md` and `ROADMAP.md` updated: two verified builds, the 1.1
  label correction, honest scope (other copies fail safe, Compatibility mode
  is experimental), 1.2 test evidence.

### Unchanged from 1.1
- Safe multi-build handling (layout check, vanilla safe mode, opt-in
  Compatibility mode with signature relocation), Doctor/launcher build
  reports, installer helpers (`install.bat`, `cutscenes.bat`,
  `uninstall.bat`), all 1.0/1.1 display, texture, 2D/UI, audio, cutscene,
  input and stability features.

## 1.1 "Works Everywhere" - 2026-12-28

Launcher **v0.7** + hook DLL **v0.10** + `RemyMaster-Doctor.exe` v1.1.
Published as `RemyMaster-1.1-Core.rar`; the optional HD-cutscene parts are
unchanged from 1.0 and stay on the v1.0 release page.

Focus: safe behaviour on untested PC builds, clear diagnostics, install helpers
and automated validation. HD/crisp text, the remaining HUD art and quality
presets move to the next update (see `ROADMAP.md`).

### Multi-build support
- Build fingerprint: SHA-256 + size of `Rat\overlay.exe` compared against a
  known-build table (verified: the 2007 PC executable, 4,339,232 bytes,
  `93B29AC6...D943A47`).
- Patch-site layout check in memory: 49 generated masked signatures
  (`src/common/sites_table.h`, built by `tools/gen_sites.py` from the retail
  exe and `hook.cpp`). If a file has an untested hash but all 49 sites match at
  the retail RVAs, it runs in normal mode.
- **Unknown layout -> vanilla safe mode:** no bytes are written, the game
  starts unpatched, and the log explains how to report the build. No more
  per-site `FAIL` spam on foreign builds.
- **Compatibility mode (opt-in):** launcher checkbox (15th toggle),
  `compat_mode=1` in `remymaster.ini`, or `REMYMASTER_COMPAT=1`. Each missing
  site is relocated by its unique masked signature; non-unique/missing sites
  and fixed-address support hooks are skipped and logged. Off by default.
- IAT hooks (`Direct3DCreate9`, `D3DXCreateTextureFromFileInMemoryEx`,
  `DirectInput8Create`, `XInputGetState` ordinal 2) now resolve their slots
  from the PE import directory instead of hard-coded addresses, so they work
  on relocated builds too.

### Diagnostics
- **`RemyMaster-Doctor.exe`** (new, built by `build.bat`): standalone plain-text
  report (`--out`, `--quiet`, `--no-wait`) with build verdict, site-by-site
  match/relocation table, and installed-file hashes. Only hashes, sizes and
  site checks - no game files.
- **Launcher v0.7:** live build verdict in the status card (green verified /
  amber same layout / red unknown), **Save build report** link in the LOG
  header (writes `RemyMaster-diagnostics.txt` next to the launcher), and the
  Compatibility mode toggle. Play button and all existing controls unchanged.
- `docs/TESTED-BUILDS.md`: verdict table, tested/reported builds, how to
  submit a report.

### Installer helpers
- `install.bat`: verifies Core files and optional packs, backs up the original
  Bink DLL once (never overwritten by the proxy), installs the cutscene proxy;
  `/repair`, `/nocutscenes`, `/silent`.
- `cutscenes.bat`: `/on` (default), `/off` (restore original Bink), `/status`
  (proxy state, `_cutscenes\` clip count, `Rat\VIDEOS\NTSC\*.bik` presence).
- `uninstall.bat`: restores `Rat\binkw32.dll` from `Rat\binkw32_orig.dll`,
  removes RemyMaster files/docs/packs, optionally deletes `_cutscenes\`
  (7.6 GB); never touches other game files or saves. `/yes` for scripted use.

### Validation
- `tools/stability_matrix.ps1` (new): isolated-copy matrix across
  1920x1080, 2560x1440, 3440x1440 (FOV 112) and 3840x2160 (FOV 100), checking
  build verdict, `done: 34 ok, 0 failed`, `READY`, D3D9 device size and
  back-buffer dump size. **Result 2026-12-28: 4/4 PASS.**
- Synthetic unknown-layout test (`overlay_cave.exe`, 45/49 sites at retail
  RVA): safe mode `0 ok / 0 failed / READY`; compatibility mode relocated 3
  sites by signature, skipped 1, `33 ok / 0 failed / READY`, D3D9 device
  1920x1080. Doctor reports the same relocation plan.
- Retail 1080p isolated run with launcher v0.7 + hook v0.10:
  `build: Retail 2007 PC (verified)`, `done: 34 ok, 0 failed`, `READY`,
  `d3d9 device: 1920x1080`.
- `install.bat` / `cutscenes.bat` / `uninstall.bat` exercised in a scratch
  folder: install, idempotent re-install and `/repair` keep the original
  backup, `/off` and `/on` switch the proxy, uninstall restores Bink and
  removes all RemyMaster files; `/yes` keeps `_cutscenes\`.

### Build-support correction (2026-12-28, after release)

- The verified executable (`93B29AC6...D943A47`) is a common 2007 PC no-CD
  build (it carries a `TNT Forever!` header marker and modified disc-check
  code), not the unmodified disc file. The 1.1 binaries still label it
  "Retail 2007 PC"; renaming the labels is planned for the next release.
- The original retail disc executable (`62488A01...37CA73`, same 4,339,232
  bytes, differs in 50 bytes around the disc check) was tested in an isolated
  1080p copy: vanilla safe mode applies no patches (`0 ok / 0 failed`, READY)
  and the unmodified game asks for the game disc; Compatibility mode reaches
  `done: 32 ok, 1 failed`, READY, `d3d9 device: 1920x1080` and a 1920x1080
  back-buffer dump (only `disc.bypass3` is skipped; not tested above 1080p).
- "Works Everywhere" therefore means **fails safe on untested builds**, not
  full remaster support on every copy. Only `93B29AC6...` is fully verified;
  see `docs/TESTED-BUILDS.md`.

### Unchanged from 1.0
- All 1.0 display, texture, 2D/UI, audio, cutscene, input and stability
  features. `text_scale` stays `1.00`; HD/crisp text is not part of 1.1.

## 1.0 - 2026-12-26

First public release. Launcher **v0.6b** + hook DLL **v0.9**.

### Display & performance
- Borderless / windowed / fullscreen at 4K UHD 3840x2160 (16:9), 3440x1440
  (21:9), 2560x1440 / 1920x1080 / 1280x720 (16:9) or the desktop size; explicit
  **3840x2160 (4K)** launcher preset; FOV presets 95 / 100 / 112; uncapped frame
  rate with an optional in-hook limiter (default 165); 16x anisotropic
  filtering; far view distance / culling off / max LOD; D3D9 device-loss
  recovery; edge-strip fix.
- 4K UHD validated in a clean suite: hook 34 ok / 0 failed, D3D9 device
  `3840x2160 fmt=21 windowed=1`, back-buffer dump 3840x2160, FOV 100.
- Modern Windows fixes: gamepad A = confirm at boot / jump in game, tutorial
  "Info" popup dismissable with Enter/Space/click, "Fatal error - Can't create
  RenderTarget texture" on alt-tab fixed, "File corrupted" / "Profile creation
  failure" fixed (`Rat\thumb.png` restored), disc-free launch, borderless
  window fixes, shadow draw-order bugfix.

### HD art
- `_hd\`: 326 4x AI-upscaled 3D textures (pure-AI v4 pack, alpha cut-out fix),
  41.8 MB DXT1/DXT5 DDS.
- `_hd_2d\`: 6 AI-upscaled 2D/UI bitmaps - legal notice plate (2048), both
  title logos (1024), gold menu frame (512), chef hat (128), loading-screen
  farmhouse painting (2048). The runtime override is gated by the active menu
  dialog (hook v0.9), so the engine's bitmap reuse cannot leak HD art into
  the wrong screen (e.g. the "Checking for Ratatouille saved games" box).
- 26 genuine cutscenes restored and AI-upscaled to 2048 px JPEG (38,197
  frames) served by the Bink proxy v0.7 with a 4-frame prefetch ring; shipped
  as a separate optional HD-cutscene download.

### Audio
- Classical-DSP audio remaster (no AI): 18 music tracks and 270 dialogue
  lines decoded from the original IMA-ADPCM, 48 kHz / 16-bit, clip repair,
  zero-phase EQ, polyphase resampling, TPDF dither; served in-game by
  block-hash lookup from `_extras\audio_hq\` (288 WAV + `audio_hq.dat`).

### Launcher
- Custom-drawn Paris-bistro / cookbook GUI with live log, 14 option
  checkboxes, display / FOV / performance / enhancement cards and Play button.
- Removed the experimental "Large text at 1440p" checkbox; the launcher always
  writes `text_scale=1.00` (original engine text layout).

### Rolled back / experiments (kept in the dev tree only)
- PS2 hand-painted repaint pass (261 DDS) rejected after in-game review
  (mismatched trees/bushes) and parked in `_hd_ps2\` - not loaded, not shipped.
- Hash-only 2D override (hook v0.7/v0.8) replaced by dialog-gated hook v0.9.
