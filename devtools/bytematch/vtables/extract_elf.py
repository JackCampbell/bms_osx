#!/usr/bin/env python3
"""Decode vtables and typeinfo from i386 ELF shared objects (Itanium C++ ABI).

Two modes, chosen per module:

  symbols   the module keeps `_ZTV` symbols with sizes (Black Mesa `*_srv.so`):
            each vtable object is decoded inside its symbol's extent.
  rtti-scan stripped modules: typeinfo objects are found through their
            `__cxxabiv1::*_class_type_info` vptr relocations and `_ZTS`
            names, then every `offset_to_top, &typeinfo` pair in the
            relocated data sections starts a vtable (sub)table.

Slots are named from the symbol table, then from an optional name map
(`ADDR NAME [SIZE]`, e.g. the symbol lane's `<module>.lnx.retail.map`), then by
decoding `this`-adjusting thunks; anything else stays `sub_<addr>`.

Output (one JSON per module), close to extract_retail.py's Mach-O format:

  classes: { "Class": { "bases": [[base, offset(, "virtual")], ...],
                        "vtable": "0x...", "size": bytes, "mode": "symbols",
                        "tables": [ { "offset_to_top": 0, "typeinfo": "Class",
                                      "slots": ["Class::Method(args)", ...],
                                      "addrs": ["0x...", ...] } ] } }

Usage: extract_elf.py [--map MODULE=FILE ...] [--mode auto|symbols|rtti-scan]
                      --out DIR module.so ...
"""
import argparse
import bisect
import json
import os
import re
import struct
import subprocess
import sys

R_386_32, R_386_RELATIVE = 1, 8
SHT_NOBITS, SHT_REL, SHT_SYMTAB, SHT_DYNSYM = 8, 9, 2, 11
SHF_ALLOC, SHF_EXECINSTR = 0x2, 0x4
STT_OBJECT, STT_FUNC = 1, 2
TI_KINDS = {
    '_ZTVN10__cxxabiv117__class_type_infoE': 'class',
    '_ZTVN10__cxxabiv120__si_class_type_infoE': 'si',
    '_ZTVN10__cxxabiv121__vmi_class_type_infoE': 'vmi',
}
PURE = ('__cxa_pure_virtual', '__cxa_deleted_virtual')


def demangle(names):
    if not names:
        return []
    out = subprocess.run(['c++filt'], input='\n'.join(names) + '\n', capture_output=True, text=True,
                         errors='replace').stdout.splitlines()
    if len(out) != len(names):
        raise RuntimeError('c++filt output mismatch')
    return out


def s32(v):
    return v - (1 << 32) if v & 0x80000000 else v


class ElfImage:
    def __init__(self, path):
        self.path = path
        d = self.data = open(path, 'rb').read()
        if d[:4] != b'\x7fELF' or d[4] != 1 or d[5] != 1:
            raise ValueError(f'{path}: not a little-endian ELF32')
        shoff, = struct.unpack_from('<I', d, 32)
        shentsize, shnum, shstrndx = struct.unpack_from('<HHH', d, 46)
        secs = []
        for i in range(shnum):
            f = struct.unpack_from('<10I', d, shoff + i * shentsize)
            secs.append(dict(nameoff=f[0], type=f[1], flags=f[2], addr=f[3], off=f[4], size=f[5], link=f[6],
                             info=f[7], index=i))
        strs = d[secs[shstrndx]['off']:secs[shstrndx]['off'] + secs[shstrndx]['size']]
        for s in secs:
            s['name'] = strs[s['nameoff']:strs.find(b'\0', s['nameoff'])].decode('latin-1')
        self.secs = secs
        self.alloc = sorted((s for s in secs if s['flags'] & SHF_ALLOC and s['size']), key=lambda s: s['addr'])
        self._starts = [s['addr'] for s in self.alloc]
        self.exec_ranges = [(s['addr'], s['addr'] + s['size']) for s in self.alloc if s['flags'] & SHF_EXECINSTR]
        self._symbols()
        self._relocs()

    def section(self, name):
        return next((s for s in self.secs if s['name'] == name), None)

    def sec_of(self, addr):
        i = bisect.bisect_right(self._starts, addr) - 1
        if i >= 0:
            s = self.alloc[i]
            if addr < s['addr'] + s['size']:
                return s
        return None

    def word(self, addr):
        s = self.sec_of(addr)
        if s is None or s['type'] == SHT_NOBITS or addr + 4 > s['addr'] + s['size']:
            return None
        return struct.unpack_from('<I', self.data, s['off'] + addr - s['addr'])[0]

    def cstr(self, addr):
        s = self.sec_of(addr)
        if s is None or s['type'] == SHT_NOBITS:
            return None
        o = s['off'] + addr - s['addr']
        e = self.data.find(b'\0', o, s['off'] + s['size'])
        return self.data[o:e].decode('latin-1') if e >= 0 else None

    def bytes_at(self, addr, n):
        s = self.sec_of(addr)
        if s is None or s['type'] == SHT_NOBITS:
            return b''
        o = s['off'] + addr - s['addr']
        return self.data[o:min(o + n, s['off'] + s['size'])]

    def is_exec(self, addr):
        return any(a <= addr < b for a, b in self.exec_ranges)

    def _symbols(self):
        d = self.data
        self.syms = []          # (name, value, size, type, bind, shndx, dynamic)
        self.dynsyms = []
        for s in self.secs:
            if s['type'] not in (SHT_SYMTAB, SHT_DYNSYM):
                continue
            st = self.secs[s['link']]
            strs = d[st['off']:st['off'] + st['size']]
            out = []
            for name, value, size, info, other, shndx in struct.iter_unpack('<IIIBBH', d[s['off']:s['off'] + s['size']]):
                n = strs[name:strs.find(b'\0', name)].decode('latin-1')
                out.append((n, value, size, info & 0xf, info >> 4, shndx, s['type'] == SHT_DYNSYM))
            if s['type'] == SHT_DYNSYM:
                self.dynsyms = out
            self.syms.extend(out)
        self.func_name = {}     # addr -> preferred mangled name
        rank = {}
        for n, v, sz, t, b, shndx, dyn in self.syms:
            if not n or shndx == 0 or shndx >= 0xff00 or t != STT_FUNC:
                continue
            # prefer global names, then names without GCC clone suffixes
            r = (b == 0, '.' in n, len(n))
            if v not in rank or r < rank[v]:
                rank[v], self.func_name[v] = r, n
        self.obj_syms = {}
        for n, v, sz, t, b, shndx, dyn in self.syms:
            if n and shndx and shndx < 0xff00 and t == STT_OBJECT:
                self.obj_syms.setdefault(n, (v, sz))
        # stripped modules keep at most a few exported (global) vtables
        self.has_vtable_syms = any(n.startswith('_ZTV') and b == 0 and shndx
                                   for n, v, sz, t, b, shndx, dyn in self.syms if not dyn)

    def _relocs(self):
        d = self.data
        self.rel = {}           # addr -> ('sym', name, defined_value|None, type) | ('rel',)
        for s in self.secs:
            if s['type'] != SHT_REL or not (s['flags'] & SHF_ALLOC or s['name'].startswith('.rel')):
                continue
            symsec = self.secs[s['link']] if s['link'] else None
            syms = self.dynsyms if symsec is not None and symsec['type'] == SHT_DYNSYM else []
            for r_off, r_info in struct.iter_unpack('<II', d[s['off']:s['off'] + s['size']]):
                t, si = r_info & 0xff, r_info >> 8
                if t == R_386_RELATIVE:
                    self.rel[r_off] = ('rel',)
                elif t == R_386_32 and si < len(syms):
                    n, v, sz, st, b, shndx, _ = syms[si]
                    self.rel[r_off] = ('sym', n, v if shndx else None, st)

    def pointer(self, addr):
        """-> ('addr', target) | ('ext', symbol, addend) | ('raw', value) | None."""
        w = self.word(addr)
        if w is None:
            return None
        r = self.rel.get(addr)
        if r is None:
            return ('raw', w)
        if r[0] == 'rel':
            return ('addr', w)
        if r[2] is not None:
            return ('addr', (r[2] + w) & 0xffffffff)
        return ('ext', r[1], w)


class Extractor:
    def __init__(self, img, name_map=None, mode='auto'):
        self.img = img
        self.name_map = name_map or {}
        self.mode = mode if mode != 'auto' else ('symbols' if img.has_vtable_syms else 'rtti-scan')
        self.ti = {}            # addr -> {'kind', 'zts', 'extent'}
        self.ext_ti = {}        # symbol -> mangled class (for external typeinfo)
        self._find_typeinfo()

    # ---- typeinfo
    def _find_typeinfo(self):
        img = self.img
        for a, r in img.rel.items():
            if r[0] == 'sym' and r[1] in TI_KINDS and img.word(a) == 8:
                kind = TI_KINDS[r[1]]
                p = img.pointer(a + 4)
                name = img.cstr(p[1]) if p and p[0] == 'addr' else None
                if not name:
                    continue
                # GCC marks types with internal linkage with a leading '*'
                name = name.lstrip('*')
                ext = 8 if kind == 'class' else 12
                if kind == 'vmi':
                    ext = 16 + 8 * (img.word(a + 12) or 0)
                self.ti[a] = {'kind': kind, 'zts': name, 'extent': ext}
        zts = sorted({v['zts'] for v in self.ti.values()})
        dem = dict(zip(zts, (x[len('typeinfo name for '):] if x.startswith('typeinfo name for ') else x
                             for x in demangle(['_ZTS' + z for z in zts]))))
        for v in self.ti.values():
            v['name'] = dem[v['zts']]
        ext = sorted({r[1] for r in img.rel.values() if r[0] == 'sym' and r[1].startswith('_ZTI') and r[2] is None})
        for s, dname in zip(ext, demangle(ext)):
            self.ext_ti[s] = dname[len('typeinfo for '):] if dname.startswith('typeinfo for ') else dname
        self._ti_cover = sorted((a, a + v['extent']) for a, v in self.ti.items())

    def ti_name(self, addr):
        p = self.img.pointer(addr)
        if p is None:
            return None
        if p[0] == 'addr' and p[1] in self.ti:
            return self.ti[p[1]]['name']
        if p[0] == 'ext' and p[1] in self.ext_ti and p[2] == 0:
            return self.ext_ti[p[1]]
        return None

    def inside_ti(self, addr):
        i = bisect.bisect_right(self._ti_cover, (addr, 1 << 40)) - 1
        return i >= 0 and self._ti_cover[i][0] <= addr < self._ti_cover[i][1]

    def bases(self, addr):
        v = self.ti[addr]
        img = self.img
        if v['kind'] == 'class':
            return []
        if v['kind'] == 'si':
            return [[self.ti_name(addr + 8), 0]]
        out = []
        for k in range(img.word(addr + 12) or 0):
            b = self.ti_name(addr + 16 + 8 * k)
            fl = s32(img.word(addr + 20 + 8 * k) or 0)
            e = [b, fl >> 8]
            if fl & 1:
                e.append('virtual')
            if not fl & 2:
                e.append('nonpublic')
            out.append(e)
        return out

    # ---- slots
    def slot(self, addr):
        """-> (kind, target) with kind 'fn'|'ext'|'pure', or None when the word isn't a code pointer."""
        p = self.img.pointer(addr)
        if p is None:
            return None
        if p[0] == 'addr':
            return ('fn', p[1]) if self.img.is_exec(p[1]) else None
        if p[0] == 'ext':
            n = p[1]
            if n in PURE:
                return ('pure', n)
            if n.startswith(('_ZTI', '_ZTV', '_ZTS')) or n in TI_KINDS:
                return None
            return ('ext', n)
        return None

    def header_at(self, addr):
        """offset_to_top at addr and a typeinfo pointer after it -> (ott, class) else None."""
        w = self.img.word(addr)
        if w is None or addr in self.img.rel or self.inside_ti(addr + 4):
            return None
        ott = s32(w)
        if not (-0x400000 < ott <= 0 and ott % 4 == 0):
            return None
        t = self.ti_name(addr + 4)
        return (ott, t) if t else None

    def decode_tables(self, start, end):
        """Tables within [start, end): vbase/vcall prefixes, offset_to_top, typeinfo, slots."""
        tables, a = [], start
        while a + 8 <= end:
            pre = a
            while a + 8 <= end and self.header_at(a) is None and a not in self.img.rel:
                a += 4
            h = self.header_at(a) if a + 8 <= end else None
            if h is None:
                break
            t = {'offset_to_top': h[0], 'typeinfo': h[1], 'slot_targets': []}
            if a > pre:
                t['vbase_offsets'] = [s32(self.img.word(x)) for x in range(pre, a, 4)]
            a += 8
            while a + 4 <= end and self.header_at(a) is None:
                s = self.slot(a)
                if s is None:
                    break
                t['slot_targets'].append(s)
                a += 4
            tables.append(t)
            if a + 4 <= end and self.header_at(a) is None and self.slot(a) is None and a in self.img.rel:
                break
        return tables

    def vtables_from_symbols(self):
        out = {}
        img = self.img
        for n, (v, sz) in img.obj_syms.items():
            if not n.startswith('_ZTV') or n in TI_KINDS or sz < 8:
                continue
            tables = self.decode_tables(v, v + sz)
            if tables:
                out[n] = {'addr': v, 'size': sz, 'tables': tables}
        names = sorted(out)
        res = {}
        for n, dname in zip(names, demangle(names)):
            cls = dname[len('vtable for '):] if dname.startswith('vtable for ') else dname
            res[cls] = out[n]
        return res

    def vtables_from_scan(self):
        img = self.img
        heads = []
        for s in img.alloc:
            if s['type'] == SHT_NOBITS or s['flags'] & SHF_EXECINSTR or not s['name'].startswith(('.data', '.rodata')):
                continue
            for a in range(s['addr'] & ~3, s['addr'] + s['size'] - 4, 4):
                if a + 4 in img.rel and self.header_at(a):
                    heads.append(a)
        res = {}
        objs = []
        for i, a in enumerate(heads):
            ott, cls = self.header_at(a)
            nxt = heads[i + 1] if i + 1 < len(heads) else a + 0x100000
            # vbase/vcall offsets precede offset_to_top; they are only meaningful for virtual bases
            t = self.decode_tables(a, nxt)
            if not t:
                continue
            t = t[0]
            if objs and objs[-1]['cls'] == cls and ott != 0 and objs[-1]['end'] <= a:
                objs[-1]['tables'].append(t)
            else:
                objs.append({'cls': cls, 'addr': a, 'tables': [t]})
            objs[-1]['end'] = a + 8 + 4 * len(t['slot_targets'])
        for o in objs:
            if o['tables'][0]['offset_to_top'] != 0:
                continue        # orphan secondary or construction table
            if o['cls'] in res:
                res[o['cls']].setdefault('duplicates', []).append(o['addr'])
                continue
            res[o['cls']] = {'addr': o['addr'], 'size': o['end'] - o['addr'], 'tables': o['tables']}
        return res

    # ---- names
    def thunk_target(self, addr):
        """`add dword [esp+4], imm; jmp rel32` -> (adjust, target)."""
        b = self.img.bytes_at(addr, 16)
        if b[:4] == b'\x83\x44\x24\x04' and len(b) >= 10 and b[5] == 0xe9:
            adj = struct.unpack_from('<b', b, 4)[0]
            return adj, (addr + 10 + struct.unpack_from('<i', b, 6)[0]) & 0xffffffff
        if b[:4] == b'\x81\x44\x24\x04' and len(b) >= 13 and b[8] == 0xe9:
            adj = struct.unpack_from('<i', b, 4)[0]
            return adj, (addr + 13 + struct.unpack_from('<i', b, 9)[0]) & 0xffffffff
        return None

    def name_of(self, target):
        n = self.img.func_name.get(target) or self.name_map.get(target)
        if n:
            return n, 'symbol' if target in self.img.func_name else 'map'
        th = self.thunk_target(target)
        if th:
            inner = self.img.func_name.get(th[1]) or self.name_map.get(th[1])
            if inner and inner.startswith('_Z'):
                return (f'_ZThn{-th[0]}_{inner[2:]}' if th[0] < 0 else f'_ZTh{th[0]}_{inner[2:]}',
                        'thunk' if th[1] in self.img.func_name else 'thunk-map')
        return None, None

    def run(self):
        vts = self.vtables_from_symbols() if self.mode == 'symbols' else self.vtables_from_scan()
        parents = {v['name']: [b[0] for b in self.bases(a) if b[0]] for a, v in self.ti.items()}
        lineage = {}

        def ancestors(c, seen=()):
            if c not in lineage:
                out = {c}
                for p in parents.get(c, ()):
                    if p not in seen:
                        out |= ancestors(p, seen + (c,))
                lineage[c] = out
            return lineage[c]

        mangled, where, from_map = [], [], []
        for cls, v in vts.items():
            for ti, t in enumerate(v['tables']):
                t['slots'] = [None] * len(t['slot_targets'])
                t['addrs'] = []
                # where each name came from: symbol, import, thunk, map, thunk-map, pure or None
                t['src'] = [None] * len(t['slot_targets'])
                for si, (kind, tgt) in enumerate(t['slot_targets']):
                    if kind == 'pure':
                        t['slots'][si] = '__cxa_pure_virtual'
                        t['src'][si] = 'pure'
                        t['addrs'].append(tgt)
                        continue
                    if kind == 'ext':
                        n, src = tgt, 'import'
                        t['addrs'].append('import')
                    else:
                        n, src = self.name_of(tgt)
                        t['addrs'].append(f'{tgt:#x}')
                    if n is None:
                        t['slots'][si] = f'sub_{tgt:x}'
                    else:
                        t['src'][si] = src
                        mangled.append(n)
                        where.append((t, si, cls))
                        from_map.append(src in ('map', 'thunk-map') and tgt)
                del t['slot_targets']
        for (t, si, cls), d, mapped in zip(where, demangle(mangled), from_map):
            # code-similarity names from a map can belong to an unrelated class; an overrider is
            # always a method of the vtable's class or one of its bases
            if mapped is not False and owner_of(d) not in ancestors(cls):
                t['slots'][si] = f'sub_{mapped:x}'
                t['src'][si] = None
                continue
            t['slots'][si] = d
        classes = {}
        for cls, v in vts.items():
            c = {'vtable': f"{v['addr']:#x}", 'size': v['size'], 'tables': v['tables']}
            if 'duplicates' in v:
                c['duplicates'] = [f'{x:#x}' for x in v['duplicates']]
            classes[cls] = c
        for a, t in self.ti.items():
            c = classes.setdefault(t['name'], {'tables': []})
            c['bases'] = self.bases(a)
            c['typeinfo'] = f'{a:#x}'
        named = sum(1 for c in classes.values() for t in c['tables'] for s in t['slots'] if s and not s.startswith('sub_'))
        total = sum(len(t['slots']) for c in classes.values() for t in c['tables'])
        return {'module': os.path.basename(self.img.path), 'mode': self.mode, 'classes': classes,
                'stats': {'vtables': len(vts), 'typeinfo': len(self.ti), 'slots': total, 'named_slots': named}}


def owner_of(demangled):
    """'non-virtual thunk to vgui::Panel::SetSize(int, int)' -> 'vgui::Panel' ('' for free functions)."""
    s = re.sub(r'^(?:non-virtual|virtual) thunk to ', '', demangled)
    depth, head = 0, s
    for i, ch in enumerate(s):
        if ch == '<':
            depth += 1
        elif ch == '>':
            depth -= 1
        elif ch == '(' and depth == 0:
            head = s[:i]
            break
    depth, cut = 0, -1
    for i, ch in enumerate(head):
        if ch == '<':
            depth += 1
        elif ch == '>':
            depth -= 1
        elif depth == 0 and head[i:i + 2] == '::':
            cut = i
    return head[:cut] if cut >= 0 else ''


def read_map(path, methods=None):
    """ADDR NAME [SIZE [CONFIDENCE METHOD ...]] -> {addr: name}.

    `methods` keeps only names found by those methods; 'METHOD:N' also requires SIZE >= N."""
    want = None
    if methods is not None:
        want = {}
        for m in methods:
            name, _, size = m.partition(':')
            want[name] = int(size or 0)
    out = {}
    for line in open(path, encoding='latin-1'):
        if line.startswith('#') or not line.strip():
            continue
        p = re.split(r'\s+', line.strip())
        if want is not None and (len(p) < 5 or p[4] not in want or int(p[2]) < want[p[4]]):
            continue
        if len(p) >= 2 and p[0].startswith('0x'):
            name = p[1]
            if re.match(r'^Z[NKLT0-9]', name):
                name = '_' + name
            out.setdefault(int(p[0], 16), name)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--out', required=True)
    ap.add_argument('--map', action='append', default=[], help='MODULE=FILE name map for a stripped module')
    ap.add_argument('--map-methods', help='comma-separated METHOD column values to accept from the maps')
    ap.add_argument('--mode', default='auto', choices=['auto', 'symbols', 'rtti-scan'])
    ap.add_argument('modules', nargs='+')
    a = ap.parse_args()
    maps = dict(m.split('=', 1) for m in a.map)
    os.makedirs(a.out, exist_ok=True)
    for path in a.modules:
        mod = os.path.basename(path)[:-3] if path.endswith('.so') else os.path.basename(path)
        nm = read_map(maps[mod], set(a.map_methods.split(',')) if a.map_methods else None) if mod in maps else None
        res = Extractor(ElfImage(path), nm, a.mode).run()
        res['module'] = mod
        res['path'] = path
        with open(os.path.join(a.out, mod + '.json'), 'w') as fh:
            json.dump(res, fh, indent=0, sort_keys=True)
        st = res['stats']
        print(f"{mod:28} {res['mode']:9} {st['vtables']:5} vtables {st['typeinfo']:5} typeinfo "
              f"{st['named_slots']}/{st['slots']} slots named", file=sys.stderr)


if __name__ == '__main__':
    main()
