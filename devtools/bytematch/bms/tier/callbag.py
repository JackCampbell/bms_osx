#!/usr/bin/env python3
"""Call-target and string-reference bags of one function, ours (object relocations) vs retail
(_srv symbol map, .got.plt-relative strings); prints the differences.
usage: callbag.py <retail.so> <obj.o> <mangled symbol>
"""
import collections
import re
import subprocess
import sys

HERE = sys.path[0]
so, obj, sym = sys.argv[1:4]
OD = '/opt/homebrew/opt/llvm/bin/llvm-objdump'


def ours():
    nm = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-nm', '-S', obj], capture_output=True, text=True).stdout
    addr = size = None
    for line in nm.splitlines():
        p = line.split()
        if len(p) == 4 and p[3] == sym:
            addr, size = int(p[0], 16), int(p[1], 16)
    out = subprocess.run([OD, '-dr', '--demangle', '--no-show-raw-insn', '-j', '.text',
                          '--start-address=%d' % addr, '--stop-address=%d' % (addr + size), obj],
                         capture_output=True, text=True).stdout
    bag = collections.Counter()
    strs = {}
    ro = subprocess.run([OD, '-s', '-j', '.rodata.str1.1', '-j', '.rodata.str1.4', '-j', '.rodata', obj],
                        capture_output=True, text=True).stdout
    for line in out.splitlines():
        m = re.search(r'R_386_(PLT32|PC32|GOTOFF|GOT32)\s+(.*)$', line)
        if m and m.group(2) != '__x86.get_pc_thunk.bx' and not m.group(2).startswith('_GLOBAL_OFFSET'):
            bag[m.group(1)[:3] + ' ' + m.group(2)] += 1
    return bag


def retail():
    r = subprocess.run([sys.executable, HERE + '/rdis.py', so, sym], capture_output=True, text=True).stdout
    bag = collections.Counter()
    for line in r.splitlines()[1:]:
        m = re.match(r'^[0-9a-f]+: (\S+)\s+(.*?)\s{2,}(\S.*)$', line)
        if not m:
            continue
        mn, note = m.group(1), m.group(3).strip()
        if mn == 'call' and 'get_pc_thunk' not in note:
            bag['call ' + note.replace('@plt', '')] += 1
        elif note.startswith("'"):
            bag['str ' + note] += 1
    return bag


o, r = ours(), retail()
print('ours (relocation targets):')
for k, v in sorted(o.items()):
    print('  %2d %s' % (v, k[:150]))
print('retail (calls and strings):')
for k, v in sorted(r.items()):
    print('  %2d %s' % (v, k[:150]))
