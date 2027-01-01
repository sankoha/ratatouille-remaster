# RemyMaster — Ratatouille PC Remaster Suite

> **Full technical manual.** New here? Start with the landing `README.md` and
> the step-by-step `INSTALL.md` (packaged as `INSTALL.txt`) guide. In the player
> archive this file is `MANUAL.md`; the developer suite calls it
> `REMYMASTER_README.md`.

Our own remaster tooling for the 2007 Asobo/THQ PC release of Ratatouille
(`overlay.exe`, the PS2-style game: farm → stream → … → kitchen).
Built from scratch in this folder.

**Current: 1.4 (tagged in the repository; public package not uploaded yet) —
launcher v1.0 + hook DLL v0.14 + HD cutscene proxy v0.10 +
`RemyMaster-Doctor.exe` v1.4.** 1.4 folds in the 1.3 launcher/hook polish and
the HD text work, and adds a sampler mip-filter fix and the cutscene proxy
v0.10 (raw-JPEG prefetch ring + WIC decode). It brings QUICK PRESETS, **Reset
profile**, a Windows display-scaling warning, cursor auto-hide
(`cursor_autohide=1`, site `cursor.auto_hide` at RVA `0x254711`), a scaled FPS
overlay with a dark backdrop, HD text Path A (uncompressed A8R8G8B8 font
atlases with a full 11-level mip chain and forced trilinear/anisotropic
sampling on the font stage), the fixed coloured key icon page with a gamepad
A/B/X/Y prompt variant and a corrected/re-scaled gamepad camera (hook v0.14),
`tools\make_release.ps1` (with optional `-WithCutscenes`), the gallery /
cutscene-supply / localisation / ideas docs and `tools\build_font_atlas.py`.
Both verified builds still have **50 patch sites** and log `done: 35 ok, 0
failed` (no-CD 50/50, original disc 49/50). Stability matrix 4/4 PASS on both
verified builds (2026-12-31, isolated copies, hook v0.14). **The 1.4 package
has not been uploaded yet**: the full play-through, the remaining HD 2D/UI art
and the 21:9 HUD layout are still open (see `ROADMAP.md`).

**Public release: 1.2 "Verified Builds" — 2026-12-28.** Launcher **v0.8** +
hook DLL **v0.11** + `RemyMaster-Doctor.exe` v1.2. Both 2007 PC executables
are verified: the common **2007 PC no-CD variant** (`93B29AC6...D943A47`,
49/49 sites in 1.2; labelled "Retail 2007 PC" in 1.1) and the unmodified
**2007 PC original disc** executable (`62488A01...37CA73`, 48/49 sites in
1.2; its `disc.bypass3` byte is already patched, so it is accepted as
`already applied` instead of `FAIL`). Build labels were corrected in launcher,
hook and Doctor; both builds passed the 4-profile stability matrix (34 ok,
0 failed). Added `tools\check_build_report.py` and the GitHub **Build report /
unsupported copy** issue form. Everything from 1.1/1.0 is unchanged: safe
multi-build handling (SHA-256 fingerprint + masked layout check + vanilla
safe mode + opt-in compatibility mode), Doctor/launcher build reports,
installer helpers (`install.bat` repair, `cutscenes.bat`, `uninstall.bat`),
`tools\stability_matrix.ps1`, D3D9 device hooks + dialog-gated runtime 2D/UI
bitmap overrides, 4× HD textures = our pure-AI v4 pack (326 DDS, cut-out fix)
+ `_hd_2d\` (6 AI-upscaled 2D bitmaps), all 26 cutscenes restored and
AI-upscaled (38,197 frames; Bink proxy v0.10 in 1.4, v0.7 in 1.2), audio remaster, 4K UHD
(3840×2160) / 3440×1440 ultrawide / 165 fps support, in-game modern toggles.

**Player releases:** the public release is 1.2
(`RemyMaster-1.2-Core.rar`); 1.1 (`RemyMaster-1.1-Core.rar`) and 1.0
(`RemyMaster-1.0-Core.rar`) remain published unchanged. The optional
HD-cutscene volumes `RemyMaster-1.0-HD-Cutscenes.part1.rar` .. `part4.rar` are
unchanged since 1.0 and stay on the v1.0 release page. Summaries are in
`CHANGELOG.md`; remaining work is tracked in `ROADMAP.md`, verified builds in
`docs/TESTED-BUILDS.md`, localisation notes in `docs/LOCALISATION.md`,
cutscene supply in `docs/CUTSCENE-SUPPLY.md` and pictures in
`docs/GALLERY.md`.

> **Text size (fixed 2026-12-26 evening):** the experimental **2× UI text
> scaling at 1440p is retired and off.** It scaled every glyph in the draw
> routine but not the fixed 1× text boxes the menus are laid out in, so menu
> headings/labels were clipped and drifted to the right (e.g. "PROFILES",
> "LOAD", "FAR AWAY IN FRANCE", banner text). The checkbox was removed from
> the launcher, `text_scale` is forced to `1.00`, and the game now draws all
> text at its original size and layout again. `hook.cpp` still contains the
> dormant text-scale hooks (they install only when `text_scale` > 1.0).

> **Rolled back from the live suite (2026-12-26, kept as experiments only):**
> the hand-painted PS2 repaint pass (261 DDS from the two community packs).
> In the live game the PS2 art looked wrong on trees/bushes and did not match
> the PC alpha masks; `_hd\` is back to the pure-AI v4 pack and the PS2 DDS
> stay parked in `_hd_ps2\` (not loaded) and `_extras\ps2_hd_packs\`.

> **2D/UI bitmap override — fixed with dialog gating in hook v0.9 (live).**
> The v0.7/v0.8 hash-only override broke the live game (the engine reuses 2D
> bitmap objects, so the HD legal plate appeared inside the "Checking for
> Ratatouille saved games" box and HD title logos leaked into other UI).
> **v0.9** only substitutes a bitmap while the screen that owns it is active
> (dialog index 3/4 legal plate, 4/5 title logos, -1 loading painting) and
> binds the original bitmap everywhere else. Verified in the isolated
> `_extras\_test2d` suite at the live render settings (3440×1440, text ×1.00,
> 6-DDS pack): HD legal screen, HD title plate, **original red Checking box**,
> correct menus/book pages, HD loading painting, clean gameplay.
> If anything looks off, delete `<suite>\_hd_2d\` (or untick HD texture pack)
> to get the original 2D art back; hook v0.9 without `_hd_2d\` is identical to
> the old v0.6 behaviour.

## Download and install (players)

The player package is published on the GitHub Releases page (the same archives
are listed in the release manifest):

| File | Size | What it is |
|---|---|---|
| `RemyMaster-1.2-Core.rar` (public release; **1.4 package not uploaded yet**) | ~112 MB | **Required.** Launcher `RemyMaster.exe` v0.8, hook `remymaster.dll` v0.11, `RemyMaster-Doctor.exe` v1.2, default `remymaster.ini` (desktop resolution, FOV 100, 165 fps limit), launcher art, `README.md`, `INSTALL.md`, `INSTALL.txt`, `MANUAL.md` (this file), `TESTED-BUILDS.md`, `CHANGELOG.md`, `ROADMAP.md`, `install.bat`, `cutscenes.bat`, `uninstall.bat`, `_hd\` (326 DDS), `_hd_2d\` (6 DDS), `_extras\audio_hq\` (288 WAV + `audio_hq.dat`), `_bink_proxy\binkw32.dll` (HD-cutscene proxy v0.7). Extracts to ~436 MB. |
| `RemyMaster-1.0-HD-Cutscenes.part1.rar` .. `part4.rar` (v1.0 release page; unchanged) | ~7.64 GB total (3 x 1.86 GiB + 1.45 GiB) | **Optional.** All 38,197 AI-upscaled cutscene frames (`_cutscenes\<CLIP>\fNNNNN.jpg`, 2048 px wide, JPEG q92). Needs all four parts. Skip it and the game still plays its original cutscene video. |

> **Supported PC builds (1.2 public / 1.4).** Two 2007 PC
> executables are verified, both `Rat\overlay.exe`, 4,339,232 bytes,
> `SizeOfImage 0x45E000`. 1.3+ adds one site (`cursor.auto_hide`), so the
> tables below show **50 patch sites** (1.2: 49):
>
> | Build (1.2+ label) | SHA-256 | Sites at verified RVAs | Notes |
> |---|---|---|---|
> | **2007 PC no-CD variant** (1.1 called it "Retail 2007 PC") | `93B29AC6DF5F12A1C2AF894CB2B44FE037D39E26C7FA08A50137410D4D943A47` | 50/50 (49/49 in 1.2) | `TNT Forever!` header marker; modified disc-check code. 4/4 stability profiles PASS (`35 ok` in 1.3, `34 ok` in 1.2). |
> | **2007 PC original disc** | `62488A0178BE255BB15E37D2D88C90746B0F6602DDCCD3340575E0728437CA73` | 49/50 (48/49 in 1.2) | Unmodified disc executable; 50 bytes differ from the no-CD file around the header/disc check. `disc.bypass3` at RVA `0x255015` is already `EB 7D ...` (the target byte), logged as `already applied (no change needed)`. 4/4 stability profiles PASS (`35 ok` in 1.3, `34 ok` in 1.2). Full play-through still outstanding for both builds. |
>
> Any other layout runs **vanilla safe mode** by default (nothing written, log
> says `WARNING unknown build layout - all patches skipped`), with an opt-in
> **Compatibility mode** that relocates sites by unique signature. "Works
> Everywhere" / "Verified Builds" means the two hashes above are fully
> verified and untested copies fail safe - not full support on every copy.
> See "Multi-build support" below and `docs/TESTED-BUILDS.md`; report new
> builds as described in `INSTALL.txt` section 10.

Install (1.2):

1. Own a legal copy of the PC game. Both verified targets are `Rat\overlay.exe`
   4,339,232 bytes: SHA-256 `93B29AC6...D943A47` (no-CD variant) or
   `62488A01...37CA73` (original disc executable).
2. Extract `RemyMaster-1.2-Core.rar` into the game folder (the one containing
   `Rat\overlay.exe`), merging folders.
3. Run `install.bat` once from that folder. It keeps your original Bink
   decoder as `Rat\binkw32_orig.dll` and copies the proxy to
   `Rat\binkw32.dll`. Running it again is harmless; `/repair` re-checks the
   Core files and proxy, `/nocutscenes` leaves Bink untouched, `/silent` skips
   the pause. `cutscenes.bat` shows `/status`, enables (`/on`) or disables
   (`/off`) the proxy; `uninstall.bat` restores Bink and removes RemyMaster.
4. Optional HD cutscenes: put all four `RemyMaster-1.0-HD-Cutscenes.part*.rar`
   (from the v1.0 release page) in one folder and extract `part1.rar` into the same game folder, so
   `_cutscenes\` sits next to `Rat\`. The genuine movie files must be in
   `Rat\VIDEOS\NTSC\*.bik` (original game data on disc 2 - not included).
   Without `_cutscenes\` the proxy falls back to the native frames.
5. Start the game with `RemyMaster.exe`, never `Rat\overlay.exe` directly.
   The shipped config defaults to borderless at desktop resolution, FOV 100
   (16:9) and a 165 fps cap. On a 4K display pick 3840x2160 (4K) and FOV 100
   if Desktop (auto) does not fill the screen (Windows display scaling can make
   auto choose a smaller size). On a 21:9 ultrawide pick 3440x1440 and FOV 112
   in the launcher before Play. The developer copy in the project root stays
   on the tuned 3440x1440 / FOV 112 configuration.

Not in the player package: the game itself (`Rat\`, `LIBPC_Common\`, the real
`.bik` movies), the dev sources (`src\`, `tools\`, `backup\`, `_source-art\`),
the parked PS2 experiment (`_hd_ps2\`) and the 7.6 GB cutscene frames (separate
optional download). The `backup\Ratatouille-original\` pristine copy and the
test suites exist only in the developer's folder.

## Game folder layout (`G:\Games\Ratatouille`)

```
G:\Games\Ratatouille\
  RemyMaster.exe          launcher + settings GUI   <- double-click this
  RemyMaster-Doctor.exe   build fingerprint + installation report (v1.4 in 1.4; v1.3 in 1.3; v1.2 in 1.2)
  remymaster.dll          runtime hook (x86, injected by the launcher)
  remymaster.ini          settings (the launcher writes it; editable by hand)
  remymaster.log          written by the hook on every launch
  RemyMaster-diagnostics.txt  build report saved by the launcher/Doctor (v1.4 in 1.4; v1.3 in 1.3; v1.2 in 1.2)
  install.bat             install / repair helper
  cutscenes.bat           HD cutscene helper (/on, /off, /status)
  uninstall.bat           clean removal helper (v1.1)
  remymaster-bink.ini     HD cutscene proxy settings (scale=4 use_frames=1 prefetch=1 prefetch_ahead=6 prefetch_threads=3)
  REMYMASTER_README.md
  remymaster-art.png      1024x1024 Remy art for the launcher medallion
  Rat\                    the game itself (overlay.exe + DATAS/RTC/WORLD/MUSIC/VIDEOS/…)
  Rat\binkw32.dll         our Bink proxy (v0.10 in 1.4, v0.7 in 1.2): serves the HD cutscene frames
  Rat\binkw32_orig.dll    untouched original Bink DLL (kept as fallback/reference)
  _hd\                    HD texture pack: our pure-AI v4 pack, 326 DXT1/DXT5 DDS,
                          41.8 MB (identical to _extras\hd_v4_ai_baseline)
  _hd_2d\                 HD 2D/UI pack (live, hook v0.9 dialog-gated): 6 AI-upscaled
                          DDS, 43.1 MB: legal plate 2048², both title logos 1024²,
                          gold frame 512², chef hat 128², loading painting 2048²
  _hd_ps2\                EXPERIMENTAL, not loaded by the game: the 261 matched PS2
                          repaint DDS (35.75 MB, with the PC-alpha repair applied)
  _cutscenes\             HD cutscene frames: <CLIP>\fNNNNN.jpg, 4x AI upscale (26 clips)
  _source-art\            source art pack: 2,020 PNGs + manifest.csv + upscaled\ + extras\
  _extras\                non-essential leftovers, safe to ignore
    audio_hq\             mastered PCM clips for the hq_audio hook
    hd_v2_baseline\       Lanczos HD pack (fallback)
    hd_v3_baseline\       first AI HD pack, before the cut-out fix (fallback)
    hd_v4_ai_baseline\    pure-AI v4 pack (326 DDS) — the pack that is live in _hd
    hd_2d_experimental\   fallback copy of the 6-DDS 2D/UI pack that is live in _hd_2d
    ps2_hd_packs\         the two community PS2 HD repaint packs (reference only)
      ps2_hd_pre_alpha_fix\  the 261 PS2 DDS before the alpha repair (fallback)
    videos_stubs_backup\  the original 156-byte cutscene stubs
    docs\                 original readmes + disclaimer
    original-launcher\    GameSetup.exe (the game's original pre-launcher), icons, art
    uninstaller\          unins000.exe/.dat
  LIBPC_Common\           shader files the game loads at runtime (keep it, it is required!)
```

## Running

Double-click **`RemyMaster.exe`** in `G:\Games\Ratatouille`.
The window is a custom-drawn "Paris bistro / cookbook" launcher (GDI+
anti-aliased, no native controls): burgundy banner with a gold chef's-seal
medallion holding Remy, parchment cards for **Display**, **Field of View**,
**Performance** and **Enhancements**, a **QUICK PRESETS** strip
(Performance / Balanced / Quality), a live **LOG** panel, and a **Play
Ratatouille** button that saves the settings, injects the DLL and starts the
game. v0.9 also has **Save settings**, **Reset profile** and the
**Save build report** link. Drag the banner to move the window, Enter = Play,
Esc = close.

Don't run `Rat\overlay.exe` directly (it skips the remaster patches).

`remymaster.log` is written next to the DLL on every launch. A good run ends with:

```
done: 35 ok, 0 failed
READY
```

(1.4: hook v0.14 + launcher v1.0, 35 with `cursor.auto_hide`, the
anisotropic sampler, FPS overlay and audio hooks; 34 in 1.2 with hook v0.11 +
launcher v0.8 and no `cursor.auto_hide`; minus one each when
`aniso=0`/`fps_counter=0`/`cursor_autohide=0`. The dormant text-scale hooks
are not installed at `text_scale=1.00`. On a verified or verified-layout
build a `FAIL` line means a patch found unexpected bytes and was skipped
(a site whose bytes already equal the target is accepted as `already
applied`, which is what the original disc build logs for `disc.bypass3`);
on an unknown build the log instead shows `done: 0 ok, 0 failed` with the
vanilla safe-mode warning, or `reloc`/`skip` lines in Compatibility mode.)

After `READY` the hook logs what it did on the real D3D9 device:

```
ok    d3d9 import hook      Direct3DCreate9 -> … (orig …)
ok    d3d9 create hook      IDirect3D9::CreateDevice vtable[16] -> … (orig …)
info  d3d9 device: 3440x1440 fmt=21 windowed=1 …
ok    endscene hook         device vtable[42] -> … (orig …)
ok    fps.limit=165 (EndScene limiter active on game device)
ok    edge.strip_fix        row/col 1 -> 0 on 3440x1440 backbuffer (hr=0x0)
info  fps.measured          ~165 fps
```

### Fixes in this build

- **UI text is original size again (2× scaling retired).** The v0.6 text-scale
  hook (draw path VA `0x5ce25d`, measure VA `0x5cdc00`) multiplied glyph
  geometry and only one measure path, not the fixed 1× text boxes and widget
  coordinates the menus use. At `text_scale=2.0` on 3440×1440 the result was
  clipped headings ("PROFILES", "LOAD"), banner text running off to the right
  ("Loading …'s Profile…"), left-aligned labels overflowing to the right, and
  the 2× text not fitting the dialog boxes. **Fix:** launcher v0.6b drops the
  "Large text at 1440p" checkbox, ignores `text_scale` from the ini, always
  writes `text_scale=1.00`; the hook then logs
  `info  text.scale  effective 1.00 = original text size (hooks not installed)`
  and leaves the engine's text path untouched. The dormant hook code remains in
  `hook.cpp` for reference (it installs only when `text_scale` > 1.0, which the
  launcher no longer produces; 1080p always stayed ×1.00).
- **Dialog-gated HD 2D/UI bitmaps (hook v0.9, live).** The v0.7/v0.8 runtime
  2D override matched bitmaps by content hash alone; the engine repaints the
  legal-plate object into the red "Checking for Ratatouille saved games"
  dialog and reuses the title-logo objects for other overlays, so HD art leaked
  into the wrong screens. v0.9 adds `twod_gate_allows(hash, dialog)` at
  `SetTexture`: legal plate only on dialog 3/4, title logos only on 4/5,
  loading painting only on -1, gold frame/chef hat always, everything else
  original. Keeps the v0.8 read-only re-hash at bind time. Verified at
  3440×1440 with the live 6-DDS pack (frames + `tex2d.gate` log), deployed to
  the live suite (`remymaster.dll` 218,112 B, SHA-256 `EEEB6CDD…DA7E205`,
  `_hd_2d\` 6 DDS) — see "2D / UI bitmap override".
- **VSync, 16× anisotropic filtering and an in-game FPS counter (v0.5).**
  `vsync=1` writes `D3DPRESENT_INTERVAL_ONE` into the engine's
  `D3DPRESENT_PARAMETERS` in `CreateDevice`/`Reset` (default off = immediate,
  our 165 fps limiter paces); `aniso=1` (default) hooks device vtable[69]
  `SetSamplerState` to raise `MAXANISOTROPY` to 16 and turn `LINEAR`
  min/mag into `ANISOTROPIC` (MIPFILTER stays a valid NONE/POINT/LINEAR
  value; v0.13 fixed the v0.12 mapping that made D3D reject MIPFILTER=LINEAR); `fps_counter=1` (default) draws our own
  top-left counter just before `EndScene` (GDI-rasterised glyph atlas
  `2048x32` A8R8G8B8, `DrawPrimitiveUP` quads, white text with dark drop
  shadow, refreshed twice a second, full state save/restore, SEH-guarded,
  only when the render target is the back buffer). Built, deployed and loaded
  cleanly in game; the FPS overlay was validated in a windowless D3D9 harness
  (`test_fps.exe`); in-game legibility of the counter and the VSync toggle are
  still unconfirmed by eye.
- **Audio remaster, HD cutscene proxy and launcher v0.6** — see their own
  sections below.
- **Top strip during the intro (fixed).** The engine's full-screen 2D splash
  screens (boot logos, dining-room intro, title plate) are rasterised 1 px
  right/down, leaving screen row 0 and column 0 showing the 3D main-menu
  scene behind them ("a thin line of restaurant tables above the intro"). The
  EndScene hook copies row 1 → row 0 and column 1 → column 0 on the back
  buffer every frame, so the intro covers the full 3440×1440 frame edge to
  edge. One pixel of shift is invisible during 3D gameplay.
- **Borderless window size.** The game sized its window to 3440×1445
  (client + menu + frame metrics); the hook now passes exactly 3440×1440.
- **FPS limiter actually on the game's device.** The first limiter attempt
  hooked a throw-away D3D9 dummy device (the runtime keeps per-device
  vtables), so it never ran. The hook now intercepts `Direct3DCreate9` (IAT
  slot) and `IDirect3D9::CreateDevice` (vtable 16) and hooks the real game
  device's `EndScene`; measured ~164–165 fps with `fps_limit=165`.
- **Wireless mouse / focus.** DirectInput keyboard and mouse are created with
  `DISCL_FOREGROUND`, so they deliver nothing until the game window is the
  active window. A hook thread watches for the game's `SDK` window and brings
  it to the foreground when the launcher still owns focus (never steals focus
  from another app). The game is foreground from ~2 s after Play.
- **Alt-tab no longer freezes the game (new).** The per-frame app tick
  (`0x5c68d0`) calls a message pump at `0x6589d0`. While the game window is
  foreground the pump only drains the queue with `PeekMessage` and returns so
  the next frame can render. When the window loses focus (the engine's active
  flag `[0x7dfa90]`, set by `WM_ACTIVATE` / `WM_SETFOCUS` / `WM_KILLFOCUS`, is
  0) the pump took the `GetMessage` branch at `0x658a2a` and blocked until some
  window message arrived - the whole game slept ("freezes" on alt-tab, resumes
  only when alt-tabbed back because that sends `WM_ACTIVATE`). The hook NOPs
  the two `je 0x658a2a` instructions that select that branch (RVA `0x258A17`,
  RVA `0x258A7B`), so the pump always uses the non-blocking `PeekMessage` path
  and the frame loop keeps rendering and simulating in the background. The
  engine's active flag itself is left alone, so DirectInput keyboard/mouse stay
  unacquired while another app is in front (no accidental input) and the
  XInput gamepad keeps working. Launcher checkbox **"Keep running when
  alt-tabbed"** / INI `run_unfocused=1` (default on); set `0` to get the
  original pause-on-focus-loss behaviour back. Log lines:
  `ok unfocused.pump1 rva 0x258A17` and `ok unfocused.pump2 rva 0x258A7B`.
  Best with `mode=borderless`; in exclusive `fullscreen` keep it off if the
  driver objects to presenting while another app is in front.

If the game says **"The game is already running!"**, a previous `overlay.exe`
is still alive: close it in Task Manager, then press Play again. The launcher
tells you up front when `overlay.exe` is already running.

## What the launcher can change

**Launcher v0.9 additions (1.3 development):** the **QUICK PRESETS** strip
above Play applies one of three coherent groups (the active one is highlighted
when the current options match it exactly):

| Preset | HD textures | Far view | Anisotropic | Uncapped | FPS limit | VSync |
|---|---|---|---|---|---|---|
| **Performance** | off | off | off | on | 0 (unlimited) | off |
| **Balanced** (shipped defaults) | on | on | on | on | 165 | off |
| **Quality** | on | on | on | on | 0 (unlimited) | on |

Presets only touch those six keys; Fog, autosave, shadow fix, cursor fixes,
alt-tab, FPS counter, audio and camera speed keep their values. A status line
says `Preset applied: <name>. Press Play or Save settings to keep it.`
**Reset profile** restores every launcher option to the shipped defaults
(including `text_scale=1.00`) and saves `remymaster.ini` immediately
(`Profile reset to launcher defaults (saved).`).

| UI | INI key | Notes |
|---|---|---|
| HD texture pack | `hd_textures` | 4× upscaled textures from `_hd\` (on by default; silently falls back to the original textures if `_hd\` is missing) |

| HQ audio | `hq_audio` | on by default; feeds the declipped / DC-cleaned / loudness-normalized mastered PCM (from `_extras\audio_hq\`) through the engine's own ADPCM decoder output, so in-game music & dialog benefit too; set `0` to play the original mastered PCM as shipped |

| Resolution | `width`, `height` | presets or custom; `0` = desktop size; 3840×2160 = 4K UHD 16:9; 3440×1440 = 21:9 ultrawide |
| Field of view | `fov` | slider 60–130; 95 original, 100 = 16:9, 112 = 21:9 Hor+ (calculator value) |
| Remove frame cap | `uncap_fps` | NOPs the engine's 1 ms sleeper |
| FPS limit | `fps_limit` | our own D3D9 EndScene limiter; `0` = unlimited; presets 60/120/165/240 |
| Far view distance | `far_view` | far plane 500, culling off, max LOD, no item freezing |
| Distance fog | `fog` | uncheck = fog off |
| Automatic saving | `autosave` | uncheck = checkpoints off |
| Shadow bugfix | `bugfix_shadows` | deferred colour draw for shadow-casting meshes |
| Cursor fixes (clip + auto-hide) | `cursor_fix`, `cursor_autohide` | v0.9 row writes both keys from one checkbox (default on). `cursor_fix` confines the OS cursor to the game window in borderless; `cursor_autohide` NOPs the game's `WM_SETCURSOR` test/branch at `0x254711` (`cursor.auto_hide`, 9 bytes) so the OS cursor is always hidden and the game's own pointer is used. Set `cursor_autohide=0` (or untick the row) to get the Windows arrow back. Older configs with only `cursor_fix` load that value into the row. |
| Keep running when alt-tabbed | `run_unfocused` | on by default; keeps the engine's frame loop running in the background instead of blocking in `GetMessage` (the old alt-tab freeze); turn off to restore pause-on-focus-loss |
| Invert vertical look | `invert_y` | flips the Y axis |
| Disable bonks | `no_bonks` | |
| Developer pop-up menu | `popup_menu` | |
| Developer console | `console` | |
| VSync (lock to display refresh) | `vsync` | off by default = the hook asks D3D9 for `D3DPRESENT_INTERVAL_IMMEDIATE` in `CreateDevice`/`Reset` so the limiter controls pacing (165 fps); tick = `INTERVAL_ONE` (present on vblank). Log: `info vsync create: interval 0x... -> 0x...` |
| 16× anisotropic filtering | `aniso` | on by default; the hook's `SetSamplerState` (vtable[69]) raises `MAXANISOTROPY` to 16 and switches `LINEAR` **min/mag** filters to `ANISOTROPIC`. `MIPFILTER` is left valid (NONE/POINT/LINEAR); v0.12 wrongly mapped it to `ANISOTROPIC`, which D3D9 rejects, so mipmapping was lost on those samplers — fixed in v0.13. Log: `ok aniso.sampler hook device vtable[69] -> ...` |
| In-game FPS counter | `fps_counter` | on by default; our own D3D9 overlay, top-left corner, white text over a 60% black rectangular backdrop with a scaled dark drop shadow, refreshed twice a second. v0.12 scales text, backdrop and shadow with render height relative to 1080p (clamped 0.75×–2.4×). Log: `ok fps.counter overlay glyph atlas 2048x32 ready` |
| Text size (retired) | `text_scale` | always `1.00` in launcher v0.6b (checkbox removed, ini value ignored). 2× scaling overflowed the fixed menu text boxes, so the engine's original text size/layout is used. Log: `info text.scale effective 1.00 = original text size (hooks not installed)` |
| HQ audio (no checkbox) | `hq_audio` | on by default (see Audio remaster below); preserved when the launcher saves |
| Gamepad camera speed (no control) | `pad_cam_speed` | `3.0` default, preserved when the launcher saves. Hook v0.14 pre-shapes the raw stick by `sqrt(pad_cam_speed)` and multiplies the camera action values by `pad_cam_speed`, so full tilt is ~3x stock at the default while the raw axis clamp at 32767 no longer caps it. Log: `info pad.cam player=0 action=4 src=5 pad=... kb=... -> ...` |
| Gamepad camera horizontal direction (no control) | `pad_cam_invert_x` | `1` default, preserved when the launcher saves. Swaps the pad `CAMERA_LEFT`/`CAMERA_RIGHT` action values to fix the stock reversed horizontal turn (stick left turned the camera right); set `0` for the old behaviour. Raw camera slots are snapshotted at action 4 so the swap cannot double-scale. |
| - always on | - | disc-free launch, media folder = game folder, `timeBeginPeriod(1)` around the main loop |

### FOV and aspect ratio

Original constants are 95 (normal) and 110 (running/sliding, climbing).
`fov=95` reproduces the original look. `100` is the 16:9 value used for
1080p, 1440p and 4K UHD (3840×2160). `112` is the calculated Hor+ value for
21:9 (3440×1440) that roughly keeps the 16:9 vertical framing. Tune by eye.

### FPS notes

If animations or physics misbehave at very high frames, lower `fps_limit`
(60 or 120) or uncheck "Remove frame cap" to restore the engine cap. The limiter
uses a small busy-wait for precision and costs a little CPU.

### Mouse

The game initialises its mouse as DirectInput non-exclusive foreground
(flags 0x06), which only works while its window is the active window. Pressing
Play from the launcher now hands the foreground to the game window
automatically (`focus_thread` in the hook), so both a wired and a wireless
mouse work without clicking the game first. If a mouse still does not respond:
click once inside the game window, or uncheck "Cursor fixes (clip + auto-hide)"
(1.2 and earlier: "Fix cursor clipping (borderless)") and relaunch. The
keyboard's DirectInput flag is also relaxed from `0x16` to `0x06` so Alt+Tab /
the Windows key work in borderless mode.

**Cursor auto-hide (hook v0.12, 1.3 development).** The game's
`WM_SETCURSOR` handler at RVA `0x254711` normally tests the gameplay flag and
only hides the OS cursor during gameplay; in menus it falls through to
`DefWindowProc`, which shows the Windows arrow. The 9-byte sequence
`F6 05 3C F9 7D 00 01 74 44` (`test byte ptr [0x7df93c], 1` / `je ...`) is
NOPed, so the handler always calls `SetCursor(NULL)` and returns TRUE. The
game draws its own golden-leaf pointer where a pointer is needed, and Windows
still receives mouse positions and clicks. Set `cursor_autohide=0` to skip the
site (`skip cursor.auto_hide (cursor_autohide=0)`, `done: 34 ok, 0 failed`).
The site bytes are identical in both verified builds. Verified only by the
boot/first-frame matrix so far; menu and gameplay cursor behaviour still needs
a by-eye play-through.

### Windows display scaling (launcher v0.9)

The game is DPI-unaware while the launcher reads the real DPI
(`GetDpiForSystem`, falling back to `GetDeviceCaps(LOGPIXELSX)`). When
`Desktop (auto)` (`width=0`, `height=0`) is selected and Windows scaling is
110% or more, Windows gives the game a smaller logical desktop size instead of
the full panel; the Display card then shows two red lines: `Windows display
scaling N% · Desktop (auto) = W × H` and `Click to use the full panel: W × H`.
Clicking them sets Resolution to the full panel size (and syncs the width /
height controls). `REMYMASTER_UI_DUMP_SCALE=<percent>` overrides the detected
scaling for windowless UI dumps only, so the warning can be rendered and
checked without changing Windows settings.

### Launcher rendering (text + medallion)

The launcher draws with GDI+ using grayscale anti-aliasing and integer pixel
font sizes (not ClearType, not fractional sizes), so the text stays smooth
and crisp regardless of the Windows "smooth edges of screen fonts" setting
(useful when visual effects are tuned for performance). The window is
system-DPI aware and is drawn at native pixels.

The Remy chef's-seal medallion is rendered supersampled (4x) into an offscreen
ARGB bitmap and downscaled once, so the gold ring outline and Remy's silhouette
are smooth instead of stair-stepped. `remymaster-art.png` next to the launcher
is now the 4x upscaled 1024x1024 art (Lanczos + unsharp; the original 256x256
is kept in `assets\remymaster-art.png`).

For tooling there is a windowless render mode: set `REMYMASTER_UI_DUMP=<file.bmp>`
and run `RemyMaster.exe`; it paints the full UI into the BMP and exits without
creating a window (no focus steal, used to verify launcher visuals while the
PC is busy).

### HD texture pack (4×)

The game's PS2-era art is loaded through `D3DXCreateTextureFromFileInMemoryEx`
as tiny DDS images — the biggest are 256×256 DXT1/DXT5, which is why the world
looks so pixelated when stretched to 3440×1440. The hook intercepts that call
and substitutes our HD version of each texture (matched by the FNV-1a 64 hash
of the original bytes), so the engine still runs its original PS2 content with
sharper art.

- **Contents (v4, AI upscaled + cut-out fix):** all 326 DDS the game loads
  through that path, 4× (16×16 → 64×64 … 256×256 → 1024×1024), built from the
  AI batch in `_source-art\upscaled\` — 65 text textures upscaled with
  RealESRGAN General x4 v3 (saved in `upscaled\text\`), the other 1,955 with
  4× Nomos8kSC. 244 opaque textures are DXT1 (byte-identical to v3), 82 alpha
  textures are DXT5, each with a full mip chain — 326 files, 41.8 MB (was
  42.7 MB for the Lanczos v2 baseline). Sources: 325 manifest rows, one of
  which (`0258_CUTSCENE_MKSTA3`) maps to two runtime hashes, hence 326 DDS.
  `ai_pack.py` reads every DDS back and verifies dimensions + decode. Old
  packs kept as fallbacks: `_extras\hd_v2_baseline\` (Lanczos),
  `_extras\hd_v3_baseline\` (AI before the cut-out fix) and
  `_extras\hd_v4_ai_baseline\` (the pure-AI v4 pack, 326 DDS). **`_hd\` is
  this pure-AI v4 pack** — 326 files, 41.8 MB, SHA-256 identical to
  `_extras\hd_v4_ai_baseline\`. (A hybrid with 261 PS2 repaints was deployed
  for a few hours on 2026-12-26 and rolled back; see "PS2 HD repaint packs
  (EXPERIMENTAL)" below.)
- **Alpha / cut-outs (v4 fix):** the AI batch had left every transparent
  texel black and the colour dark (premultiplied) under the soft alpha, and
  had turned binary cut-out masks into wide 0..255 gradients. In game that
  showed as black rims around leaves and dark/black boxes around trees,
  bushes, grass cards and lattice (the wide alpha halo passed the alpha test
  with near-black RGB). `ai_pack.py` now repairs every alpha texture
  (`fix_cutout`): binary source masks get a crisp re-shaped alpha edge around
  0.5 (narrow AA band), soft masks keep the upscaled alpha, and colour is
  un-premultiplied from the confident texels then alpha-bled over the whole
  map, so no black texel is ever sampled or averaged into the mip chain.
  Before/after sheets: `_source-art\extras\cutout_fix_before_after_1.png`
  (foliage cards), `cutout_fix_before_after_2.png` (planks, grass, fence,
  characters) and `cutout_fix_before_after_3.png` (leaves, tree line,
  character heads, soft fade), plus earlier checks `dds_roundtrip_check.png`,
  `dds_alpha_check.png`; `ai_pack_report.csv` lists every packed file, size,
  verify result and the cut-out note. DXT1 sources are forced opaque (no AI
  alpha noise), as before.
- **Where:** `_hd\<hash>.dds` next to the launcher. The **HD texture pack
  (4× upscale)** checkbox at the top of the Enhancements card writes
  `hd_textures=1/0` to `remymaster.ini`; unticking it (or removing `_hd\`)
  restores the untouched original art without touching the game files.
- **2D/UI bitmaps use the separate `_hd_2d\` pack with hook v0.9:** the
  engine's 2D bitmaps (legal splash, title logos, chef hat, gold menu frame,
  loading painting…) are plain managed D3D9 textures created at runtime, not
  `D3DXCreateTextureFromFileInMemoryEx` files, so they are handled by the
  runtime override below. The same **HD texture pack (4× upscale)** checkbox
  controls both packs (`hd_textures=1/0`); removing `_hd_2d\` alone restores
  the original 2D bitmaps. Cutscenes are handled separately by the Bink proxy.

### 2D / UI bitmap override (live, dialog-gated, hook v0.9)

**Status:** live as hook v0.9 + `_hd_2d\` (6 DDS, 43.1 MB). v0.7/v0.8 matched
bitmaps by content hash only; that broke the live game because the engine
paints several pictures into the same bitmap object (the 512² legal-plate
object is later repainted as the red "Checking for Ratatouille saved games"
dialog and the title-logo objects were reused for overlays elsewhere), so
HD art leaked into the wrong screens. v0.9 keeps the unlock/bind-time
re-hashing of v0.8 and adds a **dialog gate** in `SetTexture`: an HD bitmap
is bound only while the screen that owns it is the active menu dialog, and
the original bitmap is bound otherwise. `tex2d.gate <hash> dialog=N allow=0/1`
lines in `remymaster.log` show every decision.

The intro/legal plate, title logos and loading screens never pass through the
3D texture loader. The engine creates them as ordinary managed D3D9 textures
(`IDirect3DDevice9::CreateTexture`) with `LockRect`/`UnlockRect`, then draws
them with the engine's own 2D code.

- **How the override works:** the hook (v0.7 base, v0.9 = v0.8 + dialog gate;
  live source `src\hook\hook.cpp`) hooks the device's `CreateTexture`,
  `UpdateTexture`, `SetTexture` (device vtable slot **65**) and the texture
  `LockRect`/`UnlockRect` (texture vtable 19/20). Every level-0 unlock of a
  tracked 2D texture (managed, ≤1024²) is hashed (FNV-1a 64 of the pixels) and
  **re-hashed on every unlock**; a matched bitmap is also re-hashed read-only at
  `SetTexture` bind time (v0.8) so a repaint through an unhooked path cannot
  keep a stale HD override. If `<suite>\_hd_2d\<hash>.dds` exists **and the
  dialog gate allows it**, `SetTexture` binds our HD texture instead (loaded
  from an uncompressed or DXT DDS of any size). 3D textures inside
  `D3DXCreateTextureFromFileInMemoryEx` are skipped (`g_in_d3dx_tex` guard), so
  `_hd\` and `_hd_2d\` never collide.
- **Dialog gate (v0.9):** `twod_gate_allows(hash, dialog)` in `hook.cpp`:
  `9eaa…` legal plate allowed on dialog 3/4; `f1bf…`/`267b…` title logos on
  4/5; `1eaa…` loading painting on -1 (loading/boot only); `c2c0…` gold frame
  and `9113…` chef hat always allowed (small UI decorations, never caused
  leaks). Any other dialog (0 = Checking box, 54/7/10/22/31/59 = menus and
  profile pages, 46+ gameplay/tutorial dialogs) binds the original bitmap.
  On the real boot flow the log shows `f1bf… dialog=-1 allow=0`,
  `9eaa… dialog=4 allow=1`, `9eaa… dialog=5 allow=0`, `9eaa… dialog=0 allow=0`
  and `1eaa… dialog=46 allow=0` — exactly the screens that used to break.
- **Contents (6 DDS, 43.1 MB, AI-upscaled with RealESRGAN General x4 v3,
  uncompressed A8R8G8B8, each verified on read-back):**

  | hash (2D bitmap) | source | HD | what it is |
  |---|---|---|---|
  | `9eaa1a5ce6655ec7` | 512×512 opaque | 2048×2048 | LEGALTEXT full-screen legal splash |
  | `f1bf31a63d5bc82c` | 256×256 RGBA | 1024×1024 | RAT_LOGO title plate (alpha=0 texels RGB zeroed) |
  | `267b6b4fe4f81c2c` | 256×256 RGBA | 1024×1024 | second RAT_LOGO variant (zeroed) |
  | `c2c08df3c207e307` | 128×128 RGBA | 512×512 | golden ornate menu frame |
  | `9113d83850e70e0a` | 32×32 RGBA | 128×128 | chef-hat loading/menu icon (zeroed) |
  | `1eaa597811864692` | 512×512 opaque | 2048×2048 | loading-screen farmhouse painting |

  Zeroing RGB under fully transparent texels keeps the fading title logo from
  tinting the opening book behind it (the original PNG/DDS leftovers there are
  blue `[49,55,91]`; under additive/premultiplied blends they showed as a blue
  rim on the book). The opaque plates keep alpha 255.
- **Verification run (`_extras\_test2d`, hook v0.9, 3440×1440, text ×1.00,
  `_extras\hd2d_stage` = the live 6 DDS; log archived as
  `backup\builds\2026-12-26_v10c_gated2d\test2d_v09.log`):** `done: 34 ok,
  0 failed`; `2D texture pack enabled`; `tex2d.match`/`tex2d.hd` for all six
  bitmaps; gate lines as above. Frames (34 shots): HD legal notice screen,
  HD title logo on the white plate, **original red "Checking for Ratatouille
  saved games" box with original background**, correct PROFILES/LOAD GAME/
  MENU book pages, HD loading painting while loading, gameplay without any
  HD logo/frame leaking over the world. Menu pointer is the golden leaf.
  The book's teal edge binding is part of the original cookbook art.
- **Controls / diagnostics:** the 2D pack is on whenever `hd_textures=1` and
  `_hd_2d\` exists next to the hook (log: `2D texture pack enabled` or
  `not installed (_hd_2d missing)`). `REMYMASTER_HD2D=<dir>` forces another
  2D pack folder (e.g. an empty folder = baseline without any 2D override),
  `REMYMASTER_2DDUMP=<dir>` dumps every distinct 2D bitmap the engine paints
  as `<hash>.dds` (used to recover the source art), and
  `REMYMASTER_TEST_TITLE_A=1` is a test-only switch that lets the virtual pad A
  click through the title plate for unattended runs.
- **Rollback:** delete `_hd_2d\` or untick HD texture pack — hook v0.9 then
  binds originals everywhere (`2D texture pack … not installed`). The v0.7
  hash-only build and the v0.8 diagnostic build are archived under
  `backup\builds\2026-12-26_v10_2d\` and `…_v10_2d_EXPERIMENTAL\`; do not
  deploy those, they lack the gate.
- **Not covered by this pack:** press-start text, HUD counter, radar/rat icon,
  the tutorial hint bubble, menu book text and the many named interface sprites
  (`SPLASH*`, `INT_LIFE*`, `INT_REMY`, `INT_GOLD_*`, `INT_COLLECT`…) — the
  engine draws those through its font/3D-texture and sprite paths, and the
  2D dump only ever saw the 6 bitmaps above (one 64×64 A1R5G5B5 pure-white
  patch is skipped on purpose). See Known gaps.
- **PS2 repaints are not in `_hd\`:** `_hd\` is the pure-AI v4 pack (326 DDS).
  The PS2 hybrid was reverted on 2026-12-26; see "PS2 HD repaint packs
  (EXPERIMENTAL)" below. Launch with
  `REMYMASTER_TEXDIR=G:\Games\Ratatouille\_extras\hd_v4_ai_baseline` (same as
  the default now) or remove `_hd\` for the untouched original art.
- **Regenerate:** `python tools\ai_pack.py` (about 70 s) rebuilds the whole
  pack from `_source-art\upscaled\` (+ `upscaled\text\` for the text batch)
  into `%TEMP%\opencode\hd_ai\`, using our own `tools\ddstool.py` and
  `tools\dxtenc.py`; copy the `*.dds` to `_hd\`. Text outputs are found in
  the `text` subfolder automatically. The pure-Lanczos fallback
  (`python tools\upscale_tex.py assets\texdump <out_dir>`, from the 326
  source DDS in `assets\texdump\`) still exists.
- **Debug overrides:** `REMYMASTER_TEXDUMP=<dir>` dumps each distinct source
  DDS, `REMYMASTER_TEXDIR=<dir>` forces a pack folder even when
  `hd_textures=0`, and the log lists `info  HD texture pack enabled  <dir>`
  plus up to 60 `info  tex.hd  <hash> -> <bytes> (was <bytes>)` lines.

### HD text - Path A (hook v0.13, corrected in v0.14, 1.4)

**Status:** active in the 1.4 build; log checks and an offscreen
glyph crop pass for the arrow page and the gamepad variant. By-eye review in
the live cooking minigame, at 1440p+ and in motion is still wanted.

- **What the game does:** the two bitmap-font pages are loaded through the
  single `D3DXCreateTextureFromFileInMemoryEx` call site with `MipLevels=1`.
  The original DDS pages are 256x256 DXT5. `276e45a35bc0ecea` is the white
  text page; `5c33c32cec50b832` is a second text page that also carries the
  four dark arrow-key icons used inside the game's white keycap prompts. The
  `_hd\` overrides (AI-upscaled 4x, GIF-free transparent pages) were
  1024x1024 DXT5, also loaded with only one mip level. On screen glyphs are
  20-44 px high, so the 1024 px pages are minified 4-6x; without mips and
  with DXT5 blocks that is where soft edges and shimmer came from.
- **What hook v0.13 does:** for the hashes `276e45a35bc0ecea` and
  `5c33c32cec50b832` it loads the HD override with `MipLevels=0` (complete
  chain) and logs `font.hd ... engine requested mips=1 -> full chain`; the
  returned texture is tracked, and whenever it is bound (stage 0 in tests) the
  stage is marked as a font stage. `SetSamplerState` and the bind itself force
  `MIPFILTER=LINEAR`; with `aniso=1` the min/mag filters are anisotropic and
  `MAXANISOTROPY=16`. With `aniso=0` the font stage still gets trilinear mips.
- **What hook v0.14 adds (blank key prompts fixed):** the `5c33` page keeps
  the real artwork RGB (dark arrow glyphs, white text) instead of being
  white-washed, and a gamepad variant of the page is loaded when XInput slot 0
  is connected at font-page load. Log: `font.hd 5c33c32cec50b832 gamepad
  detected -> pad variant (5592532 bytes)` and `tex.hd ... [font page pad]`;
  without a pad the normal page loads with `[font page]`. **Limitation:** the
  choice is made when the font page loads at startup, so hot-plugging a pad
  later keeps the arrow page until the game is restarted. The page's arrow
  cells map to the game's pad layout: down arrow = A, right arrow = B, left
  arrow = X, up arrow = Y.
- **Atlas format:**
  - `_hd\276e45a35bc0ecea.dds` - text page: 1024x1024 A8R8G8B8, 11 mip levels,
    5,592,532 bytes. RGB = pure white everywhere; alpha = glyph coverage with
    AI background noise below 8/255 zeroed. 78.3% of the page is fully
    transparent - no background is baked in.
  - `_hd\5c33c32cec50b832.dds` - text + key-icon page: same format/size. RGB
    is the real source artwork (dark arrow glyphs, white text) resized from
    `_source-art\input_no_text\RT_5c33c32cec50b832_256x256.png`; alpha is the
    upscaled glyph coverage (55.7% fully transparent). v0.13 forced RGB=255
    here, which made the arrows white-on-white inside the engine's white
    keycap = blank prompts; v0.14 fixes this.
  - `_hd\5c33c32cec50b832.pad.dds` - gamepad variant of the icon page, same
    format/size: the four arrow cells are replaced by coloured A/B/X/Y badges
    (green A, red B, blue X, yellow Y in the same positions).
  - Mips are box-filtered coverage averages, so edges do not darken when
    minified.
- **Rebuild:** text page:
  `python tools\build_font_atlas.py G:\Games\Ratatouille\_source-art\upscaled\RT_276e45a35bc0ecea_256x256.png _hd\276e45a35bc0ecea.dds`
  Icon page + gamepad variant:
  `python tools\build_font_atlas.py G:\Games\Ratatouille\_source-art\upscaled\RT_5c33c32cec50b832_256x256.png _hd\5c33c32cec50b832.dds --rgb-from G:\Games\Ratatouille\_source-art\input_no_text\RT_5c33c32cec50b832_256x256.png --pad-out _hd\5c33c32cec50b832.pad.dds`
  The script also accepts an older DDS, prints the format/mip/size summary
  and checks a round-trip. It is deterministic and does not need the game
  executable.
- **Log proof (isolated 1920x1080 no-CD runs, 2026-12-31, gamepad connected):**
  ```
  ok    aniso.sampler hook              device vtable[69] -> ... (16x anisotropic + font trilinear, ...)
  info  tex.load                     5c33c32cec50b832 256x256 mips=0 fmt=DXT5 bits=0 size=65664
  info  font.hd                    5c33c32cec50b832 gamepad detected -> pad variant (5592532 bytes)
  info  font.hd                    5c33c32cec50b832 engine requested mips=1 -> full chain
  info  tex.hd                     5c33c32cec50b832 -> 5592532 bytes (was 65664) [font page pad]
  ok    font.hd                    5c33c32cec50b832 1024x1024 fmt=21 levels=11 (uncompressed atlas, Path A)
  ok    font.sampler                stage 0 -> trilinear + anisotropic (HD font page)
  ```
  (and the same `font.hd` lines for `276e45a35bc0ecea` with `[font page]`).
  `fmt=21` is `D3DFMT_A8R8G8B8`. With the `.pad.dds` renamed away, the same
  run logged `[font page]` and loaded both pages with `levels=11`.
- **What was visually checked:** intro, legal, title, book menu, LOAD GAME,
  SOUND OPTIONS and OPTIONS rendered in isolated runs with no crash. A 4x
  nearest-neighbour crop of the legal text at 1080p shows both before and
  after to be clean; the after image is slightly smoother (less block/alias
  noise). For the icon page, an offscreen 4x crop on white keycap backgrounds
  showed dark up/down/left/right arrows on the normal page and A/B/X/Y badges
  on the pad page. The live cooking-minigame prompt has not been re-checked
  by eye yet; a 1440p/4K and in-motion check is listed under Known gaps.
- **Rollback:** replace `_hd\276e...dds` and `_hd\5c33...dds` with the old DXT5
  pages (or delete them), delete `_hd\5c33c32cec50b832.pad.dds` and use hook
  v0.12; the hook only switches mip count for those two hashes, so other HD
  textures are unaffected. `text_scale` is still `1.00`; do not use the
  retired global glyph multiplier.


### Source art pack for AI upscaling (`_source-art\`)

Every bitmap that could be extracted from the game's DPC packs is exported as
lossless PNG in `G:\Games\Ratatouille\_source-art\`, split into three working
folders (flat, named `NNNN_CATEGORY_PACK_WxH.png`; runtime-only files are
`RT_<hash>_WxH.png`):

- `input_text\` — 65 textures that contain visible text, found by running OCR
  (rapidocr) on all 2,020 PNGs and removing the 34 false-positive hits by eye:
  the 5 retail box **back-cover** plates (`SPLASH_PLATE_*`, ES/DE/IT/EN-PC/
  EN-console, 512² RGB888), the 4 DVD-extras title cards, the market chapter BG
  and the menu BG with in-scene posters/signs, 4 cutscene labels and 50 world
  signs / posters / labels. 43 are `1_prominent`, 22 `2_small`; list in
  `text_textures.csv`, sheet in `extras\text_textures_sheet.png`.
- `input_no_text\` — the other 1,955 PNGs: `CHAPTER_BG_` 12 × 512² (`HRRG`),
  `MENU_BG_` 1, `GALLERY_STILL_` 34 × 64² (`LRHR`, `LRRG`), `WORLD_` 1,503,
  `CUTSCENE_` 189, `CHARACTER_` 22, `PACK_` 20 (DXT1/DXT5 16–256 px; all 4
  `EXTRAS_CARD_` cards are in `input_text\`), and `RT_<hash>_WxH` 230
  runtime-only textures recovered from the hook's mip0 DDS dumps.
- `upscaled\` — return folder: upscaled PNGs with the original names, any size
  (1×/2×/4×); `upscaled\text\` is fine for the text batch.
- `extras\` — reference only: `contact_sheets\` (16 overview sheets),
  `model_tests\` (model comparison sheets) and `text_textures_sheet.png`.

`manifest.csv` maps every PNG to its DPC offset, dimensions, format, mip count
and runtime hash; `runtime_loaded=yes` (325 files) marks the ones the hook can
override today. The folder's own `README.md` documents the chaiNNer chain
(Load Images → Load Model (NCNN) + Upscale Image (NCNN) → Save Image, same
filenames). Tested NCNN models in `D:\New folder (2)\`:
`gameai-2.0-x4` (4× GameAI 2.0, trained on PS2 game textures — best all-round,
crisp lettering on signs in scenes and clean world/cutscene/character output),
`typescale-x8` (8× NMKD-Typescale, typography specialist — sharpest lettering
on the flat text artwork in `input_text\`: box-back plates, title cards,
posters, cutscene labels; over-etches plain wall/cloth/wood around the text,
so not for scenic world textures), `gameai-1.0-x4` (near-identical to 2.0),
`nomos8k-x4` (4× Nomos8kSC), `pbrify-span-x4` (4× PBRify Upscaler SPAN V4,
converted locally with chaiNNer's own ONNX→NCNN converter and verified
against the PyTorch original to 1/255), `realesrgan-general-x4v3`,
`realesrgan-x4plus-anime`, `animesharp-lite-x4`; `sharp` (4×-UltraSharp) is
photo-tuned and not recommended for this art. GameAI 1.0/2.0, Typescale and
AnimeSharp lite were converted with the same local ONNX→NCNN path.
`4x-PBRify_UpscalerV4.pth` is a DAT model and cannot be converted to NCNN;
`4x-PBRify_UpscalerSPANV4.pth` is the SPAN version. Comparison sheets:
`_source-art\extras\model_tests\Nkey_*` (Lanczos / Nomos8k / Typescale 8x /
GameAI 2.0 on the text samples), `Nalt_*` (the other models), `Nworld_*`
(world, cutscene, character samples). 8× Typescale needs tiling on 512 px
inputs (chaiNNer Tile: Auto); direct 512→4096 exceeded Vulkan memory, tiled
192 px / 32 px overlap took ~3 s.

`tools\ai_pack.py` converts `upscaled\` PNGs (and `upscaled\text\` for the
text batch) for the 325 hook-loadable files into DDS overrides (DXT1 opaque /
DXT5 alpha with the cut-out fix, full mip chain, each file read back and
verified) and reports the rest as "not runtime-loadable";
`python tools\build_source_art.py` rebuilds the pack from
`%TEMP%\opencode\alltex\manifest.csv` + `texdump_map.csv`.

**State:** the batch is done — `upscaled\text\` holds 65/65 text outputs
(RealESRGAN General x4 v3), `upscaled\` holds 1,955/1,955 non-text outputs
(4× Nomos8kSC); all 2,020 are exact 4× PNGs with matching names. They were
packed with `tools\ai_pack.py` (325 rows → 326 DDS, 244 DXT1 + 82 DXT5,
41.8 MB) and deployed to `_hd\` (v4: the 82 alpha DXT5 files were repacked
with the cut-out fix after the first in-game look showed black foliage rims
and boxes; the 244 opaque DXT1 files are unchanged from v3). The other 1,695
AI outputs (box-back plates,
extras cards, chapter/menu backgrounds, signs >256 px, gallery stills) stay
in `upscaled\` / `upscaled\text\` until the 2D/splash override path exists.
Report: `extras\ai_pack_report.csv`; spot checks: `extras\dds_roundtrip_check.png`,
`extras\dds_alpha_check.png`. Actual batch used General x4 v3 for the text
folder and Nomos8kSC for `input_no_text\` (the models above stay available
for the intro/logo repaint pass).

**Not in this drop yet:** the boot/intro pages and the 96 named 2D interface
bitmaps (`SPLASH01/02`, `SPLASH1/2`, `INT_SPLASH1/2/3`, `INT_LEGALTEXT` /
`LEGALTEXT`, `PRESSSTART`, `RAT_LOGO` / `RAT_LOGO_0..10`, `INT_LIFE*`,
`INT_REMY`, `INT_GOLD_*`, `INT_COLLECT`, radar/HUD icons, chef-hat / hint
icons). They live inside packed engine bitmap blocks (not plain DDS), so they
need the runtime bitmap dump — second drop (`05_ui_icons`); they will be added
to `input_text\` with the same naming/return path.

### HD cutscenes (Bink proxy v0.10 in 1.4; v0.7 in 1.2)

- **Real movies restored.** The install shipped 156-byte stubs in
  `Rat\VIDEOS\NTSC\`; the 26 genuine Bink files were copied in from the
  second disc (394.5 MB, 38,197 frames; stubs kept in
  `_extras\videos_stubs_backup\`). They play through the untouched original
  Bink decoder with native timing, audio and framing.
- **Proxy:** `Rat\binkw32.dll` exports the 15 `_Bink*@N` functions
  `overlay.exe` imports and loads the real decoder from `Rat\binkw32_orig.dll`.
  `BinkOpen` reports a `scale=4` surface (e.g. 512x384 -> 2048x1536) and the
  RGB copy serves AI-upscaled frames from `_cutscenes\<CLIP>\fNNNNN.jpg`
  (JPEG q92, 2048 px wide); any missing frame falls back to the native
  bilinear frame, audio and frame pacing stay with the original decoder.
  Settings live in `remymaster-bink.ini`: `[bink] scale=4 use_frames=1
  prefetch=1 prefetch_ahead=6 prefetch_threads=3`; older files with
  `prefetch_ahead=4` still work. Proxy log: `%TEMP%\_binkdebug.log`.
  - **v0.10 (1.4, 2026-12-31):** 139,776 B, SHA-256 `1D5F852D00A72C6881A064613712A318D11C7A330E10F2B1A448AF1E50F75242`;
    built from `src\binkw32\remy_binkw32_v10.cpp` (build script
    `src\binkw32\build_binkproxy_v10.bat`).
  - **v0.7 (shipped in 1.2):** 134,144 B, SHA-256 `71706B99...`; archived
    locally under `backup\builds\2026-12-26_binkproxy_v07\`.
- **History (v0.7 - v0.9):** v0.7 added one worker thread that decoded the
  next 4 frames into a 6-slot ring with GDI+ while the game thread only
  `memcpy`d: first run 900 of 904 frames served from the ring, 0.7-3.3 ms per
  frame on the game thread, confirmed in game by the user after the 5 intro
  logos and `01INT`. On the later full play-through that single GDI+ worker
  averaged 33-35 ms/frame, so many frames fell back to a synchronous decode on
  the render thread (16-53 ms stalls) - the reported stutter and black blink.
  v0.9 (development only, never shipped) moved JPEG decode to the Windows
  Imaging Component (WIC, ~5-7 ms/frame), added 3 prefetch workers on a
  10-slot ring (`prefetch_ahead=6`) and a `BinkOpen` warm-up. On a full
  `01INT` run that removed every stall, but cold first plays of `02RIVER` and
  `VIDEO021` still had a burst of sync decodes while the workers waited on
  slow disk reads (up to 182 ms on one serve).
- **v0.10 prefetch (stutter/black-blink fix):**
  - A raw-JPEG ring of 64 slots sits in front of the decoders. One I/O thread
    reads whole frame files sequentially up to 63 frames ahead (~15-25 MB for
    the ~200-300 KB frames, about two seconds of playback at 30 fps), so a
    slow-disk or anti-virus burst is absorbed by the buffer instead of
    stalling the render thread.
  - `prefetch_threads` worker threads (default 3, range 1-4) claim frames in
    `[FrameNum, FrameNum + prefetch_ahead)` (default ahead 6) and decode the
    JPEG bytes from that ring in memory with WIC; GDI+ stays only as a
    fallback. The synchronous path on the render thread also decodes from the
    raw ring first and only falls back to a direct file decode when the bytes
    are not there yet.
  - `BinkOpen` waits up to 800 ms for the first ahead frames to be decoded, so
    cold-cache / anti-virus first reads happen at cutscene open (usually hidden
    by a fade). A decode that finishes after a seek only stores its result if
    the slot still holds that frame.
  - Close summary in the log: `close summary: <CLIP> served=... ring=... sync=...
    miss=... slow>8ms=... max_serve=... ms | raw_used=... file_used=... worker
    decoded=... avg=... ms/frame | io reads=... avg=... ms/file`; serves slower
    than 8 ms are listed individually (first 12 per clip).
  - Isolated harness runs on the real BIK + `_cutscenes` (2026-12-31,
    2048x1024, 30 fps clips): full clips all served from the ring with 0 sync / 0 miss / 0 slow (>8 ms) serves: `01INT` 2,866/2,866 (33.35 ms/frame, copy avg 0.83 ms, max serve 4.16 ms), `02RIVER` 2,191/2,191 (33.39 ms/frame, copy avg 0.97 ms, max serve 6.39 ms), `13STORY` 1,383/1,383 (33.46 ms/frame, max serve 3.19 ms), `03SEWER` 2,430/2,430 (33.39 ms/frame, max serve 5.10 ms) and `VIDEO021` 3,113/3,113 (33.41 ms/frame, max serve 4.28 ms) - 11,983 frames in total, 11,959 worker decodes from the raw ring and 33 direct file fallbacks, 0 copy calls over 8 ms on the harness timing.
    These are harness numbers; the live game feel is still to be confirmed by
    eye (the build is staged in `G:` for that).
- **Frame pipeline:** `cutscene_pipeline.py` → libbink `bink_dump` (PPM) →
  PNG → `realesrgan-ncnn-vulkan` (`RealESRGAN_General_x4_v3`, ×4) → JPEG q92
  into `_cutscenes\<CLIP>\fNNNNN.jpg`. All 26 clips = 38,197 frames; the
  batch is resumable (complete clips are skipped, a half-done clip is
  re-decoded). **Complete:** 18,490 frames were already on disk plus the
  remaining 10 clips (19,707 frames) finished 18:27 on 2026-12-26; total
  38,197 JPG, 7.11 GB. `tools\verify_cutscenes.py` checks every clip's JPG
  count against its BIK header (0 mismatches) and `_cutscenes\_pipeline.log`
  ends `=== pipeline done ok=True`. Cutscenes keep their native aspect
  ratio and resolution framing (letterboxed on 21:9, no ultrawide stretch).

### PS2 HD repaint packs (EXPERIMENTAL — rolled back, not live)

**Status 2026-12-26:** the PS2 hybrid was deployed into `_hd\` for a few hours
and **rolled back to the pure-AI v4 pack** after the user's in-game check:
trees and bushes still looked wrong (the PS2 repaints carry different
artwork/UV framing from the PC originals, and their alpha does not match the
PC masks even after the repair below), so the PS2 RGB textures are not usable
as drop-in replacements for the PC set. `_hd\` is now byte-identical to
`_extras\hd_v4_ai_baseline\` again; `_hd_ps2\`, the pre-fix backup and the
tools remain as reference for a future, carefully aligned repaint pass. The
text below describes that experiment.

Both community PS2 HD packs in `_extras\ps2_hd_packs\` (`rar_hd`: 6,144 DDS;
`7z_pcs2`: 5,615 PNG; 2.67 GB; the two archives from `E:\` are `Ratatouille HD.rar`
and `Ratatouille PCSX2 HD Pack.7z`) are 4× hand-made repaints of the same PS2
art the PC game streams from its DPC packs. They were signature-matched against
our 325 PC runtime textures (63-bit DCT pHash + 4×4 colour, `cd` = mean RGB
difference): 1,816 candidate pairs, a confident best match for 286 textures
after excluding the flat-colour false matches, and **261 unique one-to-one
matches packed into `_hd_ps2\`** (35.75 MB: 103 DXT1 + 158 DXT5, 4× PC size,
full mip chains, every file read back and verified; 136 sources from the
DDS pack, 125 from the PNG pack; ham 0→75, 2→81, 4→68, 6→25, 8→12).

**Alpha repair (v4.1, foliage fix):** the PS2 repaints carried the PS2 alpha
channels, which often disagree with the PC original. For 44 of the 261
textures the PC original has a real alpha mask (hard 1-bit cut-outs for
bushes, ivy, leaves, grass cards, fur/cloth edges, or soft masks) while the
PS2 DDS arrived with soft/partial alpha (e.g. `f151a8bf6be2f1de`, the ivy
card: PC 43 % transparent / 0 % partial, PS2 3 % transparent / 55 % partial).
The PC renderer blends with the PC-authored alpha, so those showed green
halos / leaf outlines. `tools\ps2_alpha_repair.py` keeps the PS2 RGB art and
rebuilds alpha from the PC original upscaled to the HD size (binary masks
thresholded at 0.5, soft masks smooth), zeroing RGB where alpha = 0;
PC-opaque textures keep the PS2 alpha. Applied to `_hd_ps2\` and `_hd\`
(44 files, 35.75 MB unchanged in count), report
`_hd_ps2\_ps2_alpha_fix_report.csv` (copy in `_source-art\extras\`), pre-fix
pack backed up in `_extras\ps2_hd_packs\ps2_hd_pre_alpha_fix\`.

**Was deployed, now rolled back:** those 261 files *replaced* the AI texture
of the same runtime hash in `_hd\` for a few hours on 2026-12-26, then the
pure-AI v4 pack was copied back over `_hd\` (326 DDS = 326 AI, verified
SHA-256 identical to `_extras\hd_v4_ai_baseline\`). `_hd_ps2\` still holds
the 261 PS2 DDS (with the alpha repair) but nothing loads it. The experiment
report stays in `_source-art\extras\ps2_repaint_report.md` with the caveat
that the match was only a visual/pHash similarity, not a verified PC-UV
identity — that is what the trees/bushes result exposed.

Not replaced (64 textures / 65 `_hd` slots): 13 + 9 where one PS2 file is
claimed by several PC textures (HUD icons/menu glyphs), 3 flat-colour false
matches (two 64×64 colour cards and the flat-white dual-hash
`0258_CUTSCENE_MKSTA3`), and 39 with no PS2 counterpart — these keep the AI
upscale. Report: `_source-art\extras\ps2_repaint_report.md`, all pairs:
`_source-art\extras\ps2_matches.csv`, per-file: `_hd_ps2\_ps2_pack_report.csv`.
Visual proof: `_source-art\extras\ps2_ai_vs_ps2_sheet.png` (PC original |
AI v4 | PS2 repaint for 8 matched textures — same artwork in every row;
PS2 repaints carry the hand-painted detail, AI is a touch crisper on some
stone/metal). They are 4× PC size and verified.

### Multi-build support, Doctor and compatibility mode (v1.1, extended in v1.2 and v1.3)

**Files:** `src/common/rm_common.h` (header-only: SHA-256, PE32 parser, known
build table, site signature matching/scanning, import-directory IAT lookup,
`rm_analyze_file`), `src/common/sites_table.h` (generated: **50 patch sites** +
2 support signatures in 1.3 (49 in 1.2), each with RVA, overwrite/expected
length, 32-byte-or-longer masked signature; 64 KB), `tools/gen_sites.py`
(Capstone: parses `hook.cpp`'s `write_bytes`/`write_u16`/`write_u32`/
`write_byte`/`install_hook` calls and the inline `misc.no_autosave` site,
wildcards absolute VA operands and context-relative branch offsets; all 50
signatures verified unique on the verified reference exe),
`src/doctor/main.cpp`, `tools/stability_matrix.ps1`,
`tools/check_build_report.py`.

**Verdicts at hook init (before any patch is applied):**

1. `overlay.exe` is hashed (SHA-256 + size) and compared with
   `kRmKnownBuilds` (1.2 and 1.3: two verified entries, both 4,339,232 bytes,
   SizeOfImage `0x45E000`):
   - `pc-2007-nocd` - "2007 PC no-CD variant", `93b29ac6…943a47`, 50/50
     sites in 1.3 (49/49 in 1.2), `TNT Forever!` header marker and modified
     disc-check code (called "Retail 2007 PC" in 1.1).
   - `pc-2007-disc` - "2007 PC original disc", `62488a01…37ca73`, 49/50
     sites in 1.3 (48/49 in 1.2), the unmodified disc executable.
   A match logs `build: <label> (sha256 <hash>, 4339232 bytes) ...` and runs
   the normal patches. `write_bytes`/`write_u16`/`write_u32` accept a site
   whose bytes already equal the target bytes (`memcmp(p, data, len) == 0`)
   and log `ok <name> rva 0x... already applied (no change needed)`; on the
   original disc executable this is what `disc.bypass3` (`EB 7D 8B C6 ...` at
   RVA `0x255015`) reports, while any other mismatch still logs `FAIL ...`
   and skips the site (verified builds are never patched blindly).
2. Otherwise the in-memory image is checked at all 50 verified RVAs (49 in
   1.2; `rm_layout_matches`). All matching logs `same patch-site layout as the
   verified builds -> normal mode` and every site runs at its verified RVA
   (file hash may differ, e.g. a repacked exe).
3. Otherwise the build is unknown. With `compat_mode=0` (default) the hook
   logs `WARNING unknown build layout - all patches skipped, game runs
   vanilla`, `done: 0 ok, 0 failed`, `READY`, signals the launcher and returns
   - no byte is written. The game starts unpatched.
4. With `compat_mode=1` (`remymaster.ini`, the launcher's **Compatibility
   mode (untested builds)** checkbox, or `REMYMASTER_COMPAT=1`) the hook
   scans the whole mapped image for each mismatching site
   (`rm_scan_site_mem`). Exactly one hit -> site relocated, log
   `reloc <name> rva 0x... -> 0x... (signature)`. Zero or multiple hits ->
   `g_site_ok[i]=false`, log `FAIL <name> signature ... - site skipped`, and
   `write_*`/`install_hook` become no-ops for that site. The summary line is
   `info compat_mode ON: relocated N sites, M skipped (experimental - report
   results)`.
5. Fixed-address support hooks stay skipped in compatibility mode and log
   `skip`: the audio codec hook (global codec data table address unknown on
   foreign layouts) and the action-merge/timer cleanup hooks unless their
`2160p-4k:3840:2160:100`. Results 1.4 (2026-12-31 final build, launcher v1.0
+ hook v0.14) and historical 1.3 results (2026-12-29, launcher v0.9 + hook
v0.12), isolated copies on `E:`:

- **1.4, 2007 PC no-CD variant `93b29ac6...` (50/50):** all four PASS (35 ok, 0
  failed, READY, device + dump exact match); isolated copy rebuilt from the
  live game folders.
- **1.4, 2007 PC original disc `62488a01...` (49/50):** all four PASS (35 ok,
  0 failed, READY, device + dump exact match); same build binaries and HD
  packs, the isolated suite's `Rat\overlay.exe` swapped to the unmodified disc
  backup for this run; every run logs `ok disc.bypass3 rva 0x255015 already
  applied (no change needed)`.
- **1.3, no-CD variant:** all four PASS (35 ok, 0 failed, READY, device + dump
  exact match); `cursor.auto_hide` reports `ok cursor.auto_hide rva 0x254711
  (9 bytes)`, `disc.bypass3` is patched normally.
- **1.3, original disc:** all four PASS (35 ok, 0 failed, READY, device + dump
  exact match); every run logs `ok disc.bypass3 rva 0x255015 already applied
  (no change needed)` and `ok cursor.auto_hide rva 0x254711 (9 bytes)`.

**Doctor tool (v1.4; v1.3 in 1.3; v1.2 in 1.2):** `RemyMaster-Doctor.exe [overlay.exe | game folder]
[--out <file>] [--quiet] [--no-wait]` prints a plain-text report: tool hash
(`Doctor: RemyMaster-Doctor.exe v1.4 (build fingerprint + diagnostics)` in 1.4; v1.3 in 1.3; v1.2 in 1.2),
Windows version/desktop, suite + game dir, overlay size/SHA-256, PE header
fields (image base, SizeOfImage, timestamp, checksum), sites at the verified
RVA, relocatable/missing per-site list, verdict line, and an installed-files
table (hashes/sizes of `RemyMaster.exe`, `remymaster.dll`, `remymaster.ini`,
`_bink_proxy\binkw32.dll`, `_hd`, `_hd_2d`, `_extras\audio_hq`, docs, Bink
backup, ini compat flag). Verdicts: `VERIFIED BUILD - <label>` for a known
hash (a verified build with fewer than all matching sites also lists the
differing site(s); `--verbose` adds the bytes at the verified RVA),
`SAME PATCH-SITE LAYOUT AS THE VERIFIED BUILDS (file hash differs) - patches
enabled`, or `UNKNOWN BUILD LAYOUT - ...`. The footer lists both verified
builds. Default output file is `<doctor dir>\RemyMaster-diagnostics.txt`. The
launcher's **Save build report** link writes the same information to
`<suite>\RemyMaster-diagnostics.txt`. No game file contents are included
beyond short site bytes in the Doctor report.
**Launcher v1.0/v0.9 build verdict + report:** at startup the launcher calls
`rm_analyze_file` once; the kitchen status card shows green
`Build verified: 2007 PC no-CD variant (50/50 sites)` or
`Build verified: 2007 PC original disc (49/50 sites)` (49/49 and 48/49 in
v0.8), amber `Build: verified layout, untested file hash`, or red
`Build: unknown layout (N/50) - vanilla safe mode` (N/49 in v0.8). Clicking
**Save build report** (LOG header) writes `RemyMaster-diagnostics.txt` and
shows a status message. The 15th checkbox **Compatibility mode (untested
builds)** is saved as `compat_mode=0/1` in `remymaster.ini` (the launcher
preserves and writes this key; existing keys unchanged). No effect on
verified/layout-matching builds. v0.7 (1.1) had the same behaviour with the
old "retail 2007 PC" / "retail layout" wording and only one verified build.

**Stability matrix:** `tools\stability_matrix.ps1` copies `Rat\`,
`LIBPC_Common\`, `_hd\`, `_hd_2d\`, `_extras\audio_hq\audio_hq.dat`,
`_bink_proxy\binkw32.dll` and the build outputs into an isolated work folder
(never the live install), then for each profile writes `remymaster.ini`, launches
the launcher, clicks Play, waits for `READY` + `d3d9 device: WxH`, triggers a
back-buffer dump via `REMYMASTER_BBDUMP`, and checks `done: 35 ok, 0 failed`
in 1.4 / 1.3 (`34 ok` in 1.2), device size and BMP header size. The profile ini now
includes `cursor_autohide=1`; the Play click is at `(154, 677)` (1.3+ layout).
Default profiles: `1080p-16x9:1920:1080:100`,
`1440p-16x9:2560:1440:100`, `1440p-21x9:3440:1440:112`,
`2160p-4k:3840:2160:100`. Results 1.3 development (2026-12-29, launcher v0.9
+ hook v0.12, final build), isolated copies on `E:`:

- **2007 PC no-CD variant `93b29ac6...` (50/50):** all four PASS (35 ok, 0
  failed, READY, device + dump exact match); `cursor.auto_hide` reports
  `ok cursor.auto_hide rva 0x254711 (9 bytes)`, `disc.bypass3` is patched
  normally.
- **2007 PC original disc `62488a01...` (49/50):** all four PASS (35 ok, 0
  failed, READY, device + dump exact match); every run logs `ok disc.bypass3
  rva 0x255015 already applied (no change needed)` and `ok cursor.auto_hide
  rva 0x254711 (9 bytes)`.
- **Results v1.2 (2026-12-28, launcher v0.8 + hook v0.11):** both builds
  4/4 PASS with `34 ok, 0 failed`; no-CD 49/49, original disc 48/49 with the
  same `disc.bypass3 ... already applied` line.
- **1.1 results on the same original disc file:** unknown layout - vanilla
  safe mode `0 ok / 0 failed / READY` then the disc prompt ("Please insert the
  Disney/Pixar Ratatouille Game Disc.") with no D3D device created;
  Compatibility mode `32 ok / 1 failed` (`disc.bypass3` skipped), READY,
  device 1920x1080, dump 1920x1080. This led to the v1.2 known-build entry
  and already-applied handling.
- **Synthetic unknown-layout validation (`overlay_cave.exe`, hook v0.10,
  1.1):** safe mode `0 ok / 0 failed / READY`; compat mode 3 sites relocated
  by signature, 1 skipped, `33 ok / 0 failed / READY`, device 1920x1080
  (historical 49-site table; not re-run on 1.3).

Details and log excerpts in `docs/TESTED-BUILDS.md`.

### Launcher version

`v1.0` (1.4; same controls as v0.9, version/report string bump + layout polish) — **820×862** window. Adds the **QUICK PRESETS**
strip (Performance / Balanced / Quality at y 608–634; active preset
highlighted when options match), **Reset profile** next to Save, the
**Windows display scaling** warning in the Display card, and renames the
cursor row to **"Cursor fixes (clip + auto-hide)"** (writes `cursor_fix` and
`cursor_autohide`; reads either). Display card rows moved up 6–10 px to make
room for the two-line warning. Layout: Play `(24, 650, 260, 54)` (centre
`(154, 677)`), Save `(298, 660, 128, 34)`, Reset `(434, 660, 112, 34)`,
status text at x 556 width 240, log panel `(24, 712, 772, 136)` with
`RemyMaster-diagnostics` link at `(100, 716, 170, 18)`, log separator y 738
and log lines from y 744. Status messages are shorter (`Game closed. Ready
when you are.`, `Build report saved: diagnostics.txt`); the diagnostics
report starts `Launcher: RemyMaster.exe v1.0 (RemyMaster 1.4)` (v0.9/1.3 before the 1.4 version bump). The windowless
dump now reloads the log before painting so `docs/launcher.png` shows the
real status panel. Verify it with `REMYMASTER_UI_DUMP` and, for the warning,
`REMYMASTER_UI_DUMP_SCALE=150`.

**v1.0 layout polish (1.4, 2026-12-31):** the old v0.7/v0.8
collision (Play button at y=588 over the bottom of the PERFORMANCE card,
464-596) is gone because v0.9 moved Play to y=650 and put the QUICK PRESETS
strip at y=600-642; the matrix Play click `(154, 677)` already uses that
position. v1.0 additionally changes the 15 Enhancements checkbox rows from
`CHK_Y0=172` to `CHK_Y0=180` (still 21 px apart), so the divider at
`card.y+31` (y=175) no longer draws through the first checkbox and the
"HD texture pack (4x upscale)" label; the last row stays inside the card
(bottom y=500). The Performance hint moves from y=572 to y=569 for more
room above the card border, and when `active_preset(g_s)` finds no match
the presets strip shows `Custom profile (no preset matches)` instead of
`One click sets a coherent group of options`. Control rectangles, sizes and
the Play centre are unchanged. Verified with `REMYMASTER_UI_DUMP` at 100%
and 125% scaling and with a custom `fps_limit=144` profile.

`v0.8` (1.2, public) — accurate build labels: green `Build verified: 2007 PC no-CD
variant (49/49 sites)` / `Build verified: 2007 PC original disc (48/49 sites)`,
amber `Build: verified layout, untested file hash`; diagnostics report says
`Launcher: RemyMaster.exe v0.8 (RemyMaster 1.2)` and lists the differing
sites of a verified build that matches fewer than 49 sites. Play button and
all control rectangles unchanged.

`v0.7` (1.1) — adds the live build verdict, **Save build report**, the
**Compatibility mode (untested builds)** checkbox (15 toggles, row 14 at
y=466 still inside the Enhancements card), `compat_mode` load/save, and the
`v0.7` banner label. Play button and all existing control rectangles are
unchanged (`(154, 615)` still clicks Play, so the stability matrix click
coordinates stay valid).

`v0.6` — 820×806, `gdiplus.lib` (part of Windows), art from
`remymaster-art.png` (Remy with the spoon, same art as the original game
shortcut) and the original `Rat.ico` in `_extras\original-launcher\`.
v0.4 added the 11th toggle **"Keep running when alt-tabbed"**
(`run_unfocused`, default on). v0.5 added **"VSync (lock to display refresh)"**
(`vsync`, default off), **"16× anisotropic filtering"** (`aniso`, default on)
and **"In-game FPS counter"** (`fps_counter`, default on). The v0.6 15th
toggle **"Large text at 1440p (2×; 1× at 1080p)"** (`text_scale`) was removed
in **v0.6b**: 2× glyphs overflowed and clipped the fixed 1× menu text boxes,
so the launcher now has 14 checkboxes (rows 21 px apart starting at y=172,
nothing clipped) and always writes `text_scale=1.00`. The launcher reads *and
writes back* `hq_audio`, `pad_cam_speed`, `pad_cam_invert_x` and `text_scale` so saving from the
GUI no longer drops those keys. Rendered and checked offscreen with
`REMYMASTER_UI_DUMP` (v0.6 dump had 15 checkboxes; v0.6b has 14). Older builds
are kept in `backup\builds\` (`2026-12-26_launcher_v05_adv_hook\`,
`...\textscale_hook\`) and `_extras\RemyMaster-v04-old.exe`.

## Backup of the original game

A pristine copy of the untouched game is in this project at
`backup\Ratatouille-original\` (477 files, 537.4 MB — our injected files
excluded), with a SHA-256 manifest at `backup\MANIFEST-original.sha256`.

```
python tools\make_backup_manifest.py verify backup\Ratatouille-original backup\MANIFEST-original.sha256
python tools\make_backup_manifest.py diff   backup\MANIFEST-original.sha256  backup\MANIFEST-remastered.sha256
```

`diff` is the intended way to record original-vs-remastered differences for
the release notes / before-after gallery once the texture remaster lands.

## What was removed from the live game folder (all still in the backup)

- `DX9Redist\` (root and `Rat\`) — 35.2 MB DirectX 9 installer from 2007
- `overlay_win2k.exe` ×2 — Windows 2000 builds, unused on Windows 10/11
- root `overlay.exe` + `binkw32.dll` — duplicate copies; the game runs from `Rat\`
- moved to `_extras\`: readmes, `GameSetup.exe`, icons/art, `unins000.*`
- NOT removed: `LIBPC_Common\` — the game loads `..\LIBPC_Common\Shaders\*.vhl`
  at startup (found the hard way), so it stays at the top level.

## Remaster checklist (researched, ticked)

Sources: the PCGamingWiki **Ratatouille** page (video / input / audio tables and
"Issues fixed", read Dec 2026), its linked WSGF widescreen entry, the
open-source community launcher **RatataR** (`0x5abe/RatataR` - README and config
key list read for comparison only; no third-party code or binaries are used or
shipped here), and the usual Aspyr-style remaster bar (4K / ultrawide, uncapped
frame rate, HD textures, UI scaling, controller support, modern-OS fixes,
cutscene preservation, toggles for the purist).

Legend: `[x]` done and confirmed in game, `[~]` implemented / partly done but
not yet confirmed in game, `[ ]` not done, `[!]` blocked by missing data.

### Display, aspect ratio, UI

- [x] Custom resolution + borderless / windowed / exclusive modes; 3440×1440
      borderless with exact 3440×1440 window (top-strip and 3445-px height
      bugs fixed).
- [x] 4K UHD (3840×2160) support: dedicated launcher preset `3840 × 2160 (4K)`
      plus desktop auto. Validated in a clean suite with hook v0.9: `done: 34
      ok, 0 failed`, `d3d9 device: 3840x2160 fmt=21 windowed=1`, back-buffer
      dump 3840×2160 at FOV 100, 16:9 framing normal (Pixar intro matte matches
      the 3440×1440 reference). Boot/first-frame validated in a clean suite,
      not a full playthrough on a 4K panel; the 3440×1440 live suite remains
      the primary in-game test config. Explicit preset also avoids
      Windows display scaling shrinking `Desktop (auto)` below native 4K.
- [x] Hor+ FOV for 21:9 (`fov=112`; 95 original, 100 = 16:9, climbing and
      running/sliding constants scale with it).
- [ ] HUD / minimap / radar layout for 21:9 - the original stretches HUD
      elements with the aspect ratio (PCGW + WSGF); needs UI layout patches.
- [ ] Text size at 1440p+ (`text_scale`) — **attempted, retired.** The v0.6
      hook scaled glyph geometry in the draw path and the result of only one
      measure function (`0x5cdc00`). The menus use fixed 1× layout boxes and
      widget coordinates (centred labels are positioned without that measure),
      so at `text_scale=2.0` on 3440×1440 headings clipped ("PROFILES",
      "LOAD"), banner text and left-aligned labels ran off to the right, and
      centred text drifted right inside its box. Launcher **v0.6b** removes
      the checkbox, ignores the ini key and forces `text_scale=1.00`; the hook
      then leaves the text path untouched (`effective 1.00 = original text
      size`). Original 1× layout is back; a real large-text mode would need to
      reflow/scale the UI widget rectangles as well, not just glyphs. HUD /
      minimap / radar layout and bitmap UI are not scaled.
- [~] Cursor auto-hide (hook v0.12, 1.3 development): `cursor_autohide=1`
      NOPs the `WM_SETCURSOR` test/branch at `0x254711` (`cursor.auto_hide`,
      9 bytes), applied on both verified builds and covered by the matrix;
      cursor clipping *is* fixed too. Not yet confirmed by eye in menus and
      gameplay.
- [x] HD runtime 2D/UI bitmaps — **live with hook v0.9 (dialog-gated).**
      `_hd_2d\` (6 DDS: legal splash 2048², both RAT_LOGO plates 1024², gold
      menu frame 512², chef hat 128², loading painting 2048²). v0.7/v0.8
      hash-only substitution broke the saved-games box and leaked logos; v0.9
      only binds each HD bitmap on the screen that owns it (see "2D / UI
      bitmap override"). Verified at 3440×1440 in `_extras\_test2d`; menu
      pointer is the golden leaf, Checking box is the original red box.
      Remaining 2D gaps: engine bitmap font (text), PRESS START/menu labels,
      HUD counter, radar icon, tutorial bubble, named interface sprites.
- [ ] HDR output - the game is D3D9; only possible driver-side (ReShade
      auto-HDR / RTX HDR), not built.

### Frame rate & performance

- [x] Internal frame cap removed + own D3D9 EndScene limiter (165 = monitor
      Hz); measured 164-165 fps in the log.
- [x] 1 ms timer resolution around the main loop (`timeBeginPeriod(1)`).
- [x] High-fps safety - PCGW reports the Desserted Kitchen shrimp softlock
      above 180 fps; the default 165 cap stays below it (60/120/165/240 chips,
      240 is at the user's own risk). The speedrun community guide is stricter:
      safe ≤160 fps and the "plate trick" fails at ≥140 fps — pick the 120
      chip if that matters (documented in Known gaps).
- [~] Frame pacing / vsync - our EndScene limiter (busy-wait, 165 fps) plus a
      VSync toggle in the launcher (`vsync`, default off): the hook writes
      `D3DPRESENT_INTERVAL_IMMEDIATE` (off) or `INTERVAL_ONE` (on) into the
      engine's `D3DPRESENT_PARAMETERS` in `CreateDevice` and `Reset`. Built and
      deployed; in-game check pending.
- [x] Anisotropic filtering - launcher toggle `aniso` (default on): the hook's
      `SetSamplerState` (device vtable[69]) raises `MAXANISOTROPY` to 16 and
      turns `LINEAR` min/mag/mip filters into `ANISOTROPIC`, so every texture
      the engine configures gets 16× AF. MSAA (up to 8×) stays in the game's
      own video options. A ReShade/SMAA preset is not built.
- [x] Far view distance, culling off, max LOD, no item freezing - all on by
      default (same set RatataR calls "improved view distance").
- [~] Lighting / shadow upgrades - only the shadow draw-order bugfix so far;
      more spotlight/lighting tweaks still to do.

### Textures, art, video

- [x] 4× HD world textures: 326 DDS with mip chains, DXT1/DXT5, launcher
      toggle, v4 cut-out fix confirmed in game — our pure-AI v4 pack in `_hd\`
      (the PS2 repaint hybrid was rolled back to this on 2026-12-26).
- [ ] HD UI icons (radar/HUD, chef-hat + hint icons, logo plates): the 2D
      override attempt (hook v0.7 + `_hd_2d\`) broke the live UI and was
      rolled back; all 2D bitmaps are original for now (see Known gaps).
- [x] Real cutscenes restored - all 26 movies in `Rat\VIDEOS\NTSC\*.BIK` are
      the genuine Bink files (the install only had 156-byte stubs).
- [x] HD cutscenes ("HD video") - our own `Rat\binkw32.dll` proxy (v0.10 in
      1.4; v0.7 in 1.2) wraps the original RAD decoder, asks the
      engine for a `scale=4` Bink surface and serves AI-upscaled frames
      (RealESRGAN General x4 v3, 2048 px wide, JPEG q92) from
      `_cutscenes\<CLIP>\`; audio, timing and native framing stay with the
      original decoder; bilinear fallback for any missing frame. v0.7 used a
      single GDI+ prefetch worker (4-frame ring; intro cutscenes confirmed in
      game by the user). v0.10 adds a raw-JPEG ring (one I/O thread reading up
      to 63 frames ahead), WIC decode (~5-7 ms/frame instead of 30-100+ ms for
      GDI+) on 3 prefetch workers sharing a 10-slot decoded ring (ahead 6),
      and an 800 ms open warm-up; this targets the stutter and black blink
      seen on the full play-through (harness: 5 full clips / 11,983 frames served from the ring, 0 sync, 0 miss, 0 slow, max serve 6.39 ms; live by-eye check
      pending on the staged `G:` build).
- [ ] PS2 HD repaint packs — **attempted, rolled back.** 261 of 326 textures
      were matched (pHash) to the hand-painted PS2 repaints from both community
      packs and packed into `_hd_ps2\` (35.75 MB, read back and verified,
      alpha repaired to the PC masks for 44 files with `ps2_alpha_repair.py`),
      then deployed into `_hd\`. In the live game trees/bushes still looked
      wrong (PS2 artwork/UV framing does not match the PC originals), so `_hd\`
      was restored to the pure-AI v4 pack on 2026-12-26. `_hd_ps2\` and the
      pre-fix backup remain for reference only; nothing loads them.
- [ ] Model / animation remaster - out of scope for now (texture + runtime
      patch remaster only).

### Input

- [x] XInput gamepad alongside keyboard + mouse (pad gate `0x6705F4` NOP'd,
      pad + KB action merge fixed; A mirrors Enter/left click on boot dialogs
      4 / 3 / 66).
- [x] Tutorial "Info" popup (`Valid button Continue`) accepts keyboard/mouse
      (dialog 46 gets a synthetic pad-A pulse from Enter / click).
- [ ] Gamepad remapping UI / custom controls - PCGW: custom bindings only via
      the legacy `overlay_win2k.exe`; the native XInput layout works.
- [ ] Rumble, disconnect screen, PlayStation button prompts - missing from
      the PC release; would be new code.
- [x] Invert vertical look only (`InvertYAxis` / `invert_y`).
- [x] Alt-tab keeps the game running in the background (`run_unfocused`,
      default on) - in-game alt-tab confirmed by the user.

### Stability & modern Windows

- [x] Disc-free launch (3 disc-check patches, media dir = game folder, no
      overwrite of the data dir).
- [x] Focus handoff launcher → game; wired + wireless DirectInput mouse and
      keyboard work; Windows key allowed in borderless.
- [x] "File corrupted" / "Profile creation failure" save fix.
- [x] "Fatal error - Can't create RenderTarget texture" on device loss fixed
      (D3D9 `Reset` vtable hook + releasing our default-pool temp surface);
      clean run confirmed by the user.
- [~] Alt-tab pause/freeze removed (see Input above; this build).
- [x] No 4 GB / LAA work needed so far - no memory-related crash observed.

### Audio

- [x] Original audio intact (`MUSIC\` complete; Music / Sound FX / Voices
      volume options exist).
- [x] Audio remaster (classical DSP, no AI): declip, DC removal, loudness
      normalisation + TPDF dither for all 288 clips (`_extras\audio_hq\`),
      applied in-game by the `hq_audio` hook (on by default, verified in game).
- [ ] Surround / higher-sample-rate audio - not possible from the 32 kHz /
      28 kHz ADPCM source (the PC release has no surround flag).

### Launcher, options, docs

- [x] Own launcher (GDI+, medallion, toggles, live log, `remymaster.ini`,
      auto-focus) with every INI key documented.
- [x] Gameplay / comfort toggles: autosave, no-bonks, popup menu, console,
      far view, fog, invert Y, cursor fix, alt-tab keep-alive, HD pack.
- [~] In-game FPS counter overlay (`fps_counter`, default on) - our own D3D9
      overlay drawn top-left just before EndScene: GDI-rasterised glyph atlas
      (`2048x32`, `A8R8G8B8` managed texture, white cell after the glyphs for
      the backdrop) + `DrawPrimitiveUP` quads, white text over a 60% black
      backdrop with dark drop shadow, refreshed twice a second. v0.12 scales
      text/backdrop/shadow with render height relative to 1080p (0.75x-2.4x).
      Every render / texture-stage / sampler / shader / FVF state is saved and
      restored, the draw is SEH-guarded and only happens while the render
      target is the back buffer. Validated in a windowless D3D9 harness and in
      first-frame dumps at 1080p, 1440p and 4K; in-motion confirmation by eye
      pending.
- [ ] RatataR extras not planned: speedrun mode, Discord Rich Presence,
      multiple instances, empty/banned save-name bypass.
- [x] Pristine original backup + SHA-256 manifest + per-release build
      archives under `backup\builds\`.
- [x] Gallery page (`docs/GALLERY.md`, 1.3 development, updated for 1.4) -
      launcher, chef's-seal art before/after and HD samples under
      `docs/gallery/`; the full local comparison sheets stay under
      `_source-art\extras\` and are not shipped. `docs/IDEAS.md` lists the
      clear, simple re-enhancements done in 1.4 and candidates for later.
- [x] `tools\make_release.ps1` (1.3 development, `-WithCutscenes` in 1.4) -
      build, optional matrix, stage, RAR5, archive test, SHA-256 manifest;
      optional Core + generated `_cutscenes\` frames staged from
      `-CutscenesSource`, logs skipped and forbidden-file scan kept.

## Known gaps / roadmap

- **Cutscene stutter / black blink (play-through finding 1): proxy v0.10 is
  staged on `G:` for by-eye confirmation (2026-12-31).** v0.10 reads up to 63
  raw JPEG frames ahead on an I/O thread and decodes them from memory with WIC
  on 3 workers (10-slot ring, ahead 6, 800 ms open warm-up); harness runs on
  the full clips show the render thread served from the ring with serves under
  8 ms (5 full clips / 11,983 frames: 100% ring, 0 sync, 0 miss, 0 slow, max serve 6.39 ms). The black frames were not in the JPGs, so this targets
  the playback stalls; in-game confirmation is still pending.
- **HD 2D/UI art — main screens are covered; small sprites are still original.**
  Hook v0.9 + `_hd_2d\` replace the legal notice plate, both title logos, the
  gold menu frame, the chef-hat icon and the loading-screen farmhouse painting,
  gated by the active menu dialog (see "2D / UI bitmap override"). Still drawn
  with the original low-res art: PRESS START captions, the HUD "0/35" counter,
  radar/rat HUD icon, the tutorial hint bubble and the named interface sprites
  (`SPLASH*`, `INT_LIFE*`, `INT_REMY`, `INT_GOLD_*`, `INT_COLLECT`…). Those go
  through the engine's 3D-sprite paths, not the six 2D bitmaps above; the 2,020
  extracted DPC bitmaps (all upscaled in `upscaled\` / `upscaled\text\`) remain
  available, and the 3D dining-room backdrop behind the menu is part of the 3D
  world textures, already in `_hd\`.
- **Text - HD Path A is active since 1.4; visual acceptance is still by eye.**
  The two bitmap-font pages (hashes `276e45a35bc0ecea`, `5c33c32cec50b832`) are
  uncompressed 1024x1024 A8R8G8B8 `_hd\` overrides with 11 mip levels; the
  hook asks D3DX for the full chain (the engine asks for one level) and forces
  trilinear/anisotropic sampling on the font stage. `276e...` is RGB=white +
  coverage alpha; `5c33...` keeps the real artwork RGB so the dark arrow-key
  icons are visible inside the white keycaps (v0.14 fix), and
  `5c33c32cec50b832.pad.dds` supplies A/B/X/Y badges when a pad is connected at
  font-page load. Layout, glyph positions and `text_scale=1.00` are unchanged.
  Log proof: `ok font.hd ... 1024x1024 fmt=21 levels=11` and `ok font.sampler
  stage 0 -> trilinear + anisotropic`. At 1080p the static before/after
  difference is subtle; check 1440p+, motion and the live minigame by eye.
- **Done in 1.3/1.4:** cursor auto-hide (`cursor_autohide`, site
  `cursor.auto_hide` at `0x254711`), FPS-counter scaling + dark backdrop,
  launcher quality presets, profile reset, the display-scaling warning,
  `docs\GALLERY.md`, `docs\IDEAS.md`, HD text Path A and the sampler mip-filter
  fix. Still unconfirmed **by eye**: cursor auto-hide in menus/gameplay, the FPS
  counter in motion, VSync on a VRR display, the scaling warning on real HiDPI
  hardware and HD text at 1440p+.
- **Still open elsewhere:** HUD / minimap / radar layout for 21:9 (the original
  stretches them with the aspect), a real HD/large-text mode that also reflows
  menu boxes (`text_scale` retired), a full human play-through of both verified
  builds, more spotlight/lighting tweaks beyond the shadow draw-order bugfix,
  ReShade/SMAA preset not built, gamepad remapping UI / rumble / PlayStation
  prompts, HDR (D3D9, driver-side only), surround / higher-rate audio (source is
  32/28 kHz ADPCM), model/animation remaster (out of scope), a real scripted
  full play-through test (the matrix covers boot + first frame;
  `tools\probe_flow.ps1` is still a developer probe), and localisation testing.
- **Text size:** original 1× is the only supported size in launcher v0.6b and
  later (v0.9 included; `text_scale=1.00`). Do not set `text_scale` above 1.0 by hand: the hook
  will scale glyphs again and the fixed menus will clip and drift right.
- **2D override rollback:** delete `_hd_2d\` or untick HD texture pack and
  relaunch; hook v0.9 then binds originals everywhere. Do not redeploy the
  archived v0.7/v0.8 DLLs — they lack the dialog gate.
- **Version support (updated in 1.3 development):** two verified builds,
  both `overlay.exe` 4,339,232 bytes - the common **2007 PC no-CD variant**
  (`93B29AC6…D943A47`, 50/50 sites; called "retail" in 1.1) and the
  **2007 PC original disc** executable (`62488A01…37CA73`, 49/50 sites, its
  `disc.bypass3` is already patched). Both pass the stability matrix 4/4
  (1080p, 1440p, 3440×1440, 4K; 35 ok, 0 failed). Other layouts run vanilla
  safe mode by default or can try the opt-in Compatibility mode (signature
  relocation, ambiguous sites skipped). Real foreign builds (localisations,
  recompiles, demos) are still needed to move any other hash from
  "experimental" to "verified" - see `docs/TESTED-BUILDS.md` and
  `docs/LOCALISATION.md`.

## Input and saves (latest fixes)

- **Gamepad A: confirm at startup, jump in game.** The hook mirrors XInput A
  to a real Enter keystroke (scan code `0x1C` through `SendInput` plus
  `DIK_RETURN` in the DirectInput buffer) and a short left click only while a
  boot-only dialog is active: the startup title plate `PRESSSTART` ("Press the
  MOUSE button to begin" / "Press the ENTER key to begin"), the legal notice
  and the splash card. It watches the menu manager's active dialog index
  (`[0x7caf54]+0x1418`: 4 = PRESSSTART, 3 = LEGALTEXT, 66 = SPLASHSCREEN), so
  the mirror switches off the moment the game leaves those screens; a
  synthetic Enter is also released if the dialog changes or focus is lost.
  Every other screen uses the game's native pad mapping: A = menu valid in
  menus, A = jump in gameplay, START = pause (A never opens the pause menu).
  Keyboard Enter and mouse clicks keep working untouched.
- **Tutorial "Info" popup (`Valid button Continue`) no longer traps keyboard/mouse
  players.** The in-game tutorial popup is the `TUTORIAL` dialog (dialog index
  46; title "Info", body "Move the camera with the camera buttons.", help
  `STR_VALID`). Its only button is the generic `VALID` action, and
  `Rat\Input\input.PC` maps `MENU_VALID` to pad A with no keyboard key
  (`InputDefAdd MENU_VALID A NULL`), so Enter/Space/clicks did nothing and only
  a controller could dismiss it. While dialog 46 is active and the game is in
  the foreground, the hook now turns a fresh Enter (main or numpad), Space or
  left mouse click into a short synthetic XInput A pulse (130 ms; if no
  controller is attached it presents a virtual connected-pad frame for the
  pulse). The game consumes it through its own pad path exactly like a pad A
  press. The pulse ends the moment the dialog changes, so A cannot leak into
  gameplay as a jump. Every other dialog and normal gameplay input is unchanged.
- **"Fatal error — Can't create RenderTarget texture" on device loss fixed.**
  The engine's own renderer re-init (`Renderer_Z::Init` → full-screen
  A16B16G16R16F render targets, format `0x71`) calls `CreateTexture` and dies
  with that message when the D3D9 device is lost (focus switch after
  alt-tab/Win key, display sleep, UAC, driver reset). The hook's edge-strip
  helper kept a `D3DPOOL_DEFAULT` render target alive for the whole session;
  D3D9 refuses `Reset` while any default-pool resource is outstanding, so the
  game's own recovery Reset failed and the retry then hit the fatal error. The
  hook now releases its surface before every `IDirect3DDevice9::Reset` (vtable
  slot 16, hooked alongside EndScene) and whenever the game creates a new
  device, skips the edge-strip work while `TestCooperativeLevel` is not `S_OK`
  / `EndScene` returns `D3DERR_DEVICELOST`, and logs `d3d9 reset ... -> hr=...`
  so the recovery can be confirmed in `remymaster.log`. A normal launch is
  unchanged.
- **"File corrupted" / "Profile creation failure" fixed.** The game opens the
  relative file `thumb.png` from `Rat\` (its working directory) when creating a
  profile, stores its size in the save header and embeds it as the save
  thumbnail; without it new saves were written header-only (8,232 bytes) and
  rejected on load. The original 39,591-byte `Rat\thumb.png` is restored
  (SHA-256 `1249022505DF8AF755AC3A50912EE17CE68CB05CCE328C94B565C8F7AB07F0F9`)
  and must stay in `Rat\`. Saves made before the fix were quarantined, not deleted.
- **Diagnostics.** Setting the environment variable `REMYMASTER_BBDUMP` to a
  folder makes the hook write the next D3D9 back buffer to `shot_NNN.bmp` when
  a file named `trigger` appears in that folder (used to test with the monitor
  off). `REMYMASTER_PAD_SIM=1` pulses a virtual pad A for automated tests.
  Neither is needed for normal play. (`REMYMASTER_TEST_TITLE_A`,
  `REMYMASTER_2DDUMP` and `REMYMASTER_HD2D` existed only in the experimental
  v0.7/v0.8 2D hooks; the gated v0.9+ hook does not read them.)

## Build

`build.bat` (MSVC 2022 x86, `/MT`, C++17, no external libraries). Three
targets: launcher `RemyMaster.exe`, hook `remymaster.dll`, Doctor
`RemyMaster-Doctor.exe` (header-only `src/common/rm_common.h` +
`sites_table.h` shared by all three). Outputs go to `%TEMP%\RemyMasterBuild`
(obj/exe/dll) and are copied to `build\`. Redeploy to a suite = copy
`RemyMaster.exe`, `remymaster.dll`, `RemyMaster-Doctor.exe` (and
`remymaster.ini` if changed); the developer's live `G:\Games\Ratatouille` is
not touched by the 1.1-1.3 tests (use an isolated copy). Regenerate the
signature table after changing hook patch sites: `python tools\gen_sites.py`
(needs Capstone + the verified reference exe; writes
`src\common\sites_table.h`; if the default output is not writable in your
environment, pass `--out <path>` and copy the result).

**Release packaging (1.3):**
`powershell -NoProfile -ExecutionPolicy Bypass -File tools\make_release.ps1 -Version 1.3`
runs `build.bat`, stages the Core package in
`E:\RemyMaster-release\stage-1.3\RemyMaster-1.3`, refuses forbidden files
(`overlay*.exe`, `*.bik`, logs, diagnostics, bmp/tmp/bak), writes
`MANIFEST-<ver>.txt`, creates `RemyMaster-<ver>-Core.rar` with WinRAR
`a -r -m5 -md32m`, tests it with `rar t`, writes `SHA256SUMS-<ver>.txt` and
removes the stage unless `-KeepStage` is given. The stage is the 1.2 list
plus a `docs\` mirror (manual, tested builds, gallery, cutscene supply,
localisation, launcher and logo images) so the `docs/...` links work in the
extracted package: 649 files, 8 folders, 418.6 MB; test archive 119,114,303
bytes. Flags: `-SkipBuild`,
`-SkipRar` (stage + manifest only), `-KeepStage`, `-AllowDirty` (local test
without a clean git tree), `-RunMatrix` (4-profile matrix first), `-OutRoot`,
`-GameSource`. It refuses to run while `overlay.exe` is active and checks
that the Bink DLL in the game folder is the RemyMaster proxy (markers
`remymaster-bink.ini` and `remy bink proxy`) before copying it to
`_bink_proxy\`. The 7.6 GB cutscene volumes are **not** built by this script.
The HD pack
(`_hd\`) is generated, not
compiled: `python tools\ai_pack.py` builds the pure-AI v4 pack from
`_source-art\upscaled\`, and `ps2_pack.py` / `ps2_matches_csv.py` rebuild
the hand-painted PS2 hybrid from the two community packs (offline build
tools; the community packs themselves are not shipped in the suite). Tool
sources are archived in `backup\builds\<date>_<name>\` together with the
binaries they produced (`2026-12-26_v10_release\` etc.). The cutscene proxy
(v0.10) is built from `src\binkw32\remy_binkw32_v10.cpp` with
`src\binkw32\build_binkproxy_v10.bat` -> `build\binkw32.dll` (MSVC x86, WIC
JPEG decode via `windowscodecs.lib`, GDI+ fallback); the v0.7-v0.9 sources and
build bats stay in `src\binkw32\` for history; the audio remaster scripts
live in `tools\audio\`.

## Files

```
ratatouille-remaster/                 (GitHub repository - our code, tools, docs and AI packs)
  README.md                 landing page (also packaging\README.md)
  CHANGELOG.md              1.3 (development) + 1.2 + 1.1 + 1.0 summaries
  ROADMAP.md                what is done in 1.3 and what still blocks its release
  LICENSE                   MIT for code; fan-asset note for generated packs
  docs/MANUAL.md            this manual
  docs/TESTED-BUILDS.md     verified/tested overlay.exe builds + reporting guide
  docs/GALLERY.md           pictures: launcher, before/after art, HD samples
  docs/CUTSCENE-SUPPLY.md   supplying original .bik movies from your own copy
  docs/LOCALISATION.md      non-English copies: what is known / untested
  docs/gallery/             gallery images (generated derivatives, not MIT)
  remymaster.ini            developer's tuned config (3440x1440, fov 112, fps_limit 165);
                            release defaults live in packaging\remymaster.ini
                            packaging\remymaster.ini is the public default shipped in Core
                            (desktop resolution width=0/height=0, fov 100, fps_limit 165)
  remymaster-bink.ini       HD cutscene proxy settings
  build.bat                 compiler driver (x86): launcher + hook DLL + Doctor -> build\
  src/launcher/main.cpp     RemyMaster.exe: settings GUI + injector + build verdict/report
  src/hook/hook.cpp         remymaster.dll: build check, patches, D3D9 limiter, texture/2D override
  src/common/rm_common.h    shared SHA-256 / PE / build table / signatures / IAT helpers
  src/common/sites_table.h  generated 50-site masked signature table (49 in 1.2)
  src/doctor/main.cpp       RemyMaster-Doctor.exe: build + installation report
  src/binkw32/              HD cutscene proxy source (remy_binkw32_v10.cpp + build_binkproxy_v10.bat; v07/v08/v09 history)
  tools/                    recon + signature verification + backup manifest tool + launcher test
    gen_sites.py            generates src/common/sites_table.h from hook.cpp + verified exe
    stability_matrix.ps1    isolated 1080p/1440p/3440x1440/4K boot + back-buffer matrix
    check_build_report.py   summarizes RemyMaster-diagnostics.txt + remymaster.log files
    make_release.ps1        build + stage Core + RAR + test + SHA-256 manifest
    probe_flow.ps1          dev probe: launch, scripted SendInput scancodes, frame captures
    make_bb_sheet.py        contact sheet from probe frames
    make_sheet.ps1          labelled contact sheet from arbitrary frames
    ddstool.py              own DDS reader/writer (DXT1/3/5 + A8R8G8B8, mips)
    dxtenc.py               own DXT1/DXT5 block compressor (numpy)
    upscale_tex.py          4x Lanczos HD texture pack builder (alpha bleed + unsharp)
    ai_pack.py              pure-AI v4 pack builder (alpha cut-out fix, verify on read-back)
    ps2_pack.py             PS2 repaint hybrid pack builder (match report -> DDS)
    ps2_alpha_repair.py     rebuilds PS2 alpha from the PC original mask (44 files)
    ps2_matches_csv.py      writes extras\ps2_matches.csv from the match cache
    cutscene_pipeline.py    BIK -> frames -> AI upscale -> JPEG pipeline
    verify_cutscenes.py     checks every clip's JPG count against its BIK header
    audio/                  audio_remaster.py, build_audio_dat.py + ADPCM decoders
  packaging/                player package files: INSTALL.txt/.md, README, MANUAL,
                            default remymaster.ini, install.bat, cutscenes.bat, uninstall.bat
  assets/remymaster-art.png original 256x256 Remy art (1024x1024 HD in remymaster-art-hd.png)
  _hd\                      HD 3D texture pack (326 DDS, pure-AI v4, 41.8 MB)
  _hd_2d\                   HD 2D/UI pack (6 DDS, dialog-gated, 43.1 MB)
  build/                    1.4: RemyMaster.exe (v1.0), remymaster.dll (v0.14), RemyMaster-Doctor.exe (v1.4)
                            public 1.2 package: v0.8 / v0.11 / v1.2

Developer-only folders (kept locally, excluded by .gitignore):
  backup/Ratatouille-original/   pristine original game (477 files) + manifest
  backup/builds/                 archived tool sources + binaries per change
  assets/texdump/                harvested original source textures (326 DDS, 2.5 MB)
  _source-art/                   source art pack, upscaled PNGs, comparison sheets
  _extras/                       audio_hq, baseline packs, PS2 packs, test suites, docs
  _cutscenes/                    38,197 HD cutscene JPG (7.6 GB) - shipped as Release volumes
  _hd_ps2/                       parked PS2 repaint experiment (261 DDS, not loaded)
```


### Audio remaster (classical DSP, no AI)

The game ships its 18 music tracks as 4-bit IMA-ADPCM (32 kHz stereo, `MUSIC\*.AIF`)
and its 270 dialogue lines as 4-bit IMA-ADPCM (28 kHz mono, `MUSIC\DIALOG\01.SDX`). A
remaster pass (`_extras\audio_hq\`, 288 WAVs) decodes every clip and finishes it with
traditional DSP only: hard-clip repair (the game had a few clipped samples),
DC-offset removal, per-clip peak/loudness normalization to 0.98, and TPDF dither.
A matching in-game hook (`hq_audio`, on by default) intercepts the engine's own
ADPCM decoder output through the codec data table (RVA 0x331FF4/0x331FF8) and
applies the same per-clip gain/offset to the freshly-decoded PCM, so the fixes
are heard in-game - with a safe fallback to the original audio if the pack or
lookup file is missing.

---

**Status notes:**
- In-game audio remaster: **enabled & verified** (log: `ok audio.hq codec hook installed`); scope = declip + DC removal + loudness normalisation on the 32 kHz/28 kHz ADPCM source (sample-rate/lossless upgrade is out of reach of this source). Off with `hq_audio=0`.
- `run_unfocused` alt-tab fix: user-verified working.
- Gamepad right-stick camera: v0.14 fixes the reversed horizontal turn (`pad_cam_invert_x=1`) and applies the `pad_cam_speed` multiply at the camera-action level (full tilt ~3x stock at 3.0). Verified with a test-only stick simulator (`pad.cam ... src=5 pad=0.488 -> 1.465`); real-stick feel is still to confirm by hand.
- Advanced settings (`vsync`, `aniso`, `fps_counter`): implemented and deployed. Hook v0.12 added resolution-relative sizing and a 60% black backdrop to the FPS counter; first-frame dumps at 1080p, 1440p and 4K show it correctly, but **legibility in motion and the VSync toggle are still unconfirmed by eye**. Hook v0.13 fixed the invalid `MIPFILTER=ANISOTROPIC` call (mip chains now survive) and added HD text Path A; hook v0.14 fixed the blank arrow key icons, added the gamepad A/B/X/Y prompt variant and corrected/re-scaled the pad camera; `aniso` itself still defaults on.
- Cursor auto-hide (`cursor_autohide`, hook v0.12, 1.3 development, carried into 1.4): patch applies on both verified builds (`ok cursor.auto_hide rva 0x254711 (9 bytes)`, matrix 4/4 each); **menu/gameplay behaviour with the hidden OS cursor is not yet confirmed by eye**.
- Launcher v1.0 (1.4; same UI as v0.9): presets, Reset profile and the display-scaling warning were checked with windowless UI dumps at 100% and simulated 150% scaling; the stability matrix launches through the launcher and clicks Play at `(154, 677)` at all four profiles.
- Cutscene HD proxy: v0.7 (1.2) was confirmed in game by the user after the 5 intro logos and `01INT` ("literally so good"); the later full play-through showed stutter and black flashes because the single GDI+ worker could not keep up (33-35 ms/frame, many sync decodes on the render thread). **v0.10 (1.4, 2026-12-31)** adds a raw-JPEG prefetch ring (I/O thread reading up to 63 frames ahead), WIC decode (~5-7 ms/frame) on 3 workers with a 10-slot ring / ahead 6, and an 800 ms open warm-up. Harness on the real frames: 5 full clips (11,983 frames: 01INT, 02RIVER, 13STORY, 03SEWER, VIDEO021) each served 100% from the ring with 0 sync, 0 miss, 0 serve over 8 ms, max serve 6.39 ms, 33.35-33.46 ms/frame. Staged in live `G:` on 2026-12-31 for the owner's by-eye check; not pushed until then. Full 26-clip AI batch finished 2026-12-26 18:27 — 38,197 of 38,197 frames on disk (7.11 GB), every clip matches its BIK frame count (`tools\verify_cutscenes.py`, `_cutscenes\_pipeline.log` ends `=== pipeline done ok=True`).
- Text scale: the experimental 2× mode is **retired**; launcher v0.6b+ always writes `text_scale=1.00` (and v0.9 **Reset profile** restores 1.00 too). Keep it at 1.00 — values above 1 scale glyphs without reflowing the fixed menu boxes and menus clip. Text stays the original bitmap font at 1× layout; the HD/crisp improvement since 1.4 is **Path A**: uncompressed A8R8G8B8 font atlases with an 11-level mip chain and forced trilinear/anisotropic sampling on the font stage (see "HD text - Path A").
- HD texture pack live = **pure-AI v4, 326 DDS** (`_hd\`, identical to `_extras\hd_v4_ai_baseline\`, SHA-256 verified 326/326). Trees/bushes look right again with it (user-confirmed after the rollback).
- PS2 repaint pass (261 DDS): **rolled back, not live.** With the PS2 art the user still saw broken trees/bushes; the 44-file PC-alpha repair (`ps2_alpha_repair.py`) did not fix the look. Pure-AI pack restored in `_hd\`; the PS2 DDS stay in `_hd_ps2\` (not loaded) and `_extras\ps2_hd_packs\ps2_hd_pre_alpha_fix\` (pre-repair), report in `_hd_ps2\_ps2_alpha_fix_report.csv`.
- 2D/UI bitmap override (hook v0.9+ + `_hd_2d\`, 6 HD bitmaps): **fixed and live** with dialog gating (see "2D / UI bitmap override" above). The 2.3 rollout with v0.7/v0.8 was rolled back because hash-only substitution leaked HD bitmaps into unrelated screens (legal plate in the "Checking for Ratatouille saved games" box, title logos in other UI); v0.9 gates each substitution to the dialog that owns it, and the 1.2/1.3 hook keeps that logic unchanged. If anything looks off, delete `_hd_2d\` or untick HD texture pack.
