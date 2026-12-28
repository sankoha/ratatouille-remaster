# Tested builds - `Rat\overlay.exe`

RemyMaster works from a **build fingerprint** plus a **patch-site layout
check**. Every `overlay.exe` you run falls into one of three verdicts:

| Verdict | How it is decided | What the hook does | Launcher status card |
|---|---|---|---|
| **Verified build** | File size + SHA-256 matches an entry in `kRmKnownBuilds` (`src/common/rm_common.h`) | All 49 patch sites at their verified RVAs; normal mode | green `Build verified: retail 2007 PC (49/49 sites)` |
| **Same patch-site layout** | File hash is unknown, but all 49 site signatures match at the retail RVAs in memory | Normal mode, identical patch addresses (`same patch-site layout as retail -> normal mode`) | amber `Build: retail layout, untested file hash` |
| **Unknown layout** | Fewer than 49 signatures match at the retail RVAs | **Vanilla safe mode** by default: no byte is written, game starts unpatched. With `compat_mode=1` (launcher checkbox / ini / `REMYMASTER_COMPAT=1`): each missing site is relocated by its unique masked signature; non-unique or missing sites are skipped and logged | red `Build: unknown layout (N/49) - vanilla safe mode` |

No unknown build is ever patched "blind": a site is only written after its
signature matched exactly once, and known-fragile support hooks (fixed
absolute addresses) stay skipped in compatibility mode.

## Table of tested builds

| Build | `overlay.exe` size | SHA-256 | Sites at retail RVA | Result | Evidence |
|---|---|---|---|---|---|
| **Retail 2007 PC** (verified) | 4,339,232 B | `93B29AC6DF5F12A1C2AF894CB2B44FE037D39E26C7FA08A50137410D4D943A47` | 49/49 | Full remaster. Stability matrix: 4/4 profiles PASS (34 ok, 0 failed, READY, device + back-buffer dump match) | `tools\stability_matrix.ps1`, 2026-12-28: 1920x1080, 2560x1440, 3440x1440 (FOV 112), 3840x2160 |
| Retail repack with a different file hash, same code layout | any | any hash not listed | 49/49 | Normal mode (layout check). Not individually listed yet - send a build report to have the hash added to the verified table | by design; verified with the in-memory layout check |
| Synthetic relocation test build (`overlay_cave`, made only by the test script) | 4,345,856 B | `870a770ff171449fb94cbd7f47318a9662d17d22a6bcec3d26b8466267b31d65` | 45/49 | **Safe mode:** `done: 0 ok, 0 failed`, READY, game runs vanilla. **Compatibility mode:** 3 sites relocated by signature, 1 skipped (no unique signature), `done: 33 ok, 0 failed`, READY, D3D9 device 1920x1080 | `make_cave_build.py` + `run_isolated.ps1`, 2026-12-28 |
| Any other localized / recompiled / demo build | ? | ? | ? | Vanilla safe mode by default; try Compatibility mode and report | **needed: community reports** |

### What the synthetic test build proved

`overlay_cave.exe` is a copy of the retail exe in which three 32-bit float
constants in `.rdata` were changed to other valid values and their original
site bytes were copied into a new read-write section `.rmcav` (retail code
untouched; game boots normally).

- Safe mode: 45/49 signatures matched the retail RVAs, so the layout was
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
matches retail at new addresses it may be added as a known build in
`src/common/rm_common.h`. To regenerate the 49-site signature table after
adding hook patches: `python tools\gen_sites.py` (reads the retail
`overlay.exe` and `src\hook\hook.cpp`).
