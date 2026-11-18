#!/usr/bin/env python3
"""Compare a vtable emitted in a compiled object with retail server_srv.so, slot by slot.

usage: vtcheck.py <obj.o> CLASS [...]

The object must contain `vtable for CLASS` (compile a probe that defines the key function).
Slots are compared by mangled target name; `*` marks a difference. Secondary tables are
compared too (thunk names included).
"""
import os, subprocess, sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dossier  # noqa: E402

CXXFILT = '/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'


def obj_vtable(path, mangled):
    e = ELFFile(open(path, 'rb'))
    symtab = e.get_section_by_name('.symtab')
    syms = list(symtab.iter_symbols())
    vt = next((s for s in syms if s.name == mangled), None)
    if vt is None:
        return None
    sec = e.get_section(vt['st_shndx'])
    base, size = vt['st_value'], vt['st_size']
    data = sec.data()
    slots = [None] * (size // 4)
    for rs in e.iter_sections():
        if isinstance(rs, RelocationSection) and rs['sh_info'] == vt['st_shndx']:
            for r in rs.iter_relocations():
                off = r['r_offset'] - base
                if 0 <= off < size:
                    slots[off // 4] = syms[r['r_info_sym']].name or '?'
    for i, s in enumerate(slots):
        if s is None:
            slots[i] = int.from_bytes(data[base + 4 * i:base + 4 * i + 4], 'little', signed=True)
    return slots


def retail_vtable(db, mangled):
    for ad, sz, t, n, d in db['syms']:
        if n == mangled:
            break
    else:
        return None
    names = {}
    for a2, s2, t2, n2, d2 in db['syms']:
        if t2 in ('STT_FUNC', 'STT_OBJECT'):
            names.setdefault(a2, n2)
    out = []
    for i in range(sz // 4):
        v = dossier.rd32(db, ad + 4 * i)
        out.append(names.get(v & 0xffffffff, v))
    return out


def norm(x):
    if isinstance(x, int):
        return x
    if x.startswith('__cxa_pure_virtual'):
        return 0
    return x


def main():
    obj = sys.argv[1]
    db = dossier.load()
    for cls in sys.argv[2:]:
        mangled = None
        for ad, sz, t, n, d in db['syms']:
            if d == f'vtable for {cls}':
                mangled = n
                break
        ours = obj_vtable(obj, mangled)
        ret = retail_vtable(db, mangled)
        if ours is None:
            print(f'{cls}: no vtable in {obj}')
            continue
        bad = 0
        n = max(len(ours), len(ret))
        lines = []
        for i in range(n):
            a = ours[i] if i < len(ours) else '-'
            b = ret[i] if i < len(ret) else '-'
            same = norm(a) == norm(b) or (isinstance(b, str) and b.startswith('_ZTI') and isinstance(a, str) and a.startswith('_ZTI'))
            if not same:
                bad += 1
                lines.append((i, a, b))
        print(f'{cls}: ours {len(ours)} words, retail {len(ret)} words, {bad} differ')
        if lines:
            dem = subprocess.run([CXXFILT], input='\n'.join(str(x) for l in lines for x in l[1:]),
                                 capture_output=True, text=True).stdout.split('\n')
            for k, (i, a, b) in enumerate(lines[:60]):
                print(f'  {i:4d} {dem[2 * k][:70]:70s} | {dem[2 * k + 1][:70]}')


if __name__ == '__main__':
    main()
