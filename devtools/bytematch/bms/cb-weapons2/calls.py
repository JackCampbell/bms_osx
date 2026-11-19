#!/usr/bin/env python3
"""Compare the call-target sequence of one function, ours (.o relocations) vs retail (server_srv.so symbols).

usage: calls.py <tu basename> <mangled name>
Direct calls print the demangled target; indirect calls print 'vcall [reg+off]'. Output is a
difflib diff (ours '-', retail '+'), which survives block reordering better than instruction diffs
as long as the source order of calls is similar.
"""
import difflib, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../..'))
SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
OBJDUMP = '/opt/homebrew/opt/llvm/bin/llvm-objdump'
VAR = os.environ.get('VAR', 'cbw2')

def seq(lines):
    out = []
    pending_reloc = None
    for l in lines:
        m = re.search(r'R_386_(PLT32|PC32)\s+(\S+)', l)
        if m and out and out[-1] == 'call ?':
            out[-1] = 'call ' + m.group(2)
            continue
        m = re.search(r'\tcalll?\s+(.*)$', l)
        if not m:
            continue
        t = m.group(1).strip()
        if t.startswith('*'):
            mm = re.search(r'0x([0-9a-f]+)\(%(\w+)\)', t)
            out.append('vcall [%s]' % (hex(int(mm.group(1), 16)) if mm else t))
        else:
            mm = re.search(r'<([^>]+)>', t)
            name = mm.group(1) if mm else '?'
            if name.startswith(sys.argv[2]) or name in ('?',) or '+0x' in name and not '@' in name:
                out.append('call ?')
            else:
                out.append('call ' + re.sub(r'@plt$', '', name))
    return [x for x in out if not x.startswith('call __x86.get_pc_thunk') and 'get_pc_thunk' not in x]

def demangle(names):
    p = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(names), capture_output=True, text=True)
    return p.stdout.splitlines()

obj = os.path.join(TREE, 'game/server/obj_%s/%s.o' % (VAR, sys.argv[1]))
sys.path.insert(0, HERE)
from insnbag import symrange  # noqa: E402
a = subprocess.run([OBJDUMP, '-dr', '--no-show-raw-insn'] + symrange(obj, os.environ.get("OURSYM", sys.argv[2])) + [obj], capture_output=True, text=True).stdout.splitlines()
b = subprocess.run([OBJDUMP, '-d', '--no-show-raw-insn'] + symrange(SO, sys.argv[2]) + [SO], capture_output=True, text=True).stdout.splitlines()
sa, sb = seq(a), seq(b)
def dm(s):
    names = [x.split(' ', 1)[1] if x.startswith('call ') else '' for x in s]
    d = demangle(names)
    return [('call ' + re.sub(r'\(.*', '', d[i])) if s[i].startswith('call ') else s[i] for i in range(len(s))]
da, db = dm(sa), dm(sb)
for l in difflib.unified_diff(da, db, 'ours', 'retail', n=int(os.environ.get('N', 2)), lineterm=''):
    print(l)
print('calls: ours %d, retail %d' % (len(da), len(db)))
