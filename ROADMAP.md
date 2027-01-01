# RemyMaster roadmap - after 1.4

1.0 was released on 2026-12-26 (launcher v0.6b, hook v0.9). 1.1 "Works
Everywhere" was released on 2026-12-28 (launcher v0.7, hook v0.10) and added
multi-build safety, the Doctor/report tooling, installer helpers and the
stability matrix. **1.2 "Verified Builds"** was released on 2026-12-28
(launcher v0.8, hook v0.11, Doctor v1.2) and verifies both the no-CD and the
original disc 2007 PC executables; it is still the **latest public release**.

**1.4 is the current version** (launcher v1.0, hook v0.14, cutscene proxy
v0.10, Doctor v1.4; 50 patch sites, `35 ok, 0 failed`), tagged `v1.4` in the
repository (branch `v1.4`) and staged in the live test folder. It folds in the
1.3 launcher/hook polish, the HD text work, the hook v0.14
key-icon/gamepad fixes and the cutscene proxy v0.10 fix, so 1.3 was never
published separately. **The 1.4 package has not been uploaded yet**: the
latest public download is still 1.2 "Verified Builds", and the remaining MUST
items below are the gate for the public package. Nothing here is promised for
a specific date.

**Test workflow (since 2026-12-31):** the live `G:\Games\Ratatouille` folder is
the test hub. New builds are deployed there first for the owner's by-eye
check; a change is committed and pushed to GitHub only after the owner
confirms the live test.

## Done in 1.4

### 1.4 - cutscene proxy v0.10: raw-JPEG prefetch ring + WIC decode (2026-12-31)

- **Cutscene stutter/black blink fix (play-through finding 1).** Proxy v0.10
  (`src\binkw32\remy_binkw32_v10.cpp`, `src\binkw32\build_binkproxy_v10.bat`
  -> `build\binkw32.dll`, 139,776 B, SHA-256 `1D5F852D00A72C6881A064613712A318D11C7A330E10F2B1A448AF1E50F75242`) adds a raw-JPEG ring
  of 64 slots in front of the decoders: one I/O thread reads whole frame files
  up to 63 frames ahead (~15-25 MB, about two seconds at 30 fps), and 3
  prefetch workers decode from memory with WIC (~5-7 ms/frame versus 30-100+
  ms with GDI+) into a 10-slot decoded ring (`prefetch_ahead=6`), with an
  800 ms `BinkOpen` warm-up. The synchronous path also decodes from the raw
  ring first. GDI+ stays only as a fallback; older ini files with
  `prefetch_ahead=4` still work; `make_release.ps1` writes the new defaults.
  This follows the development-only v0.9 (WIC + 3 workers), which removed all
  stalls on full `01INT` but still had cold-play sync bursts on `02RIVER`
  (11 sync, 10 slow) and `VIDEO021` (47 sync, 40 slow, max serve 182.55 ms);
  v0.10 also fixes a v0.9 worker race on the scaled surface size.
- **Tests (isolated harness on real BIK + `_cutscenes`, 2026-12-31):**
  - 5 full clips, 11,983 frames, real BIK + `_cutscenes`, defaults ahead 6 / threads 3: `01INT` (2,866), `02RIVER` (2,191), `13STORY` (1,383), `03SEWER` (2,430), `VIDEO021` (3,113) all 100% ring-served, 0 sync, 0 miss, 0 slow (>8 ms), max serve 6.39 ms; harness copy avg 0.81-0.97 ms, 0 copy calls over 8 ms; 33.35-33.46 ms/frame against the 33.33 ms 30 fps budget.
- Worker decode avg 5.9-6.9 ms/frame; I/O thread 16.4-24.2 ms/file average on the real `G:` files, with the 63-frame raw ring covering the slow reads that caused v0.9's cold sync bursts (02RIVER 11 sync / 10 slow; VIDEO021 47 sync / 40 slow, max 182.55 ms).
- Also a 900-frame `01INT` run of the final binary: 900/900 ring, 0 sync, 0 slow, max serve 5.91 ms, copy avg 0.84 ms, 0 copy calls over 8 ms (harness 33.36 ms/frame).
- Not yet checked by eye in the live game; the build is staged in `G:`.
- **Status:** deployed to the live `G:` hub (proxy in `Rat\binkw32.dll` and
  `_bink_proxy\binkw32.dll`, `remymaster-bink.ini` ahead 6 / threads 3) for
  the owner's by-eye check. Not committed/pushed until the owner confirms.

### 1.4 - key icons, gamepad prompts, gamepad camera (hook v0.14, 2026-12-31)
- **Cooking minigame blank key prompts fixed.** `tools\build_font_atlas.py`
  gained `--rgb-from`: the icon page `5c33c32cec50b832` now keeps the source
  artwork RGB (dark arrow glyphs, white text) while only the text page
  `276e45a35bc0ecea` is RGB=white + coverage alpha. `_hd\5c33c32cec50b832.dds`
  is rebuilt as 1024x1024 A8R8G8B8, 11 mips, round-trip OK.
- **Gamepad prompt page.** `--pad-out` writes `_hd\5c33c32cec50b832.pad.dds`
  with coloured A/B/X/Y badges in the four arrow cells (down=A, right=B,
  left=X, up=Y). The hook reads it at font-page load only when XInput slot 0
  is connected (`font.hd ... gamepad detected -> pad variant`,
  `[font page pad]`); otherwise the normal arrow page loads. Hot-plugging a
  pad after startup keeps the arrow page until restart.
- **Gamepad camera fixed.** `pad_cam_invert_x=1` (default, preserved by the
  launcher) swaps pad CAMERA_LEFT/RIGHT using a raw-slot snapshot so the swap
  cannot double-scale; `pad_cam_speed` is pre-shaped by `sqrt` on the raw
  stick and applied for real to the camera action values (full tilt ~3x
  stock at the default 3.0). Launcher v1.0 reads/writes the new key.
- **Version:** hook bumped to v0.14; launcher stays v1.0; Doctor reports `v1.4` in the 1.4 build;
  patch sites unchanged (50 sites, `35 ok, 0 failed`).
- **Tests (isolated suite on `E:`, 2026-12-31):** final build matrix 4/4 PASS
  on both verified builds; hook v0.14 font probe with a pad connected logged
  `gamepad detected -> pad variant`, `[font page pad]`, both pages
  `1024x1024 fmt=21 levels=11`; renaming the pad file away gave `[font page]`
  and the same load; a test-only stick-simulator build logged
  `pad.cam player=0 action=4 src=5 pad=0.488 kb=0.000 -> 1.465` (swap + x3,
  no double-scaling). Not yet checked by eye in the live cooking minigame or
  with a real stick in hand.

### 1.4 - HD / crisp text, Path A (hook v0.13)
- **Uncompressed font atlases with mips.** The engine's two bitmap-font pages
  are the DDS files hashed `276e45a35bc0ecea` and `5c33c32cec50b832`. Their
  `_hd\` overrides are 1024x1024 **A8R8G8B8** pages with a full 11-level
  box-filtered mip chain. `276e...` is pure text (RGB = white, alpha =
  coverage, 78.3% transparent); `5c33...` also holds the dark arrow-key icons
  and since v0.14 keeps the source artwork RGB instead of being white-washed
  (the v0.13 cut forced RGB=255 there, which made the minigame key prompts
  blank; fixed under v0.14 above). At 1080p a
  static before/after crop is close (the old DXT5 page was already being
  minified 4-6x); the gain is cleaner minification and no DXT5 block noise.
  By-eye confirmation at 1440p+ and in motion is still recommended.
- **Engine now actually gets the chain.** The single D3DX call site
  (`0x676127`) asks for `MipLevels=1`. For the two font hashes the hook logs
  `font.hd ... engine requested mips=1 -> full chain` and loads with
  `MipLevels=0`; log evidence: `ok font.hd 276e45a35bc0ecea 1024x1024 fmt=21
  levels=11 (uncompressed atlas, Path A)` for both pages.
- **Font sampler forced to trilinear.** The stage that binds a font page is
  tracked in `SetTexture`; `SetSamplerState` and the bind itself force
  `MIPFILTER=LINEAR` (plus 16x anisotropic when `aniso=1`). Log:
  `ok font.sampler stage 0 -> trilinear + anisotropic (HD font page)`.
  With `aniso=0` the font stage still becomes trilinear.
- **Rebuildable pipeline:** `tools\build_font_atlas.py <upscaled.png|old.dds>
  <out.dds>` builds the transparent atlas and full mip chain from the lossless
  AI-upscaled PNG (or an older DDS) and verifies the round-trip.
- **No layout change:** `text_scale` stays `1.00`; the retired global glyph
  multiplier is not brought back. Path B (own text renderer) is not planned
  unless a real visual gap remains after by-eye review.

### 1.4 - sampler fix, release polish, docs
- **MIPFILTER bug fix:** hook v0.12 mapped `D3DSAMP_MIPFILTER` values of
  `LINEAR` to `D3DTEXF_ANISOTROPIC`, which D3D9 rejects for a mip filter, so
  the call failed and those samplers silently lost mipmapping. v0.13 maps only
  `MINFILTER`/`MAGFILTER` to anisotropic and leaves `MIPFILTER` valid. This
  affects every sampler the engine sets to `LINEAR`, not just text.
- **Sampler hook coverage:** `SetSamplerState` is hooked when `aniso=1` **or**
  `hd_textures=1`, so HD font mips work with anisotropic off.
- **`tools\make_release.ps1 -WithCutscenes`:** optional Core + HD cutscene
  archive mode. Adds the generated `_cutscenes\` JPG frames from the live copy
  or `-CutscenesSource`, skips logs, keeps the forbidden-file scan (no `.bik`,
  no game executables, no logs). Tested staging-only with a small dummy
  cutscene tree; the 7.6 GB cutscene pack itself was not rebuilt for this run.
- **Launcher layout polish (v1.0):** fixes the text collisions visible in the
  old v0.7/v0.8 launcher and in the current Enhancements card. The Play /
  Performance-card overlap was already removed in v0.9 (Play at y=650, presets
  strip at y=600); v1.0 moves the Enhancements checkbox rows from y=172 to
  y=180 so the card divider (y=175) no longer crosses "HD texture pack", lifts
  the Performance hint to y=569, and shows `Custom profile (no preset matches)`
  in the presets strip when no preset matches. Play click `(154, 677)` is
  unchanged; verified with windowless UI dumps at 100%/125%.
- **Versions:** launcher `v1.0` (string/report bump + layout polish), hook
  `v0.13` at that point (now `v0.14` with the key-icon/gamepad fixes above),
  Doctor `v1.4`; `tools\check_build_report.py` labels the verified hashes
  with the 1.4 site counts (50/50 and 49/50).
- **New `docs\IDEAS.md`:** clear, simple re-enhancements: what was done and a
  few small candidates for later (no overclaim, no game files).

### 1.3 - carried into 1.4 (launcher v0.9, hook v0.12 base)
- **Launcher v0.9:** QUICK PRESETS strip (Performance / Balanced / Quality),
  **Reset profile** button, Windows display-scaling warning when
  `Desktop (auto)` is used at 110%+ scaling with a one-click switch to the
  full panel size, "Cursor fixes (clip + auto-hide)" row writing both
  `cursor_fix` and `cursor_autohide`, shorter status messages, 820x862
  layout (Play centre `(154, 677)`), windowless dump loads the log.
- **Hook v0.12:** `cursor_autohide=1` default and `cursor.auto_hide` site at
  RVA `0x254711` (9 bytes NOPed; 50 sites total, `35 ok, 0 failed`); FPS
  overlay scales with render height and has a 60% black backdrop + scaled
  shadow.
- **Doctor v1.3:** corrected known-build notes (50/50 and 49/50 sites).
- **`tools\make_release.ps1`:** build -> optional matrix -> stage Core ->
  RAR5 (`-m5 -md32m`) -> archive test -> SHA-256 manifest; includes a `docs\`
  mirror so docs links work in the package. Core-only by default; the
  separate cutscene volumes are now available with `-WithCutscenes`.
- **Docs:** `docs\GALLERY.md`, `docs\CUTSCENE-SUPPLY.md`,
  `docs\LOCALISATION.md`, `docs\IDEAS.md`; README/INSTALL/MANUAL/CHANGELOG/
  TESTED-BUILDS, ini comments and probe click coordinates updated.

### Test evidence for the 1.4 build (see CHANGELOG for details)
- Isolated-suite probe on the no-CD build, 1920x1080: `font.hd` loaded both
  font pages as 1024x1024 `fmt=21` with `levels=11`; `font.sampler stage 0 ->
  trilinear + anisotropic`; intro, legal, title, menu/book, LOAD GAME, SOUND
  OPTIONS and OPTIONS screens rendered; log clean, no crash.
- Automated menu smoke probe (SendInput Enter/Space, no-CD build, 1920x1080,
  isolated suite): intro, legal, title, book menus, PROFILES, LOAD GAME,
  SOUND OPTIONS, OPTIONS and MENU rendered with `35 ok, 0 failed` and no crash;
  it did not reach gameplay, and desktop focus changes made DirectInput log
  `Acquire hr=0x80070005` until the game was foreground again. Not a play-through.
- Hook v0.14 final build, isolated suite: stability matrix 4/4 PASS on both
  verified builds (35 ok, 0 failed; 1080p, 1440p, 3440x1440 FOV 112, 4K) and
  the gamepad font-page probe (pad variant + fallback) described above.
- Stability matrix (4 profiles) and Doctor runs on both verified builds are
  recorded in `CHANGELOG.md` and `docs\TESTED-BUILDS.md`.

## Still open for the public 1.4 package (MUST)
1. **Full play-through on both verified builds.** The matrix covers boot,
   patch log, D3D9 device and the first rendered frame at four resolutions;
   it is not a play-through. Needed: start to finish (or at least every
   world, menu, cutscene transition, save/load and the ending) with the new
   launcher/hook, recording what was played and any visual issue. The owner
   plans to do this later; until then the public 1.4 package stays unpublished.
2. **By-eye checks.** Cursor auto-hide in menus and gameplay, the FPS counter
   backdrop in motion, VSync on a VRR display, the display-scaling warning on
   a real HiDPI desktop, and HD text at 1440p+ / in motion (Path A log checks
   pass, but static 1080p crops look close to the old DXT5 pages).
3. **Remaining HD 2D/UI art.** Still original: PRESS START captions, HUD
   "0/35" counter, radar / rat HUD icon, tutorial hint bubble, and the named
   interface sprites (`SPLASH*`, `INT_LIFE*`, `INT_REMY`, `INT_GOLD_*`,
   `INT_COLLECT*`). They use the font / 3D-sprite paths, not the six 2D
   bitmaps covered by `_hd_2d\`.
4. **21:9 HUD / minimap / radar layout.** These widgets still stretch with the
   aspect ratio; needs per-widget anchors or a safe-zone remap.

### Play-through findings (owner, live `G:` updated to 1.4, 2026-12-31)

Recorded while the owner played the story. Items 5 and 6 were fixed on
2026-12-31 in hook v0.14 and item 1 has a proxy v0.10 fix staged on `G:` for
by-eye confirmation (2026-12-31); items 2-4 remain open. The live folder was
synced to the final hook v0.14 build (launcher v1.0, Doctor v1.4, both `5c33`
font pages), keeping the owner's `remymaster.ini` settings, and then received
the cutscene proxy v0.10 test build.

1. **Cutscene stutter and black flashes.** `%TEMP%\_binkdebug.log` from the
   run: the v0.7 prefetch worker averages 32.8 ms/frame on `01INT`, 34.8 on
   `02RIVER`, 33.6 on `03SEWER`, while half to two-thirds of sampled frames
   fall back to a synchronous decode on the render thread (01INT at #1800:
   900 ring hits / 900 sync; 02RIVER at #3600: 1357 / 2243; 03SEWER at #6000:
   2764 / 3236), each sync decode taking 16-53 ms. That explains the FPS drops.
   The JPGs themselves have no black gap (file-size scan of all frames of
   01INT/02RIVER/14COLONY/VIDEO0xx/13STORY: only 01INT frame 0 and
   VIDEO031 frame 4 are black), so the black blink at the end of the intro and
   in the family-chase cutscene is playback-side (prefetch ring too small/slow,
   sync path stalls) and needs a proxy fix + retest. The cutscene pack itself
   is unchanged since 1.0.
   **Fix in proxy v0.10 (2026-12-31, staged on `G:` for by-eye test):** raw-JPEG
   prefetch ring (one I/O thread reading up to 63 frames ahead) + WIC decode
   (~5-7 ms/frame) on 3 prefetch workers with a 10-slot ring (`prefetch_ahead=6`)
   and an 800 ms `BinkOpen` warm-up. Harness on the full clips: 5 full clips / 11,983 frames (01INT, 02RIVER, 13STORY, 03SEWER, VIDEO021) each 100% ring-served, 0 sync, 0 miss, 0 serve over 8 ms, max serve 6.39 ms, pacing 33.35-33.46 ms/frame (30 fps clips)..
   By-eye confirmation in the live game is pending; if a black blink still
   appears, the next place to look is the game's own cutscene transition
   rather than decode stalls.
2. **Chapter backgrounds LQ except the first one.** Only the loading painting
   `1eaa597811864692` is in `_hd_2d`; the 11 other `CHAPTER_BG` pictures and
   the other 2D art (5 `SPLASH_PLATE` box-back plates, 4 `EXTRAS_CARD`, 34
   `GALLERY_STILL`, `MENU_BG`, named `SPLASH*`/`INT_*`/logo sprites) are in the
   1,695 already-upscaled PNGs under `_source-art\upscaled(\text)` that the
   hook's gated 2D override cannot load yet.
3. **HUD / 2D icons still LQ - e.g. the chicken stealth meter.** The owner
   means the in-game HUD widget shown while hiding under a box during the
   first yard/chicken stealth section (not the boot logos): the chicken-face
   icon with the green-to-red "tolerance" line that fills as you move under
   the chicken's gaze. It is drawn through the engine's 2D sprite/HUD path,
   not the six gated bitmaps in `_hd_2d`, so it has no HD override yet; it is
   not in the 2,020 extracted DPC bitmaps either and needs the runtime 2D
   dump/named-sprite path. Other HUD/UI icons (radar, hint bubble, press-start,
   menu logos) are in the same bucket. The tutorial book pages are LQ too
   (owner: water tutorial that opens the book explaining the HUD, health and
   healing - its logos/icons are low-res). Of the 11 extracted `TUT*` bitmaps,
   only `TUT04` (128 px) is hooked; `TUT04E`, `TUT07`, `TUT11`, `TUT12`,
   `TUT13` and the rest are `runtime_loaded=no`.
4. **Many world/prop textures still LQ - sewer pipes, brick-like floor, a lot
   of cans.** `_source-art\manifest.csv`: only 325 of the 2,020 bitmaps are
   `runtime_loaded=yes` (82 WORLD, 230 WORLD_RUNTIME, 5 CUTSCENE, 6 CHARACTER,
   2 PACK) and those are the ones `_hd` (326 DDS) can override. Still
   `runtime_loaded=no`: 1,421 WORLD, 184 CUTSCENE, 16 CHARACTER, 18 PACK plus
   all 2D art. Example: every `WORLD_PIPECT`/`WORLD_PIPEKN` entry (45) is
   unhooked. The upscaled PNGs exist, but these bitmaps do not pass through
   the D3DX loader `_hd` hooks, so a second texture loader path is needed
   (same workstream as item 2); this is not a missing-upscale problem.
   Owner also sees many unenhanced textures in the **dream worlds**. Those
   live in the `RTC\*.DPC` packs (manifest category `CUTSCENE_`, which the
   source-art README describes as cutscene actors, dream sequences and
   tutorials): only 5 of 189 are `runtime_loaded=yes`, so 184 are original
   low-res too. Overall only 325 of 2,020 extracted bitmaps (~16%) are
   hooked; the HD pack is far from complete until the second loader is
   covered. Upscaled PNGs for all of them already exist.
5. **Gamepad right stick camera** - horizontal look is very slow even at max
   sensitivity and left/right is inverted (stick left turns camera right).
   **Fixed in hook v0.14 (2026-12-31):** the raw stick is pre-shaped by
   `sqrt(pad_cam_speed)` and the real speed multiply is applied to the camera
   action values (`action_eval_c`), so the raw 32767 clamp no longer caps the
   speed; `pad_cam_invert_x=1` swaps CAMERA_LEFT/RIGHT using a raw-slot
   snapshot taken at action 4. Test-only stick-simulator log: `pad.cam
   player=0 action=4 src=5 pad=0.488 kb=0.000 -> 1.465` at speed 3.00, no
   sibling double-scale. Real-stick feel/sensitivity still to confirm in play.
   The final v0.14 binaries are synced to live `G:`; by-eye test of the
   minigame prompts and the pad camera is still pending.
6. **Cooking minigame key prompts are blank (1.4 Path A regression).** Owner
   screenshot: the five keycap prompts beside the ingredient plates are empty
   white squares. Cause found: the second font page `5c33c32cec50b832` is not
   plain text - its 256x256 page carries the four dark arrow-key icons
   (up/down/left/right) on transparency, while only `276e45a35bc0ecea` is the
   pure-white text page. `tools\build_font_atlas.py` forces RGB=255 on both,
   so the arrows become white-on-white and disappear inside the engine's white
   keycap. Fix (later): build the `5c33` page from the upscaled PNG keeping its
   real RGB/alpha (only the white-text page stays RGB=white), re-check the
   font sampler, and verify the minigame prompts by eye. Owner also asked that
   when a gamepad is in use those prompts show **gamepad button logos** (A/B/X/Y,
   D-pad) instead of the arrow-key icons; the stock page has only the arrows, so
   gamepad glyphs need a new atlas/override, not just a colour fix.
   **Immediate workaround applied in the live folder (2026-12-31):**
   `G:\Games\Ratatouille\_hd\5c33c32cec50b832.dds` was swapped back to the
   pre-1.4 1024x1024 DXT5 page (11 mips, real RGB, sha256 `D220C095...`, the
   `_extras\hd_v4_ai_baseline` copy) so the arrow icons are visible again and
   the minigame is playable after a game restart. The 276e text page stays the
   new A8R8G8B8 atlas. The proper coloured / gamepad-glyph rebuild is still
   to do; note the minigame reshuffles the required key on every new vegetable,
   so blank prompts make it unplayable, not just awkward.
   **Follow-up after the swap (owner, same day):** arrows are visible and
   work. On a gamepad the minigame only uses A/B/X/Y, but the stock icons are
   arrows placed by button position: up arrow = Y, left arrow = X, right arrow
   = B, down arrow = A. Owner wants those four slots to show real **A/B/X/Y
   button logos** when a gamepad is in use. Plan: keep the coloured arrow page
   for keyboard, and serve a gamepad variant of `5c33c32cec50b832` (same 4
   icon slots, A/B/X/Y art, full mips) from the hook while an XInput pad is
   connected/active - or pick the variant at font-page load based on pad state.
   Also still LQ in the minigame: the **ingredient/vegetable icons shown at the
   top when it asks for a vegetable** - another unhooked 2D/HUD icon set.
   **Fixed in hook v0.14 (2026-12-31):** `5c33c32cec50b832` is rebuilt with its
   real RGB (dark arrows visible again, 1024x1024 A8R8G8B8, 11 mips) and
   `_hd\5c33c32cec50b832.pad.dds` provides A/B/X/Y badges in the four arrow
   cells; the hook loads the pad variant when XInput slot 0 is connected at
   font-page load, otherwise the coloured arrow page. Verified in an isolated
   suite by log (`gamepad detected -> pad variant`, `[font page pad]` and the
   fallback `[font page]`, both `levels=11`) and an offscreen glyph crop; the
   live minigame still needs a by-eye confirmation, and the vegetable icons
   themselves remain an open 2D/HUD item.

## Done in 1.2
- Second verified build: the original disc executable (`62488A01...`, 48/49
  sites in 1.2, now 49/50) added to `kRmKnownBuilds`; the already-present
  `disc.bypass3` jump is accepted as `already applied (no change needed)`
  instead of `FAIL`.
- Accurate build labels everywhere: "2007 PC no-CD variant" and "2007 PC
  original disc" replace the misleading "Retail 2007 PC" / "retail layout".
- Stability matrix 4/4 PASS on both verified builds (1080p, 1440p, 3440x1440
  FOV 112, 4K - 34 ok, 0 failed, READY, device + dump match).
- `tools\check_build_report.py` and the GitHub issue form **Build report /
  unsupported copy**.

## Done in 1.1
- Build fingerprint (SHA-256 + size), masked site signature table and
  in-memory layout check.
- Vanilla safe mode on unknown builds; opt-in compatibility mode relocating
  sites by unique signature and logging skipped ones.
- `RemyMaster-Doctor.exe`, launcher build verdict, **Save build report**,
  `docs/TESTED-BUILDS.md`.
- `install.bat` repair/options, `cutscenes.bat`, `uninstall.bat`.
- `tools/stability_matrix.ps1`: 4/4 profiles PASS on the verified no-CD build.

## P2 - content and polish (after the release gate)
5. **PS2 repaint, done right.** The pHash-matched PS2 pass (261 DDS, parked in
   `_hd_ps2\`) was rejected for trees/bushes. A future attempt needs real
   per-texture UV/alpha verification and a manual per-file accept list, not
   similarity matching; 64 textures / 65 `_hd` slots had no usable PS2
   counterpart and stay AI.
6. **Texture pack v5.** Higher-quality AI model / tiled upscale with seam
   blending, compare against v4 on a fixed shot list, keep the cut-out alpha
   fix; only replace on a clear win.
7. **Lighting / post.** More spotlight and lighting tweaks beyond the shadow
   draw-order fix; optional ReShade/SMAA preset (not built); HDR is
   driver-side only under D3D9.
8. **Input.** Gamepad remapping UI, rumble, PlayStation button prompts.
9. **Audio.** Surround or higher-rate output (source is 32 kHz / 28 kHz
   ADPCM); optional per-track EQ presets; keep the block-hash clip lookup.
10. **More tested builds.** Two 2007 PC executables are verified (no-CD
    variant `93B29AC6...` 50/50, original disc `62488A01...` 49/50). Real
    builds from other releases (localisations, recompiles, demos, repacks) are
    still needed: community reports from `RemyMaster-diagnostics.txt` +
    `remymaster.log` (checked with `tools\check_build_report.py`, sent via the
    **Build report / unsupported copy** issue form) -> rows in
    `docs\TESTED-BUILDS.md` and, where justified, new entries in
    `kRmKnownBuilds`. Until then Compatibility mode stays experimental.
    `docs\LOCALISATION.md` lists what is known about non-English copies.
11. **Full scripted play-through.** `tools\probe_flow.ps1` can launch through
    the launcher, wait for the game window to take foreground, send real
    scancodes with SendInput and capture frames; it is still a developer probe
    against the live folder, not a gated pass/fail test on an isolated copy.
    A repeatable isolated run (intro, legal, title, menus, load, gameplay,
    tutorial, save/load) with an expected-log check is still to be written.

## P3 - engineering (remaining)
12. **Localisation testing.** The font atlases contain Greek/Cyrillic/accented
    glyphs, but no non-English build has been run with the dialog gate. See
    `docs\LOCALISATION.md`; reports welcome.

## Out of scope
- Model / animation remaster (out of scope), engine rewrite, online features,
  console ports.
