#!/usr/bin/env python3
"""Inventory of a stripped i386 ELF module: exports, imports by library, RTTI classes with
their bases, vtables (slot count and first-slot targets), interface-version strings, source
paths, and function names grouped by class (from .symtab or a symbol-port map).

usage: crowbar_inventory.py <module.so> [--map <mod>.lnx.map] [--known known_idents.txt] --out <dir>

Writes <dir>/{summary.txt,classes.tsv,vtables.tsv,functions.tsv,strings.txt}.
"""
import sys, os, re, struct, argparse, collections, subprocess
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from elftools.elf.dynamic import DynamicSection

R_386_32, R_386_RELATIVE = 1, 8
IFACE_RE = re.compile(rb'^[A-Za-z_][A-Za-z0-9_]*?(?:_?[Vv]ersion|_V|_)?[0-9]{3}$')


def demangle(names):
    if not names:
        return []
    p = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True)
    return p.stdout.split('\n')[:len(names)]


class Img:
    def __init__(self, path):
        self.f = open(path, 'rb')
        self.e = ELFFile(self.f)
        self.secs = [s for s in self.e.iter_sections()]
        self.mem = []
        for s in self.secs:
            if s['sh_addr'] and s['sh_type'] in ('SHT_PROGBITS', 'SHT_INIT_ARRAY', 'SHT_FINI_ARRAY'):
                self.mem.append((s['sh_addr'], s['sh_addr'] + s['sh_size'], s.name, s.data()))
        self.text = self.e.get_section_by_name('.text')
        self.tlo = self.text['sh_addr']; self.thi = self.tlo + self.text['sh_size']
        self.rel = {}      # addr -> ('sym', name) | ('rel', None)
        dsyms = self.e.get_section_by_name('.dynsym')
        for s in self.secs:
            if isinstance(s, RelocationSection) and s['sh_flags'] & 2:
                for r in s.iter_relocations():
                    t = r['r_info_type']
                    if t == R_386_32 and r['r_info_sym']:
                        self.rel[r['r_offset']] = ('sym', dsyms.get_symbol(r['r_info_sym']).name)
                    elif t == R_386_RELATIVE:
                        self.rel[r['r_offset']] = ('rel', None)

    def sec_of(self, a):
        for lo, hi, n, d in self.mem:
            if lo <= a < hi:
                return n
        return None

    def u32(self, a):
        for lo, hi, n, d in self.mem:
            if lo <= a and a + 4 <= hi:
                return struct.unpack_from('<I', d, a - lo)[0]
        return None

    def cstr(self, a):
        for lo, hi, n, d in self.mem:
            if lo <= a < hi:
                e = d.find(b'\0', a - lo)
                return d[a - lo:e].decode('latin1')
        return None


def rtti(img):
    """typeinfo objects: addr -> dict(name, kind, bases=[(addr, offset_flags)])."""
    kinds = {'_ZTVN10__cxxabiv117__class_type_infoE': 'class',
             '_ZTVN10__cxxabiv120__si_class_type_infoE': 'si',
             '_ZTVN10__cxxabiv121__vmi_class_type_infoE': 'vmi'}
    tis = {}
    for a, (k, sym) in img.rel.items():
        if k != 'sym' or sym not in kinds:
            continue
        name = img.cstr(img.u32(a + 4) or 0)
        if not name:
            continue
        kind = kinds[sym]
        bases = []
        if kind == 'si':
            bases.append((img.u32(a + 8), 0))
        elif kind == 'vmi':
            n = img.u32(a + 12) or 0
            for i in range(min(n, 32)):
                bases.append((img.u32(a + 16 + 8 * i), img.u32(a + 20 + 8 * i)))
        tis[a] = dict(name=name, kind=kind, bases=bases)
    return tis


def vtables(img, tis):
    """Primary and secondary vtables: (addr_of_first_slot, typeinfo, offset_to_top, slots)."""
    out = []
    for lo, hi, n, d in img.mem:
        if n not in ('.data.rel.ro', '.data'):
            continue
        a = lo
        while a + 8 <= hi:
            ti = img.u32(a + 4)
            ott = img.u32(a)
            if ti in tis and (a + 4) in img.rel and ott is not None and (ott == 0 or ott > 0x80000000):
                slots, b = [], a + 8
                while b + 4 <= hi:
                    v = img.u32(b)
                    r = img.rel.get(b)
                    if r and r[0] == 'sym' and r[1] == '__cxa_pure_virtual':
                        slots.append('pure')
                    elif img.tlo <= (v or 0) < img.thi:
                        slots.append(v)
                    elif v == 0 and r is None and b + 8 <= hi and img.u32(b + 4) in tis:
                        break
                    else:
                        break
                    b += 4
                out.append((a + 8, ti, ott if ott == 0 else ott - (1 << 32), slots))
                a = b if b > a + 8 else a + 4
            else:
                a += 4
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('so')
    ap.add_argument('--map')
    ap.add_argument('--known')
    ap.add_argument('--out', required=True)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    img = Img(a.so)
    e = img.e
    S = []
    S.append(f'module: {a.so}')
    S.append('sections: ' + ', '.join(f"{s.name}={s['sh_size']:#x}" for s in img.secs if s['sh_addr']))
    dyn = next(s for s in img.secs if isinstance(s, DynamicSection))
    needed = [t.needed for t in dyn.iter_tags() if t.entry.d_tag == 'DT_NEEDED']
    rp = [getattr(t, 'rpath', None) or getattr(t, 'runpath', None) for t in dyn.iter_tags()
          if t.entry.d_tag in ('DT_RPATH', 'DT_RUNPATH')]
    S.append('NEEDED: ' + ' '.join(needed))
    if rp:
        S.append('RPATH: ' + ' '.join(rp))
    cm = e.get_section_by_name('.comment')
    if cm:
        S.append('.comment: ' + ' | '.join(x.decode() for x in cm.data().split(b'\0') if x))
    exports, imports = [], []
    for s in e.get_section_by_name('.dynsym').iter_symbols():
        if not s.name:
            continue
        (imports if s['st_shndx'] == 'SHN_UNDEF' else exports).append(s)
    S.append(f'exports ({len(exports)}): ' + ' '.join(sorted(s.name for s in exports
                                                             if s['st_info']['type'] in ('STT_FUNC', 'STT_OBJECT'))[:60]))
    # imports grouped by an obvious prefix family
    fam = collections.Counter()
    for s in imports:
        n = s.name
        f = ('Qt' if re.match(r'_Z.*Q[A-Z]', n) or n.startswith('qt_') or 'Q' in n[:6] and n.startswith('_ZN') and 'Q' in n[3:6]
             else 'Steam' if 'Steam' in n else 'tier0/vstdlib' if n[:1].isupper() or 'Thread' in n or 'VProf' in n
             else 'libc/libstdc++')
        fam[f] += 1
    S.append('imports by family: ' + ', '.join(f'{k} {v}' for k, v in fam.most_common()))
    # strings
    ro = e.get_section_by_name('.rodata').data()
    strs = [x for x in re.findall(rb'[\x20-\x7e]{4,}', ro)]
    ifaces = sorted({x.decode() for x in strs if IFACE_RE.match(x) and not x.isdigit()})
    paths = sorted({x.decode() for x in strs if x.startswith(b'/workspace/') or x.endswith((b'.cpp', b'.h', b'.qml', b'.res'))})
    S.append(f'interface-like strings ({len(ifaces)}): ' + ' '.join(ifaces))
    S.append(f'source paths / file names ({len(paths)}): ' + ' '.join(paths[:80]))
    with open(os.path.join(a.out, 'strings.txt'), 'w') as f:
        for x in strs:
            f.write(x.decode() + '\n')
    # RTTI
    tis = rtti(img)
    names = {ad: t['name'] for ad, t in tis.items()}
    dnames = dict(zip(names.keys(), demangle(['_ZTS' + n for n in names.values()])))
    for ad in dnames:
        dnames[ad] = dnames[ad].replace('typeinfo name for ', '')
    known = set()
    if a.known and os.path.exists(a.known):
        known = {l.strip() for l in open(a.known)}
    vts = vtables(img, tis)
    prim = {}
    for slot0, ti, ott, slots in vts:
        if ott == 0 and ti not in prim:
            prim[ti] = (slot0, slots)
    with open(os.path.join(a.out, 'classes.tsv'), 'w') as f:
        f.write('class\tkind\tbases\tprimary_vtable\tslots\tsecondary_vtables\tknown_to_valve_trees\n')
        for ad, t in sorted(tis.items(), key=lambda kv: dnames[kv[0]]):
            bases = ','.join(dnames.get(b, hex(b or 0)) + (f'@{(of >> 8)}' if of else '') for b, of in t['bases'])
            pv = prim.get(ad)
            sec = sum(1 for v in vts if v[1] == ad and v[2] != 0)
            short = dnames[ad].split('<')[0].split('::')[-1]
            f.write(f"{dnames[ad]}\t{t['kind']}\t{bases}\t{hex(pv[0]) if pv else ''}\t{len(pv[1]) if pv else ''}\t{sec}\t"
                    f"{'yes' if short in known else ('no' if known else '')}\n")
    # functions
    fnames = {}
    st = e.get_section_by_name('.symtab')
    if st:
        for s in st.iter_symbols():
            if s['st_info']['type'] == 'STT_FUNC' and s['st_size'] and s['st_shndx'] != 'SHN_UNDEF':
                fnames[s['st_value']] = (s.name, s['st_size'], 1.0, 'symtab')
    if a.map:
        for line in open(a.map):
            if not line.startswith('0x'):
                continue
            p = line.rstrip('\n').split('\t')
            if len(p) >= 4 and p[1]:
                fnames.setdefault(int(p[0], 16), (p[1], int(p[2]), float(p[3] or 0), p[4] if len(p) > 4 else ''))
    items = sorted(fnames.items())
    dem = demangle([v[0] for _, v in items])
    with open(os.path.join(a.out, 'vtables.tsv'), 'w') as f:
        f.write('vtable_slot0\tclass\toffset_to_top\tslots\tslot_targets\n')
        for slot0, ti, ott, slots in sorted(vts):
            tg = ' '.join('pure' if x == 'pure' else hex(x) for x in slots)
            f.write(f"{slot0:#x}\t{dnames[ti]}\t{ott}\t{len(slots)}\t{tg}\n")
    byclass = collections.Counter(); bybytes = collections.Counter()
    with open(os.path.join(a.out, 'functions.tsv'), 'w') as f:
        f.write('addr\tsize\tconf\tmethod\tname\tdemangled\n')
        for (ad, (n, sz, c, m)), d in zip(items, dem):
            f.write(f'{ad:#x}\t{sz}\t{c}\t{m}\t{n}\t{d}\n')
            cls = d.split('(')[0].rsplit('::', 1)[0] if '::' in d.split('(')[0] else '<free>'
            byclass[cls] += 1; bybytes[cls] += sz
    S.append(f'RTTI classes: {len(tis)}; vtables: {len(vts)} ({len(prim)} primary)')
    if known:
        unk = sorted(dnames[ad] for ad in tis if dnames[ad].split('<')[0].split('::')[-1] not in known)
        S.append(f'classes unknown to SDK 2013 + leak ({len(unk)}): ' + ' '.join(unk))
    S.append(f'named functions: {len(items)} ({sum(v[1] for _, v in items)} bytes)')
    S.append('top classes by named bytes: ' + ', '.join(f'{k} {bybytes[k]}' for k, _ in bybytes.most_common(40)))
    open(os.path.join(a.out, 'summary.txt'), 'w').write('\n'.join(S) + '\n')
    print('\n'.join(S[:8]))


if __name__ == '__main__':
    main()
