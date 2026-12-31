#!/usr/bin/env python3
"""Check a RemyMaster diagnostics report and optional remymaster.log files.

Usage:
    python tools/check_build_report.py RemyMaster-diagnostics.txt [remymaster.log ...]

The report is the plain-text file written by "Save build report" in the
launcher or by RemyMaster-Doctor.exe. This script only reads hashes, sizes and
site counts - it never needs (or accepts) the game executable itself.
"""
import re
import sys

VERIFIED = {
    "93b29ac6df5f12a1c2af894cb2b44fe037d39e26c7fa08a50137410d4d943a47":
        "2007 PC no-CD variant (verified, 50/50 sites in 1.5; 49/49 in 1.2; 4/4 stability profiles)",
    "62488a0178be255bb15e37d2d88c90746b0f6602ddccd3340575e0728437ca73":
        "2007 PC original disc (verified, 49/50 sites in 1.5; 48/49 in 1.2; 4/4 stability profiles)",
}


def parse_report(text):
    out = {}
    m = re.search(r"size:\s*(\d+)\s+bytes\s+sha256:\s*([0-9a-fA-F]{64})", text)
    if m:
        out["size"] = int(m.group(1))
        out["sha256"] = m.group(2).lower()
    m = re.search(r"sites:\s*(\d+)/(\d+)\s+match", text)
    if m:
        out["sites_at_rva"], out["sites_total"] = int(m.group(1)), int(m.group(2))
    m = re.search(r"VERDICT:\s*(.+)", text)
    if m:
        out["verdict"] = m.group(1).strip()
    if "sha256" not in out:
        m = re.search(r"sha256\s+([0-9a-fA-F]{64})", text)
        if m:
            out["sha256"] = m.group(1).lower()
            m2 = re.search(r"(\d+)\s+bytes,\s*sha256\s+" + m.group(1), text)
            if m2:
                out["size"] = int(m2.group(1))
    return out


def parse_log(text):
    res = {}
    m = re.search(r"(?m)^(build:.*)$", text)
    if m:
        res["build"] = m.group(1).strip()
    m = re.search(r"done:\s*(\d+)\s+ok,\s*(\d+)\s+failed", text)
    if m:
        res["ok"], res["failed"] = int(m.group(1)), int(m.group(2))
    res["ready"] = bool(re.search(r"(?m)^READY\s*$", text))
    m = re.search(r"d3d9 device:\s*(\d+x\d+)", text)
    if m:
        res["device"] = m.group(1)
    res["safe_mode"] = "WARNING unknown build layout" in text
    res["compat"] = "compat_mode" in text and " ON:" in text
    return res


def main(argv):
    if len(argv) < 2:
        print(__doc__.strip())
        return 2
    report_path, logs = argv[1], argv[2:]
    try:
        report = open(report_path, encoding="utf-8", errors="replace").read()
    except OSError as exc:
        print("Cannot read report: %s" % exc)
        return 2
    info = parse_report(report)
    print("Report : %s" % report_path)
    if "sha256" not in info:
        print("  ERROR: no overlay.exe size/SHA-256 found - is this a RemyMaster-diagnostics.txt?")
        return 1
    print("  overlay.exe: %s bytes  sha256 %s" % (info.get("size", "?"), info["sha256"]))
    if "sites_at_rva" in info:
        print("  sites: %d/%d at the verified RVAs" % (info["sites_at_rva"], info["sites_total"]))
    if "verdict" in info:
        print("  verdict: %s" % info["verdict"])
    known = VERIFIED.get(info["sha256"])
    if known:
        print("  RESULT: %s" % known)
    else:
        print("  RESULT: NOT A VERIFIED BUILD YET")
        print("  Next step: open a GitHub issue and attach the report + logs. Do not upload overlay.exe.")
    for path in logs:
        try:
            log = open(path, encoding="utf-8", errors="replace").read()
        except OSError as exc:
            print("Log %s: cannot read (%s)" % (path, exc))
            continue
        l = parse_log(log)
        line = "Log %s: " % path
        parts = []
        if "build" in l:
            parts.append(l["build"])
        if "ok" in l:
            parts.append("done %d ok / %d failed" % (l["ok"], l["failed"]))
        parts.append("READY" if l["ready"] else "no READY")
        if "device" in l:
            parts.append("device " + l["device"])
        if l["safe_mode"]:
            parts.append("vanilla safe mode")
        if l["compat"]:
            parts.append("compatibility mode")
        print(line + "; ".join(parts))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
