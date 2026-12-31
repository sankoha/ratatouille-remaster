# Localisation notes

**Short version: no non-English copy of the game has been verified with
RemyMaster yet.** This page records what is known, what is likely to work,
and what needs testing before a localised executable can be called verified.

## What is verified today

Only two `Rat\overlay.exe` files are verified (see `TESTED-BUILDS.md`):

- **2007 PC no-CD variant** - SHA-256 `93B29AC6...D943A47`, 50/50 sites in
  1.5/1.3 development (49/49 in 1.2).
- **2007 PC original disc** - SHA-256 `62488A01...37CA73`, 49/50 sites in
  1.5/1.3 development (48/49 in 1.2).

Both are the same 4,339,232-byte 2007 PC executable with the same patch-site
layout. A localised release usually has a different executable (different
strings, timestamps, or code layout), so it will not match either hash.

## What happens on an unverified localised copy

1. **Default (safe mode):** the hash is unknown and the layout check does not
   find all 50 sites at the verified RVAs. The hook writes nothing, logs
   `WARNING unknown build layout - all patches skipped, game runs vanilla`,
   `done: 0 ok, 0 failed`, `READY`, and the game starts unmodified. This is
   safe but gives you no remaster features.
2. **Compatibility mode (experimental):** if the sites can be relocated by
   their unique signatures, the hook applies what it can and skips the rest.
   Fixed-address support hooks (audio codec table, some cleanup hooks) are
   skipped unless their support signature matches exactly once. Results vary
   by build; nothing is guaranteed.
3. **Same layout, different hash:** if a localised re-release only changed
   non-code data and all 50 site signatures match at the verified RVAs, the
   launcher shows amber `Build: verified layout, untested file hash` and the
   patches run in normal mode. This is promising but **not verified** until a
   report is checked and a row is added to `TESTED-BUILDS.md`.

## What is known about text and fonts

- The game's two main menu/book bitmap-font pages are original 256x256
  DXT5 glyph atlases (`276e45a35bc0ecea`, `5c33c32cec50b832`), with
  512/256/128 sizes for other styles. The extracted font data contains Greek,
  Cyrillic and Western accented glyphs, so the engine's font path is not
  limited to plain ASCII.
- RemyMaster does **not** translate anything and does not change text
  metrics: `text_scale` must stay `1.00` (the launcher enforces this;
  `Reset profile` restores it). Since no glyph or box geometry is changed,
  localised text should lay out exactly as the game intends - but this has
  not been checked on a localised build. Do not raise `text_scale` by hand;
  it scales glyphs without reflowing the fixed menu boxes and clips text.
- HD/crisp text **Path A** (hook v0.13, corrected in v0.14; 1.4/1.5
  development) replaces those two pages with uncompressed 1024x1024 A8R8G8B8
  atlases (11 mip levels) built from the lossless AI-upscaled PNGs in
  `_source-art\upscaled\RT_<hash>_256x256.png`: `276e...` is RGB=white +
  coverage alpha, `5c33...` keeps the source artwork RGB (dark arrow-key
  icons), and `5c33...pad.dds` with A/B/X/Y badges is used when a pad is
  connected at font-page load; the hook asks D3DX for
  the full mip chain and forces trilinear/anisotropic sampling on the font
  stage. The log reports `ok font.hd ... 1024x1024 fmt=21 levels=11`. This
  applies to the two overridden pages only; whether every glyph used by a
  localised build comes from those pages (and whether other font sizes still
  look right) has **not** been checked on a localised build. Non-Latin glyph
  coverage on real localised files is still open.

## What is known about the HD 2D/UI override

- The six HD bitmaps in `_hd_2d\` are bound only while a specific dialog is
  active (dialog indices 3/4 legal plate, 4/5 title logos, -1 loading
  painting) and by original-bitmap hash. If a localised executable changes
  the order of those dialogs, an HD bitmap could appear on the wrong screen.
- This is easy to undo: delete `_hd_2d\` (or untick HD texture pack). With no
  `_hd_2d\`, the 2D path binds the original bitmaps everywhere.
- The HD pack itself (`_hd\`, 326 world textures) is language-independent; it
  is keyed by hash of the original texture bytes, so it only applies where
  the same original texture exists.

## What is known about audio and cutscenes

- The audio remaster (`_extras\audio_hq\`, 288 WAVs) was built from the
  verified install's music/dialogue. The hook applies per-clip gain/offset
  by block hash; if a localised release has different audio data, unmatched
  clips simply play the original audio. The extra `audio_hq` files are not a
  translation and do not replace voice tracks.
- The HD cutscene frames were generated from the NTSC movies of the verified
  install (26 clips, 38,197 frames). A localised release with different movie
  frame counts will show native frames wherever the index does not match;
  audio and pacing stay with the original decoder. See `CUTSCENE-SUPPLY.md`.

## What a localised build report should include

Please **do not upload the game executable or game data**. Use the
**Build report / unsupported copy** issue form and attach:

1. `RemyMaster-diagnostics.txt` (run `RemyMaster-Doctor.exe` or click
   **Save build report**). It contains hashes, sizes and per-site matches -
   no game files and no personal data.
2. `remymaster.log` from one default (safe mode) launch.
3. If you tried it: `remymaster.log` from one **Compatibility mode** launch.
4. Your edition details: language, country/store (e.g. "German retail DVD",
   "Russian localisation", "Spanish re-release"), disc count, whether the
   movies are real `.BIK` files or 156-byte stubs, and the folder names used
   under `Rat\VIDEOS\`.

You can sanity-check the report first with
`python tools\check_build_report.py RemyMaster-diagnostics.txt remymaster.log`
from the repository. The Doctor report footer already lists both verified
hashes so you can see at a glance whether your file matches one of them.

## Checklist for promoting a localised build to "verified"

Not yet done for any language. Before a row could be added to
`TESTED-BUILDS.md` with a "full remaster" claim:

- [ ] Boot, legal screens, title, main menu, all in-game menus and book pages.
- [ ] Dialog and subtitles with accented / Cyrillic / Greek characters (no
      missing glyphs, no clipped lines).
- [ ] Legal/title/loading 2D screens show the intended HD bitmap and the
      "Checking for Ratatouille saved games" box stays original.
- [ ] HUD, PRESS START, radar icon, tutorial bubble (still original art).
- [ ] Create, save, reload and delete a profile.
- [ ] One cutscene of each type, with original and HD frames.
- [ ] All four matrix profiles on an isolated copy (`35 ok, 0 failed` or a
      documented different count with skipped sites listed).
- [ ] A human play-through; note the language and edition in the report.

Until then: a localised copy is **safe to try** (it falls back to vanilla),
Compatibility mode is experimental, and no translation or full-support claim
is made.
