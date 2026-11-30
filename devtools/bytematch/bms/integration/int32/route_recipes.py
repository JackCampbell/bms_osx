#!/usr/bin/env python3
"""A recipe list recorded at MSAA, made ready for metal/shipped_add.py --map-recipes.

usage: route_recipes.py <shipped tometal_pipelines.bin> <out.bin> <recorded mtlpipelines.bin> [...]
A recording with an empty shipped list (metal_route.py --baseline <a bin dir with empty lists>) holds every pipeline
the route used, the backbuffer's at the recording's sample count; a normal run's list holds those the shipped lists
lack. Each backbuffer-shaped MSAA recipe (without alpha-to-coverage) is written as its 1x original, so that
shipped_add.py lists it under the route's maps and metal/msaa_variants.py makes every sample count's copy. The rest
are written as recorded. Prints what the lists hold.
"""
import collections
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE.parents[1] / 'macos/metal'))
import msaa_variants  # noqa: E402
import shipped  # noqa: E402

SAMPLES, A2C = 181, 182		# MtlPipelineRecipe::samples, alphaToCoverage


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    size, lists = shipped.read_recipes_bin(Path(sys.argv[1]))
    have = set(lists)
    out, seen, counts = [], set(), collections.Counter()
    for path in sys.argv[3:]:
        recorded_size, recorded = shipped.read_recipes_bin(Path(path))
        assert recorded_size == size
        for r in recorded:
            n = r[SAMPLES]
            kind = '%dx' % n
            if n > 1 and not r[A2C] and msaa_variants.backbuffer_shaped(r[16:]):
                r = r[:SAMPLES] + b'\x01' + r[SAMPLES + 1:]
                kind += ' backbuffer as its 1x original'
            kind += ', shipped' if r in have else ', not shipped'
            if r not in seen:
                seen.add(r)
                counts[kind] += 1
                out.append(r)
    Path(sys.argv[2]).write_bytes(struct.pack('<III', shipped.RECIPE_MAGIC, shipped.RECIPE_VERSION, size) + b''.join(out))
    print('%s: %d recipes: %s' % (sys.argv[2], len(out), ', '.join('%d %s' % (v, k) for k, v in sorted(counts.items()))))


if __name__ == '__main__':
    main()
