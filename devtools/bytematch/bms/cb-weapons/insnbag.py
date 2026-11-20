#!/usr/bin/env python3
"""Multiset diff of one function's normalized instructions, ours vs retail (ignores block order).

usage: insnbag.py <tu basename> <mangled name>    (VAR selects game/server/obj_$VAR, default cbw2;
OURSYM names our symbol when its clone number differs)
Jump/call targets, ebx-relative GOT offsets and stack displacements are normalized; prints the
instructions ours has more of ('-') and retail has more of ('+'), with counts.
"""
import collections, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../..'))
SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
OBJDUMP = '/opt/homebrew/opt/llvm/bin/llvm-objdump'


def symrange(path, sym):
    # by address range: retail keeps .L jump-table labels in its symbol table, which end
    # --disassemble-symbols early
    if path.endswith('.o'):
        return ['--disassemble-symbols=' + sym]
    nm = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-nm', '-S', '--defined-only', path],
                        capture_output=True, text=True).stdout
    for l in nm.splitlines():
        p = l.split()
        if len(p) == 4 and p[3] == sym:
            a, n = int(p[0], 16), int(p[1], 16)
            return ['--start-address=%#x' % a, '--stop-address=%#x' % (a + n)]
    return ['--disassemble-symbols=' + sym]


def bag(path, sym, stack):
    out = subprocess.run([OBJDUMP, '-d', '--no-show-raw-insn', '-M', 'intel'] + symrange(path, sym) + [path],
                         capture_output=True, text=True).stdout.splitlines()
    c = collections.Counter()
    for l in out:
        m = re.match(r'\s*[0-9a-f]+:\s+(.*)$', l)
        if not m:
            continue
        s = re.sub(r'\s+#.*$', '', m.group(1)).strip()
        s = re.sub(r'^(j\w+|call)\s+.*', r'\1 X', s)
        s = re.sub(r'\[ebx( [+-] 0x[0-9a-f]+)?\]', '[ebx+G]', s)
        s = re.sub(r'^add ebx, 0x[0-9a-f]+$', 'add ebx, GOT', s)
        s = re.sub(r'^(nop|lea (esi|edi), \[(esi|edi)( \+ eiz)?\]|nop .*|xchg ax, ax)$', 'NOP', s)
        if not stack:
            s = re.sub(r'\[(esp|ebp) [+-] 0x[0-9a-f]+\]', r'[\1+N]', s)
        s = re.sub(r'\s+', ' ', s)
        c[s] += 1
    return c


def main():
    tu, sym = sys.argv[1], sys.argv[2]
    stack = os.environ.get('STACK') == '1'
    obj = os.path.join(TREE, 'game/server/obj_%s/%s.o' % (os.environ.get('VAR', 'cbw2'), tu))
    a, b = bag(obj, os.environ.get("OURSYM", sym), stack), bag(SO, sym, stack)
    for k in sorted(set(a) | set(b), key=lambda k: (a[k] - b[k], k)):
        if a[k] != b[k]:
            print('%+3d  %s' % (b[k] - a[k], k))
    print('insns: ours %d, retail %d' % (sum(a.values()), sum(b.values())))


if __name__ == '__main__':
    main()
