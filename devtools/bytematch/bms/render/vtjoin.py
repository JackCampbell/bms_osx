#!/usr/bin/env python3
"""Join our vtable layout (clang -fdump-vtable-layouts) with a retail vtable from the layouts
lane's stripped-module scan, slot by slot: our method (marked [pure] when we don't implement it),
the retail address, its name in the symbol survey's map, and a short disassembly of the retail
body (thunks followed). Used to fill in Crowbar's interface methods.

usage: vtjoin.py <clang dump> <class> <module> [--table N] [--pure] [--max-insns N]
  module: libtogl | shaderapidx9 | stdshader_dx9 | stdshader_dbg
Clang dumps come from vtdump.py.
"""
import sys, re, json, argparse
RB = '/Volumes/Expansion/mac-ports/blackmesa-work/render/build/devtools/bytematch/bms/linux'
sys.path.insert(0, RB)
from fnmatch_named import load_retail, retail_bytes
import capstone

BIN = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin'
MAPS = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286'
LAYOUTS = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail'
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def clang_tables(path, cls):
    """Our vtable for cls as a list of tables (split at offset_to_top entries)."""
    lines = open(path).read().split('\n')
    start = next(i for i, l in enumerate(lines) if l.startswith(f"Vtable for '{cls}'"))
    tabs = []
    for l in lines[start + 1:]:
        if not l.strip():
            break
        m = re.match(r'\s*(\d+) \| (.*)$', l)
        if not m:
            continue
        e = m.group(2)
        if e.startswith('offset_to_top'):
            tabs.append([])
        elif e.endswith(' RTTI') or e.startswith('vcall_offset') or e.startswith('vbase_offset'):
            continue
        else:
            tabs[-1].append(e)
    return tabs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('dump')
    ap.add_argument('cls')
    ap.add_argument('module')
    ap.add_argument('--table', type=int)
    ap.add_argument('--pure', action='store_true', help='only slots we leave pure')
    ap.add_argument('--max-insns', type=int, default=12)
    a = ap.parse_args()
    lib = 'libtogl' if a.module == 'togl' else a.module
    R = load_retail(f'{BIN}/{lib}.so', [f'{MAPS}/{lib}.lnx.map'])
    byaddr = {}
    for n, vs in R['names'].items():
        for ad, sz in vs:
            byaddr.setdefault(ad, (n, sz))
    rc = json.load(open(f'{LAYOUTS}/{lib}.json'))['classes'][a.cls]
    ours = clang_tables(a.dump, a.cls)
    print(f"# {a.cls}: retail tables {[len(t['addrs']) for t in rc['tables']]} ours {[len(t) for t in ours]}")
    for ti, rt in enumerate(rc['tables']):
        if a.table is not None and ti != a.table:
            continue
        ot = ours[ti] if ti < len(ours) else []
        print(f"-- table {ti} offset_to_top {rt['offset_to_top']}")
        for k in range(max(len(rt['addrs']), len(ot))):
            o = ot[k] if k < len(ot) else '-'
            if a.pure and '[pure]' not in o:
                continue
            ad = int(rt['addrs'][k], 16) if k < len(rt['addrs']) else None
            name, body = '', ''
            if ad is not None:
                code = retail_bytes(R, ad, 64) or b''
                ins = list(cs.disasm(code, ad))
                # this-adjusting thunk: add/sub [esp+4], N ; jmp target
                if len(ins) >= 2 and ins[1].mnemonic == 'jmp' and '[esp + 4]' in ins[0].op_str:
                    ad = int(ins[1].op_str, 16)
                    code = retail_bytes(R, ad, 400) or b''
                    ins = list(cs.disasm(code, ad))
                name = byaddr.get(ad, ('?', 0))[0]
                sz = byaddr.get(ad, (None, 0))[1]
                if sz:
                    ins = [i for i in ins if i.address < ad + sz]
                body = ' ; '.join(f"{i.mnemonic} {i.op_str}".strip() for i in ins[:a.max_insns])
                if len(ins) > a.max_insns or not sz:
                    body += ' ...'
            print(f"{k:3} {o[:70]:70} | {ad and hex(ad)} {name[:60]}\n      {body}")


if __name__ == '__main__':
    main()
