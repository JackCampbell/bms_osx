#!/usr/bin/env python3
"""Locate ELF text layout changes using unwind ranges and an optional GNU ld map."""

import argparse
from bisect import bisect_right
from difflib import SequenceMatcher
from pathlib import Path
import re

from elftools.dwarf.callframe import FDE
from elftools.elf.elffile import ELFFile


def unwind_ranges(path):
    with path.open("rb") as stream:
        elf = ELFFile(stream)
        text = elf.get_section_by_name(".text")
        start = text["sh_addr"]
        stop = start + text["sh_size"]
        return sorted({
            (entry["initial_location"], entry["address_range"])
            for entry in elf.get_dwarf_info().EH_CFI_entries()
            if isinstance(entry, FDE) and start <= entry["initial_location"] < stop
        })


def text_inputs(path):
    record = re.compile(r"\s+(?:\.text\S*\s+)?(0x[0-9a-f]+)\s+(0x[0-9a-f]+)\s+(\S+)\s*")
    inputs = []
    with path.open() as stream:
        for line in stream:
            if line.startswith(".text "):
                break
        pending = False
        for line in stream:
            if line.strip() and not line.startswith(" "):
                break
            # ld writes long input section names on a line of their own.
            if line.startswith(" .text"):
                pending = True
            if pending and (match := record.fullmatch(line)):
                address, size = (int(value, 16) for value in match.groups()[:2])
                if size:
                    inputs.append((address, address + size, match[3]))
                pending = False
    return inputs


def describe(ranges):
    return " ".join(f"{address:x}:{size}" for address, size in ranges[:24])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ours", type=Path)
    parser.add_argument("retail", type=Path)
    parser.add_argument("--link-map", type=Path, help="GNU ld map for the rebuilt binary")
    args = parser.parse_args()

    ours, retail = (unwind_ranges(path) for path in (args.ours, args.retail))
    inputs = text_inputs(args.link_map) if args.link_map else []
    starts = [address for address, _, _ in inputs]
    print(f"FDEs ours {len(ours)} retail {len(retail)}")
    # The size sequence locates runs of functions. Equal sizes alone do not
    # prove a function match, particularly for small wrappers and thunks.
    runs = SequenceMatcher(None, [size for _, size in ours], [size for _, size in retail],
                           autojunk=False)
    for kind, i, j, k, l in runs.get_opcodes():
        if kind == "equal":
            start_delta = ours[i][0] - retail[k][0]
            stop_delta = ours[j - 1][0] - retail[l - 1][0]
            print(f"  equal-size run {j-i} at {ours[i][0]:x} / {retail[k][0]:x}, "
                  f"address delta {start_delta:+d} to {stop_delta:+d}")
            continue
        print(f"  {kind} {j-i}/{l-k} at ordinal {i}/{k}")
        print(f"    ours   {describe(ours[i:j])}")
        print(f"    retail {describe(retail[k:l])}")
        files = {}
        for address, _ in ours[max(0, i - 1):j + 1]:
            index = bisect_right(starts, address) - 1
            if index >= 0 and address < inputs[index][1]:
                files[inputs[index][2]] = None
        if files:
            print("    inputs " + " ".join(files))


if __name__ == "__main__":
    main()
