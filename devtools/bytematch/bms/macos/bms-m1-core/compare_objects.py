#!/usr/bin/env python3
"""Compare named i386 functions with the int12 object files, including relocation targets."""

import argparse
import collections
import hashlib
import io
from pathlib import Path
import sys

from elftools.common.exceptions import ELFError
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

BUILD_ROOT = Path("/Volumes/Expansion/mac-ports/blackmesa-work")
INT12 = BUILD_ROOT / "int12/objs"
WORK = BUILD_ROOT / "bms-m1-core"


def describe_symbol(elf, sym):
    index = sym["st_shndx"]
    if sym["st_info"]["type"] == "STT_SECTION" and isinstance(index, int):
        return elf.get_section(index).name
    return sym.name


def inspect(path):
    with io.BytesIO(path.read_bytes()) as file:
        elf = ELFFile(file)
        if elf.elfclass != 32 or elf["e_machine"] != "EM_386":
            raise ValueError(f"expected i386: {path}")
        symbols = elf.get_section_by_name(".symtab")
        code = {}
        relocs = collections.defaultdict(list)
        for section in elf.iter_sections():
            if isinstance(section, RelocationSection):
                target_index = section["sh_info"]
                target = elf.get_section(target_index)
                if not target["sh_flags"] & 2:
                    continue
                table = elf.get_section(section["sh_link"])
                for rel in section.iter_relocations():
                    symbol = table.get_symbol(rel["r_info_sym"])
                    relocs[target_index].append((rel["r_offset"], rel["r_info_type"],
                                                describe_symbol(elf, symbol)))
        alloc = []
        for idx, section in enumerate(elf.iter_sections()):
            if not section["sh_flags"] & 2:
                continue
            data = b"" if section["sh_type"] == "SHT_NOBITS" else section.data()
            if section["sh_flags"] & 4:
                code[idx] = data
            alloc.append((section.name, section["sh_size"], section["sh_addralign"],
                          hashlib.sha256(data).digest(), tuple(sorted(relocs[idx]))))
        funcs = collections.defaultdict(collections.Counter)
        for sym in symbols.iter_symbols():
            idx = sym["st_shndx"]
            if sym["st_info"]["type"] != "STT_FUNC" or sym["st_size"] == 0 or idx not in code:
                continue
            start, size = sym["st_value"], sym["st_size"]
            end = start + size
            changes = tuple(sorted((offset - start, kind, name) for offset, kind, name
                                   in relocs[idx] if start <= offset < end))
            funcs[sym.name][(code[idx][start:end], changes)] += 1
        return sorted(alloc), funcs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", type=Path, default=WORK / "rebuild-manifest.txt")
    args = parser.parse_args()
    manifest = [row for row in args.manifest.read_text().splitlines() if row.endswith(".o")]
    totals = collections.Counter()
    for row in manifest:
        before, after = INT12 / row, WORK / "objs" / row
        if not after.exists() or after.stat().st_mtime_ns <= before.stat().st_mtime_ns:
            totals["pending"] += 1
            continue
        try:
            new_sections, new_funcs = inspect(after)
        except (FileNotFoundError, ELFError):
            # A progress snapshot may race the assembler opening the output.
            totals["pending"] += 1
            continue
        old_sections, old_funcs = inspect(before)
        totals["rebuilt"] += 1
        if old_sections != new_sections:
            totals["objects with changed loadable sections"] += 1
            print(f"LOADABLE DIFFERENCE\t{row}")
        for name in sorted(old_funcs.keys() | new_funcs.keys()):
            old = old_funcs.get(name, collections.Counter())
            new = new_funcs.get(name, collections.Counter())
            totals["equal named functions"] += sum((old & new).values())
            missing, added = sum((old - new).values()), sum((new - old).values())
            if missing or added:
                totals["old function versions absent"] += missing
                totals["new function versions"] += added
                print(f"FUNCTION\t{row}\t{name}\t{missing}\t{added}")
    for key in ("rebuilt", "pending", "equal named functions",
                "old function versions absent", "new function versions",
                "objects with changed loadable sections"):
        print(f"{key}: {totals[key]}")
    return bool(totals["pending"] or totals["old function versions absent"] or
                totals["new function versions"] or totals["objects with changed loadable sections"])


if __name__ == "__main__":
    sys.exit(main())
