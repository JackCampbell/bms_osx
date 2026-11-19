#!/usr/bin/env python3
"""Base-class chains and sizeof of retail classes, read from server_srv.so typeinfo.

usage: hier.py CLASS [...]        (or --tu SUBSTR: every class with a vtable among the TU's functions)
"""
import argparse, json, os, re, struct, subprocess, sys

from elftools.elf.elffile import ELFFile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'server'))
RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
DT = os.path.join(HERE, '..', 'datatables', 'json', 'server_srv.json')


class Img:
    def __init__(self, path):
        self.f = open(path, 'rb')
        e = ELFFile(self.f)
        self.secs = [(s['sh_addr'], s.data()) for s in e.iter_sections()
                     if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS']
        self.sym = {}
        self.addr2 = {}
        for s in e.get_section_by_name('.symtab').iter_symbols():
            if s.name.startswith(('_ZTI', '_ZTV', '_ZTS')):
                self.sym[s.name] = s['st_value']
                self.addr2[s['st_value']] = s.name
        self.rel = {}
        for s in e.iter_sections():
            if s['sh_type'] == 'SHT_REL':
                st = e.get_section(s['sh_link'])
                for r in s.iter_relocations():
                    if r['r_info_sym']:
                        self.rel[r['r_offset']] = st.get_symbol(r['r_info_sym']).name

    def u32(self, a):
        for b, d in self.secs:
            if b <= a < b + len(d):
                return struct.unpack_from('<I', d, a - b)[0]


def demangle(names):
    out = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True).stdout.split('\n')
    return out


def bases(img, ti):
    kind = img.rel.get(ti, '')
    if 'si_class' in kind:
        return [(img.addr2.get(img.u32(ti + 8)), 0)]
    if 'vmi_class' in kind:
        n = img.u32(ti + 12)
        return [(img.addr2.get(img.u32(ti + 16 + 8 * i)), img.u32(ti + 20 + 8 * i) >> 8) for i in range(n)]
    return []


def mangle_cls(c):
    return '_ZTI' + ''.join(f'{len(p)}{p}' for p in [c]) if '::' not in c else None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('classes', nargs='*')
    ap.add_argument('--tu')
    a = ap.parse_args()
    img = Img(RETAIL)
    sizes = {}
    try:
        dt = json.load(open(DT))
        for fac in dt.get('factories', []):
            sizes[fac.get('cls')] = fac.get('size')
    except Exception:
        pass
    cls = list(a.classes)
    if a.tu:
        import mf
        d = mf.load()
        for t in d['tus']:
            if a.tu in t['file']:
                for f in t['functions']:
                    dem = f['dem'] or ''
                    if '::' in dem and '(' in dem:
                        c = dem.split('(')[0].rsplit('::', 1)[0]
                        if '<' not in c and c not in cls and ('_ZTI' + str(len(c)) + c) in img.sym:
                            cls.append(c)
    for c in cls:
        ti = img.sym.get('_ZTI' + str(len(c)) + c)
        if ti is None:
            print(c, '?')
            continue
        chain = []
        cur = ti
        while cur:
            b = bases(img, cur)
            if not b:
                break
            chain.append(','.join(re.sub(r'^\d+', '', (n or '?')[4:]) + (f'@{o}' if o else '') for n, o in b))
            cur = img.sym.get(b[0][0]) if b[0][0] else None
        print(f"{c} [{sizes.get(c, '')}] : {' <- '.join(chain)}")


if __name__ == '__main__':
    main()
