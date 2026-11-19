#!/usr/bin/env python3
# Per function: out-of-line CMatRenderContextPtr(IMaterialSystem*) calls vs inlined
# GetRenderContext (call *0x19c(reg)), ours (objects) vs retail client.so.
# usage: ctorsites.py <fnmatch json> <obj dir> [retail.so]
import json, re, subprocess, sys, os
OBJDUMP = '/opt/homebrew/opt/llvm/bin/llvm-objdump'
CTOR = '_ZN20CMatRenderContextPtrC1EP15IMaterialSystem'
RET_CTOR = 0x2b20b0
js, objdir = sys.argv[1], sys.argv[2]
retail = sys.argv[3] if len(sys.argv) > 3 else '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
rows = json.load(open(js))

def ours(obj):
    out = subprocess.run([OBJDUMP, '-dr', '--no-show-raw-insn', obj], capture_output=True, text=True).stdout
    res, cur = {}, None
    for line in out.splitlines():
        m = re.match(r'^[0-9a-f]+ <(.+)>:$', line)
        if m:
            cur = m.group(1); res[cur] = [0, 0]; continue
        if cur is None: continue
        if 'R_386_PLT32' in line and CTOR in line or 'R_386_PC32' in line and CTOR in line: res[cur][0] += 1
        if re.search(r'calll?\s+\*0x19c\(', line): res[cur][1] += 1
    return res

def retail_counts(addr, size):
    out = subprocess.run([OBJDUMP, '-d', '--no-show-raw-insn', '--start-address=%#x' % addr,
                          '--stop-address=%#x' % (addr + size), retail], capture_output=True, text=True).stdout
    c = len(re.findall(r'calll?\s+0x%x\b' % RET_CTOR, out))
    g = len(re.findall(r'calll?\s+\*0x19c\(', out))
    return c, g

sizes = {}
for l in open('/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.retail.map'):
    p = l.split()
    if len(p) >= 3 and p[0].startswith("0x"): sizes[int(p[0], 16)] = int(p[2], 0)
cache = {}
for r in rows:
    o = os.path.join(objdir, r['obj'])
    if o not in cache: cache[o] = ours(o)
    oc, og = cache[o].get(r['name'], [0, 0])
    rc = rg = None
    if r.get('retail'):
        a = int(r['retail'], 16)
        rc, rg = retail_counts(a, sizes.get(a, r['size']))
    if oc or og or rc or rg:
        print('%-60s %-10s ours ctor=%d inl=%d | retail ctor=%s inl=%s' % (r['name'][:60], r['status'], oc, og, rc, rg))
