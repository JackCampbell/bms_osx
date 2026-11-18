#!/usr/bin/env python3
"""Whole-file comparison of a linked module with retail, after the 24-byte identity patch.

usage: wholefile.py <ours.so> <retail.so> [-o patched.so] [--no-patch]

The build-id (sha1 over the unstripped link, 20 bytes) and the .gnu_debuglink CRC32 of the
.dbg file (4 bytes) hash DWARF that cannot be reproduced, so copy retail's values into a copy of
ours (default <ours>.patched) before comparing. Then report, per section, the bytes that differ:
by file offset (cmp -l) when both files have the same size and section table, otherwise by
section name over the common length plus the size delta. Exit status 0 when the patched file is
byte-identical to retail.
"""
import argparse, os, shutil, struct, sys
from elftools.elf.elffile import ELFFile


def sections(path):
    with open(path, 'rb') as f:
        e = ELFFile(f)
        out = []
        for s in e.iter_sections():
            if s.name:
                size = 0 if s['sh_type'] == 'SHT_NOBITS' else s['sh_size']
                out.append(dict(name=s.name, off=s['sh_offset'], size=size, type=s['sh_type']))
        return out, e.header['e_shoff'], e.header['e_shnum'] * e.header['e_shentsize']


def id_fields(path):
    """File offsets of the build-id descriptor and the debuglink CRC."""
    secs, _, _ = sections(path)
    data = open(path, 'rb').read()
    bid = crc = None
    for s in secs:
        if s['name'] == '.note.gnu.build-id':
            namesz, descsz = struct.unpack_from('<II', data, s['off'])
            bid = (s['off'] + 12 + ((namesz + 3) & ~3), descsz)
        elif s['name'] == '.gnu_debuglink':
            crc = (s['off'] + s['size'] - 4, 4)
    return bid, crc


def patch(ours, retail, out):
    shutil.copyfile(ours, out)
    rb = open(retail, 'rb').read()
    (ob, oc), (rbid, rcrc) = id_fields(ours), id_fields(retail)
    n = 0
    with open(out, 'r+b') as f:
        for mine, theirs in ((ob, rbid), (oc, rcrc)):
            if mine and theirs and mine[1] == theirs[1]:
                f.seek(mine[0])
                f.write(rb[theirs[0]:theirs[0] + theirs[1]])
                n += mine[1]
    return n


def ndiff(a, b):
    if a == b:
        return 0
    return sum(1 for x, y in zip(a, b) if x != y) + abs(len(a) - len(b))


def compare(ours, retail):
    A, B = open(ours, 'rb').read(), open(retail, 'rb').read()
    sa, sha, shla = sections(ours)
    sb, shb, shlb = sections(retail)
    rows = []
    same_layout = len(A) == len(B) and [(s['name'], s['off'], s['size']) for s in sa] == \
        [(s['name'], s['off'], s['size']) for s in sb]
    if same_layout:
        covered = bytearray(len(A))
        for s in sa:
            d = ndiff(A[s['off']:s['off'] + s['size']], B[s['off']:s['off'] + s['size']])
            rows.append((s['name'], s['size'], s['size'], d))
            covered[s['off']:s['off'] + s['size']] = b'\1' * s['size']
        covered[sha:sha + shla] = b'\1' * shla
        rows.append(('(section headers)', shla, shlb, ndiff(A[sha:sha + shla], B[shb:shb + shlb])))
        rest = sum(1 for i in range(len(A)) if not covered[i] and A[i] != B[i])
        rows.append(('(ELF/program headers, padding)', len(A) - sum(covered), len(B) - sum(covered), rest))
    else:
        byname = {s['name']: s for s in sb}
        for s in sa:
            t = byname.get(s['name'])
            if t is None:
                rows.append((s['name'], s['size'], None, s['size']))
                continue
            rows.append((s['name'], s['size'], t['size'],
                         ndiff(A[s['off']:s['off'] + s['size']], B[t['off']:t['off'] + t['size']])))
        for t in sb:
            if t['name'] not in {s['name'] for s in sa}:
                rows.append((t['name'], None, t['size'], t['size']))
    return same_layout, len(A), len(B), rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('ours')
    ap.add_argument('retail')
    ap.add_argument('-o', '--out')
    ap.add_argument('--no-patch', action='store_true')
    a = ap.parse_args()
    target = a.ours
    if not a.no_patch:
        target = a.out or a.ours + '.patched'
        n = patch(a.ours, a.retail, target)
        print('patched %d bytes (build-id + debuglink CRC) into %s' % (n, target))
    same, la, lb, rows = compare(target, a.retail)
    print('file size ours %d retail %d; layout %s' % (la, lb, 'identical (cmp by offset)' if same
                                                       else 'differs (cmp by section name)'))
    print('%-32s %10s %10s %10s' % ('section', 'ours', 'retail', 'diff bytes'))
    total = 0
    for name, x, y, d in rows:
        total += d
        if d or not same:
            print('%-32s %10s %10s %10d' % (name, x if x is not None else '-', y if y is not None else '-', d))
    print('total differing bytes: %d%s' % (total, ' (byte-identical)' if total == 0 and same else ''))
    sys.exit(0 if total == 0 and same else 1)


if __name__ == '__main__':
    main()
