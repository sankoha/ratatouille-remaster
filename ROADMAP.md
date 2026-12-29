# RemyMaster roadmap - after 1.2

1.0 was released on 2026-12-26 (launcher v0.6b, hook v0.9). 1.1 "Works
Everywhere" was released on 2026-12-28 (launcher v0.7, hook v0.10) and added
multi-build safety, the Doctor/report tooling, installer helpers and the
stability matrix. **1.2 "Verified Builds"** was released on 2026-12-28
(launcher v0.8, hook v0.11, Doctor v1.2) and verifies both the no-CD and the
original disc 2007 PC executables; it is still the **latest public release**.

**1.3 is in development** on a branch (launcher v0.9, hook v0.12, Doctor
v1.3; 50 patch sites, `35 ok, 0 failed`). It is not released: the items under
"Still open before 1.3" below are the release gate. Nothing here is promised
for a specific date.

## Done in 1.3 (development branch, not released)
- **Launcher v0.9:** QUICK PRESETS strip (Performance / Balanced / Quality),
  **Reset profile** button, Windows display-scaling warning when
  `Desktop (auto)` is used at 110%+ scaling with a one-click switch to the
  full panel size, "Cursor fixes (clip + auto-hide)" row writing both
  `cursor_fix` and `cursor_autohide`, shorter status messages, 820x862
  layout (Play centre now `(154, 677)`), windowless dump loads the log.
- **Hook v0.12:** `cursor_autohide=1` default and `cursor.auto_hide` site at
  RVA `0x254711` (9 bytes NOPed; 50 sites total, `35 ok, 0 failed`); FPS
  overlay scales with render height and has a 60% black backdrop + scaled
  shadow. Matrix 4/4 PASS on both verified builds with the new counts.
- **Doctor v1.3:** version bump and corrected known-build notes (50/50 and
  49/50 sites); verdict logic unchanged and re-checked on both builds.
- **`tools\make_release.ps1`:** build -> optional matrix -> stage Core ->
  RAR5 (`-m5 -md32m`) -> archive test -> SHA-256 manifest; tested staging and
  archive run (649 files, 418.6 MB staged, 119,114,303-byte archive on a test
  tree; includes a `docs\` mirror so docs links work in the package). It
  still packages only the Core archive; the separate 7.6 GB cutscene volumes
  remain a manual/archival job from 1.0.
- **Docs:** `docs\GALLERY.md`, `docs\CUTSCENE-SUPPLY.md`,
  `docs\LOCALISATION.md`; `README`, `INSTALL`, `MANUAL`, `TESTED-BUILDS`,
  `CHANGELOG`, ini comments and probe-script click coordinates updated.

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

## Still open before 1.3 (MUST)
1. **Full play-through on both verified builds.** The matrix covers boot,
   patch log, D3D9 device and the first rendered frame at four resolutions;
   it is not a play-through. Needed: start to finish (or at least every
   world, menu, cutscene transition, save/load and the ending) with the new
   launcher/hook, recording what was played and any visual issue.
2. **By-eye checks for the new 1.3 options.** Cursor auto-hide in menus and
   gameplay, the FPS counter backdrop in motion, VSync on a VRR display, and
   the display-scaling warning on a real HiDPI desktop.
3. **HD / crisp text (deferred after 1.0, still open).** The owner reviewed
   the original text at x1.00 at 3440x1440 and is happy with it for 1.0-1.2,
   so this remains parked. What is already known for the next attempt:
   - Engine draw routine `0x5ce060` (font object in ECX, layout struct on the
     stack); centred text measured through `0x5cdc00`; glyph lookup `0x5cd8c0`;
     all glyph quads are submitted through renderer `[0x7de8a4]` vtable slot
     `+0x118` (7 args: corner/UV/colour pointers + float).
   - Font object pages `[font+0x18]` are **1024x1024 DXT5 (and 512/256/128)
     glyph atlases** rasterised at ~140 px glyph height; on screen they are
     minified to 20-44 px, bilinear without a mip chain. That is why text is
     soft / shows DXT blocking at 1440p - the source glyphs are NOT low-res.
   - Path A (cheap, exact layout): replace the font page textures with
     uncompressed A8R8G8B8 copies plus a mip chain generated with a good
     filter, force trilinear/anisotropic on that sampler. Removes DXT block
     noise and minification shimmer without touching layout at all.
   - Path B (full): capture glyph quads at the `+0x118` call and redraw them
     in EndScene with our own crisp glyph atlas/mips, or re-rasterise the same
     serif with FreeType. Must reproduce positions/clip; never change engine
     metrics.
   - Do NOT bring back the retired global `text_scale` glyph multiplier: the
     menus use fixed 1x boxes and break.
4. **Remaining HD 2D/UI art.** Still original: PRESS START captions, HUD
   "0/35" counter, radar / rat HUD icon, tutorial hint bubble, and the named
   interface sprites (`SPLASH*`, `INT_LIFE*`, `INT_REMY`, `INT_GOLD_*`,
   `INT_COLLECT*`). They use the font / 3D-sprite paths, not the six 2D
   bitmaps covered by `_hd_2d\`.
5. **21:9 HUD / minimap / radar layout.** These widgets still stretch with the
   aspect ratio; needs per-widget anchors or a safe-zone remap.

## P2 - content and polish (after the release gate)
6. **PS2 repaint, done right.** The pHash-matched PS2 pass (261 DDS, parked in
   `_hd_ps2\`) was rejected for trees/bushes. A future attempt needs real
   per-texture UV/alpha verification and a manual per-file accept list, not
   similarity matching; 64 textures / 65 `_hd` slots had no usable PS2
   counterpart and stay AI.
7. **Texture pack v5.** Higher-quality AI model / tiled upscale with seam
   blending, compare against v4 on a fixed shot list, keep the cut-out alpha
   fix; only replace on a clear win.
8. **Lighting / post.** More spotlight and lighting tweaks beyond the shadow
   draw-order fix; optional ReShade/SMAA preset (not built); HDR is
   driver-side only under D3D9.
9. **Input.** Gamepad remapping UI, rumble, PlayStation button prompts.
10. **Audio.** Surround or higher-rate output (source is 32 kHz / 28 kHz
    ADPCM); optional per-track EQ presets; keep the block-hash clip lookup.
11. **More tested builds.** Two 2007 PC executables are verified (no-CD
    variant `93B29AC6...` 50/50, original disc `62488A01...` 49/50). Real
    builds from other releases (localisations, recompiles, demos, repacks) are
    still needed: community reports from `RemyMaster-diagnostics.txt` +
    `remymaster.log` (checked with `tools\check_build_report.py`, sent via the
    **Build report / unsupported copy** issue form) -> rows in
    `docs/TESTED-BUILDS.md` and, where justified, new entries in
    `kRmKnownBuilds`. Until then Compatibility mode stays experimental.
    `docs\LOCALISATION.md` lists what is known about non-English copies.
12. **Full scripted play-through.** `tools\probe_flow.ps1` can launch through
    the launcher, wait for the game window to take foreground, send real
    scancodes with SendInput and capture frames; it is still a developer probe
    against the live folder, not a gated pass/fail test on an isolated copy.
    A repeatable isolated run (intro, legal, title, menus, load, gameplay,
    tutorial, save/load) with an expected-log check is still to be written.

## P3 - engineering (remaining)
13. **Release polish.** `tools\make_release.ps1` builds only the Core archive;
    the HD-cutscene multi-volume archive is still assembled manually from
    the 1.0 staging. Add a `-WithCutscenes` mode or a second script if the
    cutscene volumes are ever rebuilt.
14. **Localisation testing.** The font atlases contain Greek/Cyrillic/accented
    glyphs, but no non-English build has been run with the dialog gate. See
    `docs\LOCALISATION.md`; reports welcome.

## Out of scope
- Model / animation remaster (out of scope), engine rewrite, online features,
  console ports.
