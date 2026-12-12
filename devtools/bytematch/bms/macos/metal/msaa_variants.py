#!/usr/bin/env python3
"""MSAA copies of the shipped pipeline recipes that draw into the backbuffer (shipped/recipes.tsv, maprecipes.tsv).

usage: msaa_variants.py [--check]

A recipe holds the sample count of the target it draws into, so at 2x, 4x or 8x MSAA no recipe recorded at 1x matches a
draw into the backbuffer: the pipeline is built when first drawn, and its draws are left out until it is ready (lane
bms-metal-firstload's "Follow-ups"; 128 of the 130 pipelines an 8x session built were 1x recipes with only the count
changed). So every backbuffer-shaped 1x recipe gets a copy per sample count with only the count changed.

Backbuffer-shaped: one colour target, BGRA8 (sRGB or not), with the backbuffer's depth-stencil
(Depth32Float_Stencil8), the formats of every multisampled draw recorded. Off-screen targets of that shape (reflections,
post-processing copies) are not multisampled: their copies match no draw and only cost pre-build time, and tometal
pre-builds the current backbuffer's count only. Alpha-to-coverage stays off as in the 1x recipe (tometal turns it on
only with MSAA, for materials that ask; such a pipeline is built when first drawn).

Lines already there are kept; missing copies are appended, in the order of their 1x recipes (maprecipes.tsv: under
the same map). Run it after shipped_add.py adds recipes, then rebuild (waf). --check changes nothing and exits 1 if a
copy is missing.
"""
import argparse
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import shipped  # noqa: E402

SAMPLES = (2, 4, 8)
RECORD = 192		# sizeof( MtlPipelineRecipe ): vsHash, psHash (16 bytes), then the fields below
# Offsets into the record after the two hashes (the tsv's third column).
COLOR_FORMATS = 0	# uint32[4]
DEPTH_FORMAT = 16	# uint32, then stencil
SAMPLE_COUNT = 181 - 16	# uint8
BGRA8 = (80, 81)	# MTLPixelFormatBGRA8Unorm, BGRA8Unorm_sRGB
DEPTH32F_S8 = 260	# MTLPixelFormatDepth32Float_Stencil8


def backbuffer_shaped(rest):
    colors = struct.unpack_from("<4I", rest, COLOR_FORMATS)
    depth, stencil = struct.unpack_from("<2I", rest, DEPTH_FORMAT)
    return colors[0] in BGRA8 and colors[1:] == (0, 0, 0) and depth == stencil == DEPTH32F_S8


def with_samples(rest, n):
    return rest[:SAMPLE_COUNT] + bytes([n]) + rest[SAMPLE_COUNT + 1:]


def missing_copies(keys):
    """keys: (prefix, vs, ps, rest) in file order (prefix: () or (map,)). The copies not among them, in order."""
    have = set(keys)
    originals = [k for k in keys if k[3][SAMPLE_COUNT] == 1 and backbuffer_shaped(k[3])]
    out = []
    for n in SAMPLES:
        for prefix, vs, ps, rest in originals:
            copy = (prefix, vs, ps, with_samples(rest, n))
            if copy not in have:
                have.add(copy)
                out.append(copy)
    return originals, out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--check", action="store_true", help="change nothing; exit 1 if a copy is missing")
    a = ap.parse_args()
    missing = 0
    for name, columns in (("recipes.tsv", 3), ("maprecipes.tsv", 4)):
        path = shipped.SHIPPED / name
        text = path.read_text()
        keys = []
        for line in text.splitlines():
            if not line or line.startswith("#"):
                continue
            parts = line.split()
            if len(parts) != columns or 16 + len(parts[-1]) // 2 != RECORD:
                sys.exit(f"{path}: not a {RECORD}-byte recipe line: {line[:80]}")
            keys.append((tuple(parts[:-3]), parts[-3], parts[-2], bytes.fromhex(parts[-1])))
        originals, new = missing_copies(keys)
        missing += len(new)
        print(f"{name}: {len(keys)} recipes, {len(originals)} backbuffer-shaped at 1x, {len(new)} MSAA copies "
              f"{'missing' if a.check else 'added'}")
        if new and not a.check:
            lines = (" ".join(prefix + (vs, ps, rest.hex())) for prefix, vs, ps, rest in new)
            path.write_text(text.rstrip("\n") + "\n" + "".join(l + "\n" for l in lines))
    return 1 if a.check and missing else 0


if __name__ == "__main__":
    sys.exit(main())
