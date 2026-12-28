"""Scan overlay.exe for RatataR-style signatures (reference only) and report
true RVAs + matched bytes, so we can build our own build table.

Usage: python verify_sigs.py <overlay.exe> <SignaturePatterns.hpp>
"""
import re
import sys
from pathlib import Path

EXE = Path(sys.argv[1])
HPP = Path(sys.argv[2])
data = EXE.read_bytes()
src = HPP.read_text(encoding="utf-8", errors="replace")

pat = re.compile(
    r"inline\s+constexpr\s+Signature<(\d+)>\s+(\w+)\s*\{\s*\.bytes\s*=\s*\{(.*?)\}\s*,\s*\.mask\s*=\s*\{(.*?)\}\s*\}\s*;",
    re.S,
)
sigs = {}
for m in pat.finditer(src):
    n = int(m.group(1)); name = m.group(2)
    by = [int(x.strip(), 0) for x in m.group(3).replace("\n", " ").split(",") if x.strip()]
    mk = [x.strip().strip("'") for x in m.group(4).replace("\n", " ").split(",") if x.strip()]
    if len(by) == n and len(mk) == n:
        sigs[name] = (by, mk)
print(f"parsed {len(sigs)} signatures; exe file size={len(data):#x}")

def build(by, mk):
    out = bytearray()
    for b, k in zip(by, mk):
        out += re.escape(bytes([b])) if k == "x" else b"."
    return re.compile(bytes(out), re.S)

order = [
 "hookAddressCursorSig","hookAddressSetWindowPosPushSig","hookAddressConsoleEnableSig","hookAddressShowConsoleSig",
 "hookAddressFpsFixSig","hFpsFix2CleanUpSig","hookAddressDeferredCasterDrawSig","patchCursorHideSig1","patchCursorHideSig2",
 "customResPatchSig","initialWindowPosPatchSig","notShowingWindowBeforeD3d9DeviceCreatedPatchSig","patchWindowedSig",
 "patchWindowPosBorderlessOrBorderSig","patchBorderlessSig","patchWindowKeySig","bypassDiscRequirementPatchSig1",
 "bypassDiscRequirementPatchSig2","discFileDirectorySig","discFileDirectoryOverwriteSig","bypassFovOverflowSig",
 "fovSig","climbFovSig","runSlideFovSig","patchConsoleSig","patchPopupMenuSig1","patchPopupMenuSig2","patchRemoveFpsCapSig",
 "patchInvertVerticalLookSig","patchAutoSaveSig","patchAllowEmptySaveNamesSig","patchAllowBannedSaveNamesSig",
 "patchAllowMultiInstancesSig1","patchAllowMultiInstancesSig2","patchFogSig","patchForceMaxLodSig","patchRemoveItemFreezingSig",
 "patchDefaultFarValueSig1","patchDefaultFarValueSig2","defaultFarValueSig","patchRemoveCullingSig1","patchRemoveCullingSig2",
 "patchRemoveCullingSig3","patchRemoveCullingSig4","patchRemoveCullingSig5","patchRemoveCullingSig6","patchNoBonksSig",
 "levelIdBaseSig","getIDSig","playerObjectsSig","systemDatasPtrSig","rdrPtrSig","classMgrPtrSig","getFontPtrSig","drawStringFnSig","patchDrawFpsSig",
]
res = {}
for name in order:
    if name not in sigs:
        print(f"MISSING-IN-HPP {name}"); continue
    hits = [m.start() for m in build(*sigs[name]).finditer(data)]
    res[name] = hits
    if hits:
        h = hits[0]
        print(f"{name:46s} n={len(hits):2d} rva={h:#08x} bytes: {data[h:h+14].hex(' ')}")
    else:
        print(f"{name:46s} n= 0")

cur_ok = bool(res.get("patchCursorHideSig1") or res.get("patchCursorHideSig2"))
optional = {"patchAllowMultiInstancesSig1", "patchAllowMultiInstancesSig2"}
missing = [n for n in order if n not in ("patchCursorHideSig1", "patchCursorHideSig2") and n not in optional and not res.get(n)]
print("\ncursor-hide ok:", cur_ok, "| missing required:", missing or "none")
print("VERDICT:", "OK" if cur_ok and not missing else "MISMATCH")
