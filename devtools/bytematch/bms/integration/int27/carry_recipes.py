#!/usr/bin/env python3
"""Carry a tometal pipeline recipe list over the vertex-colour saturate rewrite (789d646c5).

usage: carry_recipes.py <old corpus> <old list> <new list>
The rewrite changed the MSL, so the hash, of every vertex shader that outputs colours: a list recorded
before it names shaders the shipped libraries no longer have, and tometal pre-builds none of it. This maps
each old vertex-shader hash to the new one with the substitution of metal/corpus_saturate.py and rewrites
only that field of each recipe. Pixel shaders and the pipeline state are kept. Filter the result with
metal/merge_recipes.py --libs before shipping it.
"""
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / 'macos/metal'))
from build_metallib import fnv1a64  # noqa: E402
from merge_recipes import MAGIC, VERSION, read  # noqa: E402

# The substitution of metal/corpus_saturate.py, a script that runs when imported.
OLD = '\ttogl_out.gl_FrontColor = gl_FrontColor;\n\ttogl_out.gl_FrontSecondaryColor = gl_FrontSecondaryColor;\n'
NEW = ('\ttogl_out.gl_FrontColor = saturate( gl_FrontColor );\n'
       '\ttogl_out.gl_FrontSecondaryColor = saturate( gl_FrontSecondaryColor );\n')


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    corpus, old_list, new_list = Path(sys.argv[1]), sys.argv[2], Path(sys.argv[3])
    renamed = {}
    for source in corpus.glob('*_vs.metal'):
        raw = source.read_bytes()
        msl = raw[raw.index(b'\n') + 1:].decode()
        if OLD in msl:
            renamed[int(source.name.split('_')[0], 16)] = fnv1a64(msl.replace(OLD, NEW).encode())
    size, records = read(old_list)
    out, changed = [], 0
    for record in records:
        vs = struct.unpack_from('<Q', record)[0]
        if vs in renamed:
            record = struct.pack('<Q', renamed[vs]) + record[8:]
            changed += 1
        out.append(record)
    new_list.write_bytes(struct.pack('<III', MAGIC, VERSION, size) + b''.join(out))
    print(f'{new_list}: {len(out)} recipes, {changed} vertex hashes carried over ({len(renamed)} renamed shaders)')


if __name__ == '__main__':
    main()
