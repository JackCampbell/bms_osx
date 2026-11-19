#!/usr/bin/env python3
"""Per function of one object, count calls to chosen callees in ours and in retail (server_srv.so).
usage: callcnt.py <obj.o> <callee-substring> [...]   (demangled names, e.g. 'CBaseCombatWeapon::GetOwner')
Prints only functions where any count differs. Retail text: obj_logs/s11/server_srv.dis (objdump -d --demangle)."""
import os, re, subprocess, sys
from collections import defaultdict

SRC = os.path.abspath(os.path.join(os.path.dirname(__file__), '../../../..'))
RDIS = os.environ.get('RDIS', os.path.join(SRC, 'obj_logs/s11/server_srv.dis'))
OBJDUMP = '/opt/homebrew/opt/llvm/bin/llvm-objdump'
obj, callees = sys.argv[1], sys.argv[2:]
hdr = re.compile(r'^[0-9a-f]+ <(.+)>:$')


def count(lines, wanted):
    cnt = defaultdict(lambda: [0] * len(callees))
    cur = None
    for ln in lines:
        m = hdr.match(ln)
        if m:
            cur = m.group(1)
            if wanted is not None and cur not in wanted:
                cur = None
            continue
        if cur is None:
            continue
        if 'call' in ln or 'R_386_PLT32' in ln or 'R_386_PC32' in ln:
            for i, c in enumerate(callees):
                if c + '(' in ln:
                    cnt[cur][i] += 1
        cnt[cur]
    return cnt


ours_txt = subprocess.run([OBJDUMP, '-dr', '--demangle', '--no-show-raw-insn', obj],
                          capture_output=True, text=True).stdout.splitlines()
ours = count(ours_txt, None)
names = {re.sub(r'\.(part|isra|constprop)\.\d+', '', n) for n in ours}
with open(RDIS) as f:
    retail = count(f, names)
for n in sorted(ours):
    base = re.sub(r'\.(part|isra|constprop)\.\d+', '', n)
    r = retail.get(base)
    if r is None:
        continue
    if ours[n] != r:
        print(f'{n[:90]:90s} ours {ours[n]} retail {r}')
