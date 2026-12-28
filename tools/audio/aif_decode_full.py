"""Decode Ratatouille .AIF (Asobo IMA ADPCM, 72-byte blocks) to PCM16 WAV.
Layout confirmed from overlay.exe decoder 0x67d5d0 / tables 0x731f20/0x731f40:
  file header 20 bytes: u16 0x69, u16 channels, u32 rate, u32 ?, u16 block=72, u16 ?, u16 ?, u16 64
  block: int16 predL, u8 idxL, u8 pad, int16 predR, u8 idxR, u8 pad,
         then 8 groups of (4 bytes L, 4 bytes R); each byte = 2 nibbles (low first).
  output per block: predictor frame + 63 nibble frames = 64 frames (64th nibble is padding 0).
"""
import struct, sys, os, math, wave, time, glob

IMA_STEP = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
IMA_IDX = [-1,-1,-1,-1,2,4,6,8]

def decode(path):
    d = open(path, "rb").read()
    magic, nch, rate, avg, block, b2, b3, spb = struct.unpack_from("<HHIIHHHH", d, 0)
    assert magic == 0x69 and block == 72 and nch == 2, (hex(magic), block, nch)
    nb = (len(d) - 20) // 72
    out = bytearray(nb * 64 * 4)
    step_t, idx_t = IMA_STEP, IMA_IDX
    o = 0
    for b in range(nb):
        base = 20 + b * 72
        pL, iL = struct.unpack_from("<hB", d, base)
        pR, iR = struct.unpack_from("<hB", d, base + 4)
        if iL > 88: iL = 88
        if iR > 88: iR = 88
        struct.pack_into("<hh", out, o, pL, pR); o += 4
        nl = 63
        dp = base + 8
        for g in range(8):
            for c in range(2):
                if c == 0:
                    p, i = pL, iL
                else:
                    p, i = pR, iR
                n = 8 if nl >= 8 else nl
                for k in range(4):
                    by = d[dp]; dp += 1
                    for nib in (by & 0xF, by >> 4):
                        if n <= 0:
                            break
                        step = step_t[i]
                        diff = step >> 3
                        if nib & 4:
                            diff += step
                        if nib & 2:
                            diff += step >> 1
                        if nib & 1:
                            diff += step >> 2
                        if nib & 8:
                            p -= diff
                        else:
                            p += diff
                        if p > 32767: p = 32767
                        elif p < -32768: p = -32768
                        i += idx_t[nib & 7]
                        if i < 0: i = 0
                        elif i > 88: i = 88
                        if c == 0:
                            struct.pack_into("<h", out, o, p); o += 2
                            struct.pack_into("<h", out, o, 0); o += 2  # placeholder R
                        else:
                            struct.pack_into("<h", out, o - 2, p)
                        n -= 1
                if c == 0:
                    nl = n
                    pL, iL = p, i
                else:
                    pR, iR = p, i
    return rate, out, nb * 64

def stats(out, rate, frames):
    import array
    a = array.array("h"); a.frombytes(out)
    clip = 0; peak = 0; dc = 0
    step = max(1, frames // 200000)
    for i in range(0, frames, step):
        for c in (0, 1):
            v = a[2 * i + c]
            if v >= 32767 or v <= -32768: clip += 1
            if abs(v) > peak: peak = abs(v)
            dc += v
    n = len(range(0, frames, step)) * 2
    return peak, clip, round(dc / n, 2)

if __name__ == "__main__":
    src = sys.argv[1] if len(sys.argv) > 1 else r"G:\Games\Ratatouille\Rat\MUSIC"
    outdir = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "wav_aif")
    os.makedirs(outdir, exist_ok=True)
    files = sorted(glob.glob(os.path.join(src, "*.AIF")))
    for f in files:
        t0 = time.time()
        rate, out, frames = decode(f)
        w = wave.open(os.path.join(outdir, os.path.basename(f)[:-4] + ".wav"), "wb")
        w.setnchannels(2); w.setsampwidth(2); w.setframerate(rate); w.writeframes(out); w.close()
        pk, clip, dc = stats(out, rate, frames)
        print(f"{os.path.basename(f):14s} rate={rate} frames={frames} dur={frames/rate:7.2f}s peak={pk} clip={clip} dc={dc} {time.time()-t0:.1f}s")
