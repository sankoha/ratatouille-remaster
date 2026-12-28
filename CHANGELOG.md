# Changelog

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
