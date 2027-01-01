#!/usr/bin/env python3
"""Build RemyMaster's uncompressed HD font-page atlases (HD text Path A, v1.4+).

The game's two bitmap-font pages are 256x256 DXT5 DDS textures loaded through
D3DXCreateTextureFromFileInMemoryEx with MipLevels=1 (no mip chain, DXT5 block
art).  Path A replaces them in _hd/ with uncompressed A8R8G8B8 pages with a
full mip chain; hook v0.13 asks D3DX for all levels and forces trilinear /
anisotropic sampling on the font stage.

Pages:
  * 276e45a35bc0ecea - pure white glyph coverage (letters, accents).
  * 5c33c32cec50b832 - second codepage AND the four black arrow glyphs
    (up/down/left/right) used as key/minigame prompts.  Its RGB is NOT white:
    the first HD-text cut forced RGB=255 here, which turned the dark arrows white
    and made the prompts blank.  Use --rgb-from with the original 256px PNG to
    keep the real arrow colours.

Input can be either:
  * a lossless upscaled PNG (RT_<hash>_256x256.png from _source-art/upscaled),
    recommended: coverage comes from the AI output before DXT5 compression, or
  * a DDS file (the previous _hd DXT5 page, or an already-converted page).

Usage:
  python tools/build_font_atlas.py <in.png|in.dds> <out.dds> [--floor 8]
        [--rgb-from orig.png] [--pad-out out_pad.dds]

The committed outputs in _hd/ are 1024x1024 A8R8G8B8 with 11 mip levels.
--pad-out additionally writes a gamepad variant of the 5c33 page: the four
arrow glyph cells are replaced by coloured A/B/X/Y button logos in the same
positions (up arrow = Y, left = X, right = B, down arrow = A).
"""
import argparse
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ddstool  # noqa: E402

FONT_PAGES = ("276e45a35bc0ecea", "5c33c32cec50b832")

# Arrow glyph cells in the 256x256 5c33 page: (x0, y0, x1, y1 inclusive) -> button.
PAD_CELLS = (
    ((172, 1, 195, 24), "A", (36, 160, 70)),     # down arrow
    ((146, 28, 169, 51), "B", (220, 45, 45)),    # right arrow
    ((1, 171, 24, 194), "X", (40, 110, 220)),    # left arrow
    ((177, 187, 200, 210), "Y", (245, 190, 0)),  # up arrow
)
PAD_TEXT_COLOR = (255, 255, 255)
PAD_OUTLINE = (20, 20, 20)


def load_coverage(path):
    """Return float coverage (H,W) in 0..255 from a PNG or DDS source."""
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


def load_rgb(path, w, h):
    """RGB source resized to (h, w) with Lanczos; alpha is ignored."""
    im = Image.open(path).convert("RGB")
    if im.size != (w, h):
        im = im.resize((w, h), Image.LANCZOS)
    arr = np.asarray(im)
    print("RGB source %s -> %dx%d" % (os.path.basename(path), w, h))
    return arr


def build_atlas(cov, floor=8, rgb=None):
    """Coverage -> RGBA uint8 page: RGB=white (or rgb source), alpha=coverage."""
    cov = np.where(cov < floor, 0.0, cov)
    cov = np.clip(cov, 0.0, 255.0)
    h, w = cov.shape
    rgba = np.empty((h, w, 4), dtype=np.uint8)
    if rgb is None:
        rgba[:, :, 0] = 255
        rgba[:, :, 1] = 255
        rgba[:, :, 2] = 255
    else:
        assert rgb.shape[:2] == (h, w), "RGB source size mismatch"
        rgba[:, :, :3] = rgb
    rgba[:, :, 3] = np.floor(cov + 0.5).astype(np.uint8)
    return rgba


def _find_font(size):
    for name in ("arialbd.ttf", "segoeuib.ttf", "seguisb.ttf", "DejaVuSans-Bold.ttf", "arial.ttf"):
        for root in (r"C:\Windows\Fonts", os.path.dirname(Image.__file__)):
            p = os.path.join(root, name)
            if os.path.isfile(p):
                try:
                    return ImageFont.truetype(p, size)
                except Exception:
                    pass
    return ImageFont.load_default()


def build_pad_variant(rgba):
    """Replace the four arrow cells with A/B/X/Y badges; returns new RGBA array."""
    h, w = rgba.shape[:2]
    assert (w, h) == (1024, 1024) or (w, h) == (256, 256), "pad variant expects 256 or 1024"
    k = w / 256.0
    im = Image.fromarray(rgba.copy(), "RGBA")
    dr = ImageDraw.Draw(im)
    font = _find_font(max(8, int(round(15 * k))))
    for (x0, y0, x1, y1), letter, color in PAD_CELLS:
        cx0, cy0 = int(round(x0 * k)), int(round(y0 * k))
        cx1, cy1 = int(round((x1 + 1) * k)) - 1, int(round((y1 + 1) * k)) - 1
        dr.rectangle([cx0, cy0, cx1, cy1], fill=(255, 255, 255, 0))
        cw, ch = cx1 - cx0 + 1, cy1 - cy0 + 1
        cx, cy = cx0 + cw / 2.0, cy0 + ch / 2.0
        r = min(cw, ch) * 0.47
        dr.ellipse([cx - r, cy - r, cx + r, cy + r], fill=PAD_OUTLINE + (255,))
        r2 = r * 0.84
        dr.ellipse([cx - r2, cy - r2, cx + r2, cy + r2], fill=color + (255,))
        bb = dr.textbbox((0, 0), letter, font=font)
        tw, th = bb[2] - bb[0], bb[3] - bb[1]
        dr.text((cx - tw / 2.0 - bb[0], cy - th / 2.0 - bb[1]), letter, font=font, fill=PAD_TEXT_COLOR + (255,))
    out = np.asarray(im).copy()
    z = out[:, :, 3] == 0
    out[z, 0] = 255
    out[z, 1] = 255
    out[z, 2] = 255
    return out


def save_checked(rgba, path):
    ddstool.save_dds(path, rgba, mips=True, fmt="argb")
    _, back = ddstool.load_dds(path, 0)
    ok = np.array_equal(back, rgba)
    with open(path, "rb") as f:
        hdr = ddstool.parse_header(f.read())
    nz = float((rgba[:, :, 3] > 0).mean())
    fcc = hdr["fourcc"]
    fourcc = "A8R8G8B8" if not fcc or not any(fcc) else fcc.decode(errors="replace")
    print("wrote %s: %dx%d %s mips=%d bytes=%d coverage-frac=%.3f roundtrip=%s" % (
        path, hdr["width"], hdr["height"], fourcc, hdr["mips"],
        os.path.getsize(path), nz, "OK" if ok else "FAIL"))
    return ok


def main():
    ap = argparse.ArgumentParser(description="Build uncompressed HD font-page atlases for RemyMaster (HD text Path A)")
    ap.add_argument("input")
    ap.add_argument("output")
    ap.add_argument("--floor", type=int, default=8,
                    help="coverage values below this become fully transparent (default 8; kills AI background noise)")
    ap.add_argument("--rgb-from", default=None,
                    help="PNG/DDS whose RGB is kept (resized to the atlas size) instead of pure white; needed for the 5c33 arrow icons")
    ap.add_argument("--pad-out", default=None,
                    help="also write a gamepad variant with A/B/X/Y badges over the four arrow cells")
    args = ap.parse_args()
    cov = load_coverage(args.input)
    h, w = cov.shape
    rgb = None
    if args.rgb_from:
        rgb = load_rgb(args.rgb_from, w, h)
    rgba = build_atlas(cov, args.floor, rgb=rgb)
    ok = save_checked(rgba, args.output)
    if args.pad_out:
        pad = build_pad_variant(rgba)
        ok = save_checked(pad, args.pad_out) and ok
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
