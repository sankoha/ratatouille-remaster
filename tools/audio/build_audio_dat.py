# Build audio_hq.dat for the in-game hook.
# Layout (little-endian):
#   header: u32 magic=0x51515548 "HUQ"? , u32 nclips(=288), u32 nblocks
#   clips:  nclips * { float gain, float offset }   (for clipId 0..nclips-1)
#   blocks: nblocks * { u64 hash, u16 clipId }  sorted by hash
# Block = raw compressed ADPCM block: AIF=72 bytes (stereo), SDX=36 bytes (mono).
# A clip's block i = raw block bytes -> FNV1a64 -> (clipId).
# gain/offset: mastered[i] ~= decoded[i]*gain + offset  (late squares over the clip).
import struct, wave, numpy as np, os, glob, csv

FNV1A64_OFF = 0xcbf29ce484222325
FNV1A64_PRM = 0x100000001b3
def fnv1a64(b):
    h = FNV1A64_OFF
    for bb in b:
        h ^= bb
        h = (h * FNV1A64_PRM) & 0xFFFFFFFFFFFFFFFF
    return h

def load_pcm(path):
    w = wave.open(path, "rb"); n = w.getnframes()
    x = np.frombuffer(w.readframes(n), dtype="<i2").astype(np.int64)
    w.close()
    return x

game = r"G:\Games\Ratatouille\Rat\MUSIC"
orig_music = r"C:\Users\ICY\AppData\Local\Temp\opencode\wav_aif"
orig_dlg   = r"C:\Users\ICY\AppData\Local\Temp\opencode\wav_sdx"
master     = r"C:\Users\ICY\AppData\Local\Temp\opencode\audio_master"

clips = []          # (name, block_size, list_of_blocks, gain, offset)
blocks = []         # (hash, clipId)

def mono_or_stereo(base):  # crude: wav_sdx mono, wav_aif stereo
    return 1 if base.startswith("dlg_") else 2

# order: music (names), then dialog
music_names = sorted(os.path.basename(f)[:-4] for f in glob.glob(os.path.join(game, "*.AIF")))
count = 0
for name in music_names:
    bs = 72
    raw = open(os.path.join(game, name + ".AIF"), "rb").read()
    nblocks = (len(raw) - 20) // bs
    bset = [raw[20 + i * bs: 20 + (i + 1) * bs] for i in range(nblocks)]
    # gain/offset
    o = load_pcm(os.path.join(orig_music, name + ".wav"))
    m = load_pcm(os.path.join(master, name + ".wav"))
    assert len(o) == len(m), (name, len(o), len(m))
    # least squares m ~= o*g + b
    A = np.stack([o.astype(np.float64), np.ones(len(o), dtype=np.float64)], axis=1)
    sol, *_ = np.linalg.lstsq(A, m.astype(np.float64), rcond=None)
    g = float(sol[0]); b = float(sol[1])
    clips.append((name, bs, len(bset), g, b))
    for blk in bset:
        blocks.append((fnv1a64(blk), count))
    count += 1

dlg_num = 270
for i in range(dlg_num):
    bs = 36
    nm = "dlg_%03d" % i
    # need raw blocks: from 01.SDX. Re-parse here by matching size with the mastered lengths.
    o = load_pcm(os.path.join(orig_dlg, nm + ".wav"))
    m = load_pcm(os.path.join(master, nm + ".wav"))
    assert len(o) == len(m)
    A = np.stack([o.astype(np.float64), np.ones(len(o), dtype=np.float64)], axis=1)
    sol, *_ = np.linalg.lstsq(A, m.astype(np.float64), rcond=None)
    clips.append((nm, bs, len(o) // 64, float(sol[0]), float(sol[1])))
    # blocks must come from SDX; parse SDX entries in order
    count += 1

print("clips:", len(clips), "music first/last sample counts set; dialog blocks filled below")

# Now parse SDX to get dialog blocks in clip order matching dlg_000..dlg_269
sdx = open(os.path.join(game, "DIALOG", "01.SDX"), "rb").read()
n, m, _, _ = struct.unpack_from("<4I", sdx, 0)
entries = [struct.unpack_from("<4I", sdx, 16 + i * 16) for i in range(m)]
for i, (h, f, off, sz) in enumerate(entries):
    nb = (sz - 32) // 36
    base = off + 32
    for b in range(nb):
        blocks.append((fnv1a64(sdx[base + b * 36: base + (b + 1) * 36]), 18 + i))

blocks.sort(key=lambda t: t[0])
# dedup: keep first occurrence per hash (silence maps to whichever came first is fine)
uniq = []
seen = set()
for hv, ci in blocks:
    if hv not in seen:
        seen.add(hv); uniq.append((hv, ci))
print("total blocks:", len(blocks), "unique:", len(uniq))

out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "audio_hq.dat")
with open(out, "wb") as f:
    f.write(struct.pack("<3I", 0x51515548, len(clips), len(uniq)))
    for name, bs, nblk, g, b in clips:
        f.write(struct.pack("<ff", g, b))
    for hv, ci in uniq:
        f.write(struct.pack("<QH", hv, ci))
print("wrote", out, os.path.getsize(out), "bytes")
print("sample gains:", [(c[0], round(c[3], 3), round(c[4], 1)) for c in clips[:4]])