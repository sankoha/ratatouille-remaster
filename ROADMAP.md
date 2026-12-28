# RemyMaster roadmap - after 1.0

1.0 was released on 2026-12-26 (launcher v0.6b, hook v0.9). The items below
are post-1.0 work, roughly in priority order. Nothing here is promised for a
specific date.

## P0 - compatibility (first post-1.0 update)

- **Multi-build PC support.** 1.0 is verified only on the 2007 retail PC
  `overlay.exe` (4,339,232 bytes, SHA-256
  `93B29AC6DF5F12A1C2AF894CB2B44FE037D39E26C7FA08A50137410D4D943A47`).
  Every patch already checks its expected bytes and skips safely on any other
  build (log `FAIL ... skipped`, game runs vanilla), so foreign builds are
  never corrupted - but they get no remaster. Plan: collect `overlay.exe`
  SHA-256 + `remymaster.log` from owners of other builds (localized
  re-releases, demos, re-compiled exes), then add per-build site tables
  and/or signature scanning in `install_hook`/`write_bytes`, and show a clear
  "unsupported build" notice in the launcher. Needs sample builds from the
  community - cannot be tested from this machine alone.
## P1 - visible polish

1. **HD / crisp text (deferred after 1.0).** The owner reviewed the original
   text at x1.00 at 3440x1440 and is happy with it for 1.0, so this is parked,
   not broken. What we already know for the next attempt:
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
4. **Small settings / UI polish.** In-game FPS counter legibility and
   placement, VSync toggle confirmed by eye on a VRR display, cursor
   auto-hide (`0x254711`), before/after gallery page for the README
   (comparison sheets already exist under `_source-art\extras\`).
5. **Launcher.** High-DPI / Windows display-scaling check at odd desktop
   sizes, profile reset button, and an "uninstall remaster files" helper.
   (The 3840x2160 4K preset shipped in 1.0.)

## P2 - content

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
11. **Cutscene movie supply.** `Rat\VIDEOS\NTSC\*.bik` (disc 2 data) cannot
    be redistributed; document the cleanest way for owners of other releases
    to supply them, and keep the native-frame fallback when they are absent.

## P3 - engineering & tooling

12. **Automated test pass.** Repeatable `_test2d` scripted run (intro, legal,
    title, menus, load, gameplay, tutorial) with a small expected-log check
    (`done: 34 ok, 0 failed`, gate lines) and frame spot-checks.
13. **Signature coverage.** Every patch already verifies its expected bytes
    and skips on mismatch; add a generated site-table doc/check (`tools\verify_sigs.py`)
    and log a friendly "unsupported overlay.exe build" message.
14. **Build & release.** One script that runs `build.bat`, assembles the core
    package, builds the cutscene multi-volume archive and writes SHA-256
    manifests (`tools\make_release.ps1`, to be added).
15. **Localisation.** The font atlases contain Greek/Cyrillic/accented glyphs;
    non-English builds have not been tested with the dialog gate.

## Out of scope
- Model / animation remaster, engine rewrite, online features, console ports.
