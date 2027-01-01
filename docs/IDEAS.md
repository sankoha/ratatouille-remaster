# Re-enhancements: clear and simple ideas

This page collects small, low-risk improvements that fit the RemyMaster way of
working: own code and generated packs only, no game files, no layout changes,
and every claim backed by a log or a test. Some are already in the 1.4
development build; the rest are plain ideas, not promises.

## Done in 1.4

| Idea | Why it is clear and simple | Where |
|------|----------------------------|-------|
| **HD text without touching layout (Path A)** | The engine already loads its two font pages through our D3DX hook. Swap the DXT5 override for an uncompressed **A8R8G8B8** page with a full mip chain, ask D3DX for all levels (the engine asks for 1) and force trilinear/anisotropic sampling on the font stage. Positions, glyph metrics and `text_scale=1.00` stay exactly as they were. | `src\hook\hook.cpp` (`font.hd`, `font.sampler`), `_hd\276e45a35bc0ecea.dds`, `_hd\5c33c32cec50b832.dds`, `tools\build_font_atlas.py` |
| **Transparent atlas, no baked background** | Alpha is glyph coverage with AI background noise below 8/255 zeroed; 78.3% of the text page and 55.7% of the icon page are fully transparent. `build_font_atlas.py` takes the lossless upscaled PNG or an older DDS, writes the full mip chain and checks a round-trip. The text page `276e...` is RGB=white; the icon page `5c33...` keeps its real artwork RGB. | `tools\build_font_atlas.py`, `_hd\276e45a35bc0ecea.dds`, `_hd\5c33c32cec50b832.dds` |
| **Coloured key icons + gamepad A/B/X/Y prompts (hook v0.14)** | The first HD-text cut forced RGB=255 on both font pages, hiding the dark arrow-key icons inside the white keycaps. `--rgb-from` keeps the real colours; `--pad-out` writes a gamepad variant of the icon page with coloured A/B/X/Y badges in the same four cells (down=A, right=B, left=X, up=Y), loaded when XInput slot 0 is connected at font-page load. | `tools\build_font_atlas.py`, `_hd\5c33c32cec50b832.pad.dds`, `src\hook\hook.cpp` |
| **Gamepad camera direction + speed (hook v0.14)** | The stock pad camera turns the wrong way horizontally and ignores the sensitivity slider. `pad_cam_invert_x=1` swaps CAMERA_LEFT/RIGHT via a raw-slot snapshot; `pad_cam_speed` pre-shapes the raw stick by `sqrt` and multiplies the camera action values, so full tilt is ~3x stock at the default `3.0`. | `src\hook\hook.cpp` (`action_eval_c`, `hk_xinput_getstate`), `remymaster.ini` |
| **Cutscene stutter fix (cutscene proxy v0.10)** | Cutscene frame JPGs are read up to 63 frames ahead on one I/O thread into a raw-JPEG ring and decoded from memory with WIC (~5-7 ms/frame vs 30-100+ ms with GDI+) on 3 prefetch workers sharing a 10-slot ring (ahead 6), with an 800 ms open warm-up and slow-serve logging; GDI+ is kept only as a fallback. Absorbs ~2 s slow-disk/anti-virus bursts; harness on the full clips: 5 full clips (11,983 frames) 100% ring-served, 0 sync, 0 miss, 0 slow, max serve 6.39 ms. | `src\binkw32\remy_binkw32_v10.cpp`, `src\binkw32\build_binkproxy_v10.bat` |
| **Fix the sampler mip-filter call** | Hook v0.12 mapped `MIPFILTER=LINEAR` to `D3DTEXF_ANISOTROPIC`, which D3D9 rejects, so the call failed and those samplers quietly lost mipmapping. v0.13 only maps `MINFILTER`/`MAGFILTER` to anisotropic and leaves `MIPFILTER` valid. | `src\hook\hook.cpp` (`hk_setsamplerstate`, `ok aniso.sampler hook ...`) |
| **Font mips even with `aniso=0`** | The sampler hook is now installed when `hd_textures=1` as well, and the font stage always gets `MIPFILTER=LINEAR`; anisotropic filtering itself still follows the `aniso` option. | `src\hook\hook.cpp` |
| **Core + HD cutscenes in one release run** | `tools\make_release.ps1 -WithCutscenes` adds the optional generated `_cutscenes\` JPG frames from `-CutscenesSource` to the staged package, skips logs, and still runs the forbidden-file scan. The original `.bik` movies are never packaged. | `tools\make_release.ps1` |
| **Launcher text-collision fixes + Custom hint** | The Enhancements checkboxes start at y=180 (not 172), so the card divider at y=175 no longer runs through "HD texture pack"; the Performance hint moved up 3 px; and the presets strip says `Custom profile (no preset matches)` when no preset matches. Pure paint/layout changes, Play click unchanged. | `src\launcher\main.cpp`; verified with `REMYMASTER_UI_DUMP` at 100% and 125% |
| **Version strings match the package** | Launcher `v1.0`, hook `v0.14`, cutscene proxy `v0.10`, Doctor `v1.4`; the build-report checker labels the two verified hashes with the 1.4 site counts. 1.3 was a development branch folded into 1.4. | `src\launcher\main.cpp`, `src\doctor\main.cpp`, `tools\check_build_report.py` |

## Small ideas for later (not built)

| Idea | Why it is clear and simple | First step |
|------|----------------------------|------------|
| **ReShade preset examples** | Ship read-only `.ini` preset snippets (light SMAA / subtle sharpening) under `docs\` for players who already use ReShade; RemyMaster itself does not inject ReShade and HDR stays driver-side. | Add `docs\RESHADE-EXAMPLES.md`; keep clear that it is untested optional guidance |
| **Gallery refresh from the test suite** | Re-capture the legal screen, book menu and HUD at 1080p with the uncompressed atlas and add one side-by-side crop to `docs\gallery\`. Generated screenshots only, no game bitmaps committed. | Reuse the isolated suite probe in `tools\probe_intro.ps1` |
| **Build-report checks for the font lines** | Extend `tools\check_build_report.py` to report whether a log contains `ok font.hd` (levels=11) and `ok font.sampler`, so reports show HD text state at a glance. | Add two regex checks to `parse_log` |
| **Audio EQ presets** | The HQ audio set is already our generated WAV files; a small README table of optional player-side EQ values (warm/neutral/clear) is simple and needs no game changes. | `docs\MANUAL.md` audio section + `docs\AUDIO-EQ.md` |
| **PlayStation prompt sprites** | The input layer already knows the active device; mapping PS button glyphs is a bounded art task for the launcher/manual rather than the engine. | Design pack first; no engine hook until a real glyph set exists |

## Ground rules for any addition

- Generated or own art only; never upload, download or commit game executables,
  original textures, `.bik` movies or logs.
- No stronger claim than the evidence: boot/first-frame logs, Doctor reports
  and stability-matrix runs are automated; a full play-through and by-eye checks
  still have to be done by a person.
- Keep the release gate honest: the latest public release stays **1.2** until
  the open MUST items on `ROADMAP.md` are met.
