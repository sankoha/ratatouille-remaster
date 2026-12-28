"""Map patch sites in overlay.exe: file offset -> runtime RVA via PE sections,
then dump bytes at the key sites to confirm patch semantics. Recon only."""
import re, sys, struct
from pathlib import Path

EXE = Path(sys.argv[1])
d = EXE.read_bytes()

# ---- PE parsing -----------------------------------------------------------
e_lfanew = struct.unpack_from("<I", d, 0x3C)[0]
assert d[e_lfanew:e_lfanew + 4] == b"PE\0\0"
coff = e_lfanew + 4
nsec, opt_size = struct.unpack_from("<HH", d, coff + 2)[0], struct.unpack_from("<H", d, coff + 16)[0]
opt = coff + 20
image_base = struct.unpack_from("<I", d, opt + 28)[0]
size_of_image = struct.unpack_from("<I", d, opt + 56)[0]
sec_tbl = opt + opt_size
sections = []
for i in range(nsec):
    off = sec_tbl + i * 40
    name = d[off:off + 8].rstrip(b"\0").decode(errors="replace")
    vsize, vaddr, rsize, roff = struct.unpack_from("<IIII", d, off + 8)
    sections.append((name, vaddr, vsize, roff, rsize))
print(f"image_base={image_base:#x} size_of_image={size_of_image:#x} sections={len(sections)}")
for s in sections:
    print("  %-8s va=%#08x vsize=%#08x raw=%#08x rsize=%#08x" % s)

def fo2rva(fo):
    for name, va, vs, ro, rs in sections:
        if ro <= fo < ro + rs:
            return fo - ro + va
    raise ValueError(hex(fo))

def rva2fo(rva):
    for name, va, vs, ro, rs in sections:
        if va <= rva < va + max(vs, rs):
            return rva - va + ro
    raise ValueError(hex(rva))

def hd_fo(fo, n=32, label=""):
    rva = fo2rva(fo)
    print(f" {label:22s} fo={fo:#08x} rva={rva:#08x} va={image_base + rva:#010x}  {d[fo:fo+n].hex(' ')}")

# key sites by FILE OFFSET (from signature scan)
print("\n-- sites (fo -> rva)")
for fo, lab in [
    (0x670985, "cursor_hook(+0xC)"), (0x657E58, "custom_res"), (0x5FBD0B, "show_console"),
    (0x27A9D0, "setwindowpos_hook"), (0x274750, "patchWindowed"), (0x27A9D9, "winPosBorderless"),
    (0x27A9EF, "patchBorderless"), (0x2A91C6, "patchWindowKey"),
    (0x258D00, "notShowingWin"), (0x258D05, "initWinPos"),
    (0x254F52, "discBypass1"), (0x254FD7, "discBypass2"), (0x254FD7 + 0x3E, "discBypass3"),
    (0x1C8FF6, "discDirPtr"), (0x254D57 + 0x36, "dirOverwrite"),
    (0x180C7C, "fovOverflowBypass"), (0x30A7D8, "fovVal"), (0x30A7A4, "climbFov"), (0x30A798, "runSlideFov"),
    (0x2589D7, "removeFpsCap"), (0x26A2E4, "consolePatch"), (0x26A2E7, "consoleEnableHook"),
    (0x270983, "popup0"), (0x274738, "popup1"), (0x006DB0, "invertY"),
    (0x1599FE - 6, "autoSaveSite"), (0x278593, "fog"), (0x217655, "forceMaxLod"),
    (0x09CA91, "removeItemFreeze"), (0x002326, "defaultFar1"), (0x002337, "defaultFar2"),
    (0x30A5AE, "defaultFarVal+2"), (0x278FD3, "cull1"), (0x278FB1, "cull2"),
    (0x2175D2, "cull3"), (0x2175DF, "cull4"), (0x2EDB57, "cull5"), (0x2EDB57 + 0xA, "cull6"),
    (0x2792E7, "deferredCasterHook"), (0x1C6914, "fpsFix1"), (0x1C691E, "fpsFix2"),
    (0x254711, "cursorHide"), (0x20BA3C, "patchDrawFps"),
]:
    hd_fo(fo, 16, lab)

print("\n-- custom_res context (-16..+40)")
cr = 0x657E58
hd_fo(cr - 16, 56, "custom_res")

print("\n-- setwindowpos context")
hd_fo(0x27A9C8, 48, "setwindowpos-8")

print("\n-- discDir ptr")
ptr = struct.unpack_from("<I", d, 0x1C8FF7)[0]
print("  global ptr =", hex(ptr), "rva =", hex(ptr - image_base))
print("  target string:", d[rva2fo(ptr - image_base):rva2fo(ptr - image_base) + 48])

print("\n-- fov raw floats/doubles")
for fo, lab, fmt in ((0x30A7D8, "fov float", "<f"), (0x30A7A4, "climb float", "<f"), (0x30A798, "runslide double", "<d")):
    print(" ", lab, struct.unpack_from(fmt, d, fo)[0])
print("  defaultFar float:", struct.unpack_from("<f", d, 0x30A5B0)[0])

print("\n-- timers")
print("  fpsfix global ptr:", hex(struct.unpack_from("<I", d, 0x1C6916)[0]))
