#!/usr/bin/env python3
"""Call-set difference between our functions and their retail counterparts.

usage: callcmp.py [--obj DIR] <tu.cpp> <our symbol>=<retail addr> ...
       callcmp.py [--obj DIR] <tu.cpp> --misses     (pairs tumatch's unmatched functions by name hint)

Retail call targets are named through our byte-exact functions of the same TU (tumatch claims)
first, then the client map. Prints, per pair, the callees whose call counts differ:
'+N' = ours calls it N more times (retail inlined it), '-N' = retail calls it N more times
(ours inlined it). .isra/.part/.constprop suffixes are folded.
"""
import argparse
import collections
import json
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
PY = sys.executable
OD = '/opt/homebrew/opt/llvm/bin/llvm-objdump'
NM = '/opt/homebrew/opt/llvm/bin/llvm-nm'
RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map'


def fold(n):
    return re.sub(r'\.(isra|part|constprop)\.\d+', '', n)


def retail_names(claimed):
    names = {}
    for line in open(MAP):
        if line.startswith('#'):
            continue
        p = line.split()
        if len(p) >= 2:
            try:
                names.setdefault(int(p[0], 16), p[1])
            except ValueError:
                pass
    for a, n in claimed.items():
        names[int(a, 16)] = n
    return names


def retail_calls(addr, size, names):
    out = subprocess.run([OD, '-d', '--no-show-raw-insn', '--start-address=%d' % addr,
                          '--stop-address=%d' % (addr + size), RETAIL], capture_output=True, text=True).stdout
    c = collections.Counter()
    for line in out.split('\n'):
        m = re.search(r'\tcalll\s+(0x[0-9a-f]+|\*\S+)(?:\s+<([^>]+)>)?', line)
        if not m:
            continue
        t = m.group(1)
        if t.startswith('*'):
            c['indirect ' + t] += 1
        elif m.group(2) and '@plt' in m.group(2):
            c[m.group(2).replace('@plt', '')] += 1
        elif int(t, 16) != 0x239deb:
            c[fold(names.get(int(t, 16), t))] += 1
    return c


def our_calls(obj, sym):
    nm = subprocess.run([NM, '-S', '--defined-only', obj], capture_output=True, text=True).stdout
    for line in nm.split('\n'):
        p = line.split()
        if len(p) == 4 and p[3] == sym:
            start, size = int(p[0], 16), int(p[1], 16)
            break
    else:
        raise SystemExit('no symbol ' + sym)
    sec = subprocess.run([OD, '-t', obj], capture_output=True, text=True).stdout
    secname = '.text'
    for line in sec.split('\n'):
        m = re.search(r'\s(\.\S+)\t\S+\s+(?:\.hidden\s+)?(\S+)$', line)
        if m and m.group(2) == sym:
            secname = m.group(1)
    out = subprocess.run([OD, '-dr', '--no-show-raw-insn', '--section=' + secname,
                          '--start-address=%d' % start, '--stop-address=%d' % (start + size), obj],
                         capture_output=True, text=True).stdout.split('\n')
    c = collections.Counter()
    for i, line in enumerate(out):
        m = re.search(r'\tcalll\s+(\S+)', line)
        if not m:
            continue
        t = m.group(1)
        if t.startswith('*'):
            c['indirect ' + t] += 1
            continue
        nxt = out[i + 1] if i + 1 < len(out) else ''
        r = re.search(r'R_386_(?:PC32|PLT32)\s+(\S+)', nxt)
        if r:
            if r.group(1) != '__x86.get_pc_thunk.bx':
                c[fold(r.group(1))] += 1
        else:
            local = {int(q.split()[0], 16): q.split()[-1] for q in nm.split('\n')
                     if len(q.split()) == 4 and q.split()[2] in 'tT'}
            c[fold(local.get(int(t, 16), 'local ' + t))] += 1
    return c


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--obj', default=os.path.join(TREE, 'game', 'client', 'obj_cclb'))
    ap.add_argument('tu')
    ap.add_argument('pairs', nargs='*')
    a = ap.parse_args()
    with tempfile.NamedTemporaryFile(suffix='.json', dir=os.path.join(TREE, 'game', 'client')) as tf:
        subprocess.run([PY, os.path.join(HERE, 'tumatch.py'), '--obj', a.obj, '--json', tf.name, a.tu,
                        'c_newlights', 'newrenderer', 'newpostprocess', 'c_env_cascade_light'],
                       capture_output=True, check=True)
        allres = json.load(open(tf.name))
    res = [r for r in allres if r['file'].endswith(a.tu.split('/')[-1])][0]
    claimed = {}
    for r in allres:
        claimed.update(r['claimed'])
    names = retail_names(claimed)
    obj = os.path.join(a.obj, os.path.splitext(os.path.basename(a.tu))[0] + '.o')
    sizes = {int(m[0], 16): m[1] for m in res['miss']}
    for p in a.pairs:
        sym, addr = p.split('=')
        addr = int(addr, 16)
        size = sizes.get(addr)
        if size is None:
            print('%s: %#x is not an unmatched retail function of the TU' % (sym, addr))
            continue
        r, o = retail_calls(addr, size, names), our_calls(obj, sym)
        print('== %s  retail %#x (%d calls)  ours (%d calls)' % (sym, addr, sum(r.values()), sum(o.values())))
        for k in sorted(set(r) | set(o)):
            d = o[k] - r[k]
            if d:
                print('   %+3d  %-70s retail %d ours %d' % (d, k[:70], r[k], o[k]))


if __name__ == '__main__':
    main()
