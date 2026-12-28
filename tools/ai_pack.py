#!/usr/bin/env python3
"""RemyMaster AI-upscale pack builder.

Takes AI-upscaled PNGs (e.g. chaiNNer / Nomos8k 4x output in
_source-art\\upscaled\\) and turns the ones the game can actually load at
runtime (manifest.csv: runtime_loaded == yes) into HD override textures for
the hook's REMYMASTER_TEXDIR / hd_textures path:

    <out>\\<runtime_hash>.dds     DXT1 (opaque) or DXT5 (alpha) + full mip chain

The PNG keeps the input file name from _source-art\\input\\, so no renaming is
needed on the upscale side. Files that are not runtime-loadable yet (chapter
BGs, menu BG, splash plates, gallery stills, world textures > 256) are
reported as "not runtime-loadable" and skipped.

Usage: ai_pack.py [--up <upscaled_dir>] [--out <out_dir>] [--manifest <csv>]
                  [--only file1,file2] [--scale 4]
"""
import csv
import os
import sys
import time

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ddstool
from upscale_tex import alpha_bleed

DEF_UP = r"G:\Games\Ratatouille\_source-art\upscaled"
DEF_MANIFEST = r"G:\Games\Ratatouille\_source-art\manifest.csv"
DEF_SRC = [r"G:\Games\Ratatouille\_source-art\input_no_text",
           r"G:\Games\Ratatouille\_source-art\input_text"]


def _find_source(fn, src_dirs):
    for d in src_dirs:
        for sub in ("", "text"):
            p = os.path.join(d, sub, fn)
            if os.path.exists(p):
                return p
    return None


def _smoothstep(lo, hi, x):
    t = np.clip((x - lo) / (hi - lo), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def fix_cutout(rgba, src_alpha):
    """Repair an AI-upscaled cut-out (alpha) texture in place.

    The upscale batch leaves transparent texels black and the colour dark
    (premultiplied) under soft alpha, and a binary source mask (0/255) comes
    back as a wide 0..255 gradient.  On a cut-out that renders as a black rim
    around leaves and, where the alpha test threshold is low, as a black quad
    around the whole foliage card.  Rebuild:
      * binary source mask -> re-crisp the alpha edge around 0.5 (narrow AA
        band, so the wide dark halo disappears while edges stay smooth);
      * soft source mask   -> keep the upscaled alpha gradient;
      * colour -> un-premultiply the confident texels (alpha >= threshold),
        then alpha-bleed that colour over the whole map, so no black texel is
        ever sampled or averaged into the mip chain.
    Returns a short note describing what was done.
    """
    a = rgba[:, :, 3].astype(np.float32)
    rgb = rgba[:, :, :3].astype(np.float32)
    note = ""
    if src_alpha is not None:
        mid_src = float(((src_alpha > 8) & (src_alpha < 247)).mean())
        zero_src = float((src_alpha == 0).mean())
        if mid_src < 0.05 and zero_src > 0.05:
            mid_old = float(((a > 0) & (a < 255)).mean())
            a = _smoothstep(0.42, 0.58, a / 255.0) * 255.0
            note = f"crisp(soft {mid_old:.2f}->{float(((a > 0) & (a < 255)).mean()):.2f})"
    a = np.clip(a + 0.5, 0, 255).astype(np.float32)
    rgba[:, :, 3] = a.astype(np.uint8)
    thr = 128.0
    if int((a >= thr).sum()) < 16:
        thr = 64.0
    if int((a >= thr).sum()) < 16:
        thr = max(1.0, float(a.max()) * 0.6)
    trusted = a >= thr
    if not trusted.any():
        trusted = a > 0
    if not trusted.any():
        return (note + " empty").strip()
    un = np.clip(rgb * (255.0 / np.maximum(a, 1.0))[:, :, None], 0, 255)
    mask = np.where(trusted, 255, 0).astype(np.uint8)
    bled, _ = alpha_bleed(un, mask)
    rgba[:, :, :3] = np.clip(bled + 0.5, 0, 255).astype(np.uint8)
    return (note + f" bleed(thr={int(thr)})").strip()


def main(argv):
    up = argv[argv.index("--up") + 1] if "--up" in argv else DEF_UP
    manifest = argv[argv.index("--manifest") + 1] if "--manifest" in argv else DEF_MANIFEST
    out = argv[argv.index("--out") + 1] if "--out" in argv else os.path.join(os.environ.get("TEMP", "."), "opencode", "hd_ai")
    only = set(argv[argv.index("--only") + 1].split(",")) if "--only" in argv else None
    src_dirs = [argv[argv.index("--src") + 1]] if "--src" in argv else DEF_SRC
    cutout_fix = "--no-cutout-fix" not in argv
    force_scale = int(argv[argv.index("--scale") + 1]) if "--scale" in argv else None
    os.makedirs(out, exist_ok=True)

    rows = list(csv.DictReader(open(manifest, encoding="utf-8")))
    loaded = [r for r in rows if r.get("runtime_loaded") == "yes"]
    others = [r for r in rows if r.get("runtime_loaded") != "yes"]
    present_other = [r["file"] for r in others if os.path.exists(os.path.join(up, r["file"]))]

    report = []
    counts = {}
    missing = []
    total_in = total_out = 0
    t0 = time.time()
    for r in loaded:
        fn = r["file"]
        if only and fn not in only:
            continue
        src = os.path.join(up, fn)
        if not os.path.exists(src):
            # text batch is kept in a "text" subfolder of the return dir
            alt = os.path.join(up, "text", fn)
            if os.path.exists(alt):
                src = alt
        if not os.path.exists(src):
            missing.append(fn)
            continue
        sw, sh = int(r["width"]), int(r["height"])
        rhashes = [h for h in (r["runtime_hash"] or "").split(";") if h]
        if not rhashes:
            report.append((fn, "", "ERR", "no runtime_hash"))
            continue
        try:
            im = Image.open(src).convert("RGBA")
        except Exception as e:
            report.append((fn, rhash, "ERR", f"open: {e}"))
            continue
        arr = np.asarray(im)
        aw, ah = im.size
        note = ""
        if force_scale:
            tw, th = sw * force_scale, sh * force_scale
        elif aw % sw == 0 and ah % sh == 0 and aw // sw == ah // sh and aw >= sw:
            tw, th = aw, ah  # use the AI output size as-is (e.g. 4x)
        else:
            tw, th = sw * 4, sh * 4
            note = f"non-integer {aw}x{ah} -> resized {tw}x{th}"
        if (aw, ah) != (tw, th):
            im = im.resize((tw, th), Image.LANCZOS)
            arr = np.asarray(im)
        rgba = np.array(arr, dtype=np.uint8, copy=True)

        alpha_min = int(rgba[:, :, 3].min())
        if r["format"] == "DXT1":
            rgba[:, :, 3] = 255  # source has no alpha; ignore any AI alpha noise
            alpha_min = 255
        if alpha_min == 255:
            fmt = "dxt1"
        else:
            fmt = "dxt5"
            if cutout_fix:
                src_path = _find_source(fn, src_dirs)
                src_alpha = None
                if src_path:
                    try:
                        src_alpha = np.asarray(Image.open(src_path).convert("RGBA"))[:, :, 3]
                    except Exception:
                        src_alpha = None
                cnote = fix_cutout(rgba, src_alpha)
                if cnote:
                    note = (note + " " + cnote).strip()
            else:
                # old behaviour: only grow colour into alpha==0 texels
                a_zero = rgba[:, :, 3] == 0
                if a_zero.any() and float(rgba[a_zero][:, :3].mean()) < 40.0:
                    bled, _ = alpha_bleed(rgba[:, :, :3], rgba[:, :, 3])
                    rgba[:, :, :3] = np.clip(bled + 0.5, 0, 255).astype(np.uint8)

        total_in += os.path.getsize(src)
        for rhash in rhashes:
            out_path = os.path.join(out, rhash + ".dds")
            ddstool.save_dds(out_path, rgba, mips=True, fmt=fmt)
            # verify
            try:
                hdr, back = ddstool.load_dds(out_path)
                ok = (hdr["width"], hdr["height"]) == (tw, th) and back.shape[0] == th and back.shape[1] == tw
                vnote = "ok" if ok else f"VERIFY {hdr['width']}x{hdr['height']}"
            except Exception as e:
                vnote = f"VERIFY FAIL {e}"
            size = os.path.getsize(out_path)
            total_out += size
            counts[fmt] = counts.get(fmt, 0) + 1
            report.append((fn, rhash, fmt, f"{sw}x{sh} -> {tw}x{th} {size}B {vnote} {note}".strip()))

    rep_path = os.path.join(out, "_ai_pack_report.csv")
    with open(rep_path, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["file", "runtime_hash", "format", "note"])
        w.writerows(report)
        for fn in missing:
            w.writerow([fn, "", "MISSING", "no AI output yet"])

    print(f"packed {len(set(x[0] for x in report))} / {len(loaded)} runtime-loadable textures ({len(report)} DDS) in {time.time() - t0:.1f}s")
    print(f"formats: {counts}   in {total_in / 1e6:.1f} MB -> out {total_out / 1e6:.1f} MB")
    print(f"missing AI output: {len(missing)}   not runtime-loadable (skipped): {len(present_other)} present of {len(others)}")
    bad = [x for x in report if "ERR" in x[2] or "VERIFY" in x[3]]
    if bad:
        print("PROBLEMS:")
        for x in bad[:20]:
            print("  ", x)
    if present_other:
        print("note: AI outputs present but not loadable yet (2D art / >256): e.g.", ", ".join(os.path.basename(x) for x in present_other[:8]))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
