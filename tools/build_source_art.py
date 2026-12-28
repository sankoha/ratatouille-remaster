"""Builds the user-facing source-art handover folder for AI upscaling (chaiNNer).
Output: %TEMP%\\opencode\\source-art  (then copied to G:\\Games\\Ratatouille\\_source-art)
Inputs: %TEMP%\\opencode\\alltex\\manifest.csv, texdump_map.csv, rt_png\\*, DPC splash plates.
"""
import os, sys, csv, shutil, struct, collections, re
from PIL import Image, ImageDraw

TMP = os.path.join(os.environ['TEMP'], 'opencode')
ALL = os.path.join(TMP, 'alltex')
OUT = os.path.join(TMP, 'source-art')
INP = os.path.join(OUT, 'input')
SHEETS = os.path.join(OUT, 'contact_sheets')
UP = os.path.join(OUT, 'upscaled')
RAT = r'G:\Games\Ratatouille\Rat'

for d in (OUT, INP, SHEETS, UP):
    os.makedirs(d, exist_ok=True)
for d in (INP, SHEETS):
    for _f in os.listdir(d):
        try:
            os.remove(os.path.join(d, _f))
        except Exception:
            pass

KEEP = os.path.join(UP, '.keep')
open(KEEP, 'w').write('chaiNNer output goes here\n')

rows = list(csv.DictReader(open(os.path.join(ALL, 'manifest.csv'), encoding='utf-8')))
tdmap = collections.defaultdict(list)
for _r in csv.DictReader(open(os.path.join(TMP, 'texdump_map.csv'), encoding='utf-8')):
    tdmap[_r['id']].append(_r['texdump_hash'])

def packname(f):
    return re.sub(r'[^A-Za-z0-9]+', '', os.path.splitext(os.path.basename(f))[0]).upper()

def category(r):
    f = r['file']; i = int(r['id']); w = int(r['w'])
    if f == 'DATAS/HRRG.DPC' and w == 512:
        return 'CHAPTER_BG'
    if f == 'WORLD/MENU02.DPC' and w == 512:
        return 'MENU_BG'
    if f == 'DATAS/LRHR.DPC':
        return 'GALLERY_STILL'
    if f == 'DATAS/LRRG.DPC':
        return 'GALLERY_STILL'
    if f == 'DATAS/LRVD.DPC':
        return 'EXTRAS_CARD'
    if f.startswith('RTC/'):
        return 'CUTSCENE'
    if f.startswith('WORLD/'):
        return 'WORLD'
    if f.startswith('DATAS/P_'):
        return 'CHARACTER'
    return 'PACK'

man = []
used = set()

def add(src_png, name, kind, cat, idv, src, w, h, fmt, mips, nbytes, rt_loaded, rt_hash, note=''):
    dst = os.path.join(INP, name)
    if os.path.exists(src_png):
        shutil.copyfile(src_png, dst)
    else:
        print('MISSING', src_png)
    used.add(name)
    man.append(dict(file=name, kind=kind, id=idv, category=cat, source=src, width=w, height=h,
                    format=fmt, mips=mips, bytes=nbytes, runtime_loaded=rt_loaded,
                    runtime_hash=rt_hash, note=note))

for r in rows:
    i = int(r['id']); w = int(r['w']); h = int(r['h']); cat = category(r); pk = packname(r['file'])
    name = '%04d_%s_%s_%dx%d.png' % (i, cat, pk, w, h)
    m = tdmap.get(r['id'])
    add(r['png'], name, 'game-texture', cat, r['id'], r['file'] + '@' + r['offset'], w, h,
        r['format'], r['mips'], r['bytes'], 'yes' if m else 'no', ';'.join(m) if m else '')

# raw splash plates (uncompressed 512x512 RGB at 0x1000 inside these DPC blocks)
splash_files = [('SPLASH03', 'SPLASH03.DPC', 'ES'), ('SPLASH04', 'SPLASH04.DPC', 'DE'), ('SPLASH05', 'SPLASH05.DPC', 'IT'),
                ('SPLASH10', 'SPLASH10.DPC', 'EN_PC'), ('SPLASH3', 'SPLASH3.DPC', 'EN_CONSOLE')]
for n, (tag, fn, lang) in enumerate(splash_files, 1):
    p = os.path.join(RAT, 'DATAS', fn)
    b = open(p, 'rb').read()
    raw = b[0x1000:0x1000 + 0xc0000]
    if len(raw) != 0xc0000:
        print('short splash', fn); continue
    im = Image.frombytes('RGB', (512, 512), raw)
    tmp = os.path.join(TMP, 'splash_%s.png' % tag)
    im.save(tmp)
    name = 'SPLASH_PLATE_%02d_%s_%s_512x512.png' % (n, lang, tag.upper())
    add(tmp, name, 'splash-plate', 'SPLASH_PLATE', 'S%02d' % n, 'DATAS/' + fn + '@0x1000(raw RGB888)',
        512, 512, 'RGB888', 1, 0xc0000, 'no', '', 'uncompressed packaging/back-cover plate, 512x512 RGB')

# runtime-only textures dumped from the game (DDS mip0 only) that are not in the offline set
rtdir = os.path.join(TMP, 'rt_png')
rt = []
for f in sorted(os.listdir(rtdir)):
    if not f.endswith('.png'):
        continue
    m = re.match(r'rt_([0-9a-f]{16})_(\d+)x(\d+)\.png$', f)
    if not m:
        continue
    hh, w, h = m.group(1), int(m.group(2)), int(m.group(3))
    name = 'RT_%s_%dx%d.png' % (hh, w, h)
    add(os.path.join(rtdir, f), name, 'game-texture', 'WORLD_RUNTIME', 'RT', 'runtime texdump', w, h, 'DXT', 1, 0, 'yes', hh,
        'runtime texture (mip0 dump); not present as plain DDS in the DPC packs')
    rt.append((hh, w, h, os.path.join(rtdir, f)))

man.sort(key=lambda m: (m['category'], m['file']))
with open(os.path.join(OUT, 'manifest.csv'), 'w', newline='', encoding='utf-8') as f:
    wr = csv.DictWriter(f, fieldnames=['file', 'category', 'kind', 'id', 'source', 'width', 'height', 'format',
                                       'mips', 'bytes', 'runtime_loaded', 'runtime_hash', 'note'])
    wr.writeheader()
    for m in man:
        wr.writerow(m)

# contact sheets
def sheet(items, dst, cols=16, size=96, lines=12, title=None):
    if not items:
        return
    rowsn = (len(items) + cols - 1) // cols
    top = 22 if title else 0
    im = Image.new('RGB', (cols * size, top + rowsn * (size + lines)), (28, 28, 32))
    dr = ImageDraw.Draw(im)
    if title:
        dr.text((6, 5), title, fill=(255, 220, 120))
    for i, it in enumerate(items):
        x = (i % cols) * size; y = top + (i // cols) * (size + lines)
        try:
            t = Image.open(it[1]).convert('RGBA')
        except Exception:
            continue
        t.thumbnail((size - 2, size - 2), Image.LANCZOS)
        bg = Image.new('RGBA', t.size, (70, 70, 80, 255)); bg.alpha_composite(t)
        im.paste(bg.convert('RGB'), (x + (size - t.size[0]) // 2, y + (size - t.size[1]) // 2))
        dr.text((x + 2, y + size), it[0][:22], fill=(225, 225, 225))
    im.save(dst)

for old in os.listdir(ALL):
    if old.startswith('sheet_'):
        shutil.copyfile(os.path.join(ALL, old), os.path.join(SHEETS, old))

# curated sheets
chap = [(m['file'][:-4], os.path.join(INP, m['file'])) for m in man if m['category'] in ('CHAPTER_BG', 'MENU_BG')]
sheet(chap, os.path.join(SHEETS, 'CAT_chapter_and_menu_bg.png'), cols=5, size=320, lines=16, title='CHAPTER BACKGROUNDS (512x512) + MENU BACKDROP')
gal = [(m['file'][:-4], os.path.join(INP, m['file'])) for m in man if m['category'] in ('GALLERY_STILL', 'EXTRAS_CARD')]
sheet(gal, os.path.join(SHEETS, 'CAT_gallery_stills_and_extras.png'), cols=10, size=110, lines=12, title='GALLERY STILLS (64x64) + DVD EXTRAS CARDS (128x128)')
spl = [(m['file'][:-4], os.path.join(INP, m['file'])) for m in man if m['category'] == 'SPLASH_PLATE']
sheet(spl, os.path.join(SHEETS, 'CAT_splash_plates.png'), cols=5, size=320, lines=16, title='SPLASH PACKAGING PLATES (512x512, unmodified)')
if rt:
    rts = [('%s %dx%d' % (hh, w, h), p) for hh, w, h, p in sorted(rt, key=lambda t: (t[1], t[0]))]
    sheet(rts, os.path.join(SHEETS, 'CAT_runtime_only_textures.png'), cols=20, size=56, lines=10, title='RUNTIME-ONLY TEXTURES (mip0, 16..256px)')

# counts
cnt = collections.Counter(m['category'] for m in man)
print('total files', len(man))
for k, v in sorted(cnt.items()):
    print('  %-16s %d' % (k, v))
print('runtime_loaded yes:', sum(1 for m in man if m['runtime_loaded'] == 'yes'))
