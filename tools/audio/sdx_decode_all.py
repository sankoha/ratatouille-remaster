"""Decode all 270 dialog entries of 01.SDX (AIF mono IMA ADPCM: 32-byte prefix + 36-byte blocks, 64 frames/block @ 28 kHz)."""
import struct, sys, os, wave, math, time, glob
sys.path.insert(0, r"C:\Users\ICY\AppData\Local\Temp\opencode")
from aif_var import nibl

def decode_entry(d, off, sz):
    nb = (sz - 32) // 36
    base = off + 32
    out = bytearray(nb * 64 * 2)
    o = 0
    for b in range(nb):
        blk = d[base + b * 36: base + b * 36 + 36]
        p, idx = struct.unpack_from("<hB", blk, 0)
        if idx > 88: idx = 88
        struct.pack_into("<h", out, o, p); o += 2
        nl = 63
        for by in blk[4:]:
            for nib in (by & 0xF, by >> 4):
                if nl <= 0: break
                p, idx = nibl(p, idx, nib)
                struct.pack_into("<h", out, o, p); o += 2
                nl -= 1
    return out, nb * 64

if __name__ == "__main__":
    d = open(r"G:\Games\Ratatouille\Rat\MUSIC\DIALOG\01.SDX", "rb").read()
    n, m, z0, z1 = struct.unpack_from("<4I", d, 0)
    outdir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "wav_sdx")
    os.makedirs(outdir, exist_ok=True)
    t0 = time.time()
    tot = 0
    for i in range(m):
        h, f, off, sz = struct.unpack_from("<4I", d, 16 + i * 16)
        pcm, frames = decode_entry(d, off, sz)
        tot += frames
        w = wave.open(os.path.join(outdir, "dlg_%03d.wav" % i), "wb")
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(28000); w.writeframes(pcm); w.close()
    print("decoded", m, "entries,", round(tot / 28000, 2), "s,", round(time.time() - t0, 1), "s")
    # module check
    for mod in ("numpy", "scipy", "soundfile"):
        try:
            mm = __import__(mod); print(mod, getattr(mm, "__version__", "?"))
        except Exception as e:
            print(mod, "missing:", e)
