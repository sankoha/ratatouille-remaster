# Gallery

Pictures of what RemyMaster changes. Every image here is either a screenshot
of our own launcher or is rendered from RemyMaster's generated packs; the
original low-resolution game art is **not** redistributed (the one exception
is the launcher bitmap that was already part of the repository's
`assets\remymaster-art.png`). The generated art, cutscene frames and audio are
derivatives of the original game and remain subject to the original rights
holders - see the legal note at the bottom.

## Launcher (v0.9 UI, v1.0 in 1.5 development)

![RemyMaster launcher](launcher.png)

Windowless UI dump (`REMYMASTER_UI_DUMP`) of the launcher at 820x862 on a
3440x1440 panel running at 125% Windows scaling: QUICK PRESETS strip
(Performance / Balanced / Quality), **Reset profile**, the Display card with
the scaling warning (`Desktop (auto) = 2752 × 1152`, click to use
`3440 × 1440`), and the LOG panel showing a healthy run (`done: 35 ok,
0 failed`, `READY`). At 100% scaling the warning block is hidden and the
Display card just says `Pixels · 0 = desktop resolution`. Launcher v1.0 in
1.5 development has the same UI as v0.9 (only the version/report string
changed). The public 1.2 launcher (v0.8) is 820x806 and has no presets, Reset
button or scaling warning.

## Chef's-seal art: before / after

![Original 256 px art vs RemyMaster HD 1024 px art](gallery/art-before-after.png)

Left: `assets\remymaster-art.png` (original 256x256, pixel-doubled for this
sheet). Right: `assets\remymaster-art-hd.png` (1024x1024, 4x Lanczos +
unsharp, shipped as `remymaster-art.png` in the Core package). Used for the
launcher medallion.

## HD menu and UI images (`_hd_2d\`, 6 DDS, dialog-gated)

![HD 2D/UI samples](gallery/hd2d-samples.png)

The pack replaces the legal notice plate, both title logos, the gold menu
frame, the chef-hat icon and the loading-screen painting, each only while the
screen that owns it is active (hook v0.9+ dialog gate). The loading painting
is shown uncropped in the gallery (the black bars are part of the source
image). Text, PRESS START, HUD counter and radar icons are **not** in this
pack. The bitmap font is handled separately by the 1.4/1.5 HD text Path A
overrides in `_hd\` (see `MANUAL.md`); PRESS START, the HUD counter and radar
icons still use the original art (see `ROADMAP.md`).

## HD 3D textures (`_hd\`, 326 DDS, 4x AI upscale)

![HD 3D texture samples](gallery/hd-textures.png)

Generated with RealESRGAN General x4 v3 (text textures) and Nomos8kSC (the
rest), 16x16 -> 64x64 up to 256x256 -> 1024x1024, with the v4 cut-out alpha
fix. The sample sheet shows four files from `_hd\` scaled to fit; the files on
disk are full 1024x1024 DDS.

## HD cutscene pack (optional, 26 clips, 38,197 frames)

![HD cutscene stills](gallery/cutscene-stills.jpg)

Four resized stills from the 2048-px JPEG frame sequence served by Bink proxy
v0.7. The pack is unchanged since 1.0 and stays on the
[v1.0 release page](https://github.com/sankoha/ratatouille-remaster/releases/tag/v1.0).
The original `.bik` movies are **not** included - see
[CUTSCENE-SUPPLY.md](CUTSCENE-SUPPLY.md).

## Local comparison sheets (not on GitHub)

The full development comparison sheets live only on the developer machine
under `G:\Games\Ratatouille\_source-art\extras\` (contact sheets of the 2,020
source textures, model tests, PS2-repaint review sheets, DDS round-trip and
alpha checks, cutout-fix before/after). They contain original game textures,
so they are deliberately not committed or packaged. Reproduce them locally
from your own copy of the game with `tools\make_sheet.ps1` and
`tools\make_bb_sheet.py`.

## How the gallery images are made

- `docs\launcher.png` - `REMYMASTER_UI_DUMP=<file.bmp>` with launcher v0.9,
  a copy of the staged `remymaster-art.png`, the shipped `remymaster.ini`, and
  a real `remymaster.log`; converted BMP -> PNG.
- `docs\gallery\art-before-after.png` - `assets\remymaster-art.png` (nearest
  420x420) next to `assets\remymaster-art-hd.png` (Lanczos 420x420).
- `docs\gallery\hd2d-samples.png`, `hd-textures.png` - DDS decoded with
  `tools\ddstool.py` (Pillow), composited on a dark card with labels.
- `docs\gallery\cutscene-stills.jpg` - four frames from `_cutscenes\` resized
  to 624 px wide and saved as progressive JPEG q86.

## Legal

RemyMaster is a free, non-commercial fan project, not affiliated with or
endorsed by Pixar, Disney, THQ or Asobo Studio. Ratatouille and all original
game assets belong to their respective owners. The generated HD textures,
UI images, cutscene frames and remastered audio are derivatives of the
original game art and audio; they are provided for use with your own legal
copy of the game and are **not** MIT-licensed. Our own code is MIT-licensed
(see `LICENSE`).
