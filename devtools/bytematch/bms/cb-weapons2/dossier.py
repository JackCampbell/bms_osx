#!/usr/bin/env python3
"""Everything retail knows about a server class, for writing its declaration.

usage: dossier.py [--no-vt] [--no-fn] CLASS [...]

Prints the RTTI bases, every vtable (primary and secondary) read from server_srv.so with
each slot's target (`*` marks slots the class itself defines), factory sizeof, datadesc
fields and SendTable props (datatables lane), and the class's functions in address order
with size and manifest TU.
"""
import argparse, bisect, json, os, pickle, subprocess, sys
from elftools.elf.elffile import ELFFile

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../..'))
SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
DT = '/Volumes/Storage/sco/bms-survey/datatables-scratch/server_srv.json'
MANIFEST = os.path.join(TREE, 'devtools/bytematch/bms/manifest-server/server.manifest.json')
CACHE = '/Volumes/Storage/sco/bms-survey/cb-weapons2-scratch/dossier.pkl'
CXXFILT = '/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'


def demangle(names):
    p = subprocess.run([CXXFILT], input='\n'.join(names), capture_output=True, text=True)
    return p.stdout.split('\n')[:len(names)]


def load():
    if os.path.exists(CACHE):
        return pickle.load(open(CACHE, 'rb'))
    e = ELFFile(open(SO, 'rb'))
    syms = []
    for s in e.get_section_by_name('.symtab').iter_symbols():
        if s['st_value'] and s.name and s['st_shndx'] != 'SHN_UNDEF':
            syms.append((s['st_value'], s['st_size'], s['st_info']['type'], s.name))
    dem = demangle([x[3] for x in syms])
    syms = [(a, sz, t, n, d) for (a, sz, t, n), d in zip(syms, dem)]
    secs = [(s['sh_addr'], s.data()) for s in e.iter_sections()
            if s['sh_addr'] and s['sh_type'] == 'SHT_PROGBITS']
    m = json.load(open(MANIFEST))
    F = m['function_fields']
    tu = {}
    for t in m['tus']:
        for rec in t['functions']:
            r = dict(zip(F, rec))
            tu[r['srv']] = (t['file'], r['phase'])
    db = dict(syms=syms, secs=secs, tu=tu)
    pickle.dump(db, open(CACHE, 'wb'))
    return db


def rd32(db, a):
    for base, d in db['secs']:
        if base <= a < base + len(d) - 3:
            return int.from_bytes(d[a - base:a - base + 4], 'little', signed=True)
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--no-vt', action='store_true')
    ap.add_argument('--no-fn', action='store_true')
    ap.add_argument('--no-dd', action='store_true')
    ap.add_argument('--off', help='comma-separated vtable byte offsets to show (implies --no-fn --no-dd)')
    ap.add_argument('classes', nargs='+')
    a = ap.parse_args()
    want_off = {int(x, 16) for x in a.off.split(',')} if a.off else set()
    if want_off:
        a.no_fn = a.no_dd = True
    db = load()
    funcs = {}
    for ad, sz, t, n, d in db['syms']:
        if t == 'STT_FUNC':
            funcs.setdefault(ad, d)
    byname = {}
    for ad, sz, t, n, d in db['syms']:
        byname.setdefault(d, (ad, sz, n))
    typeinfos = {ad for ad, sz, t, n, d in db['syms'] if n.startswith('_ZTI')}
    dt = json.load(open(DT))
    for cls in a.classes:
        print(f"######## {cls}")
        ti = byname.get(f'typeinfo for {cls}')
        if ti:
            # __si: vptr, name, base; __vmi: vptr, name, flags, count, (base, offflags)*
            ad = ti[0]
            kind = {8: 'class', 12: 'si_class'}.get(ti[1], 'vmi_class')
            bases = []
            if 'si_class' in kind:
                b = rd32(db, ad + 8)
                bases = [next((d for (sa, sz, t, n, d) in db['syms'] if sa == b and 'typeinfo for' in d), hex(b))]
            elif 'vmi_class' in kind:
                cnt = rd32(db, ad + 12)
                for i in range(cnt):
                    b = rd32(db, ad + 16 + 8 * i)
                    off = rd32(db, ad + 20 + 8 * i)
                    nm = next((d for (sa, sz, t, n, d) in db['syms'] if sa == b and 'typeinfo for' in d), hex(b))
                    bases.append(f"{nm} @{off >> 8}{' virtual' if off & 1 else ''}")
            print('bases:', '; '.join(x.replace('typeinfo for ', '') for x in bases) or '(none)')
        sizes = sorted({(f['classname'], f['size']) for f in dt['factories'] if f['cls'] == cls})
        if sizes:
            print('factories:', ', '.join(f'{c} sizeof {s}' for c, s in sizes))
        vt = byname.get(f'vtable for {cls}')
        if vt and not a.no_vt:
            ad, sz, _ = vt
            n = sz // 4
            i = 0
            idx = 0
            while i < n:
                v = rd32(db, ad + 4 * i)
                tgt = funcs.get(v & 0xffffffff)
                if v == 0 and i >= 2:
                    tgt = '__cxa_pure_virtual'
                if (tgt is None or v == 0) and i + 1 < n and rd32(db, ad + 4 * i + 4) in typeinfos:
                    # offset-to-top + typeinfo: start of a (secondary) table
                    print(f"  -- table offset_to_top={v} --")
                    i += 2
                    idx = 0
                    continue
                own = tgt and (tgt.startswith(cls + '::') or tgt.startswith('non-virtual thunk to ' + cls + '::'))
                if not want_off or idx * 4 in want_off:
                    print(f"  {idx:3d} {idx * 4:#5x} {'*' if own else ' '} {tgt or hex(v & 0xffffffff)}")
                i += 1
                idx += 1
        if not a.no_dd:
            for m in dt['datamaps']:
                if m['cls'] == cls:
                    print(f"datadesc base={m['base']}")
                    for f in m['fields']:
                        extra = f.get('external') or ''
                        fn = f.get('func', {}).get('sym_dm', '')
                        print(f"   {f['offset']:5d} {f['type']:22s} {f['name']:32s} {','.join(x.replace('FTYPEDESC_', '') for x in f['flag_names'])} {extra} {fn}")
            want = 'DT_' + cls[1:]
            for t in dt['sendtables']:
                if t['name'] == want:
                    print(f"sendtable {want}")
                    for p in t['props']:
                        print(f"   {p['offset']:5d} {p['type']:14s} {p['name']:32s} bits={p['bits']} flags={','.join(p['flag_names'])} {p.get('table') or ''}")
        if not a.no_fn:
            rows = sorted((ad, sz, d) for (ad, sz, t, n, d) in db['syms'] if t == 'STT_FUNC' and
                          (d.startswith(cls + '::') or f'<{cls}>' in d))
            seen = set()
            for ad, sz, d in rows:
                if (ad, d) in seen:
                    continue
                seen.add((ad, d))
                f, ph = db['tu'].get(ad, ('?', ''))
                print(f"  {ad:#9x} {sz:6d} {ph:6.6} {os.path.basename(f):34.34} {d}")


if __name__ == '__main__':
    main()
