#!/usr/bin/env python3
"""String-constant diff for the engine modules (after bms-render-r2's render/strdiff.py): retail
strings that none of our objects carry, with the retail functions that reference them and those
functions' status in a match result.

usage: strdiff.py [--map <map>] <retail.so> <result.json> <obj dir> ... [--all] [--min N] [--tsv out]

engine_srv.so names come from its .symtab; for engine.so pass --map (engine.lnx.map.r3 or a
corrected copy). A retail string counts as ours when one of our objects' .rodata* strings equals it
or ends with it (the linker merges suffixes). References are GOT-relative operands and relocated
words in data sections. A referencing function that the result doesn't pair with one of our
objects is attributed to an object when the nearest paired functions on both sides belong to the
same one (shown as `~obj`): that is unwritten code inside a TU we compile. By default only strings
with at least one such paired or attributed reference are printed (the rest belong to static
libraries and third-party code); --all prints every retail-only string.
"""
import sys, os, re, json, argparse, glob, bisect, subprocess
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import capstone

PR = set(range(32, 127)) | {9, 10, 13}


def cstrings(data, base, minlen):
    out, i = [], 0
    while i < len(data):
        j = data.find(b'\0', i)
        if j < 0:
            break
        s = data[i:j]
        if len(s) >= minlen and all(c in PR for c in s):
            out.append((base + i, s))
        i = j + 1
    return out


def ours_strings(dirs):
    S = set()
    for d in dirs:
        for f in glob.glob(os.path.join(d, '*.o')):
            e = ELFFile(open(f, 'rb'))
            for sec in e.iter_sections():
                if sec.name.startswith('.rodata') and sec['sh_type'] == 'SHT_PROGBITS':
                    for _, s in cstrings(sec.data(), 0, 1):
                        S.add(s)
    return S


def demangle(names):
    out = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True).stdout
    return dict(zip(names, out.split('\n')))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--map')
    ap.add_argument('retail')
    ap.add_argument('result')
    ap.add_argument('objdirs', nargs='+')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--min', type=int, default=4)
    ap.add_argument('--tsv')
    a = ap.parse_args()

    elf = ELFFile(open(a.retail, 'rb'))
    got = elf.get_section_by_name('.got.plt')['sh_addr']
    names = {}
    st = elf.get_section_by_name('.symtab')
    if st:
        for s in st.iter_symbols():
            if s['st_info']['type'] == 'STT_FUNC' and s['st_value']:
                names.setdefault(s['st_value'], s.name)
    if a.map:
        for line in open(a.map):
            p = line.split('\t')
            if len(p) >= 3 and p[0].startswith('0x'):
                names[int(p[0], 16)] = p[1]
    for s in elf.get_section_by_name('.dynsym').iter_symbols():
        if s['st_value'] and s['st_info']['type'] == 'STT_FUNC':
            names.setdefault(s['st_value'], s.name)
    fde = {}
    for e in elf.get_dwarf_info().EH_CFI_entries():
        h = getattr(e, 'header', None)
        if h is not None and 'initial_location' in h:
            fde[h['initial_location']] = h['address_range']
    secs = [s for s in elf.iter_sections() if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS']

    def read(ad, n):
        for s in secs:
            if s['sh_addr'] <= ad < s['sh_addr'] + s['sh_size']:
                return s.data()[ad - s['sh_addr']:ad - s['sh_addr'] + n]
        return b''

    ours = ours_strings(a.objdirs)
    tails = set()
    for s in ours:
        for k in range(len(s)):
            tails.add(s[k:])
    ro = elf.get_section_by_name('.rodata')
    # up to 4 leading bytes may be non-string data glued to the string
    ret = [(ad, s) for ad, s in cstrings(ro.data(), ro['sh_addr'], a.min)
           if not any(s[k:] in tails for k in range(min(5, len(s) - a.min + 1)))]
    want = {ad: s for ad, s in ret}
    starts = sorted(want)

    def owner(t):
        k = bisect.bisect_right(starts, t) - 1
        if k >= 0 and t < starts[k] + len(want[starts[k]]):
            o = t - starts[k]
            if o > 0 and want[starts[k]][o:] in tails:
                return None
            return starts[k]
        return None

    refs = {}
    rel = set()
    for sec in elf.iter_sections():
        if isinstance(sec, RelocationSection):
            for r in sec.iter_relocations():
                if r['r_info_type'] == 8:  # R_386_RELATIVE
                    rel.add(r['r_offset'])
    ptrs = {}
    for sec in elf.iter_sections():
        if sec.name in ('.data', '.rodata', '.init_array') or sec.name.startswith('.data.rel'):
            d = sec.data()
            for off in range(0, len(d) - 3, 4):
                if sec['sh_addr'] + off not in rel:
                    continue
                o = owner(int.from_bytes(d[off:off + 4], 'little'))
                if o is not None:
                    refs.setdefault(o, set()).add(('data', sec['sh_addr'] + off))
                    ptrs[sec['sh_addr'] + off] = o
    text = elf.get_section_by_name('.text')
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    rx = re.compile(r'\[e[a-z]{2} ([+-]) (0x[0-9a-f]+)\]')
    fstarts = sorted(fde)
    for fa in fstarts:
        if not (text['sh_addr'] <= fa < text['sh_addr'] + text['sh_size']):
            continue
        for i in cs.disasm(read(fa, fde[fa]), fa):
            for m in rx.finditer(i.op_str):
                t = (got + int(m.group(2), 16) * (1 if m.group(1) == '+' else -1)) & 0xffffffff
                o = owner(t)
                if o is not None:
                    refs.setdefault(o, set()).add(fa)
                elif t in ptrs and m.group(0).startswith('[ebx'):
                    refs.setdefault(ptrs[t], set()).add(fa)

    res = json.load(open(a.result))
    paired = {}
    for r in res:
        if r.get('retail'):
            paired[int(r['retail'], 16)] = (r['obj'], r['status'])
    pstarts = sorted(paired)

    def attribute(fa):
        if fa in paired:
            return paired[fa][0], paired[fa][1]
        k = bisect.bisect_right(pstarts, fa)
        if 0 < k < len(pstarts):
            lo, hi = paired[pstarts[k - 1]][0], paired[pstarts[k]][0]
            if lo == hi:
                return '~' + lo, 'unpaired'
        return None, None

    fnames = [names.get(f, '') for fs in refs.values() for f in fs if not isinstance(f, tuple)]
    dm = demangle(fnames)
    tsv = open(a.tsv, 'w') if a.tsv else None
    for ad, s in ret:
        rows, keep = [], False
        for f in sorted(refs.get(ad, set()), key=str):
            if isinstance(f, tuple):
                rows.append(f'data@{f[1]:#x}')
                continue
            n = names.get(f, f'sub_{f:x}')
            ob, stt = attribute(f)
            keep |= ob is not None
            rows.append(f'{f:#x} {dm.get(n, n)[:90]} [{ob or "-"} {stt or "-"}]')
            if tsv and ob:
                tsv.write(f'{ob}\t{f:#x}\t{dm.get(n, n)}\t{stt}\t{ad:#x}\t{s.decode(errors="replace")!r}\n')
        if not a.all and not keep:
            continue
        print(f'{ad:#x} {s.decode(errors="replace")[:140]!r}')
        for r in rows or ['(no reference found)']:
            print('    ' + r)


if __name__ == '__main__':
    main()
