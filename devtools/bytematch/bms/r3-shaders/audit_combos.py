#!/usr/bin/env python3
"""Compare registered shader combo tables between a retail binary and a rebuild."""
import argparse
from collections import Counter
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "render"))
from combos import Image, SHADER_RX, combo_array, find_semantics


class ElfImage(Image):
    """Cache section bytes because every combo entry involves several reads."""

    def __init__(self, path):
        super().__init__(path)
        self.sections = [
            (s["sh_addr"], s.data()) for s in self.secs if s["sh_type"] != "SHT_NOBITS"
        ]

    def read(self, address, count):
        for start, data in self.sections:
            offset = address - start
            if 0 <= offset < len(data):
                return data[offset:offset + count]
        return None


class PeImage:
    def __init__(self, path):
        import pefile

        self.pe = pefile.PE(str(path))
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.rel = {
            self.base + entry.rva
            for block in self.pe.DIRECTORY_ENTRY_BASERELOC
            for entry in block.entries
            if entry.type == pefile.RELOCATION_TYPE["IMAGE_REL_BASED_HIGHLOW"]
        }

    def read(self, address, count):
        return self.pe.get_data(address - self.base, count) if address >= self.base else None

    u32 = Image.u32
    cstr = Image.cstr

    def tables(self):
        section = next(s for s in self.pe.sections if s.Name.rstrip(b"\0") == b".rdata")
        start = self.base + section.VirtualAddress
        data = section.get_data()
        for address in sorted(self.rel):
            offset = address - start
            if not 0 <= offset <= len(data) - 20:
                continue
            name_ptr, dynamic_ptr, dynamic_count, static_ptr, static_count = struct.unpack_from(
                "<IIIII", data, offset
            )
            if dynamic_count >= 64 or static_count >= 64:
                continue
            name = self.cstr(name_ptr)
            if not name or not SHADER_RX.fullmatch(name):
                continue
            # Each nonempty table must have a relocated pointer to its entries.
            if (dynamic_count and address + 4 not in self.rel) or (
                static_count and address + 12 not in self.rel
            ):
                continue
            dynamic = combo_array(self, dynamic_ptr, dynamic_count)
            static = combo_array(self, static_ptr, static_count)
            if dynamic is not None and static is not None:
                yield dict(shader=name, dynamic=dynamic, static=static)


def signatures(path):
    if path.suffix.lower() == ".dll":
        records = PeImage(path).tables()
    else:
        records = find_semantics(ElfImage(path)).values()
    return Counter(
        (
            record["shader"],
            tuple(map(tuple, record["dynamic"])),
            tuple(map(tuple, record["static"])),
        )
        for record in records
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("retail", type=Path)
    parser.add_argument("rebuild", type=Path)
    args = parser.parse_args()
    retail = signatures(args.retail)
    rebuild = signatures(args.rebuild)
    for label, tables in (("Retail", retail), ("Rebuild", rebuild)):
        print(f"{label} has {tables.total()} records for {len({key[0] for key in tables})} shaders.")
    if not retail or not rebuild:
        parser.exit(2, "No combo tables found in one or both binaries.\n")
    for label, missing in (("Retail only", retail - rebuild), ("Rebuild only", rebuild - retail)):
        for (name, dynamic, static), count in sorted(missing.items()):
            print(f"{label} ({count}x) {name} dynamic={dynamic} static={static}")
    return int(retail != rebuild)


if __name__ == "__main__":
    sys.exit(main())
