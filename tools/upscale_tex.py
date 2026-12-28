#!/usr/bin/env python3
"""RemyMaster HD texture upscaler (v2).

Takes a folder of dumped source textures (<hash>.dds), upscales each top level
with Lanczos, and writes HD override textures for the hook's REMYMASTER_TEXDIR
override:

  * opaque textures  -> DXT1 + full mip chain
  * alpha textures   -> DXT5 + full mip chain
  * cut-outs whose transparent pixels are black in the source get an
    "alpha bleed" first: colour from the opaque neighbours is grown into the
    transparent area before upscaling, so Lanczos never interpolates black
    into leaf/glyph edges (this is what caused the dark halos in v1).
  * unsharp mask is applied on colour only and is gentler on alpha textures.

Usage: upscale_tex.py <src_dir> <out_dir> [--scale 4] [--min 16] [--only h1,h2]
                      [--format auto|dxt1|dxt5|argb]
"""
import os
import sys
import time

import numpy as np
from PIL import Image, ImageFilter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ddstool


def alpha_bleed(rgb, alpha, max_iter=96):
    """Grow known (alpha > 0) colour into alpha == 0 pixels, 8-neighbourhood.

    Returns (bled_rgb float32, bled_any bool). Pixels that remain unknown after
    max_iter steps are filled with the mean known colour.
    """
    h, w = alpha.shape
    known = alpha > 0
    if known.all() or not known.any():
        return rgb.astype(np.float32), False
    col = rgb.astype(np.float32) * known[:, :, None]
    wgt = known.astype(np.float32)
    todo = int(w - wgt.sum())
    for _ in range(max_iter):
        if todo <= 0:
            break
        pad_c = np.pad(col, ((1, 1), (1, 1), (0, 0)), mode="constant")
        pad_w = np.pad(wgt, ((1, 1), (1, 1)), mode="constant")
        cs = np.zeros_like(col)
        ws = np.zeros_like(wgt)
        for dy in (0, 1, 2):
            for dx in (0, 1, 2):
                if dy == 1 and dx == 1:
                    continue
                cs += pad_c[dy:dy + h, dx:dx + w]
                ws += pad_w[dy:dy + h, dx:dx + w]
        fill = (wgt <= 0) & (ws > 0)
        if not fill.any():
            break
        ncol = cs[fill] / ws[fill][:, None]
        col[fill] = ncol
        wgt[fill] = 1.0
        todo = int((wgt <= 0).sum())
    if todo > 0:
        col[wgt <= 0] = col[wgt > 0].mean(axis=0)
    return col, True


def upscale_image(rgba, scale):
    """rgba uint8 (H,W,4) -> upscaled uint8 (H*scale, W*scale, 4)."""
    h, w = rgba.shape[:2]
    nw, nh = max(1, w * scale), max(1, h * scale)
    rgb = rgba[:, :, :3]
    alpha = rgba[:, :, 3]

    if alpha.min() == 255:
        # opaque texture: plain Lanczos + normal unsharp
        big = Image.fromarray(rgb, "RGB").resize((nw, nh), Image.LANCZOS)
        big = big.filter(ImageFilter.UnsharpMask(radius=max(1.0, scale * 0.8), percent=60, threshold=2))
        out = np.empty((nh, nw, 4), dtype=np.uint8)
        out[:, :, :3] = np.asarray(big)
        out[:, :, 3] = 255
        return out

    # --- texture with alpha -------------------------------------------------
    a_zero = alpha == 0
    under_mean = float(rgb[a_zero].mean()) if a_zero.any() else 255.0
    cutout_black = a_zero.any() and under_mean < 40.0
    if cutout_black:
        rgb_b, _ = alpha_bleed(rgb, alpha)
    else:
        rgb_b = rgb.astype(np.float32)

    # colour and alpha are upscaled independently
    rgb_big = Image.fromarray(np.clip(rgb_b + 0.5, 0, 255).astype(np.uint8), "RGB").resize((nw, nh), Image.LANCZOS)
    rgb_big = rgb_big.filter(ImageFilter.UnsharpMask(
        radius=max(1.0, scale * 0.7), percent=(42 if cutout_black else 50), threshold=3))
    a_big = Image.fromarray(alpha, "L").resize((nw, nh), Image.LANCZOS)
    out = np.empty((nh, nw, 4), dtype=np.uint8)
    out[:, :, :3] = np.asarray(rgb_big)
    out[:, :, 3] = np.asarray(a_big)
    return out


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 1
    src_dir, out_dir = argv[1], argv[2]
    scale = int(argv[argv.index("--scale") + 1]) if "--scale" in argv else 4
    min_dim = int(argv[argv.index("--min") + 1]) if "--min" in argv else 16
    only = set(argv[argv.index("--only") + 1].split(",")) if "--only" in argv else None
    fmt_opt = argv[argv.index("--format") + 1] if "--format" in argv else "auto"
    os.makedirs(out_dir, exist_ok=True)
    files = sorted(f for f in os.listdir(src_dir) if f.lower().endswith(".dds"))
    t0 = time.time()
    done = 0
    total_in = total_out = 0
    counts = {}
    for fn in files:
        h = fn[:-4]
        if only and h not in only:
            continue
        try:
            hdr, rgba = ddstool.load_dds(os.path.join(src_dir, fn))
        except Exception as e:
            print("skip", fn, e)
            continue
        w, hgt = hdr["width"], hdr["height"]
        if min(w, hgt) < min_dim:
            continue
        big = upscale_image(rgba, scale)
        if fmt_opt == "auto":
            fmt = "dxt1" if rgba[:, :, 3].min() == 255 else "dxt5"
        else:
            fmt = fmt_opt
        out_path = os.path.join(out_dir, fn)
        ddstool.save_dds(out_path, big, mips=True, fmt=fmt)
        counts[fmt] = counts.get(fmt, 0) + 1
        total_in += os.path.getsize(os.path.join(src_dir, fn))
        total_out += os.path.getsize(out_path)
        done += 1
        print("%s  %dx%d -> %dx%d  %s (%d KB)" % (h, w, hgt, big.shape[1], big.shape[0], fmt, os.path.getsize(out_path) // 1024))
        sys.stdout.flush()
    print("done: %d textures (%s), %.1f MB -> %.1f MB in %.1fs" % (
        done, ", ".join("%s=%d" % kv for kv in sorted(counts.items())), total_in / 1e6, total_out / 1e6, time.time() - t0))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
