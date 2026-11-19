#!/usr/bin/env python3
"""Compare the ConVars declared in engine/ (and the given extra dirs) with the datatables lane's
retail dump: default value and help string per name.
usage: cvdiff.py [engine|engine_srv] [extra source dirs...]"""
import json, os, re, sys

L = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../../..'))
mod = sys.argv[1] if len(sys.argv) > 1 else 'engine'
dirs = ['engine'] + sys.argv[2:]
retail = {c['name']: c for c in json.load(open(f'{L}/devtools/bytematch/bms/datatables/json/{mod}.json'))['convars']
          if c.get('kind') == 'ConVar'}

decl = re.compile(r'\bConVar\s+\w+\s*\(\s*"([^"]+)"\s*,\s*("(?:[^"\\]|\\.)*"|\w+)\s*(?:,\s*([^,)]+))?'
                  r'(?:\s*,\s*("(?:[^"\\]|\\.)*"(?:\s*"(?:[^"\\]|\\.)*")*))?')
define = re.compile(r'^\s*#\s*define\s+(\w+)\s+"([^"]*)"', re.M)
ours = {}
for d in dirs:
    for root, _, files in os.walk(os.path.join(L, d)):
        for fn in files:
            if not fn.endswith(('.cpp', '.h')):
                continue
            p = os.path.join(root, fn)
            txt = open(p, errors='replace').read()
            defs = dict(define.findall(txt))
            for m in decl.finditer(txt):
                name, dflt, _, hlp = m.groups()
                dflt = dflt[1:-1] if dflt.startswith('"') else defs.get(dflt, '?' + dflt)
                if hlp:
                    hlp = ''.join(re.findall(r'"((?:[^"\\]|\\.)*)"', hlp))
                    hlp = bytes(hlp, 'utf-8').decode('unicode_escape')
                line = txt.count('\n', 0, m.start()) + 1
                ours.setdefault(name, []).append((os.path.relpath(p, L), line, dflt, hlp))

for name in sorted(retail):
    r = retail[name]
    for path, line, dflt, hlp in ours.get(name, []):
        out = []
        if dflt != r['default']:
            out.append(f'default {dflt!r} -> {r["default"]!r}')
        if hlp is not None and r.get('help') is not None and hlp != r['help']:
            out.append(f'help {hlp!r} -> {r["help"]!r}')
        if out:
            print(f'{path}:{line} {name}: ' + '; '.join(out))
cmds = set()
cmd_decl = re.compile(r'\bCON_COMMAND\w*\s*\(\s*(\w+)|\bConCommand\s+\w+\s*\(\s*"([^"]+)"')
for d in dirs:
    for root, _, files in os.walk(os.path.join(L, d)):
        for fn in files:
            if fn.endswith(('.cpp', '.h')):
                for m in cmd_decl.finditer(open(os.path.join(root, fn), errors='replace').read()):
                    cmds.add(m.group(1) or m.group(2))
allc = [c for c in json.load(open(f'{L}/devtools/bytematch/bms/datatables/json/{mod}.json'))['convars']
        if c.get('kind') in ('ConVar', 'ConCommand')]
print('# retail ConVars/ConCommands not declared here (kind, name, retail TU, default):')
for c in sorted(allc, key=lambda c: ((c.get('tu') or {}).get('file') or '', c['name'] or '')):
    if c['name'] and c['name'] not in (ours if c['kind'] == 'ConVar' else cmds):
        print(f"  {c['kind']:10} {c['name']:40} {(c.get('tu') or {}).get('file') or '?':32} {c.get('default')!r}")
