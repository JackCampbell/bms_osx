#!/usr/bin/env python3
"""Compare the integration 9 whole-file candidates with build 26713286."""

import argparse
import json
import sys
from collections import defaultdict
from pathlib import Path

from elftools.elf.elffile import ELFFile

from pe_identity import compare as compare_pe

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "linux"))
from wholefile import compare as compare_elf, id_fields, ndiff


BMS = Path(__file__).resolve().parents[1]
LINUX = set("""
    libtier0 libtier0_srv libvstdlib_srv shaderapiempty shaderapiempty_srv
    soundemittersystem_srv scenefilecache_srv replay replay_srv launcher
    ServerBrowser vguimatsurface srcds_linux
""".split())
WIN_R2 = set("""
    launcher_main unitlib shaderapiempty launcher soundemittersystem stdshader_dbg
    scenefilecache replay vgui2 serverbrowser vguimatsurface vvis_launcher vtex_launcher
""".split())
WINDOWS_NEAR_MATCH_PERCENT = 98.5


def metrics(rows, group, eligible, exact):
    groups = defaultdict(list)
    for row in rows:
        if eligible(row):
            groups[row[group]].append(row)
    named = [row for group in groups.values() for row in group]
    matches = [row for row in named if exact(row)]
    return {
        "exact": len(matches),
        "total": len(named),
        "exact_bytes": sum(row["size"] for row in matches),
        "total_bytes": sum(row["size"] for row in named),
        "full_tus": sum(all(exact(row) for row in group) for group in groups.values()),
        "total_tus": len(groups),
    }


def linux(work, depot):
    for line in (BMS / "linux/modules.tsv").read_text().splitlines():
        fields = line.split("\t")
        if fields[0] not in LINUX:
            continue
        name, path = fields[:2]
        ours = work / "int9/int3-i3/game" / path
        retail = depot / "362892/26713286" / path
        left, right = ours.read_bytes(), retail.read_bytes()
        layout, _, _, rows = compare_elf(ours, retail)
        candidate = bytearray(left)
        for before, after in zip(id_fields(ours), id_fields(retail)):
            if before and after and before[1] == after[1]:
                start, size = before
                offset, _ = after
                candidate[start:start + size] = right[offset:offset + size]
        differences = {}
        for label, a, b, diff in rows:
            if diff and label not in (".note.gnu.build-id", ".gnu_debuglink"):
                differences[label] = [diff, a, b]
        if not layout:
            with ours.open("rb") as built, retail.open("rb") as reference:
                a, b = ELFFile(built), ELFFile(reference)
                regions = {
                    "(ELF header)": ("e_ehsize", None, None),
                    "(program headers)": ("e_phentsize", "e_phnum", "e_phoff"),
                    "(section headers)": ("e_shentsize", "e_shnum", "e_shoff"),
                }
                for label, (width, count, offset) in regions.items():
                    slices = []
                    for elf, data in ((a, left), (b, right)):
                        start = elf[offset] if offset else 0
                        size = elf[width] * (elf[count] if count else 1)
                        slices.append(data[start:start + size])
                    diff = ndiff(*slices)
                    if diff:
                        differences[label] = [diff, *map(len, slices)]
                differences["(NOBITS size changes)"] = {
                    section.name: [section["sh_size"], other["sh_size"]]
                    for section in a.iter_sections()
                    if section["sh_type"] == "SHT_NOBITS"
                    and (other := b.get_section_by_name(section.name)) is not None
                    and section["sh_size"] != other["sh_size"]
                }
        match = json.loads((work / "int9/int9-final-r3g-res" / f"{name}.json").read_text())
        yield name, {
            "status": "identical" if left == right else
                      "identical after patch" if candidate == right else "remaining",
            "file_bytes": [len(left), len(right)],
            "section_diff_after_patch": differences,
            "match": metrics(match, "obj", lambda row: row["status"] != "unnamed",
                             lambda row: row["status"] == "exact"),
        }


def windows(work, depot):
    root = work / "windows/int9-out"
    selected = {}
    # Prefer the win-r1 SDK tool builds outside win-r2's stated 13 candidates.
    for stream in ("FD", "FC", "FA", "FB"):
        for path in sorted((root / stream / "measure").glob("*.json")):
            name = path.stem
            if name in selected and not (stream == "FC" and name in WIN_R2):
                continue
            match = json.loads(path.read_text())
            summary = match["summary"]
            percent = 100 * summary["found_bytes"] / max(1, summary["bytes"])
            if percent >= WINDOWS_NEAR_MATCH_PERCENT or name in WIN_R2:
                selected[name] = stream, match
    for name, (stream, match) in selected.items():
        path = Path(match["ours"][0])
        project = path.relative_to(next(parent for parent in path.parents if parent.name.startswith("bms-int-9")))
        slug = "_".join(project.parts[:-2])
        ours = root / stream / "Release" / slug / path.name
        retail = depot / "362894/26713286" / Path(match["retail"]).relative_to(
            "/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362894/26713286")
        result, _ = compare_pe(ours.read_bytes(), retail.read_bytes())
        result["our_path"] = str(ours)
        result["retail_path"] = str(retail)
        result["match"] = metrics(
            match["functions"], "tu", lambda row: True, lambda row: row["found"])
        result["strict"] = match["summary"].get("strict", match["summary"].get("exact", 0))
        yield name, result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path("/Volumes/Expansion/mac-ports"))
    args = parser.parse_args()
    work = args.root / "blackmesa-work"
    depot = args.root / "blackmesa-depot/depots"
    print(json.dumps({"linux": dict(linux(work, depot)), "windows": dict(windows(work, depot))}, indent=2))


if __name__ == "__main__":
    main()
