# Tested builds - `Rat\overlay.exe`

**Two 2007 PC executables are fully verified in 1.2 — not every copy of the game.**
Every executable is fingerprinted and checked before anything is written;
untested ones fall back to running vanilla instead of being patched "blind".
That fallback makes it *safe* to try on other copies - it is not a promise
that the remaster works on all of them.

**1.4 (tagged in the repository; public package not uploaded yet)** keeps the
same two verified builds and adds one patch site (`cursor.auto_hide`, RVA
`0x254711`), so the site count is **50** and a healthy launch logs
`done: 35 ok, 0 failed`. Hook v0.13 added HD text Path A (uncompressed
A8R8G8B8 font atlases with an 11-level mip chain, forced trilinear font
sampler) and fixed the sampler `MIPFILTER` mapping. Hook v0.14 corrects the
coloured key-icon page, adds a gamepad A/B/X/Y prompt variant loaded when a
pad is connected at font-page load, and fixes the gamepad right-stick camera
(horizontal direction + speed); the site count is unchanged. Cutscene proxy
v0.10 adds the raw-JPEG prefetch ring + WIC decode (harness evidence below).
Both builds passed the 4-profile stability matrix 4/4 on 2026-12-31
(launcher v1.0 + hook v0.14, with the Doctor v1.5 binary of that moment; the
current launcher/Doctor were rebuilt only to change the version text to 1.4
and the hook binary is unchanged). Doctor reports 50/50 and 49/50 (Doctor
site table unchanged) and the rebuilt Doctor prints `RemyMaster-Doctor.exe
v1.4`. A full play-through is still outstanding for both builds (the matrix
covers boot, patch log, D3D9 device and first rendered frame at four
resolutions).

> **What changed from 1.1.** 1.1 called the hash `93B29AC6...` "Retail 2007 PC"
> and the sites "retail layout". It is actually a common pre-patched **no-CD**
> executable (it carries a `TNT Forever!` header marker and modified disc-check
> code). 1.2 names it **"2007 PC no-CD variant"**, adds the unmodified disc
> executable (`62488A01...`) as a second verified build **"2007 PC original
> disc"**, and replaces "retail" with "verified" in the status and diagnostic
> strings. The optional mapping table `kRmKnownBuilds` lives in
> `src/common/rm_common.h`.

## Verdicts

Counts below are for 1.4/1.3 development (50 sites). 1.2 used the same rules with
49 sites and `34 ok`; historical 1.2 numbers are kept in the tables.

| Verdict | How it is decided | What the hook does | Launcher status card (v1.0/v0.9; v0.8 in 1.2) |
|---|---|---|---|
| **Verified build** | File size + SHA-256 matches an entry in `kRmKnownBuilds` (`src/common/rm_common.h`) | All patch sites at their verified RVAs; normal mode. A site whose bytes already equal the target is accepted as `already applied (no change needed)` | green `Build verified: 2007 PC no-CD variant (50/50 sites)` or green `Build verified: 2007 PC original disc (49/50 sites)`; 1.2 showed 49/49 and 48/49 |
| **Same patch-site layout** | File hash is unknown, but all 50 site signatures match at the verified RVAs in memory | Normal mode, identical patch addresses (log: `same patch-site layout as the verified builds -> normal mode`) | amber `Build: verified layout, untested file hash` |
| **Unknown layout** | Fewer than 50 signatures match at the verified RVAs | **Vanilla safe mode** by default: no byte is written, game starts unpatched. With `compat_mode=1` (launcher checkbox / ini / `REMYMASTER_COMPAT=1`): each missing site is relocated by its unique masked signature; non-unique or missing sites are skipped and logged | red `Build: unknown layout (N/50) - vanilla safe mode` (N/49 in 1.2) |

No unknown build is ever patched "blind": a site is only written after its
signature matched exactly once, and known-fragile support hooks (fixed
absolute addresses) stay skipped in compatibility mode. Unexpected bytes are
still refused (`FAIL`), including on a verified build.

## Table of tested builds

| Build | `overlay.exe` size | SHA-256 | Sites at expected RVAs | Result | Evidence |
|---|---|---|---|---|---|
| **2007 PC executable, no-CD variant** (called "Retail 2007 PC" in 1.1) | 4,339,232 B | `93B29AC6DF5F12A1C2AF894CB2B44FE037D39E26C7FA08A50137410D4D943A47` | **50/50** (49/49 in 1.2) | **Verified - full remaster.** Stability matrix 4/4 profiles PASS in 1.4 (`35 ok, 0 failed`, READY, D3D9 device + back-buffer dump match); Doctor v1.4: `VERIFIED BUILD - 2007 PC no-CD variant` (50/50); HD text Path A active (`font.hd ... 1024x1024 fmt=21 levels=11`). Full play-through not yet done | `tools\stability_matrix.ps1` (launcher v1.0 + hook v0.14), 2026-12-31: 1920x1080, 2560x1440, 3440x1440 (FOV 112), 3840x2160; same 4/4 with 35 ok in 1.3 (2026-12-29, hook v0.12), 34 ok in 1.2 (2026-12-28) |
| **2007 PC original disc executable** (unmodified; asks for the game disc in vanilla) | 4,339,232 B | `62488A0178BE255BB15E37D2D88C90746B0F6602DDCCD3340575E0728437CA73` | **49/50** (48/49 in 1.2) | **Verified - full remaster.** Stability matrix 4/4 profiles PASS in 1.4 (`35 ok, 0 failed`, READY, device + dump match). `disc.bypass3` is already patched in this file (`EB 7D ...` at RVA `0x255015`), logged as `already applied (no change needed)`; the other 34 sites are written normally (33 in 1.2). Doctor v1.4: `VERIFIED BUILD - 2007 PC original disc` (49/50). Full play-through not yet done | `tools\stability_matrix.ps1` (launcher v1.0 + hook v0.14), 2026-12-31: same four profiles on the isolated suite with `Rat\overlay.exe` swapped to the unmodified disc backup; `cursor.auto_hide` is applied (`ok cursor.auto_hide rva 0x254711 (9 bytes)`); 50 bytes differ from the no-CD file, all around the disc check / header |
| File with the same 50-site layout but a different hash | any | any hash not listed | 50/50 | Normal mode by design; **not yet seen on a real file** - send a report to get it listed | layout rule only |
| Synthetic relocation test build (`overlay_cave`, made only by dev test scripts) | 4,345,856 B | `870a770ff171449fb94cbd7f47318a9662d17d22a6bcec3d26b8466267b31d65` | 45/49 (historical, 49-site table) | **Safe mode:** `done: 0 ok, 0 failed`, READY, game runs vanilla. **Compatibility mode:** 3 sites relocated by signature, 1 skipped (no unique signature), `done: 33 ok, 0 failed`, READY, D3D9 device 1920x1080 | dev-only test with hook v0.10, 2026-12-28 (not in the repo; relocation logic unchanged through v0.12, but not re-run on the 50-site table) |
| Any other localized / recompiled / demo build | ? | ? | ? | Vanilla safe mode by default; Compatibility mode is experimental and not guaranteed to work. See `docs\LOCALISATION.md` | **needed: community reports** |

### How the original disc executable was verified

The backup copy of the unmodified disc executable (`62488A01...`) is the same
4,339,232-byte file as the no-CD one except for 50 bytes: the no-CD file has a
`TNT Forever!` header marker and modified disc-check code, while the original
has the real disc-check code plus a different branch at `disc.bypass3`
(`7D` conditional branch instead of the patched `EB` jump in the no-CD file).

- **Under 1.1** the file was classified as unknown (48/49 sites). Vanilla safe
  mode wrote nothing (`done: 0 ok, 0 failed`, `READY`) and the game showed
  *"Please insert the Disney/Pixar Ratatouille Game Disc."*; Compatibility mode
  booted and rendered at 1080p with `done: 32 ok, 1 failed` because the
  `disc.bypass3` signature starts with the already-patched `EB` byte.
- **Under 1.2** the file became a verified build (`kRmKnownBuilds`, id
  `pc-2007-disc`). The hook recognises that the target bytes of `disc.bypass3`
  are already present at RVA `0x255015` and accepts the site without writing
  anything; every other site is applied normally (34 sites in 1.2).
- **Under 1.3 development** the same rule applies with the added
  `cursor.auto_hide` site. Doctor v1.3 on this file:
  ```
  sites: 49/50 match the verified layout at the expected RVAs
  VERDICT: VERIFIED BUILD - 2007 PC original disc
  patch sites: 49/50 match the verified RVA, 0/50 have a unique signature somewhere
  sites that do NOT match the verified RVA:
    disc.bypass3               verified rva 0x255015 -> signature hits: 0
      bytes at verified rva: EB 7D 8B C6 8D 50 01 8D 64 24 00 8A 08 83 C0 01 
  ```
  (`--verbose` adds the bytes line; the report also lists the two verified
  builds with their hashes.)
- **Isolated stability matrix, 2026-12-29 (hook v0.12 + launcher v0.9, game
  copy on `E:`):**
  ```
  Profile    Status Ok Failed Ready Device    Dump
  1080p-16x9 PASS   35      0  True 1920x1080 1920x1080
  1440p-16x9 PASS   35      0  True 2560x1440 2560x1440
  1440p-21x9 PASS   35      0  True 3440x1440 3440x1440
  2160p-4k   PASS   35      0  True 3840x2160 3840x2160
  ```
  Key log lines (4K run):
  ```
  RemyMaster hook v0.12 starting
  build: 2007 PC original disc (sha256 62488a0178be255bb15e37d2d88c90746b0f6602ddccd3340575e0728437ca73, 4339232 bytes)
  ok    disc.bypass3             rva 0x255015 already applied (no change needed)
  ok    cursor.auto_hide         rva 0x254711 (9 bytes)
  done: 35 ok, 0 failed
  READY
  info  d3d9 device: 3840x2160 fmt=21 windowed=1 ...
  ```
  The same matrix passed 4/4 on the no-CD executable (`93B29AC6...`, 50/50,
  `done: 35 ok, 0 failed`). The matrix checks boot, patch log, D3D9 device size
  and a first rendered frame; it is not a full play-through.
- **1.4 matrix (2026-12-31, launcher v1.0 + final hook v0.14
  build, isolated suite on `E:`):** the no-CD build (`93b29ac6...`, 50/50) and the original disc
  build (`62488a01...`, 49/50, suite `Rat\overlay.exe` swapped to the
  unmodified backup) each pass all four profiles with `35 ok, 0 failed`, READY,
  D3D9 device and dump sizes matching (see `CHANGELOG.md`). Doctor on the
  same files (v1.5 binary at the time; its logic is unchanged in the rebuilt
  v1.4 binary): 50/50 and 49/50, only `disc.bypass3` differs; those reports
  name `RemyMaster-Doctor.exe v1.5`. The rebuilt v1.4 Doctor was re-run on the
  live `G:` copy and printed `RemyMaster-Doctor.exe v1.4`,
  `VERDICT: VERIFIED BUILD - 2007 PC no-CD variant` (50/50). HD text Path A
  loaded both font pages as 1024x1024 `fmt=21` with `levels=11` in the no-CD
  isolated run; the hook v0.14 font probe additionally loaded the gamepad
  prompt variant with a pad connected (`[font page pad]`) and the normal arrow
  page (`[font page]`) when the pad file was renamed away, both `levels=11`.
- **1.2 matrix on the same original disc file (2026-12-28, hook v0.11 +
  launcher v0.8):** also 4/4 PASS with `34 ok, 0 failed`; Doctor v1.2 reported
  48/49 with the same single differing site.

### What the synthetic test build proved

`overlay_cave.exe` is a copy of the no-CD exe in which three 32-bit float
constants in `.rdata` were changed to other valid values and their original
site bytes were copied into a new read-write section `.rmcav` (code untouched;
game boots normally). Tested with hook v0.10 in 1.1:

- Safe mode: 45/49 signatures matched the expected RVAs, so the layout was
  classified unknown and **all patches were skipped**: `done: 0 ok, 0 failed`,
  `READY`.
- Compatibility mode log excerpt:
  ```
  note  build check                    45/49 patch sites match the verified layout at the expected RVAs
  reloc view.far_value             rva 0x30A5B0 -> 0x45E100 (signature)
  FAIL  fov.running_sliding        signature not found - site skipped
  reloc fov.climbing               rva 0x30A7A4 -> 0x45E200 (signature)
  reloc fov.normal                 rva 0x30A7D8 -> 0x45E300 (signature)
  info  compat_mode                  ON: relocated 3 sites, 1 skipped (experimental - report results)
  ...
  done: 33 ok, 0 failed
  READY
  info  d3d9 device: 1920x1080 fmt=21 windowed=1 ...
  ```
  (1.2 replaced "retail layout" with "verified layout" in those log lines; the
  1.3 table adds one more site, so the same test would be 45/50 on the new
  table - it has not been re-run.)
- `RemyMaster-Doctor.exe` on the same file reports
  `VERDICT: UNKNOWN BUILD LAYOUT` and lists each mismatching site with its
  relocated RVA (or `signature hits: 0` when it cannot be relocated).

## Cutscene proxy v0.10 (1.4) - harness evidence

The HD cutscene proxy (`Rat\binkw32.dll`) is not `overlay.exe`; these runs are
recorded here because the proxy change targets play-through finding 1
(cutscene stutter / black blink). Final binary: 139,776 B, SHA-256
`1D5F852D00A72C6881A064613712A318D11C7A330E10F2B1A448AF1E50F75242`; source `src\binkw32\remy_binkw32_v10.cpp`, built by
`src\binkw32\build_binkproxy_v10.bat` -> `build\binkw32.dll`.

`tools\bink_harness.cpp` loads the proxy against the original
`binkw32_orig.dll`, opens the real `.BIK` at its native 30 fps and calls
`BinkDoFrame`/`BinkWait`/`BinkCopyToBufferRect` into a 2048x1024 buffer, like
the game's cutscene player (no renderer, no audio device). Frame sources: the
real `_cutscenes\<CLIP>\fNNNNN.jpg` (2048x1024). Runs on 2026-12-31 with the
defaults `prefetch_ahead=6`, `prefetch_threads=3`, raw ring 64:

| Clip (full) | Frames | Harness pacing | Copy avg / max | Copy >8 ms | Ring / sync / miss / slow | Max serve | Worker decode avg | I/O read avg |
|---|---|---|---|---|---|---|---|---|
| `01INT` | 2,866 | 95,577 ms (33.35 ms/frame) | 0.83 / 4.16 ms | 0 | 2,866 / 0 / 0 / 0 | 4.16 ms | 6.9 ms/frame (2,869) | 16.4 ms/file (2,867) |
| `02RIVER` | 2,191 | 73,157 ms (33.39 ms/frame) | 0.97 / 6.40 ms | 0 | 2,191 / 0 / 0 / 0 | 6.39 ms | 6.3 ms/frame (2,191) | 24.2 ms/file (2,191) |
| `13STORY` | 1,383 | 46,277 ms (33.46 ms/frame) | 0.86 / 3.20 ms | 0 | 1,383 / 0 / 0 / 0 | 3.19 ms | 5.9 ms/frame (1,386) | 24.1 ms/file (1,384) |
| `03SEWER` | 2,430 | 81,144 ms (33.39 ms/frame) | 0.81 / 5.10 ms | 0 | 2,430 / 0 / 0 / 0 | 5.10 ms | 5.9 ms/frame (2,433) | 19.7 ms/file (2,431) |
| `VIDEO021` | 3,113 | 104,017 ms (33.41 ms/frame) | 0.84 / 4.29 ms | 0 | 3,113 / 0 / 0 / 0 | 4.28 ms | 5.9 ms/frame (3,113) | 19.7 ms/file (3,113) |

`01INT` 900-frame run of the same final binary (separate check): 900/900 ring,
0 sync, 0 slow, max serve 5.91 ms, copy avg 0.84 ms, 0 over 8 ms. (An earlier
run of the same binary had one 317.64 ms harness copy outlier while the
proxy's own serve timer logged max 2.59 ms and 0 slow serves; it did not
recur in the rerun or in any full-clip run.) The raw ring supplied 11,959 of
the worker decodes and direct file fallback 33; no `jpg miss`.

No `miss` (bilinear fallback) occurred in these runs. For comparison, the
v0.7 build on the same harness (first 600 frames of `01INT`, `ahead=4`) took
36.00 ms/frame with copy avg 15.33 ms / max 94.40 ms and 267 of 600 copy calls
over 8 ms; v0.9 (WIC + 3 workers, no raw ring) took 33.34 ms/frame on full
`01INT` but had a cold-play burst on `02RIVER` (11 sync, 10 slow, max serve
87.77 ms) and `VIDEO021` (47 sync, 40 slow, max serve 182.55 ms). v0.10 kept
the full clips at the native 30 fps pacing with copy avg 0.81-0.97 ms, 0 copy calls over 8 ms and no serve over 8 ms.

**Not verified:** the live by-eye check of the cutscene stutter and black
blink is still pending (build staged in the live `G:` folder on 2026-12-31).
A full play-through on the 1.4 build also remains outstanding.

## Reporting a new build

1. Put `RemyMaster-Doctor.exe` in your suite folder (or use **Save build
   report** in the launcher).
2. Run it (or press the link). It writes `RemyMaster-diagnostics.txt` with the
   `overlay.exe` size/SHA-256, PE header fields, the 50-site match table and
   your installed files. It contains no game files and no personal data.
3. Optionally check it with `python tools\check_build_report.py
   RemyMaster-diagnostics.txt remymaster.log` from the GitHub repository.
4. Run the game once in vanilla safe mode, and if you want to try it, once
   with **Compatibility mode (untested builds)** ticked. Keep both
   `remymaster.log` files.
5. Open a GitHub issue with the **Build report / unsupported copy** form and
   attach the report and logs. Do **not** upload the game executable itself.

Once a build has been tested it gets a row in the table above; if it is the
unmodified executable of another release and its layout is understood, it may
be added as a known build in `src/common/rm_common.h`. To regenerate the
signature table after adding hook patches: `python tools\gen_sites.py`
(reads the verified reference `overlay.exe` and `src\hook\hook.cpp`; it
currently produces 50 sites, all unique on the reference executable).
