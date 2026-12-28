"""Build a contact sheet from probe_bb.ps1 frames (prefix_N.png).
usage: python make_bb_sheet.py <prefix> [out.png] [cols]
Only frames whose 64x36 thumbnail differs from the previous kept frame are shown."""
import sys, os, glob
from PIL import Image, ImageDraw

prefix = sys.argv[1]
out = sys.argv[2] if len(sys.argv) > 2 else prefix + "_sheet.png"
cols = int(sys.argv[3]) if len(sys.argv) > 3 else 4
fs = sorted(glob.glob(prefix + "_*.png"), key=lambda p: int(os.path.basename(p)[len(os.path.basename(prefix)) + 1:].split(".")[0]))
fs = [f for f in fs if not f.endswith("_sheet.png")]
sel, prev = [], None
for f in fs:
    try:
        im = Image.open(f).convert("RGB")
    except Exception as e:
        print("skip", f, e)
        continue
    t = im.resize((64, 36)).tobytes()
    if t != prev:
        sel.append(f)
        prev = t
print("frames:", len(fs), "unique:", [os.path.basename(s) for s in sel])
if not sel:
    sys.exit(0)
W, H = 480, 270
rows = (len(sel) + cols - 1) // cols
sheet = Image.new("RGB", (cols * W, rows * H), (20, 20, 20))
d = ImageDraw.Draw(sheet)
for i, f in enumerate(sel):
    im = Image.open(f).convert("RGB").resize((W, H))
    x, y = (i % cols) * W, (i // cols) * H
    sheet.paste(im, (x, y))
    d.rectangle([x, y, x + 90, y + 14], fill=(0, 0, 0))
    d.text((x + 3, y + 2), os.path.basename(f), fill=(255, 255, 0))
sheet.save(out)
print("sheet:", out, sheet.size)
