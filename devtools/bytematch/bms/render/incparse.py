#!/usr/bin/env python3
"""Parse generated fxctmp9 .inc headers (Source 2013 or CS:GO format) into combo tables.

Returns per shader: static/dynamic lists of [name, min, max] (from the Set*() asserts and the
GetIndex() scales), plus constructor initializer expressions other than 0.
"""
import re, os, glob

CLS_RX = re.compile(r'^class (\w+)_(Static|Dynamic)_Index\s*$', re.M)
SET_RX = re.compile(r'void Set(\w+)\( int i \)\s*\{\s*Assert\( i >= (-?\d+) && i <= (-?\d+) \);')
INIT_RX = re.compile(r'^\t\tm_n(\w+) = (.+?);?\s*$', re.M)
# 2013 format: an initialised combo is marked "m_b<name> = true" in the constructor
INIT_2013_RX = re.compile(r'm_b(\w+) = true;\s*#endif // _DEBUG\s*m_n\1 = (.+?);', re.S)


def parse_inc(path):
    txt = open(path, errors='replace').read()
    out = {}
    parts = CLS_RX.split(txt)
    # parts: [pre, name, kind, body, name, kind, body, ...]
    for i in range(1, len(parts) - 2, 3):
        name, kind, body = parts[i], parts[i + 1], parts[i + 2]
        body = body.split('\n};', 1)[0]
        combos = [[m.group(1), int(m.group(2)), int(m.group(3))] for m in SET_RX.finditer(body)]
        ctor = re.search(r'_Index\s*\(([^)]*)\)\s*\{(.*?)\n\t\}', body, re.S)
        inits = {}
        if ctor and ctor.group(1).strip():
            for m in INIT_RX.finditer(ctor.group(2)):
                v = m.group(2).strip().rstrip(';').strip()
                if v not in ('0', 'false', 'true'):
                    inits[m.group(1)] = v
        elif ctor:
            for m in INIT_2013_RX.finditer(ctor.group(2)):
                inits[m.group(1)] = m.group(2).strip()
        gi = re.search(r'return (.*?);', body.split('GetIndex', 1)[-1], re.S)
        scales = re.findall(r'\(\s*(\d+) \* m_n(\w+) \)', gi.group(1)) if gi else []
        out.setdefault(name, {})[kind.lower()] = dict(
            combos=combos, inits=inits, scales=[(int(s), n) for s, n in scales],
            ctor_args=ctor.group(1).strip() if ctor else None)
    return out


def parse_dir(d):
    res = {}
    for p in sorted(glob.glob(os.path.join(d, '*.inc'))):
        for k, v in parse_inc(p).items():
            v['file'] = os.path.basename(p)
            res[k] = v
    return res
