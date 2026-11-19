"""Check what fnmatch_named.py's relocation masking hides in functions it counts exact.

usage: python relocaudit.py <retail.so with .symtab> <obj dir|obj>... [--json out]

For every function exact by name under fnmatch_named.py's masking, each symbol-relative relocation of
ours (GOTOFF data, PC32/PLT32 calls and jumps) is resolved against retail: the retail field gives the
target address (GOT + value, or the branch target), which must equal retail's address of the same
symbol plus the addend. Section-relative relocations (string literals, anonymous data) and GOT slots
can't be checked this way and are counted separately. A mismatch means the masked field points
somewhere else in retail: a different callee, a different static, or a different member offset."""
import argparse, collections, json, os, re, struct, sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
sys.path.insert(0, os.path.join(HERE, '..', '..'))
import fnmatch_named as F  # noqa: E402
from bytematch.compare import _unlocal  # noqa: E402
from bytematch import loader  # noqa: E402

R_386_PC32, R_386_GOTOFF, R_386_PLT32 = 2, 9, 4
CLONE = re.compile(r'\.(part|isra|constprop|cold|clone)\.\d+')


def norm(n):
    return CLONE.sub(r'.\1', _unlocal(n))


def retail_syms(path):
    e = ELFFile(open(path, 'rb'))
    by_name, by_addr = {}, collections.defaultdict(set)
    for s in e.get_section_by_name('.symtab').iter_symbols():
        if s['st_shndx'] in ('SHN_UNDEF', 'SHN_ABS') or not s.name or s['st_info']['type'] == 'STT_SECTION':
            continue
        by_name.setdefault(norm(s.name), set()).add(s['st_value'])
        by_addr[s['st_value']].add(norm(s.name))
    return e.get_section_by_name('.got.plt')['sh_addr'], by_name, by_addr


def obj_relocs(path):
    """{function name: [(offset in function, type, symbol name or None, addend)]} for STT_FUNC symbols."""
    e = ELFFile(open(path, 'rb'))
    st = e.get_section_by_name('.symtab')
    funcs = collections.defaultdict(list)
    for s in st.iter_symbols():
        if s['st_info']['type'] == 'STT_FUNC' and s['st_size'] and isinstance(s['st_shndx'], int):
            funcs[s['st_shndx']].append((s['st_value'], s['st_size'], s.name))
    out = collections.defaultdict(list)
    for sec in e.iter_sections():
        if not isinstance(sec, RelocationSection) or sec['sh_info'] not in funcs:
            continue
        data = e.get_section(sec['sh_info']).data()
        for r in sec.iter_relocations():
            sym = st.get_symbol(r['r_info_sym'])
            name = None if sym['st_info']['type'] == 'STT_SECTION' else sym.name
            add = struct.unpack_from('<i', data, r['r_offset'])[0]
            for a, n, fname in funcs[sec['sh_info']]:
                if a <= r['r_offset'] < a + n:
                    out[fname].append((r['r_offset'] - a, r['r_info_type'], name, add))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('retail')
    ap.add_argument('objs', nargs='+')
    ap.add_argument('--json')
    a = ap.parse_args()
    R = F.load_retail(a.retail)
    got, by_name, by_addr = retail_syms(a.retail)
    BM = loader.load_one(a.retail)                    # names PLT stubs too
    c = collections.Counter()
    bad = []
    seen = set()
    for o in F.iter_objs(a.objs):
        try:
            fns = F.obj_functions(o)
            rel = obj_relocs(o)
        except Exception:
            c['bad_objects'] += 1
            continue
        for fn in fns:
            if fn['name'] in seen:
                continue
            seen.add(fn['name'])
            hit = None
            for addr, size in R['names'].get(fn['name'], []):
                rb = F.retail_bytes(R, addr, size)
                if rb is not None and size == fn['size'] and F.masked_eq(rb, fn['code'], fn['mask']):
                    hit = (addr, rb)
                    break
            if not hit:
                continue
            c['exact'] += 1
            addr, rb = hit
            miss = []
            for off, typ, name, add in rel.get(fn['name'], []):
                if typ not in (R_386_PC32, R_386_PLT32, R_386_GOTOFF):
                    c['field_other_type'] += 1
                    continue
                if name is None:
                    c['field_section_relative'] += 1
                    continue
                v = struct.unpack_from('<i', rb, off)[0]
                tgt = ((got + v) if typ == R_386_GOTOFF else (addr + off + 4 + v)) & 0xffffffff
                want = by_name.get(norm(name))
                if not want:
                    c['field_symbol_not_in_retail'] += 1
                    continue
                exp = {(w + add + (4 if typ != R_386_GOTOFF else 0)) & 0xffffffff for w in want}
                if tgt in exp:
                    c['field_ok'] += 1
                    continue
                if typ != R_386_GOTOFF and norm(name) in (by_addr.get(tgt, set()) | {norm(n) for n in BM.resolve(tgt)}):
                    c['field_ok'] += 1
                    continue
                c['field_mismatch'] += 1
                near = sorted(by_addr.get(tgt, set()) | {norm(n) for n in BM.resolve(tgt)}) or None
                miss.append(dict(off=off, type=typ, ours=f'{name}{add:+#x}' if typ == R_386_GOTOFF else name,
                                 retail_target=hex(tgt), retail_names=near))
            if miss:
                c['exact_with_mismatch'] += 1
                bad.append(dict(obj=os.path.basename(o), name=fn['name'], size=fn['size'], fields=miss))
    print(json.dumps(dict(c)))
    for b in bad[:25]:
        print(b['obj'], b['name'], b['size'])
        for f in b['fields'][:3]:
            print('   ', f)
    if a.json:
        json.dump(dict(counts=dict(c), mismatches=bad), open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
