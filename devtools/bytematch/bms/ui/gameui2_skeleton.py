#!/usr/bin/env python3
"""GameUI2 class list and skeleton headers.

usage: gameui2_skeleton.py <layouts GameUI2.json> <GameUI2.lnx.map> <outdir> <obj dir> [...]

Each retail RTTI class is classified by where our tree defines it (typeinfo name symbols in the
given object dirs: vgui_controls, gameui, ...), else as Crowbar-new. For Valve-GameUI-derived and
Crowbar classes a header skeleton is written: bases, sizeof, and per vtable slot whether it is
inherited unchanged from the primary base (same retail address), an override of the base's slot
(named from our base vtable in the objects), or a new virtual (named from the symbol-port map when
it has a name). Writes <outdir>/classes.tsv and <outdir>/<Class>.h.
"""
import sys, os, re, json, glob, subprocess, collections
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection


def demangle(names):
    if not names:
        return []
    p = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True)
    return p.stdout.split('\n')[:len(names)]


def obj_vtables(path):
    """{class typeinfo-name: [slot symbol, ...]} for the primary vtables defined in an object."""
    out = {}
    e = ELFFile(open(path, 'rb'))
    st = e.get_section_by_name('.symtab')
    if st is None:
        return out, set()
    syms = list(st.iter_symbols())
    tis = {s.name[4:] for s in syms if s.name.startswith('_ZTS') and s['st_shndx'] != 'SHN_UNDEF'}
    rels = {}
    for s in e.iter_sections():
        if isinstance(s, RelocationSection):
            rels[s['sh_info']] = s
    for s in syms:
        if not s.name.startswith('_ZTV') or s['st_shndx'] == 'SHN_UNDEF' or not isinstance(s['st_shndx'], int):
            continue
        r = rels.get(s['st_shndx'])
        if r is None:
            continue
        slots = {}
        for x in r.iter_relocations():
            off = x['r_offset'] - s['st_value']
            if 0 <= off < s['st_size']:
                slots[off // 4] = syms[x['r_info_sym']].name
        n = s['st_size'] // 4
        first = next((i for i in range(n) if (slots.get(i) or '').startswith('_ZTI')), None)
        if first is None:
            continue
        tab = []
        for i in range(first + 1, n):
            v = slots.get(i)
            if v and v.startswith('_ZTI'):
                tab = tab[:-1]
                break
            tab.append(v or '0')
        out[s.name[4:]] = tab
    return out, tis


def main():
    lj, mp, out = sys.argv[1:4]
    objdirs = sys.argv[4:]
    os.makedirs(out, exist_ok=True)
    classes = json.load(open(lj))['classes']
    names = {}
    for l in open(mp):
        if l.startswith('0x'):
            f = l.split('\t')
            if f[1]:
                names[int(f[0], 16)] = (f[1], float(f[3] or 0))
    origin, ourvt = {}, {}
    for d in objdirs:
        tag = d.rstrip('/').split('/')[-2] if 'obj_' in d else d
        for o in glob.glob(os.path.join(d, '*.o')):
            vt, tis = obj_vtables(o)
            ourvt.update(vt)
            for t in tis:
                origin.setdefault(t, (tag, os.path.basename(o)))
    # typeinfo-name (mangled, without _ZTS) for each demangled class name
    def mangle(c):
        parts = re.split(r'::', c)
        if '<' in c:
            return None
        return parts[0] if False else ('N' + ''.join(f'{len(p)}{p}' for p in parts) + 'E' if len(parts) > 1 else f'{len(c)}{c}')
    rows = []
    allnames = sorted({n for n, _ in names.values()})
    dmap = dict(zip(allnames, demangle(allnames)))
    for cls, info in sorted(classes.items()):
        m = mangle(cls)
        o = origin.get(m) if m else None
        kind = o[0] if o else 'crowbar-or-other'
        bases = info.get('bases', [])
        rows.append((cls, kind, o[1] if o else '', info.get('size', ''), ','.join(b[0] for b in bases),
                     len(info['tables'][0]['addrs']) if info.get('tables') else 0))
        if o and kind in ('vgui_controls', 'matsys_controls', 'vgui2'):
            continue
        if kind == 'crowbar-or-other' and (cls.startswith(('std::', 'CUtl', 'IKeyValues', 'CKeyValues', 'Con',
                                                              'IConVar', 'IConCommand', 'CDefault', 'CEmptyConVar',
                                                              'CFmtStr', 'IBaseInterface', 'CDllDemandLoader'))):
            continue
        prim = bases[0][0] if bases else None
        pinfo = classes.get(prim, {}) if prim else {}
        paddrs = pinfo['tables'][0]['addrs'] if pinfo.get('tables') else []
        pm = mangle(prim) if prim else None
        pours = ourvt.get(pm, []) if pm else []
        pdem = demangle(pours)
        lines = [f'// {cls}: GameUI2.so (build 26713286) skeleton from devtools/bytematch/bms/ui/gameui2_skeleton.py',
                 f'// origin: {kind} {o[1] if o else ""}; sizeof {info.get("size", "?")} (operator new)', '',
                 f'class {cls}' + (' : ' + ', '.join('public ' + b[0] for b in bases) if bases else ''), '{', 'public:']
        tabs = info.get('tables', [])
        for ti, t in enumerate(tabs):
            lines.append(f'\t// vtable {ti} offset_to_top {t.get("offset_to_top")}: {len(t["addrs"])} slots '
                         f'(primary base {prim}: {len(paddrs)})' if ti == 0 else
                         f'\t// vtable {ti} offset_to_top {t.get("offset_to_top")}: {len(t["addrs"])} slots')
            if ti:
                continue
            for i, a in enumerate(t['addrs']):
                base_name = pdem[i] if i < len(pdem) else ''
                if i < len(paddrs) and paddrs[i] == a:
                    continue
                nm = ''
                if a.startswith('0x') and int(a, 16) in names:
                    n, c = names[int(a, 16)]
                    nm = f'{dmap.get(n, n)} (map {c:.2f})'
                if i < len(paddrs):
                    lines.append(f'\t//  [{i}] {a} overrides {base_name or "?"}' + (f'  -- {nm}' if nm else ''))
                else:
                    lines.append(f'\t//  [{i}] {a} new virtual' + (f': {nm}' if nm else ''))
        lines.append('};')
        fn = re.sub(r'[^A-Za-z0-9_]+', '_', cls).strip('_')
        open(os.path.join(out, fn + '.h'), 'w').write('\n'.join(lines) + '\n')
    with open(os.path.join(out, 'classes.tsv'), 'w') as f:
        f.write('class\torigin\tour_object\tsizeof\tbases\tprimary_slots\n')
        for r in rows:
            f.write('\t'.join(str(x) for x in r) + '\n')
    c = collections.Counter(r[1] for r in rows)
    print(dict(c))


if __name__ == '__main__':
    main()
