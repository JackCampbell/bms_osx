#!/usr/bin/env python3
"""Retail-side match report for a named retail module, split by component.

usage: ded_report.py [--json out.json] [--map retail.map] [--misses N] <retail.so> <component>=<obj|dir>[,...] ...

Every STT_FUNC of the retail .symtab (or of a symbol-port map, `ADDR NAME SIZE` lines, for
stripped modules) is attributed to a component:
  1. by name: the component whose objects define a function of that name (first in argument
     order wins, mirroring link order); `.isra.N`/`.part.N`/`.constprop.N` numbers are ignored
     for the lookup;
  2. by name pattern: CryptoPP::, std:: inside the Crypto++ range, libgcc unwinder and crt
     functions, libedit (the C functions after the last first-party function);
  3. by address: an unattributed function between two functions of the same component gets it.
A retail function is exact when some compiled function with a matching name has the same size
and identical relocation-masked bytes at the retail address (fnmatch_named.py masking).
"""
import sys, os, re, json, argparse, collections, bisect
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'linux'))
import fnmatch_named as fm
from elftools.elf.elffile import ELFFile

SUFFIX = re.compile(r'\.(isra|part|constprop|clone|cold|lto_priv)\.\d+')
RUNTIME = re.compile(r'^(_init|_fini|_start|deregister_tm_clones|register_tm_clones|__do_global_dtors_aux|frame_dummy|'
                     r'__x86\.get_pc_thunk\.\w+|__libc_csu_\w+|__i686\.get_pc_thunk\.\w+|_GLOBAL__sub_I_\w+)$')
LIBGCC = re.compile(r'^(_Unwind_\w+|__register_frame\w*|__deregister_frame\w*|__frame_state_for|base_from_cb_data|'
                    r'base_from_object|init_dwarf_reg_size_table|uw_\w+|execute_cfa_program|execute_stack_op|'
                    r'read_encoded_value\w*|size_of_encoded_value|search_object|classify_object_over_fdes|'
                    r'add_fdes|linear_search_fdes|binary_search_\w+|fde_\w+|frame_downheap|frame_heapsort|'
                    r'init_object|get_cie_encoding|extract_cie_info|_Unwind_Find_FDE|unw_eh_callback|'
                    r'__gcc_personality_v0|__(div|mod|udiv|umod)di3|__(u)?cmpdi2|__popcount\w*|__bswap\w+|'
                    r'__(ffs|clz|ctz)\w+|start_fde_sort|end_fde_sort|fde_split|get_cie|next_fde|last_fde|'
                    r'_Unwind_IteratePhdrCallback|_Unwind_Backtrace|_Unwind_GetCFA|__gthread\w*|.*_once)$')


def norm(n):
    return SUFFIX.sub('', n)


def load_retail_funcs(path, mapfile, csvfile=None):
    byaddr = {}
    if csvfile:
        # symbol-port CSV: every discovered function, named or not (address,size,name,...)
        import csv
        for r in csv.DictReader(open(csvfile)):
            addr, size = int(r['address'], 16), int(r['size'])
            byaddr[addr] = (size, '' if mapfile else (r['name'] or ''))
    if mapfile:
        for line in open(mapfile):
            if line.startswith('#') or not line.strip():
                continue
            p = line.rstrip('\n').split('\t') if '\t' in line else line.split()
            if len(p) < 3 or not p[0].startswith('0x'):
                continue
            addr, name, size = int(p[0], 16), p[1], int(p[2])
            if not size:
                continue
            prev = byaddr.get(addr)
            if prev is None or not prev[1]:
                byaddr[addr] = (size, name)
    if byaddr:
        funcs = [(a, s, n) for a, (s, n) in byaddr.items()]
    else:
        funcs = []
        with open(path, 'rb') as f:
            e = ELFFile(f)
            seen = set()
            for tn in ('.symtab', '.dynsym'):
                t = e.get_section_by_name(tn)
                if t is None:
                    continue
                for s in t.iter_symbols():
                    if s['st_info']['type'] == 'STT_FUNC' and s['st_size'] and s['st_shndx'] != 'SHN_UNDEF':
                        k = (s['st_value'], s.name)
                        if k not in seen:
                            seen.add(k)
                            funcs.append((s['st_value'], s['st_size'], s.name))
    funcs.sort()
    return funcs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json')
    ap.add_argument('--map', help='symbol-port map for stripped retail (ADDR NAME SIZE)')
    ap.add_argument('--misses', type=int, default=0, help='print the N largest non-exact functions per component')
    ap.add_argument('--only', help='comma list of components to print misses for')
    ap.add_argument('--csv', help='symbol-port CSV listing every retail function (named or not)')
    ap.add_argument('--bytes', action='store_true',
                    help='also accept any compiled function of the same size and identical masked bytes '
                         '(status exact_bytes; names the unnamed retail functions)')
    ap.add_argument('--no-strict', action='store_true',
                    help='diagnostics only: skip strict_exact target and literal checks')
    ap.add_argument('retail')
    ap.add_argument('comps', nargs='+')
    a = ap.parse_args()

    strict = not a.no_strict
    R = fm.load_retail(a.retail, maps=[a.map] if a.map else (), targets=strict)
    if strict:
        R['T']['min_conf'] = 0.9
    rfuncs = load_retail_funcs(a.retail, a.map, a.csv)
    order = []
    byname = collections.defaultdict(list)   # norm name -> [(comp, obj, fn)]
    bysize = collections.defaultdict(list)   # size -> [(comp, obj, fn)] (functions of >= 16 bytes)
    for spec in a.comps:
        comp, paths = spec.split('=', 1)
        order.append(comp)
        for o in fm.iter_objs(paths.split(',')):
            for fn in fm.obj_functions(o, refs=strict):
                byname[norm(fn['name'])].append((comp, os.path.basename(o), fn))
                if strict and fn['bind'] != 'STB_LOCAL':
                    R['T']['ours'].setdefault(fn['name'], (fn['code'], fn['mask']))
                if fn['size'] >= 16:
                    bysize[fn['size']].append((comp, os.path.basename(o), fn))

    rows = []
    for addr, size, name in rfuncs:
        cands = byname.get(norm(name), []) if name else []
        comps = {c for c, _, _ in cands}
        comp = cands[0][0] if len(comps) == 1 else None
        st, obj = ('missing' if not cands else 'diff'), None
        rb = fm.retail_bytes(R, addr, size)
        for c, o, fn in cands:
            if obj is None:
                obj = o
            if fn['size'] == size and rb is not None and fm.strict_exact(R, fn, addr, rb):
                st, obj = 'exact', o
                break
        if st != 'exact' and a.bytes and rb is not None:
            hit = [(c, o, fn) for c, o, fn in bysize.get(size, ()) if fm.strict_exact(R, fn, addr, rb)]
            if hit and len({c for c, _, _ in hit}) == 1:
                st, comp, obj = 'exact_bytes', hit[0][0], hit[0][1]
                name = name or hit[0][2]['name']
        if comp is None:
            if RUNTIME.match(name):
                comp = 'runtime'
            elif LIBGCC.match(name):
                comp = 'libgcc'
            elif 'CryptoPP' in name or name.startswith('_ZN8CryptoPP') or name.startswith('_ZTv0_') and 'CryptoPP' in name:
                comp = 'cryptopp'
        rows.append(dict(addr=addr, size=size, name=name, comp=comp, status=st, obj=obj, cands=sorted(comps)))

    # Crypto++ range: std:: / anonymous helpers between the first and last CryptoPP function
    cp = [i for i, r in enumerate(rows) if r['comp'] == 'cryptopp']
    if cp:
        for i in range(cp[0], cp[-1] + 1):
            if rows[i]['comp'] is None:
                rows[i]['comp'] = 'cryptopp'
    # gap fill between equal neighbours
    known = [i for i, r in enumerate(rows) if r['comp']]
    for k in range(len(known) - 1):
        i, j = known[k], known[k + 1]
        if j > i + 1 and rows[i]['comp'] == rows[j]['comp']:
            for t in range(i + 1, j):
                rows[t]['comp'] = rows[i]['comp']
    # libedit: unattributed C symbols after the last Crypto++ function and before libgcc
    if cp:
        for r in rows[cp[-1] + 1:]:
            if r['comp'] is None and not r['name'].startswith('_Z'):
                r['comp'] = 'libedit'
    # names defined in several components (templates, inline helpers): the previous attributed
    # function's component if it is one of them (COMDATs sit with the first object that keeps them)
    prev = None
    for r in rows:
        if r['comp'] is None and r['cands']:
            r['comp'] = prev if prev in r['cands'] else r['cands'][0]
        if r['comp']:
            prev = r['comp']
    for r in rows:
        r['comp'] = r['comp'] or 'unattributed'
        del r['cands']
        # Crypto++ header templates instantiated inside a first-party TU (common/crypto.cpp)
        if r['comp'] in order and 'CryptoPP' in r['name']:
            r['comp'] += '/cryptopp'
    order = [c for comp in order for c in (comp, comp + '/cryptopp')]

    stats = collections.OrderedDict()
    for c in order + ['cryptopp', 'libedit', 'libgcc', 'runtime', 'unattributed']:
        sub = [r for r in rows if r['comp'] == c]
        if not sub:
            continue
        ex = [r for r in sub if r['status'] in ('exact', 'exact_bytes')]
        bx = [r for r in sub if r['status'] == 'exact_bytes']
        df = [r for r in sub if r['status'] == 'diff']
        stats[c] = dict(funcs=len(sub), exact=len(ex), by_bytes=len(bx), diff=len(df),
                        missing=len(sub) - len(ex) - len(df),
                        bytes=sum(r['size'] for r in sub), exact_bytes=sum(r['size'] for r in ex))
    print(f"{'component':16} {'funcs':>6} {'exact':>6} {'fn%':>6} {'byB':>5} {'diff':>5} {'miss':>5} {'bytes':>8} "
          f"{'exactB':>8} {'B%':>6}")
    for c, s in stats.items():
        print(f"{c:16} {s['funcs']:6} {s['exact']:6} {100*s['exact']/s['funcs']:6.1f} {s['by_bytes']:5} {s['diff']:5} "
              f"{s['missing']:5} {s['bytes']:8} {s['exact_bytes']:8} {100*s['exact_bytes']/max(1,s['bytes']):6.1f}")
    if a.misses:
        only = set(a.only.split(',')) if a.only else None
        for c in stats:
            if only and c not in only:
                continue
            ms = sorted((r for r in rows if r['comp'] == c and r['status'] not in ('exact', 'exact_bytes')),
                        key=lambda r: -r['size'])
            if ms:
                print(f"\n== {c}: largest non-exact")
                for r in ms[:a.misses]:
                    print(f"  {r['addr']:#08x} {r['size']:6} {r['status']:7} {r['obj'] or '-':24} {r['name'][:110]}")
    if a.json:
        json.dump(dict(stats=stats, rows=rows), open(a.json, 'w'), indent=0)


if __name__ == '__main__':
    main()
