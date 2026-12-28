"""Optional _hd_ps2 pack builder: PS2 HD repaint textures matched to PC runtime textures.

Reads the perceptual-signature matches (ps2work/matches.pkl + pc_sigs.pkl),
picks one confident PS2 source per PC runtime texture and writes
<out>/<runtime_hash>.dds (4x PC size, DXT1/DXT5 + full mip chain) so the hook
can use it with REMYMASTER_TEXDIR=<suite>\\_hd_ps2.  Never touches _hd.

Usage: python ps2_pack.py [out_dir]
"""
import csv, os, pickle, shutil, sys, time, collections
import numpy as np
from PIL import Image

TOOLS = r'C:\Users\ICY\Documents\Default Project\ratatouille-remaster\tools'
sys.path.insert(0, TOOLS)
import ddstool
from upscale_tex import alpha_bleed

W = os.path.join(os.environ['TEMP'], 'opencode', 'ps2work')
R = r'G:\Games\Ratatouille\_extras\ps2_hd_packs\rar_hd\SLUS-21541\replacements'
P = r'G:\Games\Ratatouille\_extras\ps2_hd_packs\7z_pcs2\Ratatouille PCSX2 HD Pack\SLUS-21541\replacements'
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.environ['TEMP'], 'opencode', 'hd_ps2')

MAX_HAM = 8
MAX_CD = 25.0
# Signatures that are flat / near-flat and match several unrelated PC textures.
# 0258_CUTSCENE_MKSTA3_32x32 is flat white (mean 255, std 0.5) and maps to two
# runtime hashes ("a;b"), so it cannot be a hash-named override anyway.
FALSE_PC = {'RT_dcfb5acddc85d018_64x64.png', 'RT_97884f7bdf3fdb45_64x64.png',
            '0258_CUTSCENE_MKSTA3_32x32.png'}


def log(msg):
    print(time.strftime('%H:%M:%S'), msg, flush=True)


def pick():
    pc = pickle.load(open(os.path.join(W, 'pc_sigs.pkl'), 'rb'))
    rows = pickle.load(open(os.path.join(W, 'matches.pkl'), 'rb'))
    by_pc = {p['hash']: p for p in pc}
    best = {}
    for r in rows:
        if r['ham'] > MAX_HAM or r['cd'] > MAX_CD:
            continue
        if r['pc'] in FALSE_PC or ';' in r['pc_hash']:
            continue
        sc = r['ham'] + r['cd'] / 25.0
        k = r['pc_hash']
        if k not in best or sc < best[k][0]:
            best[k] = (sc, r)
    # one PS2 file per PC texture: if two PC textures claim the same PS2 file,
    # keep the clearly better one, drop it when the scores are within 1.0.
    claims = collections.defaultdict(list)
    for k, (sc, r) in best.items():
        claims[(r['src'], r['ps2'])].append((sc, k, r))
    chosen = {}
    dropped_shared = []
    for key, lst in claims.items():
        lst.sort(key=lambda x: x[0])
        if len(lst) == 1:
            chosen[lst[0][1]] = lst[0][2]
        elif lst[0][0] + 1.0 <= lst[1][0]:
            chosen[lst[0][1]] = lst[0][2]
            for sc, k, r in lst[1:]:
                dropped_shared.append((r['pc'], r['ps2'], r['ham'], r['cd'], 'ambiguous PS2 source'))
        else:
            for sc, k, r in lst:
                dropped_shared.append((r['pc'], r['ps2'], r['ham'], r['cd'], 'shared PS2 source'))
    return pc, by_pc, chosen, dropped_shared


def load_ps2(r):
    if r['src'] == 'png':
        p = os.path.join(P, r['ps2'])
        return np.asarray(Image.open(p).convert('RGBA'))
    p = os.path.join(R, r['ps2'])
    hdr, rgba = ddstool.load_dds(p)
    return rgba


def main():
    os.makedirs(OUT, exist_ok=True)
    pc, by_pc, chosen, dropped = pick()
    log(f'pc={len(pc)} chosen={len(chosen)} dropped_ambig={len(dropped)}')
    report = []
    counts = collections.Counter()
    total = 0
    t0 = time.time()
    for i, p in enumerate(pc):
        h = p['hash']
        r = chosen.get(h)
        if not r:
            continue
        tw, th = p['w'] * 4, p['h_px'] * 4
        try:
            rgba = load_ps2(r)
        except Exception as e:
            report.append((p['name'], h, 'ERR', r['src'], r['ps2'], r['ham'], f'{r["cd"]:.1f}', f'load: {e}'))
            continue
        src_h, src_w = rgba.shape[:2]
        if (src_w, src_h) != (tw, th):
            im = Image.fromarray(rgba, 'RGBA').resize((tw, th), Image.LANCZOS)
            rgba = np.asarray(im)
        rgba = np.array(rgba, dtype=np.uint8, copy=True)
        a = rgba[:, :, 3]
        amin = int(a.min())
        if amin == 255:
            fmt = 'dxt1'
            rgba[:, :, 3] = 255
            # PS2 overlays sometimes carry an all-zero alpha channel with DXT1
            # data; if every alpha is zero treat it as opaque colour.
        else:
            fmt = 'dxt5'
        if amin == 0 and int((a > 0).sum()) < 16:
            rgba[:, :, 3] = 255
            fmt = 'dxt1'
        elif amin < 255:
            # keep colour under transparency clean so mipmaps do not pick up
            # black halos (same trick as the AI pack).
            mask = (rgba[:, :, 3] > 0).astype(np.uint8) * 255
            if mask.any() and not mask.all():
                bled, _ = alpha_bleed(rgba[:, :, :3].astype(np.float32), mask)
                rgba[:, :, :3] = np.clip(bled + 0.5, 0, 255).astype(np.uint8)
        out_path = os.path.join(OUT, h + '.dds')
        ddstool.save_dds(out_path, rgba, mips=True, fmt=fmt)
        try:
            hdr, back = ddstool.load_dds(out_path)
            vnote = 'ok' if (hdr['width'], hdr['height']) == (tw, th) else f'VERIFY {hdr["width"]}x{hdr["height"]}'
        except Exception as e:
            vnote = f'VERIFY FAIL {e}'
        size = os.path.getsize(out_path)
        total += size
        counts[fmt] += 1
        report.append((p['name'], h, fmt, r['src'], r['ps2'], r['ham'], f'{r["cd"]:.1f}',
                       f'{r["ps2_w"]}x{r["ps2_h"]} -> {tw}x{th} {size}B {vnote}'))
        if (i + 1) % 20 == 0:
            log(f'  {i + 1}/{len(pc)}  packed={sum(counts.values())}  {total / 1e6:.0f} MB')

    with open(os.path.join(OUT, '_ps2_pack_report.csv'), 'w', newline='', encoding='utf-8') as f:
        w = csv.writer(f)
        w.writerow(['pc_file', 'runtime_hash', 'format', 'ps2_src', 'ps2_file', 'ham', 'cd', 'note'])
        w.writerows(report)
        for (pcname, ps2name, ham, cd, why) in dropped:
            w.writerow([pcname, '', 'SKIPPED', '', ps2name, ham, f'{cd:.1f}', why])
    log(f'done: packed={sum(counts.values())} formats={dict(counts)} out={total / 1e6:.1f} MB in {time.time() - t0:.1f}s')
    bad = [x for x in report if 'ERR' in x[2] or 'VERIFY' in x[-1]]
    for b in bad[:10]:
        log('  BAD ' + str(b))


if __name__ == '__main__':
    main()
