#!/usr/bin/env python3
"""Build RemyMaster's uncompressed HD font-page atlases (HD text Path A).

The game's two bitmap-font pages are 256x256 DXT5 DDS textures whose RGB is
constant white and whose alpha channel is the glyph coverage.  (The 256px page
is upscaled in memory by the engine to a large glyph atlas, minified to
20-44 px on screen.)  The stock engine loads each page through
D3DXCreateTextureFromFileInMemoryEx with MipLevels=1, so the page has no mip
chain and its DXT5 blocks show up as soft, blocky text.

Path A replaces the _hd overrides (276e45a35bc0ecea.dds and
5c33c32cec50b832.dds) with an uncompressed A8R8G8B8 page, RGB = white
everywhere, alpha = the AI-upscaled coverage, plus a full box-filtered mip
chain.  Hook v0.13 then asks D3DX for the full chain and forces trilinear
sampling on the font page's sampler.  Layout, glyph positions and metrics are
untouched.

Input can be either:
  * a lossless upscaled PNG (RT_<hash>_256x256.png from _source-art/upscaled),
    recommended: coverage comes from the AI output before DXT5 compression, or
  * a DDS file (the previous _hd DXT5 page, or an already-converted page).

Usage:
  python tools/build_font_atlas.py <in.png|in.dds> <out.dds> [--floor 8]

The committed outputs in _hd/ are 1024x1024 A8R8G8B8 with 11 mip levels.
"""
import argparse
import os
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ddstool  # noqa: E402

FONT_PAGES = ("276e45a35bc0ecea", "5c33c32cec50b832")


def load_coverage(path):
    """Return float coverage (H,W) in 0..1 from a PNG or DDS source."""
    if path.lower().endswith(".dds"):
        hdr, rgba = ddstool.load_dds(path, 0)
        r = rgba[:, :, 0].astype(np.float32)
        a = rgba[:, :, 3].astype(np.float32)
        cov = np.maximum(r, a)
        print("source DDS %dx%d %s mips=%d" % (hdr["width"], hdr["height"],
                                              hdr["fourcc"].decode(errors="replace"), hdr["mips"]))
    else:
        im = Image.open(path).convert("RGBA")
        arr = np.asarray(im)
        r = arr[:, :, 0].astype(np.float32)
        a = arr[:, :, 3].astype(np.float32)
        cov = np.maximum(r, a)
        print("source PNG %dx%d" % (im.size[0], im.size[1]))
    return cov


def build_atlas(cov, floor=8):
    """Coverage -> RGBA uint8 page: RGB=white, alpha=coverage (noise below floor = 0)."""
    cov = np.where(cov < floor, 0.0, cov)
    cov = np.clip(cov, 0.0, 255.0)
    h, w = cov.shape
    rgba = np.empty((h, w, 4), dtype=np.uint8)
    rgba[:, :, 0] = 255
    rgba[:, :, 1] = 255
    rgba[:, :, 2] = 255
    rgba[:, :, 3] = np.floor(cov + 0.5).astype(np.uint8)
    return rgba


def main():
    ap = argparse.ArgumentParser(description="Build uncompressed HD font-page atlases for RemyMaster (HD text Path A)")
    ap.add_argument("input")
    ap.add_argument("output")
    ap.add_argument("--floor", type=int, default=8,
                    help="coverage values below this become fully transparent (default 8; kills AI background noise)")
    args = ap.parse_args()
    cov = load_coverage(args.input)
    rgba = build_atlas(cov, args.floor)
    ddstool.save_dds(args.output, rgba, mips=True, fmt="argb")
    _, back = ddstool.load_dds(args.output, 0)
    ok = np.array_equal(back, rgba)
    hdr = ddstool.parse_header(open(args.output, "rb").read())
    nz = float((rgba[:, :, 3] > 0).mean())
    fcc = hdr["fourcc"]
    fourcc = "A8R8G8B8" if not fcc or not any(fcc) else fcc.decode(errors="replace")
    print("wrote %s: %dx%d %s mips=%d bytes=%d coverage-frac=%.3f roundtrip=%s" % (
        args.output, hdr["width"], hdr["height"], fourcc, hdr["mips"],
        os.path.getsize(args.output), nz, "OK" if ok else "FAIL"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
