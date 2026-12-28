# RemyMaster roadmap - after 1.1

1.0 was released on 2026-12-26 (launcher v0.6b, hook v0.9). **1.1 "Works
Everywhere"** was released on 2026-12-28 (launcher v0.7, hook v0.10) and adds
multi-build safety, the Doctor/report tooling, installer helpers and the
stability matrix. Everything still open is listed below, roughly in priority
order. Nothing here is promised for a specific date.

## Done in 1.1
- Build fingerprint (SHA-256 + size), 49-site masked signature table and
  in-memory layout check.
- Vanilla safe mode on unknown builds; opt-in compatibility mode relocating
  sites by unique signature and logging skipped ones.
- `RemyMaster-Doctor.exe`, launcher build verdict, **Save build report**,
  `docs/TESTED-BUILDS.md`.
- `install.bat` repair/options, `cutscenes.bat`, `uninstall.bat`.
- `tools/stability_matrix.ps1`: 4/4 profiles PASS on the retail build.

## P1 - visible polish (next update)
1. **HD / crisp text (deferred after 1.0, still open).** The owner reviewed
   the original text at x1.00 at 3440x1440 and is happy with it for 1.0/1.1,
   so this remains parked. What we already know for the next attempt:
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
2. **Remaining HD 2D/UI art.** Still original: PRESS START captions, HUD
   "0/35" counter, radar / rat HUD icon, tutorial hint bubble, and the named
   interface sprites (`SPLASH*`, `INT_LIFE*`, `INT_REMY`, `INT_GOLD_*`,
   `INT_COLLECT*`). They use the font / 3D-sprite paths, not the six 2D
   bitmaps covered by `_hd_2d\`.
3. **21:9 HUD / minimap / radar layout.** These widgets still stretch with the
   aspect ratio; needs per-widget anchors or a safe-zone remap.
4. **Quality presets + display-scaling polish.** Launcher presets that set
   coherent groups of options (e.g. Performance / Balanced / Quality) and a
   desktop-resolution check that warns when Windows display scaling (125-200%)
   makes `Desktop (auto)` smaller than the physical panel; in-game FPS counter
   legibility/placement; VSync toggle confirmed on a VRR display; cursor
   auto-hide (`0x254711`); profile reset button; before/after gallery page.

## P2 - content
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
10. **Cutscene movie supply.** `Rat\VIDEOS\NTSC\*.bik` (disc 2 data) cannot
    be redistributed; document the cleanest way for owners of other releases
    to supply them, and keep the native-frame fallback when they are absent.
11. **More tested builds.** Community build reports from
    `RemyMaster-diagnostics.txt` -> rows in `docs/TESTED-BUILDS.md` and, where
    justified, new entries in `kRmKnownBuilds`. First real second build tested
    2026-12-28: the original disc executable (`62488A01...`, 48/49) boots and
    renders at 1080p under Compatibility mode with `32 ok, 1 failed` (one
    skipped site); need tests at other resolutions, a play-through and more
    real builds. Also rename the 1.1 "Retail 2007 PC"/"retail layout" labels
    (the verified hash is a common no-CD variant, not the unmodified disc
    file). Compatibility mode stays experimental until then.

## P3 - engineering & tooling
12. **Automated test pass.** Repeatable `_test2d` scripted run (intro, legal,
    title, menus, load, gameplay, tutorial) with a small expected-log check
    (`done: 34 ok, 0 failed`, gate lines) and frame spot-checks. The stability
    matrix already covers boot + device + back-buffer dump at four resolutions.
13. **Build & release.** One script that runs `build.bat`, assembles the core
    package, builds the cutscene multi-volume archive and writes SHA-256
    manifests (`tools\make_release.ps1`, to be added).
14. **Localisation.** The font atlases contain Greek/Cyrillic/accented glyphs;
    non-English builds have not been tested with the dialog gate.

## Out of scope
- Model / animation remaster, engine rewrite, online features, console ports.
