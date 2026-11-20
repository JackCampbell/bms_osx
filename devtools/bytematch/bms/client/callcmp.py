#!/usr/bin/env python3
"""Compare the call multisets of one function: retail (by address) vs ours (object + symbol).

usage: callcmp.py <obj.o> <mangled symbol> <retail addr>

Direct calls are compared by demangled name (retail names from the client map, ours from the
relocations), virtual calls by vtable offset. Prints the entries whose counts differ.
"""
import collections, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
PY = os.path.join(HERE, '../../.venv-bms/bin/python')
OBJDUMP = '/opt/homebrew/opt/llvm/bin/llvm-objdump'


def retail_calls(addr):
    out = subprocess.run([PY, os.path.join(HERE, 'rdis.py'), addr], capture_output=True, text=True).stdout
    c = collections.Counter()
    for l in out.splitlines():
        m = re.search(r'\bcall\s+(.*)', l)
        if not m:
            continue
        t = m.group(1)
        v = re.match(r'dword ptr \[\w+ \+ (0x[0-9a-f]+)\]', t)
        if v:
            c['vcall +' + v.group(1)] += 1
        elif ';' in t:
            c[re.sub(r'\s*\[[-0-9.]+\]$', '', t.split(';', 1)[1].strip())] += 1
        elif re.match(r'0x[0-9a-f]+$', t.strip()):
            c['? ' + t.strip()] += 1
        else:
            c['indirect'] += 1
    return c


def our_calls(obj, sym):
    out = subprocess.run([OBJDUMP, '-dr', '-C', '--no-show-raw-insn', '--x86-asm-syntax=intel', obj], capture_output=True, text=True).stdout
    dem = subprocess.run(['c++filt', sym], capture_output=True, text=True).stdout.strip()
    c = collections.Counter()
    inside = False
    pending = False
    for l in out.splitlines():
        if re.match(r'^[0-9a-f]+ <', l):
            inside = l.split('<', 1)[1].rstrip('>:') == dem
            continue
        if not inside:
            continue
        if pending:
            r = re.search(r'R_386_(?:PLT32|PC32)\s+(.*)', l)
            pending = False
            if r:
                n = r.group(1)
                c[n if n != '__x86.get_pc_thunk.bx' else '?thunk'] += 1
                continue
        m = re.search(r'\bcall\s+(.*)', l)
        if not m:
            continue
        t = m.group(1)
        v = re.match(r'dword ptr \[\w+ \+ (0x[0-9a-f]+)\]', t)
        if v:
            c['vcall +' + v.group(1)] += 1
        elif re.match(r'dword ptr', t) or re.match(r'e\w\w$', t.strip()):
            c['indirect'] += 1
        else:
            pending = True
    return c


def main():
    obj, sym, addr = sys.argv[1:4]
    a, b = retail_calls(addr), our_calls(obj, sym)
    for k in sorted(set(a) | set(b)):
        if a[k] != b[k]:
            print('%3d %3d  %s' % (a[k], b[k], k))
    print('total retail %d ours %d' % (sum(a.values()), sum(b.values())))


main()
