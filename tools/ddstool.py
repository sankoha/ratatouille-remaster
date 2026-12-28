#!/usr/bin/env python3
"""Minimal own-code DDS reader/writer for the RemyMaster texture pipeline.

Supports decoding DXT1/DXT3/DXT5/A8R8G8B8/X8R8G8B8/A8B8G8R8 (any mip level) and
writing uncompressed A8R8G8B8 or compressed DXT1/DXT5 DDS files with a full
box-filtered mip chain (DXT blocks come from our own tools/dxtenc.py).

CLI:
  ddstool.py info  <file.dds> [...]
  ddstool.py png   <file.dds> <out.png> [--mip N]
  ddstool.py sheet <dir> <out.png> [--cols N] [--size N]
  ddstool.py frompng <in.png> <out.dds> [--mips] [--fmt argb|dxt1|dxt5]
"""
import os
import struct
import sys

import numpy as np
from PIL import Image, ImageDraw


# ----------------------------------------------------------------------------
# DDS header parsing
# ----------------------------------------------------------------------------
DDS_MAGIC = b"DDS "
DDSD_MIPMAPCOUNT = 0x20000
DDPF_FOURCC = 0x4
DDPF_RGB = 0x40
DDPF_ALPHAPIXELS = 0x1


def parse_header(data):
    if data[:4] != DDS_MAGIC or len(data) < 128:
        raise ValueError("not a DDS file")
    (size, flags, height, width, pitch, depth, mips) = struct.unpack_from("<7I", data, 4)
    pf_size, pf_flags, fourcc, bits, rmask, gmask, bmask, amask = struct.unpack_from("<8I", data, 76)
    fcc = struct.pack("<I", fourcc)
    return {
        "width": width, "height": height, "mips": max(1, mips), "flags": flags,
        "pitch": pitch, "fourcc": fcc, "bits": bits,
        "rmask": rmask, "gmask": gmask, "bmask": bmask, "amask": amask,
        "pf_flags": pf_flags,
    }


def _block_count(w, h):
    return max(1, (w + 3) // 4), max(1, (h + 3) // 4)


def _rgb565(c):
    c = c.astype(np.uint32)
    r = ((c >> 11) & 31).astype(np.float32) * (255.0 / 31.0)
    g = ((c >> 5) & 63).astype(np.float32) * (255.0 / 63.0)
    b = (c & 31).astype(np.float32) * (255.0 / 31.0)
    return r, g, b


def decode_dxt_color(blk, dx, dy, dxt1=True):
    """blk: (N,8) uint8. returns (N,16,4) uint8 RGBA in block order (dy*4+dx)."""
    n = blk.shape[0]
    c0 = blk[:, 0].astype(np.uint32) | (blk[:, 1].astype(np.uint32) << 8)
    c1 = blk[:, 2].astype(np.uint32) | (blk[:, 3].astype(np.uint32) << 8)
    r0, g0, b0 = _rgb565(c0)
    r1, g1, b1 = _rgb565(c1)
    pal = np.zeros((n, 4, 4), dtype=np.float32)
    pal[:, 0, 0], pal[:, 0, 1], pal[:, 0, 2] = r0, g0, b0
    pal[:, 1, 0], pal[:, 1, 1], pal[:, 1, 2] = r1, g1, b1
    c0_gt = c0 > c1
    pal[:, 2, 0] = np.where(c0_gt, (2 * r0 + r1) / 3.0, (r0 + r1) / 2.0)
    pal[:, 2, 1] = np.where(c0_gt, (2 * g0 + g1) / 3.0, (g0 + g1) / 2.0)
    pal[:, 2, 2] = np.where(c0_gt, (2 * b0 + b1) / 3.0, (b0 + b1) / 2.0)
    pal[:, 3, 0] = np.where(c0_gt, (r0 + 2 * r1) / 3.0, 0.0)
    pal[:, 3, 1] = np.where(c0_gt, (g0 + 2 * g1) / 3.0, 0.0)
    pal[:, 3, 2] = np.where(c0_gt, (b0 + 2 * b1) / 3.0, 0.0)
    pal[:, :, 3] = 255.0
    if dxt1:
        # c0 <= c1: index 3 is transparent black
        pal[:, 3, 3] = np.where(c0_gt, 255.0, 0.0)
        pal[:, 3, 0:3] = np.where(c0_gt[:, None], pal[:, 3, 0:3], 0.0)
    else:
        pal[:, 3, 3] = 255.0
    idx = np.frombuffer(np.ascontiguousarray(blk[:, 4:8]).tobytes(), dtype=np.uint32).reshape(n)
    out = np.zeros((n, 16, 4), dtype=np.float32)
    for p in range(16):
        code = (idx >> (2 * p)) & 3
        out[:, p, :] = pal[np.arange(n), code]
    return out.astype(np.uint8)


def decode_dxt5_alpha(blk):
    """returns (N,16) uint8 alpha values."""
    n = blk.shape[0]
    a0 = blk[:, 0].astype(np.float32)
    a1 = blk[:, 1].astype(np.float32)
    bits = np.zeros(n, dtype=np.uint64)
    for i in range(6):
        bits |= blk[:, 2 + i].astype(np.uint64) << np.uint64(8 * i)
    pal = np.zeros((n, 8), dtype=np.float32)
    pal[:, 0] = a0
    pal[:, 1] = a1
    ge = a0 > a1
    for i in range(2, 8):
        eight = ((8 - i) * a0 + (i - 1) * a1) / 7.0     # a0 > a1: 6 interpolated values
        six = ((6 - i) * a0 + (i - 1) * a1) / 5.0       # a0 <= a1: 4 interpolated + 0 + 255
        six = np.where(i == 6, 0.0, np.where(i == 7, 255.0, six))
        pal[:, i] = np.where(ge, eight, six)
    out = np.zeros((n, 16), dtype=np.float32)
    for p in range(16):
        code = ((bits >> np.uint64(3 * p)) & np.uint64(7)).astype(np.int64)
        out[:, p] = pal[np.arange(n), code]
    return out.astype(np.uint8)


def decode_level(data, hdr, level=0):
    w, h, fcc, bits = hdr["width"], hdr["height"], hdr["fourcc"], hdr["bits"]
    off = 128
    for _ in range(level):
        off += _level_size(w, h, hdr)
        w = max(1, w // 2)
        h = max(1, h // 2)
    if fcc == b"DXT1" or fcc == b"DXT3" or fcc == b"DXT5":
        bw, bh = _block_count(w, h)
        n = bw * bh
        if fcc == b"DXT1":
            blk = np.frombuffer(data, dtype=np.uint8, count=n * 8, offset=off).reshape(n, 8)
            cols = decode_dxt_color(blk, bw, bh, dxt1=True)
        elif fcc == b"DXT3":
            blk = np.frombuffer(data, dtype=np.uint8, count=n * 16, offset=off).reshape(n, 16)
            cols = decode_dxt_color(np.ascontiguousarray(blk[:, 8:16]), bw, bh, dxt1=False)
            # DXT3: first 8 bytes are 16 explicit 4-bit alpha nibbles (low nibble first).
            nib = np.zeros((n, 16), dtype=np.float32)
            for p in range(16):
                byte = blk[:, p // 2]
                nib[:, p] = np.where(p % 2 == 0, byte & 15, byte >> 4) * 17.0
            cols[:, :, 3] = nib.astype(np.uint8)
        else:
            blk = np.frombuffer(data, dtype=np.uint8, count=n * 16, offset=off).reshape(n, 16)
            cols = decode_dxt_color(np.ascontiguousarray(blk[:, 8:16]), bw, bh, dxt1=False)
            cols[:, :, 3] = decode_dxt5_alpha(blk)
        img = np.zeros((bh * 4, bw * 4, 4), dtype=np.uint8)
        for by in range(bh):
            for bx in range(bw):
                b = by * bw + bx
                block = cols[b].reshape(4, 4, 4)
                img[by * 4:by * 4 + 4, bx * 4:bx * 4 + 4] = block
        return img[:h, :w]
    # uncompressed
    bpp = bits // 8
    if bpp not in (1, 2, 3, 4):
        raise ValueError("unsupported bpp %d" % bits)
    row = w * bpp
    arr = np.frombuffer(data, dtype=np.uint8, count=row * h, offset=off).reshape(h, row)
    px = arr.reshape(h, w, bpp)
    out = np.zeros((h, w, 4), dtype=np.uint8)
    if fcc == b"DXT2" or fcc == b"DXT4":
        raise ValueError("unsupported fourcc")
    if bpp == 4:
        if hdr["rmask"] == 0x00FF0000 and hdr["gmask"] == 0x0000FF00 and hdr["bmask"] == 0x000000FF:
            # BGRA in memory (little-endian A8R8G8B8 / X8R8G8B8)
            out[:, :, 0] = px[:, :, 2]
            out[:, :, 1] = px[:, :, 1]
            out[:, :, 2] = px[:, :, 0]
            out[:, :, 3] = px[:, :, 3] if hdr["amask"] else 255
        elif hdr["rmask"] == 0x000000FF and hdr["bmask"] == 0xFF000000:
            out[:] = px  # RGBA
        else:
            raise ValueError("unsupported 32-bit masks %08x %08x %08x %08x" % (hdr["rmask"], hdr["gmask"], hdr["bmask"], hdr["amask"]))
    elif bpp == 3:
        out[:, :, 0] = px[:, :, 2]
        out[:, :, 1] = px[:, :, 1]
        out[:, :, 2] = px[:, :, 0]
        out[:, :, 3] = 255
    elif bpp == 2:
        v = px[:, :, 0].astype(np.uint16) | (px[:, :, 1].astype(np.uint16) << 8)
        out[:, :, 0] = ((v >> 11) & 31) * 255 // 31
        out[:, :, 1] = ((v >> 5) & 63) * 255 // 63
        out[:, :, 2] = (v & 31) * 255 // 31
        out[:, :, 3] = 255
    else:
        raise ValueError("unsupported 8-bit indexed DDS")
    return out


def _level_size(w, h, hdr):
    fcc = hdr["fourcc"]
    if fcc in (b"DXT1",):
        bw, bh = _block_count(w, h)
        return bw * bh * 8
    if fcc in (b"DXT3", b"DXT5"):
        bw, bh = _block_count(w, h)
        return bw * bh * 16
    return w * h * (hdr["bits"] // 8)


def load_dds(path, level=0):
    with open(path, "rb") as f:
        data = f.read()
    hdr = parse_header(data)
    rgba = decode_level(data, hdr, level)
    return hdr, rgba


# ----------------------------------------------------------------------------
# DDS writing (A8R8G8B8 with mip chain)
# ----------------------------------------------------------------------------
def _encode_uncompressed(rgba, mip_count):
    """rgba uint8 (H,W,4) -> DDS bytes with full box-filtered mip chain."""
    h, w = rgba.shape[:2]
    levels = [rgba]
    cw, ch = w, h
    for _ in range(mip_count - 1):
        nw, nh = max(1, cw // 2), max(1, ch // 2)
        if nw == cw and nh == ch:
            break
        levels.append(_box_down(levels[-1]))
        cw, ch = nw, nh
    header = bytearray(128)
    header[0:4] = DDS_MAGIC
    flags = 0x1 | 0x2 | 0x4 | 0x1000 | 0x8 | 0x20000
    struct.pack_into("<7I", header, 4, 124, flags, h, w, w * 4, 0, len(levels))
    struct.pack_into("<8I", header, 76, 32, DDPF_RGB | DDPF_ALPHAPIXELS, 0, 32,
                     0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000)
    caps = 0x1000 | (0x400008 if len(levels) > 1 else 0)
    struct.pack_into("<5I", header, 108, caps, 0, 0, 0, 0)
    out = bytearray(header)
    for lv in levels:
        bgra = np.empty(lv.shape, dtype=np.uint8)
        bgra[:, :, 0] = lv[:, :, 2]
        bgra[:, :, 1] = lv[:, :, 1]
        bgra[:, :, 2] = lv[:, :, 0]
        bgra[:, :, 3] = lv[:, :, 3]
        out += bgra.tobytes()
    return bytes(out)


def _box_down(rgba):
    h, w = rgba.shape[:2]
    nh, nw = max(1, h // 2), max(1, w // 2)
    if h >= 2 and w >= 2:
        a = rgba[:nh * 2, :nw * 2].astype(np.uint16).reshape(nh, 2, nw, 2, 4).sum(axis=(1, 3))
        return ((a + 2) // 4).astype(np.uint8)
    return rgba[:nh, :nw].copy()


def _mip_count(w, h, mips):
    if not mips:
        return 1
    n = 0
    cw, ch = w, h
    while True:
        n += 1
        if cw == 1 and ch == 1:
            break
        cw, ch = max(1, cw // 2), max(1, ch // 2)
    return n


def _encode_compressed(rgba, mip_count, fourcc):
    """rgba uint8 (H,W,4) -> DDS bytes, DXT1 or DXT5 blocks with a full mip chain."""
    import dxtenc
    h, w = rgba.shape[:2]
    enc = dxtenc.encode_dxt5 if fourcc == b"DXT5" else dxtenc.encode_dxt1
    block_bytes = 16 if fourcc == b"DXT5" else 8
    levels = []
    lv = np.ascontiguousarray(rgba)
    cw, ch = w, h
    for _ in range(mip_count):
        levels.append(enc(lv))
        nw, nh = max(1, cw // 2), max(1, ch // 2)
        if nw == cw and nh == ch:
            break
        lv = _box_down(lv)
        cw, ch = nw, nh
    header = bytearray(128)
    header[0:4] = DDS_MAGIC
    flags = 0x1 | 0x2 | 0x4 | 0x80000 | 0x1000 | 0x20000
    top_pitch = max(1, (w + 3) // 4) * max(1, (h + 3) // 4) * block_bytes
    struct.pack_into("<7I", header, 4, 124, flags, h, w, top_pitch, 0, len(levels))
    struct.pack_into("<8I", header, 76, 32, DDPF_FOURCC, struct.unpack("<I", fourcc)[0], 0, 0, 0, 0, 0)
    caps = 0x1000 | (0x400008 if len(levels) > 1 else 0)
    struct.pack_into("<5I", header, 108, caps, 0, 0, 0, 0)
    return bytes(header) + b"".join(levels)


def save_dds(path, rgba, mips=True, fmt="argb"):
    """fmt: "argb" (A8R8G8B8), "dxt1" (opaque) or "dxt5" (alpha)."""
    rgba = np.ascontiguousarray(rgba)
    h, w = rgba.shape[:2]
    n = _mip_count(w, h, mips)
    if fmt == "argb":
        data = _encode_uncompressed(rgba, n)
    elif fmt == "dxt1":
        data = _encode_compressed(rgba, n, b"DXT1")
    elif fmt == "dxt5":
        data = _encode_compressed(rgba, n, b"DXT5")
    else:
        raise ValueError("unknown format %r" % (fmt,))
    with open(path, "wb") as f:
        f.write(data)


# ----------------------------------------------------------------------------
# CLI helpers
# ----------------------------------------------------------------------------
def cmd_info(files):
    for p in files:
        with open(p, "rb") as f:
            d = f.read()
        h = parse_header(d)
        fcc = h["fourcc"].decode("latin1").strip("\0") if h["fourcc"][:3] != b"\0\0\0" else "rgb%d" % h["bits"]
        print("%-24s %4dx%-4d mips=%-2d fmt=%-6s size=%d" % (os.path.basename(p), h["width"], h["height"], h["mips"], fcc, len(d)))


def cmd_png(src, dst, mip=0):
    hdr, rgba = load_dds(src, mip)
    Image.fromarray(rgba, "RGBA").save(dst)
    print("%s -> %s (%dx%d)" % (os.path.basename(src), dst, rgba.shape[1], rgba.shape[0]))


def cmd_sheet(src_dir, dst, cols=8, size=192):
    files = sorted(f for f in os.listdir(src_dir) if f.lower().endswith(".dds"))
    if not files:
        print("no dds files in", src_dir)
        return
    # decode all, sort by area descending
    items = []
    for fn in files:
        try:
            hdr, rgba = load_dds(os.path.join(src_dir, fn))
            items.append((hdr["width"] * hdr["height"], fn, hdr, rgba))
        except Exception as e:
            print("skip", fn, e)
    items.sort(key=lambda t: (-t[0], t[1]))
    rows = (len(items) + cols - 1) // cols
    cell_h = size + 16
    sheet = Image.new("RGB", (cols * size, rows * cell_h), (24, 24, 28))
    dr = ImageDraw.Draw(sheet)
    for i, (_, fn, hdr, rgba) in enumerate(items):
        im = Image.fromarray(rgba, "RGBA")
        # composite on checker-ish dark background
        bg = Image.new("RGBA", im.size, (40, 40, 48, 255))
        bg.alpha_composite(im)
        bg = bg.convert("RGB")
        bg.thumbnail((size, size), Image.LANCZOS)
        x = (i % cols) * size + (size - bg.width) // 2
        y = (i // cols) * cell_h + (size - bg.height) // 2
        sheet.paste(bg, (x, y))
        dr.text(((i % cols) * size + 3, (i // cols) * cell_h + size + 2), "%dx%d %s" % (hdr["width"], hdr["height"], fn[:8]), fill=(200, 200, 210))
    sheet.save(dst)
    print("sheet: %s (%dx%d) items=%d" % (dst, sheet.width, sheet.height, len(items)))


def cmd_frompng(src, dst, mips=False, fmt="argb"):
    im = Image.open(src).convert("RGBA")
    save_dds(dst, np.array(im), mips=mips, fmt=fmt)
    print("%s -> %s (%dx%d, mips=%s, fmt=%s)" % (src, dst, im.width, im.height, mips, fmt))


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 1
    cmd = argv[1]
    if cmd == "info":
        cmd_info(argv[2:])
    elif cmd == "png":
        cmd_png(argv[2], argv[3], int(argv[5]) if len(argv) > 5 and argv[4] == "--mip" else 0)
    elif cmd == "sheet":
        cols = int(argv[argv.index("--cols") + 1]) if "--cols" in argv else 8
        size = int(argv[argv.index("--size") + 1]) if "--size" in argv else 192
        cmd_sheet(argv[2], argv[3], cols, size)
    elif cmd == "frompng":
        cmd_frompng(argv[2], argv[3], "--mips" in argv,
                    argv[argv.index("--fmt") + 1] if "--fmt" in argv else "argb")
    else:
        print("unknown command", cmd)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
