"""Generate src/common/sites_table.h from the retail overlay.exe and hook.cpp.

Every runtime patch site named in hook.cpp (write_bytes / write_u16 /
write_u32 / install_hook) gets:
  - its retail RVA and overwrite/expected length,
  - a masked byte signature starting at the site (wildcards cover absolute
    image addresses and, in code after the site, relative branch offsets).

The hook uses the retail RVA first; the signature is only used to relocate a
site on builds with a different code layout (compat mode) and by the doctor
tool to diagnose unknown builds.

Usage: python tools/gen_sites.py [--exe <overlay.exe>] [--out <header>]
"""
import argparse
import re
import struct
from pathlib import Path

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_GRP_BRANCH_RELATIVE

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_EXE = Path(r"G:\Games\Ratatouille\Rat\overlay.exe")
DEFAULT_OUT = ROOT / "src" / "common" / "sites_table.h"
HOOK_CPP = ROOT / "src" / "hook" / "hook.cpp"

SIG_MAX = 96

# Sites patched inline (not through the named helpers in hook.cpp).
INLINE_SITES = [
    # name, rva, overwrite_len, expect_len, mode
    ("misc.no_autosave", 0x1599F8, 13, 13, "raw"),
]

# Support addresses (functions/data the hook needs but does not patch itself).
# Used only in compat mode to follow a shifted layout.
SUPPORT_SIGS = [
    ("support.timer_cleanup", 0x1C5170, 24),   # function called by the timer-stop stub
    ("support.action_merge_call", 0x2706D5, 16),  # call action_eval (callee = rel32 target)
]


def parse_pe(data):
    lf = struct.unpack_from("<I", data, 0x3C)[0]
    assert data[lf:lf + 4] == b"PE\0\0"
    nsec = struct.unpack_from("<H", data, lf + 6)[0]
    optsz = struct.unpack_from("<H", data, lf + 20)[0]
    opt = lf + 24
    image_base = struct.unpack_from("<I", data, opt + 28)[0]
    size_of_image = struct.unpack_from("<I", data, opt + 56)[0]
    sections = []
    sec_tbl = opt + optsz
    for i in range(nsec):
        o = sec_tbl + i * 40
        name = data[o:o + 8].rstrip(b"\0").decode(errors="replace")
        vsize, vaddr, raw_size, raw_off = struct.unpack_from("<IIII", data, o + 8)
        sections.append(dict(name=name, va=vaddr, vs=vsize, rs=raw_size, ro=raw_off))
    return image_base, size_of_image, sections


def split_args(text):
    args, cur, depth, in_str = [], [], 0, False
    for ch in text:
        if ch == '"':
            in_str = not in_str
        if not in_str:
            if ch in "([{":
                depth += 1
            elif ch in ")]}":
                depth -= 1
            elif ch == "," and depth == 0:
                args.append("".join(cur).strip())
                cur = []
                continue
        cur.append(ch)
    if "".join(cur).strip():
        args.append("".join(cur).strip())
    return args


def eval_int(expr):
    expr = expr.strip()
    m = re.fullmatch(r"(?:\(size_t\)|\(unsigned\)|\(DWORD\))?\s*(0x[0-9A-Fa-f]+|\d+)", expr)
    if not m:
        return None
    return int(m.group(1), 0)


def parse_hook_sites(hook_src):
    sites = {}
    for m in re.finditer(r"\b(write_bytes|write_u16|write_u32|install_hook)\(", hook_src):
        fn = m.group(1)
        # extract balanced argument text
        i = m.end()
        depth = 1
        in_str = False
        start = i
        while i < len(hook_src) and depth > 0:
            ch = hook_src[i]
            if ch == '"':
                in_str = not in_str
            elif not in_str:
                if ch == '(':
                    depth += 1
                elif ch == ')':
                    depth -= 1
            i += 1
        inner = hook_src[start:i - 1]
        args = split_args(inner)
        if len(args) < 3:
            continue
        nm = re.fullmatch(r'"([^"]+)"', args[0])
        rva = eval_int(args[1])
        if not nm or rva is None:
            continue
        name = nm.group(1)
        if fn == "write_bytes":
            if len(args) < 6:
                continue
            expect_len, overwrite_len, mode = eval_int(args[3]), eval_int(args[5]), "code"
        elif fn == "write_u16":
            expect_len, overwrite_len, mode = 2, 2, "raw"
        elif fn == "write_u32":
            if len(args) < 6:
                continue
            overwrite_len, expect_len, mode = eval_int(args[3]), eval_int(args[5]), "raw"
        else:  # install_hook
            if len(args) < 6:
                continue
            expect_len, overwrite_len, mode = eval_int(args[3]), eval_int(args[5]), "code"
        if expect_len is None or overwrite_len is None:
            print(f"WARN cannot evaluate lengths for {name}: {args}")
            continue
        if name in sites and sites[name]["rva"] != rva:
            print(f"WARN duplicate site name {name} at {rva:#x} and {sites[name]['rva']:#x}; keeping first")
            continue
        if name in sites:
            continue
        sites[name] = dict(name=name, rva=rva, expect_len=expect_len, overwrite_len=overwrite_len, mode=mode)
    for name, rva, ow, ex, mode in INLINE_SITES:
        sites.setdefault(name, dict(name=name, rva=rva, expect_len=ex, overwrite_len=ow, mode=mode))
    return sorted(sites.values(), key=lambda s: s["rva"])


class Image:
    def __init__(self, data):
        self.data = data
        self.image_base, self.size_of_image, self.sections = parse_pe(data)

    def fo(self, rva):
        for s in self.sections:
            if s["va"] <= rva < s["va"] + max(s["vs"], s["rs"]):
                off = rva - s["va"]
                if off >= s["rs"]:
                    return None
                return s["ro"] + off
        return None

    def read(self, rva, n):
        fo = self.fo(rva)
        if fo is None or fo + n > len(self.data):
            raise ValueError(f"rva {rva:#x} out of range")
        return self.data[fo:fo + n]

    def va_like(self, val):
        return self.image_base <= val < self.image_base + self.size_of_image


def mask_for(img, site, raw):
    length = len(raw)
    rva = site["rva"]
    if site["mode"] == "code":
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        md.detail = True
        insns = list(md.disasm(raw, img.image_base + rva))
        ok = bool(insns) and insns[0].address == img.image_base + rva and \
            sum(i.size for i in insns) == length
        if ok:
            mask = [1] * length
            for ins in insns:
                rel_off = ins.address - (img.image_base + rva)
                if rel_off + ins.size > length:
                    ok = False
                    break
                if ins.disp_size == 4:
                    val = struct.unpack_from("<I", raw, rel_off + ins.disp_offset)[0]
                    if img.va_like(val):
                        for k in range(4):
                            mask[rel_off + ins.disp_offset + k] = 0
                if ins.imm_size in (1, 2, 4) and ins.group(X86_GRP_BRANCH_RELATIVE):
                    # Context branches are wildcarded; a branch at the site
                    # itself keeps its displacement so the matched instruction
                    # still has the same control flow.
                    if rel_off != 0:
                        for k in range(ins.imm_size):
                            mask[rel_off + ins.imm_offset + k] = 0
            if ok:
                return mask
    # Raw/data mode (also the fallback when a code site does not start at an
    # instruction boundary): wildcard absolute image addresses.
    mask = [1] * length
    for off in range(0, length - 3):
        val = struct.unpack_from("<I", raw, off)[0]
        if img.va_like(val):
            for k in range(4):
                mask[off + k] = 0
    return mask


def find_hits(img, raw, mask):
    length = len(raw)
    first = next((i for i in range(length) if mask[i]), None)
    hits = []
    for s in img.sections:
        if s["rs"] < length:
            continue
        blob = img.data[s["ro"]:s["ro"] + s["rs"]]
        pos = 0
        while True:
            j = blob.find(bytes([raw[first]]), pos + first)
            if j < 0:
                break
            start = j - first
            pos = j + 1
            if start < 0 or start + length > len(blob):
                continue
            if all(blob[start + i] == raw[i] for i in range(length) if mask[i]):
                hits.append(s["va"] + start)
    return hits


def build_sig(img, site):
    rva = site["rva"]
    base_len = max(site["overwrite_len"], site["expect_len"])
    target = max(32, base_len + 16)
    length = target
    while length <= SIG_MAX:
        raw = img.read(rva, length)
        mask = mask_for(img, site, raw)
        hits = find_hits(img, raw, mask)
        if hits == [rva]:
            return raw, mask
        if not hits:
            raise RuntimeError(f"signature for {site['name']} does not match itself?!")
        length += 8
    raise RuntimeError(f"could not build unique signature for {site['name']} ({rva:#x}); hits={len(hits)}")


def fmt_bytes(bs):
    return ", ".join(f"0x{b:02X}" for b in bs)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default=str(DEFAULT_EXE))
    ap.add_argument("--hook", default=str(HOOK_CPP))
    ap.add_argument("--out", default=str(DEFAULT_OUT))
    args = ap.parse_args()
    data = Path(args.exe).read_bytes()
    img = Image(data)
    hook_src = Path(args.hook).read_text(encoding="utf-8", errors="replace")
    sites = parse_hook_sites(hook_src)
    entries = []
    for s in sites:
        raw, mask = build_sig(img, s)
        entries.append((s, raw, mask))
        print(f"{s['name']:26s} rva={s['rva']:#08x} ow={s['overwrite_len']:2d} ex={s['expect_len']:2d} "
              f"mode={s['mode']:4s} siglen={len(raw):2d} fixed={sum(mask)}/{len(mask)}")
    support = []
    for name, rva, length in SUPPORT_SIGS:
        st = dict(name=name, rva=rva, overwrite_len=length, expect_len=length, mode="raw")
        raw, mask = build_sig(img, st)
        support.append((st, raw, mask))
        print(f"{name:26s} rva={rva:#08x} support siglen={len(raw):2d} fixed={sum(mask)}/{len(mask)}")
    out = []
    out.append("// Auto-generated by tools/gen_sites.py - do not edit by hand.")
    out.append(f"// Source: overlay.exe size={len(data)}; {len(entries)} patch sites.")
    out.append("#pragma once")
    out.append(f"#define RM_SITE_SIG_MAX {SIG_MAX}")
    out.append("struct RmSiteDef {")
    out.append("    const char* name;")
    out.append("    unsigned long rva;")
    out.append("    unsigned short overwrite_len;")
    out.append("    unsigned short expect_len;")
    out.append("    unsigned short sig_len;")
    out.append("    unsigned char sig[RM_SITE_SIG_MAX];")
    out.append("    unsigned char mask[RM_SITE_SIG_MAX]; // 1 = compare byte, 0 = wildcard")
    out.append("};")
    out.append("static const RmSiteDef kRmSites[] = {")
    for s, raw, mask in entries:
        pad_sig = raw + b"\0" * (SIG_MAX - len(raw))
        pad_mask = bytes(mask) + b"\0" * (SIG_MAX - len(mask))
        out.append("    {")
        out.append(f'        "{s["name"]}", 0x{s["rva"]:06X}u, {s["overwrite_len"]}u, {s["expect_len"]}u, {len(raw)}u,')
        out.append("        { " + fmt_bytes(pad_sig) + " },")
        out.append("        { " + fmt_bytes(pad_mask) + " }")
        out.append("    },")
    out.append("};")
    out.append(f"static const int kRmSiteCount = {len(entries)};")
    out.append("static const RmSiteDef kRmSupportSites[] = {")
    for s, raw, mask in support:
        pad_sig = raw + b"\0" * (SIG_MAX - len(raw))
        pad_mask = bytes(mask) + b"\0" * (SIG_MAX - len(mask))
        out.append("    {")
        out.append(f'        "{s["name"]}", 0x{s["rva"]:06X}u, {s["overwrite_len"]}u, {s["expect_len"]}u, {len(raw)}u,')
        out.append("        { " + fmt_bytes(pad_sig) + " },")
        out.append("        { " + fmt_bytes(pad_mask) + " }")
        out.append("    },")
    out.append("};")
    out.append(f"static const int kRmSupportCount = {len(support)};")
    out.append("")
    outp = Path(args.out)
    outp.parent.mkdir(parents=True, exist_ok=True)
    outp.write_text("\n".join(out) + "\n", encoding="utf-8", newline="\n")
    print(f"wrote {outp} ({outp.stat().st_size} bytes, {len(entries)} sites)")


if __name__ == "__main__":
    main()
