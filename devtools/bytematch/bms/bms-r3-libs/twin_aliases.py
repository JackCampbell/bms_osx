#!/usr/bin/env python3
"""Emit a supplementary matcher map of function aliases from a retail Linux twin."""

import argparse
from collections import defaultdict
from pathlib import Path
import re

from elftools.elf.elffile import ELFFile


TWIN_ADDRESS = re.compile(r"same normalized code as (\S+) (0x[0-9a-f]+)$")


def aliases_by_address(twin):
    aliases = defaultdict(set)
    with twin.open("rb") as stream:
        elf = ELFFile(stream)
        for symbol in elf.get_section_by_name(".symtab").iter_symbols():
            if symbol["st_info"]["type"] == "STT_FUNC" and symbol["st_size"]:
                aliases[symbol["st_value"], symbol["st_size"]].add(symbol.name)
    return aliases


def alias_rows(twin, symbol_map):
    aliases = aliases_by_address(twin)
    entries = defaultdict(set)
    anchors = []
    for line in symbol_map.read_text().splitlines():
        if line.startswith("#") or not line.strip():
            continue
        address, name, size, confidence, method, evidence = line.split("\t", 5)
        key = (int(address, 16), int(size))
        entries[key].add(name)
        if method == "srv-twin" and float(confidence) >= 0.99:
            match = TWIN_ADDRESS.fullmatch(evidence)
            if match and match[1] == twin.name:
                anchors.append((key, name, int(match[2], 16)))

    for key, name, twin_address in anchors:
        address, size = key
        names = aliases[twin_address, size]
        if name not in names:
            continue
        for alias in sorted(names - entries[key]):
            entries[key].add(alias)
            yield (f"0x{address:08x}\t{alias}\t{size}\t0.99\tsrv-twin-alias\t"
                   f"same .symtab range as {name} in {twin.name} at {twin_address:#x}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("twin", type=Path)
    parser.add_argument("symbol_map", type=Path)
    args = parser.parse_args()
    print("# Supplement to", args.symbol_map.name)
    for row in alias_rows(args.twin, args.symbol_map):
        print(row)


if __name__ == "__main__":
    main()
