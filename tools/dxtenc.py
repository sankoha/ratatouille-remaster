#!/usr/bin/env python3
"""Own-code DXT1 / DXT5 block compressor for the RemyMaster HD texture pack.

Vectorised numpy implementation (no third-party encoder). Colour blocks use a
PCA fit followed by two least-squares refinement passes; alpha blocks use the
8-value interpolation mode of DXT5. Good enough for upscaled source art (which
is smooth and low-frequency by nature) and small enough to audit.

API:
  encode_dxt1(rgba)  -> bytes  (opaque textures; 8 bytes / 4x4 block)
  encode_dxt5(rgba)  -> bytes  (textures with alpha; 16 bytes / 4x4 block)
  rgba is uint8 (H, W, 4); width/height need not be multiples of 4 (blocks are
  padded by edge replication, as the D3D runtime expects).
"""
import numpy as np

CHUNK = 8192


def _blocks(rgba):
    h, w = rgba.shape[:2]
    bh, bw = (h + 3) // 4, (w + 3) // 4
    ph, pw = bh * 4 - h, bw * 4 - w
    if ph or pw:
        rgba = np.pad(rgba, ((0, ph), (0, pw), (0, 0)), mode="edge")
    blk = rgba.reshape(bh, 4, bw, 4, 4).transpose(0, 2, 1, 3, 4).reshape(bh * bw, 16, 4)
    return np.ascontiguousarray(blk)


def _to565(c):
    """c: (..., 3) float RGB 0..255 -> uint16 RGB565."""
    c = np.clip(c + 0.5, 0, 255).astype(np.uint32)
    r = (c[..., 0] * 31 + 127) // 255
    g = (c[..., 1] * 63 + 127) // 255
    b = (c[..., 2] * 31 + 127) // 255
    return ((r << 11) | (g << 5) | b).astype(np.uint16)


def _from565(v):
    v = v.astype(np.uint32)
    r = ((v >> 11) & 31).astype(np.float32) * (255.0 / 31.0)
    g = ((v >> 5) & 63).astype(np.float32) * (255.0 / 63.0)
    b = (v & 31).astype(np.float32) * (255.0 / 31.0)
    return np.stack([r, g, b], axis=-1)


def _assign(px, pal, weights=(1.0, 1.0, 1.0)):
    """px (N,16,3), pal (N,4,3) -> idx (N,16), total squared error per block."""
    w = np.asarray(weights, dtype=np.float32)
    # distance (N,16,4): compute via squared expansion to keep memory low
    d = np.zeros((px.shape[0], px.shape[1], pal.shape[1]), dtype=np.float32)
    for ch in range(3):
        diff = px[:, :, ch, None] - pal[:, None, :, ch]
        d += (diff * diff) * w[ch]
    idx = d.argmin(axis=2).astype(np.uint8)
    err = d.min(axis=2).sum(axis=1)
    return idx, err


def _palette4(c0, c1):
    """c0, c1: (N,3) float decoded RGB565 -> (N,4,3) 4-colour palette (c0 > c1)."""
    p = np.empty((c0.shape[0], 4, 3), dtype=np.float32)
    p[:, 0] = c0
    p[:, 1] = c1
    p[:, 2] = (2.0 * c0 + c1) / 3.0
    p[:, 3] = (c0 + 2.0 * c1) / 3.0
    return p


def _fit_endpoints(px, idx):
    """Least squares endpoints: idx 0..3 map to c0, c1, 2/3+1/3, 1/3+2/3."""
    a = np.array([1.0, 0.0, 2.0 / 3.0, 1.0 / 3.0], dtype=np.float32)
    b = np.array([0.0, 1.0, 1.0 / 3.0, 2.0 / 3.0], dtype=np.float32)
    onehot = np.zeros((idx.shape[0], 16, 4), dtype=np.float32)
    np.put_along_axis(onehot, idx[:, :, None], 1.0, axis=2)
    aa = (onehot * (a * a)[None, None, :]).sum(axis=(1, 2))
    bb = (onehot * (b * b)[None, None, :]).sum(axis=(1, 2))
    ab = (onehot * (a * b)[None, None, :]).sum(axis=(1, 2))
    wa = (onehot * a[None, None, :]).sum(axis=2)            # (N,16)
    wb = (onehot * b[None, None, :]).sum(axis=2)
    ra = np.einsum("np,npc->nc", wa, px)
    rb = np.einsum("np,npc->nc", wb, px)
    det = aa * bb - ab * ab
    ok = det > 1e-6
    det = np.where(ok, det, 1.0)
    c0 = (bb[:, None] * ra - ab[:, None] * rb) / det[:, None]
    c1 = (aa[:, None] * rb - ab[:, None] * ra) / det[:, None]
    # degenerate blocks (all pixels one index): fall back to pixel min/max
    lo = px.min(axis=1)
    hi = px.max(axis=1)
    c0 = np.where(ok[:, None], c0, hi)
    c1 = np.where(ok[:, None], c1, lo)
    return np.clip(c0, 0, 255), np.clip(c1, 0, 255)


def _encode_color_blocks(px, dxt1_alpha=False):
    """px (N,16,3) float 0..255 -> (c0 uint16 (N,), c1 uint16 (N,), idx uint8 (N,16))."""
    n = px.shape[0]
    mean = px.mean(axis=1)
    cen = px - mean[:, None, :]
    # power iteration for the principal axis of the block
    axis = cen[:, 0, :] - cen[:, 1, :]          # corner-to-corner seed
    axis = axis + (cen[:, 2, :] - cen[:, 3, :]) * 0.5
    norm = np.linalg.norm(axis, axis=1, keepdims=True)
    axis = axis / np.maximum(norm, 1e-6)
    for _ in range(5):
        # cov = cen^T cen  (N,3,3);  axis <- cov @ axis
        cov = np.einsum("npc,npd->ncd", cen, cen)
        nxt = np.einsum("ncd,nd->nc", cov, axis)
        norm = np.linalg.norm(nxt, axis=1, keepdims=True)
        good = norm[:, 0] > 1e-4
        axis = np.where(good[:, None], nxt / np.maximum(norm, 1e-6), axis)
    proj = np.einsum("npc,nc->np", cen, axis)
    imax = proj.argmax(axis=1)
    imin = proj.argmin(axis=1)
    ar = np.arange(n)
    hi = px[ar, imax]
    lo = px[ar, imin]

    # initial candidate: PCA endpoints
    q_hi = _to565(hi)
    q_lo = _to565(lo)
    swap = q_hi < q_lo
    c0q = np.where(swap, q_lo, q_hi)
    c1q = np.where(swap, q_hi, q_lo)
    pal = _palette4(_from565(c0q), _from565(c1q))
    idx, err = _assign(px, pal)

    # two least-squares refinement passes
    for _ in range(2):
        c0f, c1f = _fit_endpoints(px, idx)
        q0 = _to565(c0f)
        q1 = _to565(c1f)
        swap = q0 < q1
        n0 = np.where(swap, q1, q0)
        n1 = np.where(swap, q0, q1)
        npal = _palette4(_from565(n0), _from565(n1))
        nidx, nerr = _assign(px, npal)
        better = nerr < err
        c0q = np.where(better, n0, c0q)
        c1q = np.where(better, n1, c1q)
        idx = np.where(better[:, None], nidx, idx)
        err = np.where(better, nerr, err)
        pal = np.where(better[:, None, None], npal, pal)

    # make sure c0 > c1 (4-colour mode); if equal, nudge so the block stays legal
    eq = c0q == c1q
    if eq.any():
        c0q = np.where(eq & (c0q < 0xFFFF), c0q + 1, c0q)
        c1q = np.where(eq & (c0q == c1q), np.maximum(c1q.astype(np.int32) - 1, 0).astype(np.uint16), c1q)
        eq2 = c0q == c1q
        c0q = np.where(eq2, np.minimum(c0q.astype(np.int32) + 1, 0xFFFF).astype(np.uint16), c0q)
    # a DXT1 transparent block would need c0 <= c1; we never produce one
    return c0q, c1q, idx


def _pack_indices(idx, bits):
    n = idx.shape[0]
    if bits == 2:
        v = np.zeros(n, dtype=np.uint32)
        for p in range(16):
            v |= idx[:, p].astype(np.uint32) << np.uint32(2 * p)
        return v.view(np.uint8).reshape(n, 4)
    v = np.zeros(n, dtype=np.uint64)
    for p in range(16):
        v |= idx[:, p].astype(np.uint64) << np.uint64(3 * p)
    out = np.zeros((n, 6), dtype=np.uint8)
    for i in range(6):
        out[:, i] = ((v >> np.uint64(8 * i)) & np.uint64(0xFF)).astype(np.uint8)
    return out


def _encode_alpha_blocks(alpha):
    """alpha (N,16) float 0..255 -> (a0 (N,), a1 (N,), idx (N,16) uint8)."""
    n = alpha.shape[0]
    a0 = np.clip(alpha.max(axis=1) + 0.5, 0, 255).astype(np.int32)
    a1 = np.clip(alpha.min(axis=1) + 0.5, 0, 255).astype(np.int32)
    # if rounding collapsed the range, keep it legal (a0 >= a1)
    a1 = np.minimum(a1, a0)
    # 8-value mode palette (a0 > a1); when a0 == a1 every palette entry is a0
    pal = np.zeros((n, 8), dtype=np.float32)
    pal[:, 0] = a0.astype(np.float32)
    pal[:, 1] = a1.astype(np.float32)
    for i in range(2, 8):
        pal[:, i] = ((8 - i) * a0.astype(np.float32) + (i - 1) * a1.astype(np.float32)) / 7.0
    d = (alpha[:, :, None] - pal[:, None, :]) ** 2
    idx = d.argmin(axis=2).astype(np.uint8)
    # blocks where a0 == a1: index 0 only
    eq = (a0 == a1)[:, None]
    idx = np.where(eq, 0, idx)
    return a0.astype(np.uint8), a1.astype(np.uint8), idx


def _out_dxt1(rgba):
    blk = _blocks(rgba)
    n = blk.shape[0]
    out = np.empty((n, 8), dtype=np.uint8)
    for s in range(0, n, CHUNK):
        e = min(n, s + CHUNK)
        px = blk[s:e, :, :3].astype(np.float32)
        c0, c1, idx = _encode_color_blocks(px)
        out[s:e, 0:2] = c0.astype("<u2").view(np.uint8).reshape(-1, 2)
        out[s:e, 2:4] = c1.astype("<u2").view(np.uint8).reshape(-1, 2)
        out[s:e, 4:8] = _pack_indices(idx, 2)
    return out.tobytes()


def _out_dxt5(rgba):
    blk = _blocks(rgba)
    n = blk.shape[0]
    out = np.empty((n, 16), dtype=np.uint8)
    for s in range(0, n, CHUNK):
        e = min(n, s + CHUNK)
        px = blk[s:e, :, :3].astype(np.float32)
        al = blk[s:e, :, 3].astype(np.float32)
        a0, a1, aidx = _encode_alpha_blocks(al)
        out[s:e, 0] = a0
        out[s:e, 1] = a1
        out[s:e, 2:8] = _pack_indices(aidx, 3)
        c0, c1, idx = _encode_color_blocks(px)
        out[s:e, 8:10] = c0.astype("<u2").view(np.uint8).reshape(-1, 2)
        out[s:e, 10:12] = c1.astype("<u2").view(np.uint8).reshape(-1, 2)
        out[s:e, 12:16] = _pack_indices(idx, 2)
    return out.tobytes()


def encode_dxt1(rgba):
    rgba = np.ascontiguousarray(rgba, dtype=np.uint8)
    return _out_dxt1(rgba)


def encode_dxt5(rgba):
    rgba = np.ascontiguousarray(rgba, dtype=np.uint8)
    return _out_dxt5(rgba)
