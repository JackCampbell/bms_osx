#!/usr/bin/env python3
"""Compare the file layout of a linked module with its retail counterpart.

usage: layout.py <ours.so> <retail.so>

Sections (order, sizes), DT_NEEDED, SONAME, TEXTREL, .comment strings, build-id and
.gnu_debuglink. report.py uses compare() and the md_* helpers.
"""
import os, struct, sys
from elftools.elf.elffile import ELFFile
from elftools.elf.dynamic import DynamicSection

KEY = ['.text', '.rodata', '.data.rel.ro', '.data', '.bss', '.eh_frame', '.gcc_except_table', '.dynsym']


def info(path):
    with open(path, 'rb') as f:
        e = ELFFile(f)
        secs, needed, soname, textrel, comment, build_id, debuglink = [], [], None, False, [], None, None
        for s in e.iter_sections():
            if not s.name:
                continue
            secs.append((s.name, s['sh_size']))
            if isinstance(s, DynamicSection):
                for t in s.iter_tags():
                    if t.entry.d_tag == 'DT_NEEDED':
                        needed.append(t.needed)
                    elif t.entry.d_tag == 'DT_SONAME':
                        soname = t.soname
                    elif t.entry.d_tag == 'DT_TEXTREL' or (t.entry.d_tag == 'DT_FLAGS' and t.entry.d_val & 4):
                        textrel = True
            elif s.name == '.comment':
                comment = [c.decode('latin-1') for c in s.data().split(b'\0') if c]
            elif s.name == '.note.gnu.build-id':
                d = s.data()
                namesz, descsz = struct.unpack_from('<II', d)
                build_id = d[12 + ((namesz + 3) & ~3):][:descsz].hex()
            elif s.name == '.gnu_debuglink':
                d = s.data()
                name = d.split(b'\0')[0].decode()
                debuglink = (name, d[-4:].hex())
        return dict(sections=secs, needed=needed, soname=soname, textrel=textrel, comment=comment,
                    build_id=build_id, debuglink=debuglink, size=os.path.getsize(path))


def compare(ours, retail):
    a, b = info(ours), info(retail)
    an, bn = [n for n, _ in a['sections']], [n for n, _ in b['sections']]
    sa, sb = dict(a['sections']), dict(b['sections'])
    return dict(ours=ours, retail=retail, size=(a['size'], b['size']),
                order_equal=an == bn, missing=[n for n in bn if n not in sa], extra=[n for n in an if n not in sb],
                sizes={n: (sa.get(n), sb.get(n)) for n in dict.fromkeys(bn + an)},
                needed=(a['needed'], b['needed']), soname=(a['soname'], b['soname']),
                textrel=(a['textrel'], b['textrel']), comment=(a['comment'], b['comment']),
                build_id=(a['build_id'], b['build_id']), debuglink=(a['debuglink'], b['debuglink']))


def delta(pair):
    a, b = pair
    if a is None or b is None:
        return '-' if a == b else ('missing' if a is None else 'extra')
    if a == b:
        return '='
    return '%+.1f%%' % (100.0 * (a - b) / b) if b else '+%d' % a


def oneline(lo):
    s = lo['sizes']
    return ('file %s, sections %s, .text %s, .rodata %s, .data %s, .bss %s, NEEDED %s, .comment %s, TEXTREL %s/%s' % (
        delta(lo['size']), 'same order' if lo['order_equal'] else 'differ (-%s +%s)' % (
            ','.join(lo['missing']) or '0', ','.join(lo['extra']) or '0'),
        delta(s.get('.text', (None, None))), delta(s.get('.rodata', (None, None))),
        delta(s.get('.data', (None, None))), delta(s.get('.bss', (None, None))),
        'equal' if lo['needed'][0] == lo['needed'][1] else 'differ',
        'equal' if lo['comment'][0] == lo['comment'][1] else 'differ',
        'y' if lo['textrel'][0] else 'n', 'y' if lo['textrel'][1] else 'n'))


def md_header():
    cols = ['module', 'file', 'section set/order'] + ['`%s`' % k for k in KEY] + ['NEEDED', '`.comment`', 'TEXTREL ours/retail']
    return '| %s |\n|%s' % (' | '.join(cols), '---|' * len(cols))


def md_row(mid, lo):
    s = lo['sizes']
    order = 'same' if lo['order_equal'] else ('same set, order differs' if not lo['missing'] and not lo['extra']
                                               else '-%d +%d' % (len(lo['missing']), len(lo['extra'])))
    cells = ['`%s`' % mid, delta(lo['size']), order] + [delta(s.get(k, (None, None))) for k in KEY] + [
        'equal' if lo['needed'][0] == lo['needed'][1] else 'differs',
        'equal' if lo['comment'][0] == lo['comment'][1] else 'differs',
        '%s/%s' % ('y' if lo['textrel'][0] else 'n', 'y' if lo['textrel'][1] else 'n')]
    return '| %s |' % ' | '.join(cells)


def md_details(mid, lo):
    out = []
    if lo['missing'] or lo['extra']:
        out.append('- `%s` sections missing: %s; extra: %s' % (
            mid, ', '.join('`%s`' % n for n in lo['missing']) or 'none', ', '.join('`%s`' % n for n in lo['extra']) or 'none'))
    elif not lo['order_equal']:
        out.append('- `%s` section order differs' % mid)
    a, b = lo['needed']
    if a != b:
        out.append('- `%s` NEEDED: ours %s; retail %s' % (mid, ' '.join(a), ' '.join(b)))
    a, b = lo['comment']
    if a != b:
        out.append('- `%s` .comment: ours %s; retail %s' % (mid, ' + '.join('`%s`' % c for c in a),
                                                         ' + '.join('`%s`' % c for c in b)))
    return out


if __name__ == '__main__':
    lo = compare(sys.argv[1], sys.argv[2])
    print(oneline(lo))
    for n, (x, y) in lo['sizes'].items():
        print('  %-24s %10s %10s %s' % (n, x, y, delta((x, y))))
    for l in md_details('module', lo):
        print(l)
