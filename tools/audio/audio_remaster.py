"""RemyMaster audio remaster (traditional DSP only - no AI, no third-party code).

  * Rat\\MUSIC\\*.AIF  (Asobo IMA ADPCM 32 kHz stereo) -> 48 kHz / 16-bit PCM WAV
  * Rat\\MUSIC\\DIALOG\\01.SDX (mono 28 kHz IMA ADPCM, 270 lines) -> 48 kHz / 16-bit mono WAV

Chain: exact engine-equivalent ADPCM decode -> zero-phase FFT EQ (rumble HPF,
gentle high shelf) -> Kaiser-windowed polyphase sinc sample-rate conversion
(exact 3/2 for 32k->48k, 12/7 for 28k->48k) -> TPDF dither -> 16-bit PCM.

Usage: python audio_remaster.py <aif_copy_dir> <sdx_path> <out_dir_songs> <out_dir_dialog>
"""
import os, sys, math, wave, time
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from aif_decode_full import decode as aif_decode
from sdx_decode_all import decode_entry as sdx_decode_entry

# ---------------------------------------------------------------------------
# Polyphase windowed-sinc resampler (L/M rational)
# ---------------------------------------------------------------------------
def design_polyphase(L, M, K, fc_norm, beta=8.6):
    """Per-phase FIR taps for y[m] = sum_i x[i] * h[M*m - L*i] (intermediate rate L*fs).

    Returns L phases (p = (M*m) mod L): list of (qs, taps) with y[m] = sum_q x[base - q]*taps[q],
    base = (M*m - p) // L.  Each phase is normalized to unity DC gain.
    """
    n = np.arange(-K * L, K * L + 1, dtype=np.float64)
    h = 2.0 * fc_norm * np.sinc(2.0 * fc_norm * n) * np.kaiser(2 * K * L + 1, beta)
    h *= float(L) / h.sum()  # DC gain L on the zero-stuffed signal -> unity after phase norm
    phases = []
    for p in range(L):
        qs = np.arange(-K, K + 1)
        idx = p + L * qs + K * L
        ok = (idx >= 0) & (idx < len(h))
        qs, idx = qs[ok], idx[ok]
        c = h[idx].copy()
        c /= c.sum()
        phases.append((qs, c))
    return phases

def resample_frac(x, fs_in, L, M, K, cutoff_ratio=0.94, beta=8.6):
    fc = (fs_in / 2.0) * cutoff_ratio            # Hz
    fc_norm = fc / (fs_in * L)                     # cycles per intermediate sample
    phases = design_polyphase(L, M, K, fc_norm, beta)
    N = len(x)
    n_out = (N * L) // M
    y = np.empty(n_out, dtype=np.float64)
    pad = K + 2
    xp = np.concatenate([np.zeros(pad), x, np.zeros(pad + 2)])
    invM = pow(M, -1, L) if L > 1 else 0
    for p in range(L):
        # outputs m with M*m ≡ p (mod L)  ->  m ≡ p * M^-1 (mod L)
        m0 = (p * invM) % L
        ms = np.arange(m0, n_out, L)
        if len(ms) == 0:
            continue
        base = (M * ms - p) // L
        acc = np.zeros(len(ms), dtype=np.float64)
        qs, c = phases[p]
        for q, coef in zip(qs, c):
            acc += coef * xp[base - q + pad]
        y[ms] = acc
    return y

def fft_eq(x, fs, hpf=None, shelf=None):
    """Zero-phase FFT EQ. hpf=(fc, order); shelf=(fc, dB)."""
    n = len(x)
    X = np.fft.rfft(x)
    f = np.fft.rfftfreq(n, 1.0 / fs)
    g = np.ones_like(f)
    if hpf:
        fc, order = hpf
        g *= 1.0 / np.sqrt(1.0 + (fc / np.maximum(f, 1e-3)) ** (2 * order))
    if shelf:
        fc, db = shelf
        G = 10.0 ** (db / 20.0)
        r = (f / fc) ** 2
        g *= (1.0 + (G - 1.0) * r / (1.0 + r))
    return np.fft.irfft(X * g, n)

def to_i16(x, rng):
    # TPDF dither (+-1 LSB triangular) then round and clip
    d = (rng.random(len(x)) - rng.random(len(x))) * 0.5  # TPDF, +-0.5 LSB
    v = np.rint(x + d)
    return np.clip(v, -32768, 32767).astype(np.int16)

def write_wav(path, data_i16, fs, channels):
    w = wave.open(path, "wb")
    w.setnchannels(channels); w.setsampwidth(2); w.setframerate(fs)
    w.writeframes(data_i16.astype("<i2").tobytes())
    w.close()

def master_song(src, dst, rng):
    rate, raw, frames = aif_decode(src)
    assert rate == 32000
    a = np.frombuffer(raw, dtype="<i2").reshape(-1, 2).astype(np.float64) / 32768.0
    out = np.empty(((frames * 3) // 2, 2), dtype=np.int16)
    for c in range(2):
        x = a[:, c]
        x = fft_eq(x, rate, hpf=(20.0, 2), shelf=(8000.0, 1.5))
        y = resample_frac(x, rate, 3, 2, 40, cutoff_ratio=0.95)
        out[:len(y), c] = to_i16(y * 32768.0, rng)
    write_wav(dst, out, 48000, 2)
    return len(out) / 48000.0

def master_dialog(raw_i16, dst, rng, fs_in=28000):
    x = raw_i16.astype(np.float64) / 32768.0
    x = fft_eq(x, fs_in, hpf=(75.0, 2), shelf=(4500.0, 2.0))
    y = resample_frac(x, fs_in, 12, 7, 16, cutoff_ratio=0.95)
    out = to_i16(y * 32768.0, rng)
    write_wav(dst, out, 48000, 1)
    return len(out) / 48000.0

def main():
    aif_dir, sdx_path, out_songs, out_dlg = sys.argv[1:5]
    os.makedirs(out_songs, exist_ok=True); os.makedirs(out_dlg, exist_ok=True)
    rng = np.random.default_rng(20072007)
    t0 = time.time()
    names = sorted(f for f in os.listdir(aif_dir) if f.upper().endswith(".AIF"))
    for i, nm in enumerate(names):
        src = os.path.join(aif_dir, nm)
        dst = os.path.join(out_songs, os.path.splitext(nm)[0] + ".WAV")
        t1 = time.time()
        dur = master_song(src, dst, rng)
        print(f"[{i+1:2d}/{len(names)}] {nm} -> {os.path.basename(dst)}  {dur:6.2f}s @48k stereo  ({time.time()-t1:.1f}s)", flush=True)
    print("songs done in %.1fs" % (time.time() - t0), flush=True)
    if sdx_path and os.path.exists(sdx_path):
        import struct
        d = open(sdx_path, "rb").read()
        n, m, z0, z1 = struct.unpack_from("<4I", d, 0)
        t1 = time.time(); tot = 0.0
        for i in range(m):
            h, f, off, sz = struct.unpack_from("<4I", d, 16 + i * 16)
            pcm, frames = sdx_decode_entry(d, off, sz)
            raw = np.frombuffer(pcm, dtype="<i2")
            dur = master_dialog(raw, os.path.join(out_dlg, "dlg_%03d.wav" % i), rng)
            tot += dur
            if (i + 1) % 30 == 0:
                print(f"[dialog {i+1:3d}/{m}] {tot:.1f}s mastered ({time.time()-t1:.1f}s)", flush=True)
        print("dialog done: %d lines, %.1fs in %.1fs" % (m, tot, time.time() - t1), flush=True)
    print("total %.1fs" % (time.time() - t0), flush=True)

if __name__ == "__main__":
    main()
