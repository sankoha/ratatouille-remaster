#!/usr/bin/env python3
"""RemyMaster cutscene remaster pipeline (offline build tool).

For each cutscene BIK:
  1. decode all frames with libbink bink_dump (PPM)
  2. convert PPM -> PNG (lossless)
  3. AI upscale 4x with realesrgan-ncnn-vulkan (RealESRGAN_General_x4_v3)
  4. convert 4x PNG -> JPEG q92 into G:\\Games\\Ratatouille\\_cutscenes\\<NAME>\\f<NNNNN>.jpg
Work dir is removed after each video. Re-running skips completed videos.
"""
import glob
import multiprocessing as mp
import os
import shutil
import struct
import subprocess
import sys
import time

from PIL import Image

G = r"G:\Games\Ratatouille"
VID = os.path.join(G, r"Rat\VIDEOS\NTSC")
FIN = os.path.join(G, "_cutscenes")
WORK = os.path.join(FIN, "_work")
T = os.path.join(os.environ["TEMP"], "opencode")
DUMP = os.path.join(T, r"libbink\build\bink_dump.exe")
NCNN = os.path.join(T, r"models\realesrgan\realesrgan-ncnn-vulkan.exe")
MD = os.path.join(T, r"models\cand")
MODEL = "RealESRGAN_General_x4_v3"
LOG = os.path.join(FIN, "_pipeline.log")
Q = 92


def log(msg):
    line = time.strftime("%H:%M:%S ") + str(msg)
    print(line, flush=True)
    os.makedirs(FIN, exist_ok=True)
    with open(LOG, "a", encoding="utf-8") as f:
        f.write(line + "\n")


def bik_info(path):
    b = open(path, "rb").read(32)
    d = struct.unpack_from("<8I", b, 0)
    return d[5], d[6], d[2]  # width, height, frames


def ppm_to_png(p):
    im = Image.open(p)
    im.save(p[:-4] + ".png", compress_level=1)
    return 1


def png_to_jpg(task):
    src, dst, q = task
    im = Image.open(src).convert("RGB")
    im.save(dst, "JPEG", quality=q, subsampling=2, optimize=False)
    return os.path.getsize(dst)


def process(name, pool):
    bik = os.path.join(VID, name + ".BIK")
    if not os.path.isfile(bik):
        log(f"{name}: missing BIK {bik}")
        return False
    w, h, frames = bik_info(bik)
    finaldir = os.path.join(FIN, name)
    have = len(glob.glob(os.path.join(finaldir, "f*.jpg"))) if os.path.isdir(finaldir) else 0
    if have == frames:
        log(f"{name}: already complete ({frames} frames)")
        return True
    wd = os.path.join(WORK, name)
    shutil.rmtree(wd, ignore_errors=True)
    ind = os.path.join(wd, "in")
    outd = os.path.join(wd, "out")
    os.makedirs(ind)
    os.makedirs(outd)
    t0 = time.time()
    r = subprocess.run([DUMP, "--frames", str(frames), bik, ind], capture_output=True, text=True)
    ppms = sorted(glob.glob(os.path.join(ind, "*.ppm")))
    if len(ppms) != frames:
        log(f"{name}: decode count mismatch {len(ppms)} vs {frames}; out={r.stdout[-200:]!r} err={r.stderr[-200:]!r}")
        return False
    log(f"{name}: decoded {frames} frames {w}x{h} in {time.time()-t0:.1f}s; PPM->PNG")
    t1 = time.time()
    pool.map(ppm_to_png, ppms, chunksize=16)
    for p in ppms:
        try:
            os.remove(p)
        except OSError:
            pass
    log(f"{name}: PNG done in {time.time()-t1:.1f}s; AI upscale x4 ({MODEL}) ...")
    t2 = time.time()
    rr = subprocess.run(
        [NCNN, "-i", ind, "-o", outd, "-m", MD, "-n", MODEL, "-s", "4", "-f", "png"],
        capture_output=True, text=True)
    pngs = sorted(glob.glob(os.path.join(outd, "*.png")))
    if len(pngs) != frames:
        log(f"{name}: ncnn output count mismatch {len(pngs)} vs {frames}; tail={rr.stderr[-300:]!r} {rr.stdout[-200:]!r}")
        return False
    log(f"{name}: AI done in {time.time()-t2:.1f}s ({time.time()-t2:.2f}s/frame); PNG->JPEG q{Q}")
    t3 = time.time()
    os.makedirs(finaldir, exist_ok=True)
    for p in glob.glob(os.path.join(finaldir, "f*.jpg")):
        os.remove(p)
    tasks = []
    for p in pngs:
        base = os.path.basename(p)
        idx = int(base.split("_")[1].split(".")[0])
        dst = os.path.join(finaldir, "f%05d.jpg" % (idx + 1))
        tasks.append((p, dst, Q))
    sizes = pool.map(png_to_jpg, tasks, chunksize=8)
    log(f"{name}: JPEG done in {time.time()-t3:.1f}s; {len(sizes)} frames, {sum(sizes)/1e6:.1f} MB total, avg {sum(sizes)/max(len(sizes),1)/1024:.0f} KB")
    shutil.rmtree(wd, ignore_errors=True)
    return True


def main():
    names = sys.argv[1:]
    if not names or names == ["--all"]:
        names = sorted(os.path.splitext(os.path.basename(p))[0] for p in glob.glob(os.path.join(VID, "*.BIK")))
    os.makedirs(WORK, exist_ok=True)
    ncpu = max(2, min(8, (os.cpu_count() or 4)))
    log(f"=== pipeline start names={names} cpus={ncpu}")
    ok = True
    with mp.Pool(ncpu) as pool:
        for name in names:
            try:
                if not process(name, pool):
                    ok = False
            except Exception as e:  # noqa
                log(f"{name}: EXCEPTION {e!r}")
                ok = False
    log(f"=== pipeline done ok={ok}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
