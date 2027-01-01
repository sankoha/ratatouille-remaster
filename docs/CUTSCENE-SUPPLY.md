# Supplying the original cutscene movies (`.bik`)

RemyMaster's optional HD cutscene pack replaces the **frames** the game shows;
it does not contain the original Bink movies. This page explains what the
proxy needs, how to supply it from your own copy of the game, and what to do
when your release does not have the movies.

**RemyMaster never provides, links to or downloads game files.** The `.bik`
movies are original game data. Use the discs or files you already own.

## What the proxy needs

- The 26 genuine movies in `Rat\VIDEOS\NTSC\*.BIK` (Bink Video, upper/lower
  case does not matter on Windows). On a full 2007 PC DVD install they are
  about **394.5 MB** in total, from a few hundred KB up to ~32 MB each.
- The untouched original Bink decoder, saved by `install.bat` as
  `Rat\binkw32_orig.dll` (173,088 bytes on the verified install), and the
  RemyMaster proxy as `Rat\binkw32.dll` (139,776 bytes for proxy v0.10 in
  1.4; 134,144 bytes for v0.7 in the public 1.2 package). `install.bat` sets
  this up; `cutscenes.bat /status` shows the current state.
- The HD frame folders `_cutscenes\<CLIP>\fNNNNN.jpg` from the
  `RemyMaster-1.0-HD-Cutscenes.part1-4.rar` download, next to `Rat\`.

The proxy loads the real decoder from `binkw32_orig.dll`, reports a 4x larger
surface, and serves the HD JPEG frames by frame index; audio and pacing come
from the original decoder. If `_cutscenes\` or a frame is missing, the
original decoder's native frame is shown instead. The proxy log is
`%TEMP%\_binkdebug.log`; settings are in `remymaster-bink.ini` (defaults:
`[bink] scale=4 use_frames=1 prefetch=1 prefetch_ahead=6 prefetch_threads=3`;
older files with `prefetch_ahead=4` still work). Proxy v0.10 in 1.4
reads the frame files ahead on an I/O thread and decodes them with WIC on 3
prefetch workers; the log's `close summary` line reports ring/sync/miss counts,
`slow>8ms`, `max_serve`, `raw_used`/`file_used` and the I/O read average.

## Check what your copy has

Look in your game folder under `Rat\VIDEOS\NTSC\`:

| What you see | What it means |
|---|---|
| 26 `.BIK` files, together about 394.5 MB | Real movies are present - the HD frames can be served |
| 26 `.BIK` files of **156 bytes** each | Placeholder stubs (the original installer left these when the movies were not installed from disc 2). They are not playable movies |
| Folder missing or fewer files | That release did not install the NTSC movies where RemyMaster expects them |

The 26 clip names are:

```
01INT  02RIVER  03ACOURT  03BKITCH  03SEWER  04SEWER  05COURT  06COURT
07KITCHD  08KITCHC  09MARKET  10MARKET  12KITCHN  13STORY  14COLONY
ASOBO  BVG  HIRON  PIXAR  THQ  VIDEO011  VIDEO021  VIDEO031  VIDEO041
VIDEO051  VIDGMPL
```

`tools\verify_cutscenes.py` (repository) checks the frame count of every HD
clip folder against the BIK header.

## Option A - full 2007 PC DVD (disc 2)

The 2007 PC DVD release ships most movies on the second disc.

1. Put disc 2 in the drive (no need to run its installer).
2. Browse the disc for a `VIDEOS\NTSC` folder with the 26 `.BIK` files. On
   some pressings it sits inside a `DATA` / `GAME` folder rather than at the
   root; the folder name `NTSC` and the file names above are the reliable
   markers.
3. Copy those 26 `.BIK` files into your installed game's `Rat\VIDEOS\NTSC\`,
   replacing the 156-byte stubs. If you want to keep the stubs, they are also
   backed up in `_extras\videos_stubs_backup\`.
4. Run `cutscenes.bat /status`. With the proxy enabled and `_cutscenes\`
   extracted, the next cutscene should be HD.

If your disc 2 organises the movies differently (different folder, a `.cab`
or packed container), do not rename files blindly: extract only the
`VIDEOS\NTSC\*.BIK` content if your archiver can, or report what you see.

## Option B - another release that already includes the movies

Some later PC re-releases and localised editions ship the movies on the
drive instead of stubs.

- If `Rat\VIDEOS\NTSC\*.BIK` already contains real files (hundreds of KB to
  tens of MB each), nothing needs to be copied; just add `_cutscenes\` and
  run `cutscenes.bat /status`.
- If the movies sit in a different video folder (for example a PAL folder or
  a different language directory), RemyMaster's verified layout expects the
  NTSC names. Copying PAL or re-encoded movies over the NTSC names is **not
  tested** - the frame count must match the HD frame sequence or the extra /
  missing frames fall back to native. Please share a build report and say
  which folder names your release uses.
- Localised releases may have different audio on the movies. The proxy keeps
  the original decoder's audio and only replaces video frames; if the frame
  count differs, the native frame is shown where no matching HD frame exists.

## Option C - an existing backup of your own copy

If you already have a backup of the full game (disc image, GOG-style offline
backup, or another PC that has the complete install), copy **only**
`VIDEOS\NTSC\*.BIK` from that backup into your game's `Rat\VIDEOS\NTSC\`.
Do not copy a whole `Rat\` folder from another edition over your install -
the executable and data files differ between releases.

## After copying

1. Install the HD frames if you have not already: extract
   `RemyMaster-1.0-HD-Cutscenes.part1.rar` .. `part4.rar` from the
   [v1.0 release page](https://github.com/sankoha/ratatouille-remaster/releases/tag/v1.0)
   into the game folder, so `_cutscenes\` sits next to `Rat\`.
2. Run `cutscenes.bat /status` (or `cutscenes.bat /on` if the proxy is off).
3. Start the game through `RemyMaster.exe`. Check the first logo movies and
   `01INT`.

## Troubleshooting

| Symptom | Check |
|---|---|
| Cutscenes look like the original game | `cutscenes.bat /status`; `_cutscenes\` exists next to `Rat\`; `Rat\VIDEOS\NTSC\*.BIK` are real files (not 156 bytes); `remymaster-bink.ini` has `use_frames=1` |
| `_cutscenes\` is extracted but movies are missing | The proxy cannot invent a movie; supply the `.BIK` files as above or use the original game's cutscenes |
| Some frames look native inside an HD clip | The clip's BIK frame count differs from the HD frame folder; native frames are shown where no HD frame exists |
| No sound or wrong pacing in a cutscene | The original decoder handles audio and pacing; if you replaced the BIK files with a different edition, test with the original files from your own release and report it |
| Proxy log | `%TEMP%\_binkdebug.log`; `cutscenes.bat /off` restores the original `binkw32.dll` from `binkw32_orig.dll` |

If your release has a different movie layout, [open an issue](https://github.com/sankoha/ratatouille-remaster/issues/new?template=build-report.yml)
with your `RemyMaster-diagnostics.txt` and a description of the video folder
(do **not** upload game files or the movies themselves).
