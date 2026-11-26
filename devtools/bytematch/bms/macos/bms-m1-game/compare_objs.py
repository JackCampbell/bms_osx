#!/usr/bin/env python3
"""Compare rebuilt lane objects against int12 objects of the same name.

Full-file identity is not required: this worktree's plan.py object directory
is obj_int3-i3, while int12 used obj_int3-i3_client_bms, so DWARF strings
differ. Allocated ELF sections and their non-debug relocations must match.
"""

import argparse
import struct
import sys
from pathlib import Path

INT12 = Path("/Volumes/Expansion/mac-ports/blackmesa-work/int12/objs")
LANE = Path("/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-game/objs")
PROJECTS = (
    ("game_client_obj_int3-i3_client_bms", "game_client_obj_int3-i3"),
    ("game_server_obj_int3-i3_server_bms", "game_server_obj_int3-i3"),
    ("game_server_obj_int3-i3_srv_server_bms", "game_server_obj_int3-i3_srv"),
)

SHF_ALLOC = 0x2
SHT_NOBITS = 8


def elf_sections(path):
    data = path.read_bytes()
    if data[:4] != b"\x7fELF":
        raise ValueError("%s is not ELF" % path)
    endian = "<" if data[5] == 1 else ">"
    e_shoff, = struct.unpack_from(endian + "I", data, 32)
    e_shentsize, e_shnum, e_shstrndx = struct.unpack_from(endian + "HHH", data, 46)
    shstr_off, = struct.unpack_from(
        endian + "I", data, e_shoff + e_shstrndx * e_shentsize + 16
    )
    sections = {}
    for i in range(e_shnum):
        base = e_shoff + i * e_shentsize
        sh_name, sh_type, sh_flags, _addr, sh_offset, sh_size = struct.unpack_from(
            endian + "IIIIII", data, base
        )
        end = data.find(b"\0", shstr_off + sh_name)
        name = data[shstr_off + sh_name:end].decode("latin-1")
        content = b"" if sh_type == SHT_NOBITS else data[sh_offset:sh_offset + sh_size]
        sections[name] = (sh_type, sh_flags, sh_size, content)
    return sections


def loadable_key(sections):
    rows = []
    for name in sorted(sections):
        sh_type, flags, size, content = sections[name]
        debug = name.startswith(".debug") or name.startswith(".rel.debug") or name.startswith(".rela.debug")
        if debug:
            continue
        if (flags & SHF_ALLOC) or name.startswith(".rel") or name.startswith(".rela"):
            rows.append((name, sh_type, flags, size, content))
    return rows


def compare_pair(old_path, new_path):
    old = loadable_key(elf_sections(old_path))
    new = loadable_key(elf_sections(new_path))
    if old == new:
        return "exact"
    old_map = {n: (t, f, s, c) for n, t, f, s, c in old}
    new_map = {n: (t, f, s, c) for n, t, f, s, c in new}
    if old_map.keys() != new_map.keys():
        return "sections"
    mismatches = [name for name in old_map if old_map[name] != new_map[name]]
    if not mismatches:
        return "exact"
    # init_0292 embeds __TIME__; the rest of the object matches int12.
    if mismatches == [".rodata.str1.1"] and old_path.name.startswith("init_0292"):
        return "timestamp"
    return "bytes:%s" % mismatches[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--projects", nargs="*", default=None)
    args = parser.parse_args()
    projects = (
        [(p, p) for p in args.projects] if args.projects else list(PROJECTS)
    )
    exact = timestamp = different = missing = extra = 0
    diffs = []
    for old_folder, new_folder in projects:
        old_dir = INT12 / old_folder
        new_dir = LANE / new_folder
        old_files = {p.name: p for p in old_dir.glob("*.o")}
        new_files = {p.name: p for p in new_dir.glob("*.o")}
        for name in sorted(set(old_files) | set(new_files)):
            if name not in old_files:
                extra += 1
                diffs.append("extra %s/%s" % (new_folder, name))
                continue
            if name not in new_files:
                missing += 1
                diffs.append("missing %s/%s" % (new_folder, name))
                continue
            status = compare_pair(old_files[name], new_files[name])
            if status == "exact":
                exact += 1
            elif status == "timestamp":
                timestamp += 1
                diffs.append("timestamp %s/%s" % (new_folder, name))
            else:
                different += 1
                diffs.append("%s %s/%s" % (status, new_folder, name))
        print(old_folder, "old", len(old_files), "new", len(new_files), "in", new_folder)
    print(
        "exact", exact, "timestamp", timestamp,
        "different", different, "missing", missing, "extra", extra,
    )
    for row in diffs[:40]:
        print(row)
    if len(diffs) > 40:
        print("...", len(diffs) - 40, "more")
    return 1 if different or missing else 0


if __name__ == "__main__":
    sys.exit(main())
