# Tested builds - `Rat\overlay.exe`

**Short answer: RemyMaster is not verified on every copy of Ratatouille.**
Only one PC executable is fully verified. Every executable is fingerprinted and
checked before anything is written; untested ones fall back to running vanilla
instead of being patched "blind". That fallback makes it *safe* to try on other
copies - it is not a promise that the remaster works on all of them.

> **Note on labels.** The 1.1 binaries call the verified file "Retail 2007 PC"
> and matching sites "retail layout". That label refers to the hash
> `93B29AC6...` below, which is a common pre-patched (no-CD) 2007 PC executable:
> it carries a `TNT Forever!` header marker and modified disc-check code. The
> unmodified disc executable is a different file (`62488A01...`). The labels
> are misleading and are planned to be renamed in the next release.

## Verdicts

| Verdict | How it is decided | What the hook does | Launcher status card |
|---|---|---|---|
| **Verified build** | File size + SHA-256 matches an entry in `kRmKnownBuilds` (`src/common/rm_common.h`) | All 49 patch sites at their verified RVAs; normal mode | green `Build verified: retail 2007 PC (49/49 sites)` (1.1 label) |
| **Same patch-site layout** | File hash is unknown, but all 49 site signatures match at the verified RVAs in memory | Normal mode, identical patch addresses (`same patch-site layout as retail -> normal mode`) | amber `Build: retail layout, untested file hash` |
| **Unknown layout** | Fewer than 49 signatures match at the verified RVAs | **Vanilla safe mode** by default: no byte is written, game starts unpatched. With `compat_mode=1` (launcher checkbox / ini / `REMYMASTER_COMPAT=1`): each missing site is relocated by its unique masked signature; non-unique or missing sites are skipped and logged | red `Build: unknown layout (N/49) - vanilla safe mode` |

No unknown build is ever patched "blind": a site is only written after its
signature matched exactly once, and known-fragile support hooks (fixed
absolute addresses) stay skipped in compatibility mode.

## Table of tested builds

| Build | `overlay.exe` size | SHA-256 | Sites at expected RVAs | Result | Evidence |
|---|---|---|---|---|---|
| **2007 PC executable, no-CD variant** (the verified "retail 2007 PC" file in 1.1) | 4,339,232 B | `93B29AC6DF5F12A1C2AF894CB2B44FE037D39E26C7FA08A50137410D4D943A47` | 49/49 | **Full remaster.** Stability matrix: 4/4 profiles PASS (34 ok, 0 failed, READY, D3D9 device + back-buffer dump match) | `tools\stability_matrix.ps1`, 2026-12-28: 1920x1080, 2560x1440, 3440x1440 (FOV 112), 3840x2160 |
| **Original retail disc executable** (unmodified; asks for the game disc in vanilla) | 4,339,232 B | `62488A0178BE255BB15E37D2D88C90746B0F6602DDCCD3340575E0728437CA73` | 48/49 | **Vanilla safe mode:** `done: 0 ok, 0 failed`, READY, then the game shows "Please insert the Disney/Pixar Ratatouille Game Disc" and never creates a D3D9 device (stays unpatched, as designed). **Compatibility mode:** `done: 32 ok, 1 failed`, READY, `d3d9 device: 1920x1080`, back-buffer dump 1920x1080 - it boots and renders the game; only `disc.bypass3` is skipped (reported as `FAIL ... site skipped` because its signature starts with the already-patched byte `EB`). Tested at 1080p only; not played through | `tools\stability_matrix.ps1` in an isolated 1080p suite (game copy on `E:`), 2026-12-28; 50 bytes differ from the verified file, all around the disc check / header |
| File with the same 49-site layout but a different hash | any | any hash not listed | 49/49 | Normal mode by design; **not yet observed on a real file** - send a report to get it listed | layout rule only |
| Synthetic relocation test build (`overlay_cave`, made only by dev test scripts) | 4,345,856 B | `870a770ff171449fb94cbd7f47318a9662d17d22a6bcec3d26b8466267b31d65` | 45/49 | **Safe mode:** `done: 0 ok, 0 failed`, READY, game runs vanilla. **Compatibility mode:** 3 sites relocated by signature, 1 skipped (no unique signature), `done: 33 ok, 0 failed`, READY, D3D9 device 1920x1080 | dev-only scripts, 2026-12-28 (not in the repo) |
| Any other localized / recompiled / demo build | ? | ? | ? | Vanilla safe mode by default; Compatibility mode is experimental and not guaranteed to work | **needed: community reports** |

### What the original disc executable proved (real second build)

The backup copy of the original disc executable (`62488A01...`) is the same
4,339,232-byte file as the verified one except for 50 bytes: a `TNT Forever!`
header marker and modified disc-check code in the verified file (it is a
pre-patched no-CD build), and the real disc-check code plus a different branch
at `disc.bypass3` in the original. Doctor reports 48/49 sites at the expected
RVAs and 0 unique relocation hits for `disc.bypass3`.

- **Vanilla safe mode (default):** `WARNING unknown build layout - all patches
  skipped, game runs vanilla`, `done: 0 ok, 0 failed`, `READY` - and the game
  then shows *"Please insert the Disney/Pixar Ratatouille Game Disc."* Nothing
  was modified; the remaster is simply not applied.
- **Compatibility mode (`REMYMASTER_COMPAT=1`), isolated 1080p copy:**
  ```
  note  build check                    48/49 patch sites match the retail layout at the expected RVAs
  FAIL  disc.bypass3               signature not found - site skipped
  info  compat_mode                  ON: relocated 0 sites, 1 skipped (experimental - report results)
  FAIL  disc.bypass3             site has no unique signature on this build - skipped
  skip  disc.media_dir                 (compat mode: data buffer address unknown)
  ...
  done: 32 ok, 1 failed
  READY
  info  d3d9 device: 1920x1080 fmt=21 windowed=1 ...
  ```
  The 1920x1080 back-buffer dump was captured; boot and first rendered frame
  work. `done: 32 ok, 1 failed` is the honest count (the skipped
  `disc.bypass3` site is reported as `FAIL`), so this build is usable in
  Compatibility mode but not "fully verified". Not tested at other
  resolutions; the missing `disc.bypass3` and skipped fixed-address hooks may
  matter later in the game.

### What the synthetic test build proved

`overlay_cave.exe` is a copy of the verified exe in which three 32-bit float
constants in `.rdata` were changed to other valid values and their original
site bytes were copied into a new read-write section `.rmcav` (code untouched;
game boots normally).

- Safe mode: 45/49 signatures matched the expected RVAs, so the layout was
  classified unknown and **all patches were skipped**: `done: 0 ok, 0 failed`,
  `READY`.
- Compatibility mode log excerpt:
  ```
  note  build check                    45/49 patch sites match the retail layout at the expected RVAs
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
- `RemyMaster-Doctor.exe` on the same file reports
  `VERDICT: UNKNOWN BUILD LAYOUT` and lists each mismatching site with its
  relocated RVA (or `signature hits: 0` when it cannot be relocated).

## Reporting a new build

1. Put `RemyMaster-Doctor.exe` in your suite folder (or use **Save build
   report** in the launcher).
2. Run it (or press the link). It writes `RemyMaster-diagnostics.txt` with the
   `overlay.exe` size/SHA-256, PE header fields, the 49-site match table and
   your installed files. It contains no game files and no personal data.
3. Run the game once in vanilla safe mode, and if you want to try it, once
   with **Compatibility mode (untested builds)** ticked. Keep both
   `remymaster.log` files.
4. Open a GitHub issue and attach the report and logs. Do **not** upload the
   game executable itself.

Once a build has been tested it gets a row in the table above; if its layout
matches a verified build it may be added as a known build in
`src/common/rm_common.h`. To regenerate the 49-site signature table after
adding hook patches: `python tools\gen_sites.py` (reads the verified reference
`overlay.exe` and `src\hook\hook.cpp`).
