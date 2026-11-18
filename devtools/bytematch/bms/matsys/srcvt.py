#!/usr/bin/env python3
"""Vtables emitted by one of our TUs (clang i386 IR) aligned against a retail _srv module.

usage: srcvt.py <build log> <tu.cpp> <retail module json stem> [--only REGEX] [--all]

The compile line for <tu.cpp> is taken from the build log (build_batch.sh output) for its -D/-I;
retail vtables come from the layouts lane (layouts-scratch/retail/<stem>.json). Paths in the log
under /workspace/src are mapped to this checkout.
"""
import sys, os, re, json, shlex, subprocess, difflib, argparse

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
CLANG = os.environ.get('BMS_CLANG', '/opt/homebrew/opt/llvm/bin/clang++')
SYSROOT = os.environ.get('BMS_SYSROOT', '/Volumes/Expansion/mac-ports/blackmesa-work/layouts/sysroot')
RETAIL = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail'
sys.path.insert(0, HERE)
from vtalign import strip_owner


def compile_flags(log, tu):
    base = os.path.basename(tu)
    lines = [l for l in open(log, errors='replace') if ' -c ' in l and 'g++' in l]
    own = [l for l in lines if re.search(r'[\s/]' + re.escape(base) + r'(\s|$)', l)]
    for line in own or lines[:1]:
            args = shlex.split(line.strip())
            out = []
            for i, x in enumerate(args):
                if x.startswith('-D') or x.startswith('-I'):
                    out.append(x.replace('/workspace/src', ROOT))
                elif x in ('-include',):
                    out += ['-include', args[i + 1].replace('/workspace/src', ROOT)]
            return out
    sys.exit(f'no compile line for {base} in {log}')


def ir_vtables(tu, flags):
    rd = subprocess.run([CLANG, '-print-resource-dir'], capture_output=True, text=True).stdout.strip()
    cmd = [CLANG, '-target', 'i386-unknown-linux-gnu', '-std=gnu++11', '-nostdinc', '-w', '-Wno-everything',
           '-fsigned-char', '-fno-strict-aliasing', '-S', '-emit-llvm', '-O0', '-ferror-limit=0',
           '-Wno-c++11-narrowing', '-fdelayed-template-parsing', '-o', '-']
    for d in ['usr/include/c++/4.8', 'usr/include/x86_64-linux-gnu/c++/4.8/32', 'usr/include/c++/4.8/backward']:
        cmd += ['-isystem', os.path.join(SYSROOT, d)]
    cmd += ['-isystem', os.path.join(rd, 'include')]
    for d in ['usr/include/x86_64-linux-gnu', 'usr/include']:
        cmd += ['-isystem', os.path.join(SYSROOT, d)]
    cmd += [f for f in flags if not f.startswith('-include')] + [tu]
    p = subprocess.run(cmd, capture_output=True, text=True, cwd=os.path.dirname(tu))
    if p.returncode:
        errs = [l for l in p.stderr.splitlines() if 'error' in l]
        sys.exit('clang failed:\n' + '\n'.join(errs[:20]))
    vts = {}
    for line in p.stdout.splitlines():
        m = re.match(r'@(_ZTV\S+) = .*?constant \{ (.*) \} \{ (.*) \}, (?:comdat, )?align', line)
        if not m:
            continue
        groups = re.findall(r'\[\d+ x ptr\] \[([^\]]*)\]', m.group(3))
        tabs = []
        for g in groups:
            ents = [e.strip() for e in g.split(',')]
            syms = []
            for e in ents:
                s = re.search(r'@(\w+)', e)
                syms.append(s.group(1) if s else ('null' if 'null' in e else e))
            tabs.append(syms)
        vts[m.group(1)] = tabs
    return vts


def demangle(names):
    p = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True)
    return dict(zip(names, p.stdout.split('\n')))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('log')
    ap.add_argument('tu')
    ap.add_argument('retail')
    ap.add_argument('--only')
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    tu = os.path.abspath(a.tu)
    vts = ir_vtables(tu, compile_flags(a.log, tu))
    allsyms = sorted({s for t in vts.values() for g in t for s in g} | set(vts))
    dm = demangle(allsyms)
    R = json.load(open(f'{RETAIL}/{a.retail}.json'))['classes']
    for zt, tabs in sorted(vts.items(), key=lambda kv: dm[kv[0]]):
        cls = dm[zt].replace('vtable for ', '')
        if a.only and not re.search(a.only, cls):
            continue
        rc = R.get(cls)
        if not rc:
            print(f"?? {cls}: not in retail")
            continue
        out = []
        for ti, (rt, st) in enumerate(zip(rc['tables'], tabs)):
            s = [dm.get(x, x) for x in st[2:]]   # drop offset_to_top, typeinfo
            s = ['__cxa_pure_virtual' if x == '__cxa_pure_virtual' else x for x in s]
            r = rt['slots']
            rn, sn = [strip_owner(x) for x in r], [strip_owner(x) for x in s]
            if rn == sn and not a.all:
                continue
            out.append(f"-- table {ti} (offset_to_top {rt['offset_to_top']}): retail {len(r)} ours {len(s)}")
            sm = difflib.SequenceMatcher(None, sn, rn, autojunk=False)
            for op, i1, i2, j1, j2 in sm.get_opcodes():
                if op == 'equal':
                    continue
                for k in range(i1, i2):
                    out.append(f"  - ours[{k:3}] {s[k]}")
                for k in range(j1, j2):
                    out.append(f"  + [{k:3}] {r[k]}")
        if len(rc['tables']) != len(tabs):
            out.append(f"  table count retail {len(rc['tables'])} ours {len(tabs)}")
        print(f"{'OK' if not out else '!!'} {cls}")
        for l in out:
            print(l)


if __name__ == '__main__':
    main()
