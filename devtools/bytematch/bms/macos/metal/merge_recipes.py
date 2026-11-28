#!/usr/bin/env python3
"""Merge tometal pipeline recipe lists (mtlpipelines.bin from test runs) into the shipped list.

usage: merge_recipes.py <out tometal_pipelines.bin> <mtlpipelines.bin> [...] [--libs <dir with tometal_shaders.*.metallib>]

Keeps each recipe once, in first-seen order. With --libs, drops recipes whose shaders are not in the shipped
libraries (tometal would skip them anyway). tometal pre-builds the shipped list at startup in the background,
so a first launch compiles those pipelines before they are drawn instead of on first use.
"""
import argparse
import re
import struct
import subprocess
from pathlib import Path

MAGIC, VERSION = 0x504C544D, 1


def read(path):
    data = Path(path).read_bytes()
    magic, version, size = struct.unpack_from("<III", data)
    if magic != MAGIC or version != VERSION:
        raise SystemExit(f"{path}: not a version {VERSION} recipe list")
    return size, [data[12 + i:12 + i + size] for i in range(0, len(data) - 12 - size + 1, size)]


def shipped_hashes(lib_dir):
    names = set()
    for lib in sorted(Path(lib_dir).glob("tometal_shaders.*.metallib")):
        # The function names are in the library's string table (togl_<16 hex digits>).
        names.update(int(m.group(1), 16) for m in re.finditer(rb"togl_([0-9a-f]{16})", lib.read_bytes()))
    return names


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("lists", nargs="+")
    ap.add_argument("--libs")
    a = ap.parse_args()
    size, seen, out = None, set(), []
    shipped = shipped_hashes(a.libs) if a.libs else None
    dropped = 0
    for path in a.lists:
        s, recs = read(path)
        if size is None:
            size = s
        elif s != size:
            raise SystemExit(f"{path}: record size {s}, expected {size}")
        for r in recs:
            if r in seen:
                continue
            seen.add(r)
            vs, ps = struct.unpack_from("<QQ", r)
            if shipped is not None and (vs not in shipped or ps not in shipped):
                dropped += 1
                continue
            out.append(r)
    Path(a.out).write_bytes(struct.pack("<III", MAGIC, VERSION, size) + b"".join(out))
    print(f"{a.out}: {len(out)} recipes ({dropped} dropped: shaders not shipped) from {len(a.lists)} lists")


if __name__ == "__main__":
    main()
