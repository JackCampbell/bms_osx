#!/usr/bin/env python3
"""Whole-file PE comparison between our built Windows PE and retail 26713286.

Compares file size, Rich header entries, section sizes/RVAs, debug directory, load config,
difflib byte-alignment per section, and first differing offsets in .text/.rdata/.data.
"""
import argparse, difflib, os, sys, pefile


def rich_pairs(pe):
    rh = pe.parse_rich_header()
    if not rh:
        return []
    vals = rh["values"]
    return [(vals[i], vals[i + 1]) for i in range(0, len(vals), 2)]


def compare_pe(retail_path, ours_path):
    r = pefile.PE(retail_path)
    o = pefile.PE(ours_path)
    rsz = os.path.getsize(retail_path)
    osz = os.path.getsize(ours_path)
    print(f"=== Whole-file PE diff: {os.path.basename(ours_path)} ===")
    print(f"  file size: retail={rsz} ours={osz} (delta={osz - rsz:+d})")

    # Rich header
    rr = rich_pairs(r)
    or_ = rich_pairs(o)
    if rr == or_:
        print(f"  Rich header: IDENTICAL ({len(rr)} entries)")
    else:
        print(f"  Rich header: DIFFERS (retail {len(rr)} vs ours {len(or_)})")
        rmap, omap = dict(rr), dict(or_)
        for k in sorted(set(rmap) | set(omap)):
            rv, ov = rmap.get(k, 0), omap.get(k, 0)
            if rv != ov:
                prod, build = k >> 16, k & 0xffff
                print(f"    prod={prod:#06x} build={build:5d} (0x{k:08x}): retail={rv} ours={ov}")

    # Sections
    rsecs = {s.Name.rstrip(b"\0"): s for s in r.sections}
    osecs = {s.Name.rstrip(b"\0"): s for s in o.sections}
    for name in [b".text", b".rdata", b".data", b".rsrc", b".reloc"]:
        if name not in rsecs and name not in osecs:
            continue
        rs, os_ = rsecs.get(name), osecs.get(name)
        if not rs or not os_:
            print(f"  {name.decode():7s}: MISSING on {'retail' if not rs else 'ours'}")
            continue
        rd = rs.get_data()[:rs.Misc_VirtualSize]
        od = os_.get_data()[:os_.Misc_VirtualSize]
        exact = sum(1 for a, b in zip(od, rd) if a == b)
        if len(rd) <= 20000 and len(od) <= 20000:
            sm = difflib.SequenceMatcher(None, od, rd, autojunk=True)
            matched = sum(b.size for b in sm.get_matching_blocks())
            aligned_pct = 100.0 * matched / max(1, len(rd))
            ops = [op for op in sm.get_opcodes() if op[0] != "equal"]
        else:
            aligned_pct = 100.0 * exact / max(1, len(rd))
            ops = []
            # Find first few direct mismatch offsets
            i = 0
            n = min(len(od), len(rd))
            while i < n and len(ops) < 5:
                if od[i] != rd[i]:
                    j = i
                    while j < n and od[j] != rd[j] and j - i < 64:
                        j += 1
                    ops.append(("replace", i, j, i, j))
                    i = j
                else:
                    i += 1
        print(
            f"  {name.decode():7s}: rva R={rs.VirtualAddress:#x} O={os_.VirtualAddress:#x} | "
            f"vsize R={len(rd):6d} O={len(od):6d} ({len(od)-len(rd):+d}) | "
            f"aligned={aligned_pct:5.1f}% direct={100.0*exact/max(1,len(rd)):5.1f}%"
        )
        if name in (b".text", b".rdata", b".data") and od != rd:
            for tag, i1, i2, j1, j2 in ops[:5]:
                print(f"    diff {tag:7s} ours[{i1:#x}:{i2:#x}] ({i2-i1}B) vs retail[{j1:#x}:{j2:#x}] ({j2-j1}B)")

    # Exports
    r.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
    o.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
    rexp = [s.name.decode() if s.name else f"#{s.ordinal}" for s in getattr(getattr(r, "DIRECTORY_ENTRY_EXPORT", None), "symbols", [])]
    oexp = [s.name.decode() if s.name else f"#{s.ordinal}" for s in getattr(getattr(o, "DIRECTORY_ENTRY_EXPORT", None), "symbols", [])]
    print(f"  exports: retail={len(rexp)} ours={len(oexp)} match={rexp == oexp}")


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("retail")
    ap.add_argument("ours")
    a = ap.parse_args()
    compare_pe(a.retail, a.ours)


if __name__ == "__main__":
    main()
