# Changelog

## 1.4 - 2026-12-31

Launcher **v1.0** + hook DLL **v0.14** + HD cutscene proxy **v0.10** +
`RemyMaster-Doctor.exe` **v1.4**.

1.4 is the current version: tagged `v1.4` in the repository (branch `v1.4`)
and staged in the live test folder. **The 1.4 package has not been uploaded
yet** — the latest public download is still 1.2 "Verified Builds"
(`RemyMaster-1.2-Core.rar`). 1.3 was a development branch folded into 1.4, so
1.4 is the next cumulative package; its archive name, size and SHA-256 will be
fixed when the public package is built. The release gate (full play-through on
both verified builds and the open items in `ROADMAP.md`) is still open.

### 1.4 - cutscene proxy v0.10: raw-JPEG prefetch ring + WIC decode (2026-12-31)

- **Cutscene stutter / black blink (play-through finding 1).** The v0.7 proxy
  decoded every 2048x1024 upscaled frame with GDI+ on one worker thread. On
  the owner's play-through that worker averaged 33-35 ms/frame on `01INT`,
  `02RIVER` and `03SEWER`, so 16-69% of frames missed the 4-frame prefetch
  ring and were decoded synchronously on the render thread (16-53 ms each).
  The JPG frames themselves have no black gap, so the stutter and black blink
  were playback-side stalls.
- **v0.9 (development step, not shipped):** JPEG decode moved to the Windows
  Imaging Component (WIC, ~5-7 ms/frame versus 30-100+ ms for GDI+), with 3
  prefetch workers on a 10-slot ring (`prefetch_ahead=6`) and a 500 ms
  `BinkOpen` warm-up. Full `01INT` then had 0 sync / 0 slow serves, but cold
  first plays of `02RIVER` and `VIDEO021` still had a burst of sync decodes
  while the workers waited on slow disk reads (up to 182.55 ms on one serve,
  40 serves over 8 ms in `VIDEO021`).
- **v0.10 proxy (`src\binkw32\remy_binkw32_v10.cpp`,
  `src\binkw32\build_binkproxy_v10.bat` -> `build\binkw32.dll`, 139,776 B,
  SHA-256 `1D5F852D00A72C6881A064613712A318D11C7A330E10F2B1A448AF1E50F75242`):**
  - A raw-JPEG ring of 64 slots sits in front of the decoders. One I/O thread
    reads whole frame files sequentially up to 63 frames ahead (~15-25 MB for
    the ~200-300 KB frames, about two seconds of playback at 30 fps), so a
    slow-disk or anti-virus burst is absorbed by the buffer instead of
    stalling the render thread.
  - 3 prefetch workers (range 1-4) claim frames in `[FrameNum, FrameNum +
    prefetch_ahead)` (default 6) and decode the JPEG bytes from that ring in
    memory with WIC; GDI+ remains only as a fallback. The synchronous path
    also decodes from the raw ring first and only reads the file directly if
    the bytes are not there yet.
  - `BinkOpen` waits up to 800 ms for the first ahead frames; stale decodes
    after a seek cannot overwrite a newer slot.
  - Fixed a worker race in v0.9: workers read the scaled output size from the
    shared BINK header while the render thread was refreshing it and could
    briefly see the unscaled size, failing that frame's decode to the sync
    path. The scaled size is now snapshotted once per clip.
  - Close summary logs `served/ring/sync/miss/slow>8ms/max_serve`,
    `raw_used/file_used`, worker decode average and I/O reads/average; serves
    slower than 8 ms are listed individually (first 12 per clip).
  - `tools\make_release.ps1` writes `prefetch_ahead=6` and
    `prefetch_threads=3` into the staged `remymaster-bink.ini`.
- **Tests (isolated `tools\bink_harness.cpp`, real BIK + `_cutscenes`, 2026-12-31, default ahead 6 / threads 3):**
- Full clips (same harness, real BIK + `_cutscenes`, defaults ahead 6 / threads 3): `01INT` 2,866/2,866 frames (95,577 ms, 33.35 ms/frame), `02RIVER` 2,191/2,191 (73,157 ms, 33.39), `13STORY` 1,383/1,383 (46,277 ms, 33.46), `03SEWER` 2,430/2,430 (81,144 ms, 33.39), `VIDEO021` 3,113/3,113 (104,017 ms, 33.41). All 11,983 frames ring-served, 0 sync, 0 miss, 0 slow (>8 ms), max serve 6.39 ms (`02RIVER`); harness copy avg 0.81-0.97 ms, max 6.40 ms, 0 copy calls over 8 ms.
- Worker decode avg 5.9-6.9 ms/frame; I/O reads avg 16.4-24.2 ms/file; raw ring supplied 11,959 worker decodes and direct file fallback 33 (workers started before the raw slot arrived); 0 `jpg miss`.
- `01INT` 900-frame run of the final binary: 900/900 ring, 0 sync, 0 slow, max serve 5.91 ms, copy avg 0.84 ms, 0 over 8 ms. One earlier run of the same binary showed a single 317.64 ms harness copy outlier while the proxy's serve timer logged max 2.59 ms and 0 slow serves; it did not recur in the 900-frame rerun or in any full-clip run.
- Comparison: v0.7 `01INT` 600 frames = 36.00 ms/frame, copy avg 15.33 ms / max 94.40 ms, 267 of 600 over 8 ms; v0.9 full `01INT` = 0 sync / 0 slow, but cold `02RIVER` = 11 sync / 10 slow (max 87.77 ms) and `VIDEO021` = 47 sync / 40 slow (max 182.55 ms).
- Not verified in the live game yet: by-eye cutscene check pending on the build staged in `G:` on 2026-12-31.
- **Status:** staged in the live `G:` folder on 2026-12-31 for the owner's
  by-eye check; not pushed until that check passes. These are harness numbers,
  not an in-game confirmation.

### 1.4 - coloured key prompts, gamepad prompt logos, gamepad camera (hook v0.14)

- **Cooking-minigame key prompts no longer blank (Path A regression fixed).**
  The second font page `5c33c32cec50b832` is not plain text: it also holds the
  four dark arrow-key icons used inside the game's white keycaps. v0.13 forced
  RGB=255 on both font pages, so those dark arrows became white-on-white and
  the minigame prompts showed empty white squares. `tools\build_font_atlas.py`
  now accepts `--rgb-from <orig.png>` and keeps the real RGB (dark arrows,
  white text) for `5c33c32cec50b832`; only the pure text page
  `276e45a35bc0ecea` stays RGB=white + coverage alpha. The rebuilt
  `_hd\5c33c32cec50b832.dds` is still a 1024x1024 A8R8G8B8 page with 11 mips
  (5,592,532 bytes, coverage-fraction 0.443, round-trip OK).
- **Gamepad prompt logos.** `--pad-out <file>` writes a gamepad variant of the
  same page (`_hd\5c33c32cec50b832.pad.dds`): the four arrow cells (down/right/
  left/up in the 256 px source) are replaced by coloured **A / B / X / Y**
  badges, matching the game's pad layout (down arrow = A, right = B, left = X,
  up = Y). At font-page load the hook checks whether XInput slot 0 is connected
  and, if so, reads `<texdir>\<hash>.pad.dds` instead of the normal page
  (log `font.hd 5c33c32cec50b832 gamepad detected -> pad variant`,
  `tex.hd ... [font page pad]`). Without a pad (or without the `.pad.dds`) the
  normal coloured arrow page loads (`[font page]`). **Limitation:** the variant
  is chosen when the font page loads at game start; hot-plugging a pad later
  keeps the arrow page until the game is restarted.
- **Gamepad right-stick camera fixed.** Two separate problems were fixed in the
  hook:
  - Horizontal inversion: the stock pad camera turns the wrong way horizontally.
    `pad_cam_invert_x=1` (new config key, default on) swaps the pad
    `CAMERA_LEFT`/`CAMERA_RIGHT` action values. The raw camera slots are
    snapshotted when action 4 is evaluated, so the swap cannot feed the already
    scaled sibling slot back into itself.
  - Speed: v0.13 multiplied the raw XInput right-stick axis by `pad_cam_speed`
    but clamped at 32767, so full tilt was still the stock slow rate. v0.14
    pre-shapes the raw stick by `sqrt(pad_cam_speed)` and applies the real
    multiply to the camera action values in `action_eval_c` (full tilt ~3x
    stock at the default `3.0`, mid-stick gain is `sqrt(speed)*speed`).
    Log: `info pad.cam player=0 action=4 src=5 pad=0.488 kb=0.000 -> 1.465`.
- **Launcher preserves `pad_cam_invert_x`.** No checkbox; the key is read and
  written back like `pad_cam_speed`/`hq_audio`/`text_scale`, default `1`, so
  saving from the GUI does not drop it. The shipped `remymaster.ini` files and
  the generated ini include it.
- **Atlas tooling:** `tools\build_font_atlas.py` gains `--rgb-from` and
  `--pad-out`; the text page recipe is unchanged. The header docstring now
  documents both pages and the gamepad variant.
- **Versions:** hook bumped to **v0.14** (the log line reads
  `RemyMaster hook v0.14 starting`); launcher stays **v1.0**, Doctor **v1.4**.
  Patch-site count unchanged (50 sites, `35 ok, 0 failed`).

### 1.4 - HD / crisp text, Path A (hook v0.13)
- **Uncompressed font atlases with a full mip chain.** `_hd\276e45a35bc0ecea.dds`
  and `_hd\5c33c32cec50b832.dds` are 1024x1024 **A8R8G8B8** pages with an
  11-level box-filtered mip chain (5,592,532 bytes each, up from 1,398,256 for
  the DXT5 pages). `276e45a35bc0ecea` is pure text (RGB = white, alpha =
  coverage, 78.3% transparent); `5c33c32cec50b832` also carries the dark
  arrow-key icons, so since v0.14 it keeps the source artwork RGB instead of
  being forced to white - the v0.13 first cut white-washed this page and made
  the minigame key prompts blank (fixed above; 55.7% transparent).
- **The engine now gets all levels.** The only `D3DXCreateTextureFromFileInMemoryEx`
  call site (`0x676127`) asks for `MipLevels=1`; for the two font hashes the
  hook switches to `MipLevels=0` and logs `font.hd ... engine requested
  mips=1 -> full chain`. Verified in an isolated 1920x1080 run:
  `ok font.hd 5c33c32cec50b832 1024x1024 fmt=21 levels=11 (uncompressed atlas,
  Path A)` and the same for `276e45a35bc0ecea`.
- **Font sampler forced to trilinear (+ anisotropic).** The stage that binds a
  font page is tracked in `SetTexture`; the sampler state hook and the bind
  itself force `MIPFILTER=LINEAR` (and 16x anisotropic when `aniso=1`). Log:
  `ok font.sampler stage 0 -> trilinear + anisotropic (HD font page)`. With
  `aniso=0` the font stage still gets trilinear mips.
- **Pipeline tool:** `tools\build_font_atlas.py <upscaled.png|old.dds> <out.dds>`
  builds the transparent atlas from the lossless AI-upscaled PNG (preferred) or
  an older DDS, zeroes AI background noise below 8/255, writes the ARGB page
  with full mips and checks the round-trip. Log-only evidence is automated; at
  1080p a static legal-screen before/after crop is close (the old DXT5 page was
  already minified 4-6x), so a 1440p+ / in-motion by-eye check is still wanted.
- **Layout untouched:** `text_scale` stays `1.00`; glyph positions, metrics and
  the retired global text multiplier are unchanged.

### 1.4 - sampler fix, release polish, docs
- **MIPFILTER bug fix (hook v0.13):** v0.12 mapped `D3DSAMP_MIPFILTER` values
  of `LINEAR` to `D3DTEXF_ANISOTROPIC`, which D3D9 rejects for a mip filter.
  The call failed and those samplers silently lost mipmapping. Now only
  `MINFILTER`/`MAGFILTER` map `LINEAR` to anisotropic; `MIPFILTER` stays valid.
  This applies to every sampler the engine sets to `LINEAR`, not only text.
- **Sampler hook coverage:** `SetSamplerState` is hooked when `aniso=1` **or**
  `hd_textures=1`, so HD font mips still work with anisotropic filtering off.
  Log prefix remains `ok aniso.sampler hook device vtable[69] -> ...`.
- **`tools\make_release.ps1 -WithCutscenes`:** optional Core + HD cutscene
  mode. Copies the generated `_cutscenes\` JPG frames from
  `-CutscenesSource` (default `<repo>\_cutscenes`), skips logs, keeps the
  forbidden-file scan (no `.bik`, game executables, logs). Tested staging-only
  with a small dummy tree; the 7.6 GB cutscene pack was not rebuilt here.
  `docs\IDEAS.md` is added to the staged docs mirror.
- **Launcher layout polish (v1.0, 2026-12-31):** fixes the text collisions
  reported from the old v0.7 launcher. The Play-button/Performance-card
  overlap of v0.7/v0.8 was already removed in v0.9 (Play moved to y=650, with
  the QUICK PRESETS strip at y=600 between card and Play); v1.0 additionally
  moves the 15 Enhancements checkboxes from y=172 down to y=180 so the card
  divider (y=175) no longer runs through "HD texture pack (4x upscale)",
  lifts the Performance hint 3 px off the bottom border, and shows
  `Custom profile (no preset matches)` in the presets strip when the settings
  do not match Performance/Balanced/Quality. Control rectangles and the Play
  click centre `(154, 677)` are unchanged.
- **Versions:** launcher `v1.0` (label/report string + the layout polish
  above; otherwise the v0.9 UI), hook `v0.13` at that point (bumped to `v0.14`
  with the key-icon/gamepad fixes above), Doctor `v1.4`.
  `tools\check_build_report.py` labels the verified hashes with the 1.4 counts
  (50/50 and 49/50).
- **New `docs\IDEAS.md`:** clear, simple re-enhancements - what was done and a
  few small candidates for later, with no stronger claim than the evidence.

### 1.3 items carried into 1.4 (launcher v0.9, hook v0.12 base)
- **Launcher v0.9:** QUICK PRESETS strip (Performance / Balanced / Quality),
  **Reset profile**, Windows display-scaling warning when `Desktop (auto)` is
  used at 110%+ scaling with a one-click switch to the full panel size,
  "Cursor fixes (clip + auto-hide)" row, shorter status messages, 820x862
  layout (Play centre `(154, 677)`), windowless dump loads the log.
- **Hook v0.12:** `cursor_autohide=1` default, `cursor.auto_hide` site at RVA
  `0x254711` (9 bytes NOPed; 50 sites total, `35 ok, 0 failed`); FPS overlay
  scaled with render height plus 60% black backdrop and scaled shadow.
- **Doctor v1.3:** corrected known-build notes (50/50 and 49/50 sites).
- **`tools\make_release.ps1`:** build -> optional matrix -> stage Core ->
  RAR5 -> archive test -> SHA-256 manifest; docs mirror; refuses forbidden
  files and dirty trees without `-AllowDirty`.
- **Docs:** `docs\GALLERY.md`, `docs\CUTSCENE-SUPPLY.md`,
  `docs\LOCALISATION.md`, ini comments and probe click coordinates updated.

### Test evidence for the 1.4 build (2026-12-31, isolated copies)
- **Binaries built from this tree (1.4: hook v0.14, cutscene proxy v0.10, Doctor v1.4):**
  `RemyMaster.exe` 265,216 B sha256
  `8A272814AB67F747D14B119CA1CEE282F0CE6D0BE3EBE9DA869C36E9724DA013`;
  `remymaster.dll` 242,176 B sha256
  `400F860D29B6F8CDA5088349F189B252620ED6F0F72636C1CBF7E1B45D8FA701` (the
  same hook v0.14 binary that passed the matrix below); `RemyMaster-Doctor.exe`
  184,320 B sha256
  `15AC0E66F1EF838391E342AC37E91EF0E8D1CC4C3DB4F17BF67F6350883D4B5D`;
  `build\binkw32.dll` (proxy v0.10) 139,776 B sha256
  `1D5F852D00A72C6881A064613712A318D11C7A330E10F2B1A448AF1E50F75242`.
  `RemyMaster.exe` and `RemyMaster-Doctor.exe` were rebuilt on 2026-12-31 only
  to change the version text to `RemyMaster 1.4` / `RemyMaster-Doctor.exe v1.4`;
  the builds that passed the matrix were otherwise identical (`RemyMaster.exe`
  `F4CFB57E...C4520EC1`, Doctor `EC83A5D4...BB7D116E`; earlier `RemyMaster.exe`
  `75d20e28...`, `remymaster.dll` `9ebac575...`, Doctor `4af05cde...` were the
  same source before the hook v0.14 key-icon/gamepad changes; MSVC rebuilds of
  the same source differ in hash/timestamp, so the hashes above are the ones
  shipped). With the rebuilt pair, a windowless `REMYMASTER_UI_DUMP` render
  wrote the launcher image at 100% scaling and Doctor on the live `G:` copy
  printed `Doctor: RemyMaster-Doctor.exe v1.4` + `VERDICT: VERIFIED BUILD -
  2007 PC no-CD variant`. The launcher v1.0 layout polish was verified with
  windowless `REMYMASTER_UI_DUMP` renders at 100% and 125% scaling.
- **Hook v0.14 runtime probe (isolated suite on `E:`, final build, gamepad
  connected on XInput slot 0):** log line `RemyMaster hook v0.14 starting`;
  `config: ... pad_cam_speed=3.00 pad_cam_invert_x=1`; the font page loaded
  with `info font.hd 5c33c32cec50b832 gamepad detected -> pad variant
  (5592532 bytes)`, `tex.hd ... [font page pad]`, `ok font.hd
  5c33c32cec50b832 1024x1024 fmt=21 levels=11 (uncompressed atlas, Path A)`
  and the `276e45a35bc0ecea` page as normal. With the `.pad.dds` temporarily
  renamed away, the same run logged `[font page]` and both pages loaded
  (`levels=11`). Arrow cells of the normal page and A/B/X/Y badges of the pad
  page were also checked in an offscreen 4x crop on white keycap backgrounds.
  **Not yet re-checked by eye in the live cooking minigame** (owner stopped
  playing); the log/crop evidence is not a gameplay play-through.
- **Gamepad camera runtime check (test-only build, not shipped):** a
  `REMYMASTER_PAD_CAM_SIM` build injected right-stick X=16000 and logged
  `info pad.cam player=0 action=4 src=5 pad=0.488 kb=0.000 -> 1.465` at
  `pad_cam_speed=3.00` - CAMERA_LEFT reads the un-swapped CAMERA_RIGHT pad
  slot, scaled x3, and the sibling action did not double-scale. Real-stick
  feel/sensitivity is still to confirm in play.
- **Stability matrix, final hook v0.14 build, no-CD exe (`93b29ac6...`):**
  4/4 PASS at 1080p, 1440p, 3440x1440 (FOV 112) and 4K; `35 ok, 0 failed`,
  READY, device and dump match each profile, isolated suite on `E:`.
- **Stability matrix, final hook v0.14 build, original disc exe
  (`62488a01...`):** 4/4 PASS at the same four profiles; `35 ok, 0 failed`,
  READY, device and dump match, `build: 2007 PC original disc ...`, `ok
  disc.bypass3 rva 0x255015 already applied (no change needed)`. Same suite
  binaries/HD packs with `Rat\overlay.exe` swapped to the unmodified disc
  backup; live install untouched.
- **Doctor (v1.5 binary during the matrix runs, rebuilt as v1.4 for the release):**
  no-CD build `50/50 match the verified layout at the expected RVAs`,
  `VERDICT: VERIFIED BUILD - 2007 PC no-CD variant`; original disc build
  `49/50 match ...`, `VERDICT: VERIFIED BUILD - 2007 PC original disc`, only
  `disc.bypass3` differing. Those matrix reports name
  `RemyMaster-Doctor.exe v1.5`; the rebuilt v1.4 binary re-run on the live
  `G:` copy prints `RemyMaster-Doctor.exe v1.4` with the same verdict.
- **HD text probe (hook v0.13; v0.14 re-probed for the pad variant above), no-CD build, 1920x1080:** isolated suite; intro, legal,
  title, menu book (PROFILES, LOAD GAME, SOUND OPTIONS, OPTIONS) rendered;
  both font pages loaded as 1024x1024 `fmt=21` with `levels=11`; `font.sampler
  stage 0 -> trilinear + anisotropic`; log 614 lines, no crash, 120 FPS.
- **Menu smoke probe (automated SendInput, no-CD build, 1920x1080, isolated
  suite, 2026-12-31):** scripted Enter/Space taps launched through the
  launcher and reached the Pixar/THQ intro, legal notice, title, book menu,
  PROFILES, LOAD GAME, SOUND OPTIONS / OPTIONS and MENU screens (38 captures,
  log 563 lines, `done: 35 ok, 0 failed`, no crash or error line). It did
  **not** reach gameplay, so it is not a play-through and says nothing about
  level, gameplay or cutscene-transition issues. Mid-run the desktop focus
  moved to other windows (Task Switching / RustCord / OpenCode Rune); after
  that DirectInput logged `Acquire hr=0x80070005` and the scripted keys were
  correctly not delivered to the unfocused game (`run_unfocused=1` keeps
  rendering, input stops). `tools\probe_flow.ps1` remains a developer probe,
  not a gated pass/fail test.

### Still open after 1.4 (before the public package is uploaded)
- Full play-through on both verified builds (boot + first frame is automated;
  the owner plans to play through later - not done yet).
- HD text by-eye check at 1440p+ and in motion (Path A log checks pass).
- Remaining HD 2D/UI art (PRESS START, HUD counter, radar icon, hint bubble,
  named interface sprites).
- 21:9 HUD / minimap / radar anchoring.
- By-eye confirmation of cursor auto-hide, the FPS counter in motion and
  VSync on a VRR display; real-hardware HiDPI check of the scaling warning.
- More verified builds and a real scripted full play-through test.
- P2/P3 ideas from `ROADMAP.md` (PS2 repaint accept list, texture pack v5,
  lighting/ReShade, input remapping, audio, localisation testing).

## 1.3 (development, folded into 1.4 - not released separately)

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
