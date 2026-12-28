"""Write SHA-256 manifests for the pristine game backup.

Usage:
  python make_backup_manifest.py write <backup_dir> <out_manifest>
  python make_backup_manifest.py verify <backup_dir> <manifest>
  python make_backup_manifest.py diff <manifestA> <manifestB>   (compare two states, e.g. original vs remastered)

The manifest is a plain text file: "<sha256>  <relative/path>" per line, sorted by path.
Used to (1) prove the backup is untouched and (2) record original-vs-remastered
differences for the release notes / before-after gallery.
"""
import hashlib
import os
import sys


def sha256(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest().upper()


def walk(root: str):
    for base, _dirs, files in os.walk(root):
        for name in files:
            full = os.path.join(base, name)
            rel = os.path.relpath(full, root).replace("\\", "/")
            yield rel, full


def cmd_write(root: str, out: str):
    entries = sorted((rel, sha256(full)) for rel, full in walk(root))
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        for rel, digest in entries:
            f.write(f"{digest}  {rel}\n")
    print(f"wrote {len(entries)} entries to {out}")


def read_manifest(path: str):
    entries = {}
    with open(path, "r", encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if not line:
                continue
            digest, rel = line.split("  ", 1)
            entries[rel] = digest
    return entries


def cmd_verify(root: str, manifest: str):
    want = read_manifest(manifest)
    have = {rel: sha256(full) for rel, full in walk(root)}
    missing = sorted(set(want) - set(have))
    extra = sorted(set(have) - set(want))
    changed = sorted(r for r in set(want) & set(have) if want[r] != have[r])
    for r in missing:
        print("MISSING", r)
    for r in extra:
        print("EXTRA  ", r)
    for r in changed:
        print("CHANGED", r)
    print(f"{len(want)} files: {len(missing)} missing, {len(extra)} extra, {len(changed)} changed")
    return 0 if not (missing or extra or changed) else 1


def cmd_diff(man_a: str, man_b: str):
    a, b = read_manifest(man_a), read_manifest(man_b)
    added = sorted(set(b) - set(a))
    removed = sorted(set(a) - set(b))
    changed = sorted(r for r in set(a) & set(b) if a[r] != b[r])
    print(f"== added ({len(added)})")
    for r in added:
        print("  +", r)
    print(f"== removed ({len(removed)})")
    for r in removed:
        print("  -", r)
    print(f"== changed ({len(changed)})")
    for r in changed:
        print("  ~", r)
    return 0


if __name__ == "__main__":
    if len(sys.argv) < 4:
        print(__doc__)
        sys.exit(2)
    cmd = sys.argv[1]
    if cmd == "write":
        cmd_write(sys.argv[2], sys.argv[3])
    elif cmd == "verify":
        sys.exit(cmd_verify(sys.argv[2], sys.argv[3]))
    elif cmd == "diff":
        cmd_diff(sys.argv[2], sys.argv[3])
    else:
        print(__doc__)
        sys.exit(2)
