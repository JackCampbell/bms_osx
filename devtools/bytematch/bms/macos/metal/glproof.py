#!/usr/bin/env python3
"""Show that the GL path's modules are unchanged: compare two staged/built game trees section by section.

usage: glproof.py <baseline-game-dir> <new-game-dir> [--skip name ...]

Whole Mach-O files differ between builds even when the code is the same (LC_UUID and the debug map's object
paths and times), so each module is compared by the bytes of its __TEXT and __DATA* sections and by its
exported symbols. Prints one line per module: identical, or which sections differ.
"""
import argparse, hashlib, struct, subprocess, sys
from pathlib import Path

LC_SEGMENT_64 = 0x19


def sections(path):
    data = path.read_bytes()
    magic, cputype, cpusub, ftype, ncmds, sizeofcmds, flags, _ = struct.unpack_from("<IiiIIIII", data, 0)
    if magic != 0xfeedfacf:
        raise ValueError(f"{path}: not a thin 64-bit Mach-O")
    off = 32
    out = {}
    for _ in range(ncmds):
        cmd, cmdsize = struct.unpack_from("<II", data, off)
        if cmd == LC_SEGMENT_64:
            segname = data[off + 8:off + 24].rstrip(b"\0").decode()
            nsects = struct.unpack_from("<I", data, off + 64)[0]
            s = off + 72
            for _ in range(nsects):
                sectname = data[s:s + 16].rstrip(b"\0").decode()
                addr, size, offset = struct.unpack_from("<QQI", data, s + 32)
                stype = struct.unpack_from("<I", data, s + 64)[0] & 0xff
                if segname.startswith(("__TEXT", "__DATA")) and stype not in (0x1, 0xc, 0x12):  # skip zerofill
                    out[f"{segname},{sectname}"] = hashlib.sha256(data[offset:offset + size]).hexdigest()
                elif segname.startswith(("__TEXT", "__DATA")):
                    out[f"{segname},{sectname}"] = f"zerofill {size}"
                s += 80
        off += cmdsize
    return out


def exports(path):
    r = subprocess.run(["nm", "-gU", "-j", str(path)], capture_output=True, text=True)
    return hashlib.sha256("\n".join(sorted(r.stdout.split())).encode()).hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("base", type=Path)
    ap.add_argument("new", type=Path)
    a = ap.parse_args()
    mods = sorted(p.relative_to(a.base) for p in a.base.rglob("*")
                  if p.is_file() and not p.is_symlink() and (p.suffix == ".dylib" or p.name in ("bms_osx", "srcds_osx"))
                  and "thirdparty" not in p.parts)
    same = diff = missing = 0
    for rel in mods:
        b, n = a.base / rel, a.new / rel
        if not n.exists():
            print(f"missing   {rel}")
            missing += 1
            continue
        try:
            sb, sn = sections(b), sections(n)
        except ValueError as e:
            print(f"skip      {rel}: {e}")
            continue
        changed = sorted(k for k in set(sb) | set(sn) if sb.get(k) != sn.get(k))
        if exports(b) != exports(n):
            changed.append("exported symbols")
        if changed:
            print(f"DIFFERS   {rel}: {', '.join(changed)}")
            diff += 1
        else:
            print(f"identical {rel}")
            same += 1
    print(f"{same} identical, {diff} differ, {missing} missing")


if __name__ == "__main__":
    main()
