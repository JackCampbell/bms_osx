#!/usr/bin/env python3
"""Compare one object's .text function order with retail.

usage: tuorder.py <retail.so> <obj.o> [-q]

Lists the functions of the object's plain .text section (COMDAT groups excluded) in address
order, each with its retail address in <retail.so> (local symbols included; GCC clone numbers
.part.N/.isra.N/.constprop.N are matched by base name). Prints "order: OK" when the retail
addresses rise in the same order, otherwise the functions that are out of place and the size of
the shift at the first difference. -q prints only the summary line.
"""
import re, sys
from elftools.elf.elffile import ELFFile

clone = re.compile(r'\.(part|isra|constprop|cold)\.\d+')


def norm(n):
    return clone.sub(lambda m: '.' + m.group(1), n)


def syms(path, want_text_only):
    f = ELFFile(open(path, 'rb'))
    secs = [s.name for s in f.iter_sections()]
    out = []
    st = f.get_section_by_name('.symtab')
    for s in st.iter_symbols():
        if s['st_info']['type'] != 'STT_FUNC' or not s.name or s['st_shndx'] in ('SHN_UNDEF', 'SHN_ABS'):
            continue
        if want_text_only and secs[s['st_shndx']] != '.text':
            continue
        out.append((s['st_value'], s['st_size'], s.name))
    if want_text_only:
        seen, uniq = set(), []
        for x in sorted(out, key=lambda x: (x[0], x[2])):
            if x[0] not in seen:
                seen.add(x[0])
                uniq.append(x)
        return uniq
    return sorted(out)


def main():
    retail, obj = sys.argv[1], sys.argv[2]
    quiet = '-q' in sys.argv[3:]
    ours = syms(obj, True)
    ret = {}
    for a, sz, n in syms(retail, False):
        ret.setdefault(norm(n), []).append((a, sz))
    rows = []
    for a, sz, n in ours:
        r = ret.get(norm(n))
        rows.append((a, sz, n, r[0][0] if r and len(r) == 1 else None, r[0][1] if r and len(r) == 1 else None))
    known = [r for r in rows if r[3] is not None]
    # longest increasing subsequence of retail addresses = functions in place
    import bisect
    seq = [r[3] for r in known]
    tails, idx, prev = [], [], [-1] * len(seq)
    for i, v in enumerate(seq):
        j = bisect.bisect_left([seq[t] for t in tails], v)
        if j == len(tails):
            tails.append(i)
        else:
            tails[j] = i
        prev[i] = tails[j - 1] if j else -1
    keep = set()
    k = tails[-1] if tails else -1
    while k >= 0:
        keep.add(k)
        k = prev[k]
    moved = [known[i][2] for i in range(len(known)) if i not in keep]
    # first offset difference: our offset from the TU start vs retail offset from its first function
    base_o, base_r = known[0][0], min(seq) if seq else 0
    first = None
    for i, (a, sz, n, ra, rs) in enumerate(known):
        if a - base_o != ra - base_r:
            first = (n, (a - base_o) - (ra - base_r))
            break
    unk = len(rows) - len(known)
    print(f"{obj}: {len(rows)} .text functions, {len(known)} in retail, {unk} unmapped; "
          f"order: {'OK' if not moved else f'{len(moved)} out of place'}; "
          f"first offset difference: {first[0] + f' ({first[1]:+d})' if first else 'none'}")
    if moved:
        print('  moved:', ' '.join(moved))
    if quiet:
        return
    for i, (a, sz, n, ra, rs) in enumerate(rows):
        mark = ' ' if ra is None or known.index(rows[i]) in keep else '*'
        ras = f'{ra:#x}' if ra is not None else '-'
        print(f'{mark} {a - base_o:6x} {sz:5d}  {ras:>9} {rs if rs is not None else "-":>5}  {n}')


if __name__ == '__main__':
    main()
