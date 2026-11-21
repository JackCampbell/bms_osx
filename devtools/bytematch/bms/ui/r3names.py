"""Round-3 symbol names (bms-symbols-r3) of a stripped retail module: {address: (demangled, size, conf)}.

Reads <module>.lnx.map.r3 next to the round-2 files; returns {} when there is none.
"""
import os, subprocess

MAPS = os.environ.get('MAPS', '/Volumes/Storage/sco/bms-survey/symbols/out/26713286')
CXXFILT = '/opt/homebrew/opt/binutils/bin/c++filt'


def load(module):
    for ext in ('.lnx.map.r3f', '.lnx.map.r3e', '.lnx.map.r3d', '.lnx.map.r3c', '.lnx.map.r3b', '.lnx.map.r3'):
        p = os.path.join(MAPS, module + ext)
        if os.path.exists(p):
            break
    else:
        return {}
    rows = []
    for l in open(p):
        if l.startswith('#'):
            continue
        f = l.rstrip('\n').split('\t')
        if len(f) >= 4:
            rows.append((int(f[0], 16), f[1], int(f[2] or 0), f[3]))
    exe = CXXFILT if os.path.exists(CXXFILT) else 'c++filt'
    dem = subprocess.run([exe], input='\n'.join(r[1] for r in rows), capture_output=True,
                         text=True).stdout.split('\n')
    return {a: (dem[i] if i < len(dem) and dem[i] else n, s, c) for i, (a, n, s, c) in enumerate(rows)}
