"""Compare the engine's linked Win32 JPEG functions at their retail positions."""
import argparse
from collections import Counter
from pathlib import Path
import re

from probe_layout import Text, winmatch
from raw_pe import difference


def compare_functions(build, retail, rows, functions, retail_start):
    """Only ignore fields recorded by the compiler in the corresponding object."""
    if not rows or rows[0][1:] != ("_error_exit", "jerror.obj"):
        raise ValueError("Expected the JPEG error handler at the start of the block")
    first = end = rows[0][0]
    counts = Counter()
    for va, name, obj in rows:
        code, fields = functions[obj, name]
        if not code or va < end:
            raise ValueError(f"Empty or overlapping function {name}")
        end = va + len(code)
        left = bytearray(build.read(va, len(code)))
        right = bytearray(retail.read(retail_start + va - first, len(code)))
        raw = difference(left, right)
        counts["bytes"] += len(code)
        counts["raw_differences"] += raw
        counts["literal"] += int(raw == 0)
        for offset, size, kind, symbol in fields:
            if offset < 0 or offset + size > len(code):
                raise ValueError(f"Invalid relocation for {symbol} in {name}")
            left[offset:offset + size] = right[offset:offset + size] = bytes(size)
        if left != code:
            raise ValueError(f"Object and linked body disagree for {obj}:{name}")
        counts["matched"] += int(right == code)
        counts["non_relocation_differences"] += difference(left, right)
    return dict(counts, functions=len(rows), start=hex(first), shift=first - retail_start)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("engine", type=Path)
    parser.add_argument("retail", type=Path)
    parser.add_argument("objects", type=Path)
    # First JPEG symbol in the engine survey for depot 362894, build 26713286.
    parser.add_argument("--retail-start", type=lambda value: int(value, 0), default=0x10035ef0)
    args = parser.parse_args()
    link_map = args.engine.with_suffix(".map").read_text(errors="replace")
    rows = sorted((int(addr, 16), name, obj) for name, addr, obj in re.findall(
        r"^ 0001:\w+\s+(\S+)\s+(\w+) f\s+jpeglib:(\w+\.obj)", link_map, re.M))
    namer = winmatch.Namer()
    functions = {(obj, f["name"]): f["norm"] for obj in sorted({row[2] for row in rows})
                 for f in winmatch.coff_functions(args.objects / obj, namer)}
    result = compare_functions(Text(args.engine.read_bytes()), Text(args.retail.read_bytes()),
                               rows, functions, args.retail_start)
    print(result)
    if result["functions"] != result["matched"]:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
