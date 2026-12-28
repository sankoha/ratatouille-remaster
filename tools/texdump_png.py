import os, sys, csv, struct, collections
sys.path.insert(0, r'C:\Users\ICY\Documents\Default Project\ratatouille-remaster\tools')
import ddstool
from PIL import Image, ImageDraw
import numpy as np

TMP = os.path.join(os.environ['TEMP'], 'opencode')
td = r'C:\Users\ICY\Documents\Default Project\ratatouille-remaster\assets\texdump'
out = os.path.join(TMP, 'rt_png')
os.makedirs(out, exist_ok=True)
matched = set()
for r in csv.DictReader(open(os.path.join(TMP, 'texdump_map.csv'), encoding='utf-8')):
    matched.add(r['texdump_hash'])

items = []
for f in sorted(os.listdir(td)):
    if not f.lower().endswith('.dds'):
        continue
    hh = os.path.splitext(f)[0].lower()
    if hh in matched:
        continue
    p = os.path.join(td, f)
    b = open(p, 'rb').read()
    w, h = struct.unpack_from('<II', b, 12)
    fc = b[84:88].decode('latin1')
    try:
        hdr, rgba = ddstool.load_dds(p, 0)
        pp = os.path.join(out, 'rt_%s_%dx%d.png' % (hh, w, h))
        Image.fromarray(rgba, 'RGBA').save(pp)
        items.append((hh, w, h, fc, pp))
    except Exception as e:
        print('ERR', hh, e)

print('unmatched converted', len(items), collections.Counter((i[1], i[2]) for i in items))
# sheet
def sheet(sel, dst, cols=16, size=64, lines=12):
    n = len(sel)
    if not n: return
    rowsn = (n + cols - 1) // cols
    im = Image.new('RGB', (cols * size, rowsn * (size + lines)), (30, 30, 34))
    dr = ImageDraw.Draw(im)
    for i, it in enumerate(sel):
        x = (i % cols) * size; y = (i // cols) * (size + lines)
        t = Image.open(it[4]).convert('RGBA'); t.thumbnail((size - 2, size - 2), Image.LANCZOS)
        bg = Image.new('RGBA', t.size, (70, 70, 80, 255)); bg.alpha_composite(t)
        im.paste(bg.convert('RGB'), (x + (size - t.size[0]) // 2, y + (size - t.size[1]) // 2))
        dr.text((x + 2, y + size), '%s %dx%d' % (it[1], it[1], it[2]), fill=(225, 225, 225))
    im.save(dst); print(dst, im.size)

for k in range(0, len(items), 160):
    sheet(items[k:k+160], os.path.join(TMP, 'rt_sheet_%d.png' % (k // 160)))
items.sort(key=lambda t: (t[1], t[0]))
sheet(items, os.path.join(TMP, 'rt_sheet_all.png'), cols=20, size=48, lines=10)
