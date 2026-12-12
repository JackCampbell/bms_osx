"""Audit one retained Win32 winmatch JSON against the corresponding linked DLLs.

This reads historical matches. It never edits the images, map, or scores.
"""
import argparse
from bisect import bisect_left, bisect_right
from collections import Counter
import hashlib
import json
from pathlib import Path
import struct
import sys

import capstone
import pefile
import raw_pe

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "win"))
import winmatch


class Text:
    """Keep just .text and its HIGHLOW sites, without pefile objects for data relocations."""

    def __init__(self, data):
        with pefile.PE(data=data, fast_load=True) as pe:
            if pe.FILE_HEADER.Machine != 0x14c:
                raise ValueError("Expected x86")
            section, = (s for s in pe.sections if s.Name.rstrip(b"\0") == b".text")
            self.start = pe.OPTIONAL_HEADER.ImageBase + section.VirtualAddress
            self.data = section.get_data()
            directory = pe.OPTIONAL_HEADER.DATA_DIRECTORY[5]
            blocks = pe.get_data(directory.VirtualAddress, directory.Size)
            self.relocs = set()
            pos = 0
            while pos < len(blocks):
                page, size = struct.unpack_from("<II", blocks, pos)
                if size < 8 or pos + size > len(blocks):
                    raise ValueError("Invalid relocation block")
                for entry, in struct.iter_unpack("<H", blocks[pos + 8:pos + size]):
                    va = pe.OPTIONAL_HEADER.ImageBase + page + (entry & 4095)
                    if entry >> 12 and self.start <= va < self.start + len(self.data):
                        if entry >> 12 != 3:
                            raise ValueError("Expected HIGHLOW")
                        self.relocs.add(va)
                pos += size
            if not self.relocs:
                raise ValueError("Expected relocatable code")

    def read(self, va, size):
        offset = va - self.start
        if offset < 0 or offset + size > len(self.data):
            raise ValueError(f"Outside .text at {va:#x}")
        return self.data[offset:offset + size]

    def u32(self, va):
        return struct.unpack("<I", self.read(va, 4))[0]


def hit(row):
    if row["status"] in ("exact", "wrong_target"):
        return row["retail"]
    return row.get("found_at")


def ordered_bytes(pairs):
    """Maximum bytes in a non-overlapping, order-preserving subset of (retail VA, size)."""
    # Fenwick prefix maxima let each body follow any prior body ending by its start.
    coords = sorted({va + size for va, size in pairs})
    best = [0] * (len(coords) + 1)
    for va, size in pairs:
        i = bisect_right(coords, va)
        before = 0
        while i:
            before = max(before, best[i])
            i -= i & -i
        i = bisect_left(coords, va + size) + 1
        while i < len(best):
            best[i] = max(best[i], before + size)
            i += i & -i
    return max(best)


def alternatives(rows, build, retail):
    """Test a second location for ambiguous hits bracketed by two strict matches."""
    used = {hit(r) for r in rows if r["found"]}
    anchors = [r for r in rows if r["status"] == "exact"]
    keys = [r["va"] for r in anchors]
    for row in rows:
        if row.get("found_unique") is not False:
            continue
        va, size = row["va"], row["size"]
        i = bisect_left(keys, va)
        if not 0 < i < len(keys):
            continue
        left, right = anchors[i - 1:i + 1]
        delta = left["retail"] - left["va"]
        candidate = va + delta
        if delta != right["retail"] - right["va"] or candidate in used:
            continue
        if winmatch.compare(winmatch.pe_fields(build, va, size),
                            winmatch.pe_fields(retail, candidate, size)):
            yield candidate, size


def address_bytes(build, retail, va, target, size, decoder):
    """Classify changed bytes after pairing. Keep undecoded differences explicit."""
    a, b = build.read(va, size), retail.read(target, size)
    changes = {i for i, (x, y) in enumerate(zip(a, b)) if x != y}
    total = len(changes)
    for i in range(size - 3):
        if va + i in build.relocs and target + i in retail.relocs:
            changes.difference_update(range(i, i + 4))
    absolute = total - len(changes)
    if changes:
        # Confirm common direct branch encodings at instruction boundaries on
        # both sides. These are candidate displacements, not verified callees.
        instructions = zip(decoder.disasm_lite(a, 0), decoder.disasm_lite(b, 0))
        for (i, n, _, _), (j, m, _, _) in instructions:
            if i != j or n != m:
                break
            if ((n == 5 and a[i] in (0xe8, 0xe9)) or
                    (n == 6 and a[i] == 0x0f and 0x80 <= a[i+1] <= 0x8f) or
                    (n == 2 and (a[i] == 0xeb or 0x70 <= a[i] <= 0x7f))):
                pos = i + n - (1 if n == 2 else 4)
                if a[i:pos] == b[i:pos]:
                    changes.difference_update(range(pos, i + n))
            if not changes:
                break
    return absolute, total - absolute - len(changes), len(changes)


def union_size(pairs):
    end = count = 0
    for va, size in sorted(pairs):
        count += max(0, va + size - max(end, va))
        end = max(end, va + size)
    return count


def audit(rows, build, retail):
    rows = sorted(rows, key=lambda r: r["va"])
    decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    counts, misses, shifts = Counter(), Counter(), Counter()
    strict, spans = [], []
    end = build.start
    for row in rows:
        va, n = row["va"], row["size"]
        if va < end or n <= 0:
            raise ValueError("Overlapping or empty build procedures")
        end = va + n
        offset = va - build.start
        data = build.read(va, n)
        fixed = raw_pe.difference(data, retail.data[offset:offset+n])
        if not row["found"]:
            counts["miss_fixed"] += fixed
            counts["miss_" + row["status"]] += n
            misses[row["tu"]] += n
            continue
        target = hit(row)
        spans.append((target, n))
        counts["found_fixed"] += fixed
        if target - retail.start != offset:
            counts["moved_bytes"] += n
        if row["status"] == "exact":
            strict.append((target, n))
            shifts[target - va] += n
            counts["strict_fixed"] += fixed
        elif row.get("found_unique") is False:
            counts["ambiguous_bytes"] += n
        if data == retail.read(target, n):
            counts["literal_bytes"] += n
            counts["literal_funcs"] += 1
        else:
            absolute, branch, other = address_bytes(build, retail, va, target, n, decoder)
            counts["highlow"] += absolute
            counts["branch"] += branch
            counts["other"] += other
            if row["status"] == "exact":
                counts["strict_aligned"] += absolute + branch + other
    extra = list(alternatives(rows, build, retail))
    counts["retail_union"] = union_size(spans)
    counts["extra_candidates"] = len(extra)
    counts["extra_union"] = union_size(spans + extra) - counts["retail_union"]
    counts["strict_ordered"] = ordered_bytes(strict)
    counts["text_fixed"] = raw_pe.difference(build.data, retail.data)
    counts["outside_fixed"] = counts["text_fixed"] - counts["found_fixed"] - counts["miss_fixed"]
    return dict(build_text=len(build.data), retail_text=len(retail.data),
                bytes_and_counts=counts, strict_top_shifts=shifts.most_common(5),
                missed_object_bytes=misses.most_common(15))


def survey_gaps(folder, record, first):
    """Reconstruct the survey before winmatch excludes additional CRT matches from the PDB."""
    sizes = {}
    mp, = record["maps"]
    with (folder / Path(mp).name).open(errors="replace") as stream:
        for line in stream:
            if line.startswith("0x"):
                addr, _, n, *_ = line.split("\t")
                va = int(addr, 16)
                if int(n):
                    sizes[va] = max(int(n), sizes.get(va, 0))
    excluded = {hit(r) for r in record["functions"] if r["found"]}
    path = folder / (Path(record["retail"]).stem + ".win.json")
    for entry in json.loads(path.read_bytes()):
        va = int(entry["address"], 16)
        sizes.setdefault(va, entry.get("size") or 0)
        if entry.get("method") == "objmatch-crt":
            excluded.add(va)
    gaps = {va: n for va, n in sizes.items() if va not in excluded and n}
    return dict(unhit_bytes=sum(gaps.values()), unhit_starts=len(gaps),
                before_first=sum(n for va, n in gaps.items() if va < first))


def sdk_prefix(folder, build, retail, length):
    """Check for SDK S3TC COFF contributions before the old ATI code."""
    contributions = []
    namer = winmatch.Namer()
    for obj in sorted(folder.glob(".\\S3TC___Win32_Release\\*.obj")):
        for func in winmatch.coff_functions(obj, namer):
            data, fields = func["norm"]
            spans = []
            start = 0
            for offset, size, *_ in fields:
                spans.append((offset - start, start))
                start = offset + size
            n, i = max(spans + [(len(data) - start, start)])
            if n < 16:
                continue
            anchor = data[i:i+n]
            at = retail.data.find(anchor, 0, length)
            if at < i or retail.data.find(anchor, at + 1, length) >= 0:
                continue
            pos = at - i
            if pos + len(data) > length:
                continue
            code = bytearray(retail.data[pos:pos + len(data)])
            for offset, size, *_ in fields:
                code[offset:offset + size] = bytes(size)
            if code == data:
                contributions.append((pos, len(data)))
    if not contributions or union_size(contributions) != sum(n for _, n in contributions):
        raise ValueError("Missing or overlapping S3TC contributions")
    # Compare the intervening runs in place, without emitting a modified image.
    start = offset = aligned = 0
    for pos, n in sorted(contributions):
        stop = offset + pos - start
        aligned += raw_pe.difference(build.data[offset:stop], retail.data[start:pos])
        offset, start = stop, pos + n
    aligned += raw_pe.difference(build.data[offset:length], retail.data[start:start + length - offset])
    return dict(contributions=sorted(contributions), sdk_bytes=union_size(contributions),
                prefix_length=length, fixed=raw_pe.difference(build.data[:length], retail.data[:length]),
                aligned=aligned)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("measurement", type=Path)
    parser.add_argument("build", type=Path)
    parser.add_argument("--retail", type=Path)
    parser.add_argument("--sdk-bitmap", type=Path, help="Extracted SDK bitmap.lib for engine/client")
    parser.add_argument("--survey", type=Path, help="Survey directory with .win.json and .win.map.w2e")
    args = parser.parse_args()
    record = json.loads(args.measurement.read_bytes())
    rows = record["functions"]
    summary = record["summary"]
    if any(summary.get(k) != v for k, v in winmatch.summarize(rows).items()):
        raise ValueError("Stored totals disagree with procedure records")
    reference = args.retail or Path(record["retail"])
    if args.build.samefile(reference) or args.build.name.lower() != reference.name.lower():
        raise ValueError("Expected distinct images of the same module")
    retail = reference.read_bytes()
    build = args.build.read_bytes()
    left, right = Text(build), Text(retail)
    result = audit(rows, left, right)
    first = min(rows, key=lambda r: r["va"])
    if (args.survey or args.sdk_bitmap) and first["status"] != "exact":
        raise ValueError("Expected a strict match for the first procedure")
    if args.sdk_bitmap:
        result["sdk"] = sdk_prefix(args.sdk_bitmap, left, right, first["va"] - left.start)
    if args.survey:
        result["survey"] = survey_gaps(args.survey, record, first["retail"])
    result.update(historical=summary, whole_fixed=raw_pe.difference(build, retail),
                  build_sha256=hashlib.sha256(build).hexdigest(),
                  retail_sha256=hashlib.sha256(retail).hexdigest())
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
