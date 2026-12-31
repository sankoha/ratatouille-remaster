# RemyMaster roadmap - after 1.2

1.0 was released on 2026-12-26 (launcher v0.6b, hook v0.9). 1.1 "Works
Everywhere" was released on 2026-12-28 (launcher v0.7, hook v0.10) and added
multi-build safety, the Doctor/report tooling, installer helpers and the
stability matrix. **1.2 "Verified Builds"** was released on 2026-12-28
(launcher v0.8, hook v0.11, Doctor v1.2) and verifies both the no-CD and the
original disc 2007 PC executables; it is still the **latest public release**.

**1.5 is in development** (launcher v1.0, hook v0.13, Doctor v1.5; 50 patch
sites, `35 ok, 0 failed`). It folds in the 1.3 launcher/hook polish and the
1.4 HD text work, so 1.3 and 1.4 were never published separately and the next
public package is 1.5. It is **not released**: the remaining MUST items below
are the release gate. Nothing here is promised for a specific date.

## Done in 1.5 development

### 1.4 - HD / crisp text, Path A (hook v0.13)
- **Uncompressed font atlases with mips.** The engine's two bitmap-font pages
  are the DDS files hashed `276e45a35bc0ecea` and `5c33c32cec50b832`. Their
  `_hd\` overrides are now 1024x1024 **A8R8G8B8** pages (RGB = pure white
  everywhere, alpha = glyph coverage, 78.3% / 55.7% fully transparent, no
  baked background) with a full 11-level box-filtered mip chain. At 1080p a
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

### 1.5 - sampler fix, release polish, docs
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
  `v0.13`, Doctor `v1.5`; `tools\check_build_report.py` labels the verified
  hashes with the 1.5 site counts (50/50 and 49/50).
- **New `docs\IDEAS.md`:** clear, simple re-enhancements: what was done and a
  few small candidates for later (no overclaim, no game files).

### 1.3 - carried into 1.5 (launcher v0.9, hook v0.12 base)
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

### Test evidence for the 1.5 development build (see CHANGELOG for details)
- Isolated-suite probe on the no-CD build, 1920x1080: `font.hd` loaded both
  font pages as 1024x1024 `fmt=21` with `levels=11`; `font.sampler stage 0 ->
  trilinear + anisotropic`; intro, legal, title, menu/book, LOAD GAME, SOUND
  OPTIONS and OPTIONS screens rendered; log clean, no crash.
- Automated menu smoke probe (SendInput Enter/Space, no-CD build, 1920x1080,
  isolated suite): intro, legal, title, book menus, PROFILES, LOAD GAME,
  SOUND OPTIONS, OPTIONS and MENU rendered with `35 ok, 0 failed` and no crash;
  it did not reach gameplay, and desktop focus changes made DirectInput log
  `Acquire hr=0x80070005` until the game was foreground again. Not a play-through.
- Stability matrix (4 profiles) and Doctor runs on both verified builds are
  recorded in `CHANGELOG.md` and `docs\TESTED-BUILDS.md`.

## Still open before 1.5 can be released (MUST)
1. **Full play-through on both verified builds.** The matrix covers boot,
   patch log, D3D9 device and the first rendered frame at four resolutions;
   it is not a play-through. Needed: start to finish (or at least every
   world, menu, cutscene transition, save/load and the ending) with the new
   launcher/hook, recording what was played and any visual issue. The owner
   plans to do this later; until then 1.5 stays a development branch.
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
