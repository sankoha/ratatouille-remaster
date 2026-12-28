#!/usr/bin/env python3
"""Repair the alpha channel of PS2-repainted HD textures (ps2_alpha_repair).

The PS2 repaint pack replaces RGB art, but its alpha channels follow the PS2
texture set and often disagree with the PC original: hard 1-bit cut-outs
(bushes, leaves, clothes, rat fur borders) arrive as soft / partial alpha, so
the PC renderer (alpha test / alpha blend as authored for the PC texture) shows
pale green halos, green fringes and missing strips around foliage.

Rule: whenever the PC original has a real alpha channel (anything other than
all-opaque), the PS2 replacement keeps its RGB art but gets the PC original's
alpha mask, upscaled to the HD size (thresholded for 1-bit cut-outs, smooth
for soft masks). RGB is zeroed where alpha == 0 so mipmaps cannot bleed colour.
Textures whose PC original is fully opaque are left untouched (there the PS2
alpha is an intentional cut-out / fade from the repaint).

usage: python ps2_alpha_repair.py <texdump_dir> <hd_ps2_dir> <out_dir> [report.csv]
Writes only the repaired <hash>.dds files into <out_dir> plus a CSV report.
"""
import csv
import os
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ddstool


def repair_one(pc_path, ps2_path):
    """Return (rgba_fixed, info) or (None, None) when nothing needs fixing."""
    _, pc = ddstool.load_dds(pc_path, 0)
    _, ps2 = ddstool.load_dds(ps2_path, 0)
    pa = pc[:, :, 3]
    if int(pa.min()) == 255:
        return None, None  # PC original is fully opaque: PS2 alpha is part of the repaint
    h, w = ps2.shape[:2]
    a = pa.astype(np.uint8)
    binary = bool(((a > 0) & (a < 255)).mean() < 0.01)
    up = np.asarray(Image.fromarray(a, 'L').resize((w, h), Image.LANCZOS)).astype(np.float32)
    new_a = np.where(up >= 128.0, 255, 0).astype(np.uint8) if binary else np.clip(up + 0.5, 0, 255).astype(np.uint8)
    old = ps2[:, :, 3]
    # Any real alpha difference counts, including partial alpha where the PC
    # original is a hard cut-out (alpha-test passes at >=128 but blending shows
    # the PS2 alpha as a translucent halo / ghost image).
    absdiff = float(np.abs(old.astype(np.int16) - new_a.astype(np.int16)).mean() / 255.0)
    if binary:
        old_mask = (old >= 128).astype(np.uint8) * 255
        diff = max(float((old_mask != new_a).mean()), absdiff)
    else:
        diff = absdiff
    if diff < 0.01:
        return None, None
    out = ps2.copy()
    out[:, :, 3] = new_a
    out[new_a == 0, :3] = 0
    info = dict(w=w, h=h, pc_w=pc.shape[1], pc_h=pc.shape[0], binary=int(binary),
                old_zero=round(float((old == 0).mean()), 3), old_part=round(float(((old > 0) & (old < 255)).mean()), 3),
                new_zero=round(float((new_a == 0).mean()), 3), diff=round(diff, 3))
    return out, info


def main():
    if len(sys.argv) < 4:
        print(__doc__)
        return 1
    src, ps2dir, out = sys.argv[1], sys.argv[2], sys.argv[3]
    report = sys.argv[4] if len(sys.argv) > 4 else None
    os.makedirs(out, exist_ok=True)
    rows = []
    fixed = 0
    for fn in sorted(os.listdir(ps2dir)):
        if not fn.lower().endswith('.dds'):
            continue
        h = fn[:-4]
        pc_path = os.path.join(src, h + '.dds')
        if not os.path.exists(pc_path):
            continue
        rgba, info = repair_one(pc_path, os.path.join(ps2dir, fn))
        if rgba is None:
            continue
        dst = os.path.join(out, fn)
        ddstool.save_dds(dst, rgba, mips=True, fmt='dxt5')
        hdr, back = ddstool.load_dds(dst, 0)
        assert (hdr['width'], hdr['height']) == (info['w'], info['h'])
        fixed += 1
        rows.append([h, info['w'], info['h'], info['binary'], info['old_zero'], info['old_part'], info['new_zero'], info['diff']])
        print(f"{h} {info['w']}x{info['h']} binary={info['binary']} old z/p={info['old_zero']}/{info['old_part']} new_zero={info['new_zero']} diff={info['diff']}")
    if report:
        with open(report, 'w', newline='') as f:
            w = csv.writer(f)
            w.writerow(['runtime_hash', 'w', 'h', 'pc_alpha_binary', 'ps2_zero_frac', 'ps2_partial_frac', 'fixed_zero_frac', 'mask_diff'])
            w.writerows(rows)
    print(f'repaired={fixed}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
