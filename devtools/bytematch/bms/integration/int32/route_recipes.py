#!/usr/bin/env python3
"""A recipe list recorded at MSAA, made ready for metal/shipped_add.py --map-recipes.

usage: route_recipes.py <recorded mtlpipelines.bin> <shipped tometal_pipelines.bin> <out.bin>
A recording with an empty shipped list (metal_route.py --baseline <a bin dir with empty lists>) holds every pipeline
the route used, the backbuffer's at the recording's sample count. Each of those whose 1x original is shipped is written
as that original, so that shipped_add.py lists it under the route's maps and metal/msaa_variants.py gives the map
lists every sample count's copy. The rest are written as recorded. Prints what the list holds.
"""
import collections
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE.parents[1] / 'macos/metal'))
import shipped  # noqa: E402

SAMPLES = 181		# MtlPipelineRecipe::samples


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    size, recorded = shipped.read_recipes_bin(Path(sys.argv[1]))
    shipped_size, lists = shipped.read_recipes_bin(Path(sys.argv[2]))
    assert size == shipped_size
    have = set(lists)
    out, seen, counts = [], set(), collections.Counter()
    for r in recorded:
        n = r[SAMPLES]
        original = r[:SAMPLES] + b'\x01' + r[SAMPLES + 1:]
        if n > 1 and original in have:
            counts['%dx, its 1x original shipped' % n] += 1
            r = original
        else:
            counts['%dx, %s' % (n, 'shipped' if r in have else 'not shipped')] += 1
        if r not in seen:
            seen.add(r)
            out.append(r)
    Path(sys.argv[3]).write_bytes(struct.pack('<III', shipped.RECIPE_MAGIC, shipped.RECIPE_VERSION, size) + b''.join(out))
    print('%d recorded recipes: %s' % (len(recorded), ', '.join('%d %s' % (v, k) for k, v in sorted(counts.items()))))
    print('%s: %d recipes' % (sys.argv[3], len(out)))


if __name__ == '__main__':
    main()
