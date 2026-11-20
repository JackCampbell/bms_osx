#!/usr/bin/env python3
"""Compare the CS:GO network-var flags our send tables would put in SendProp offset bits 20+
with retail's (datatables server_srv.json, builder argument 1).

Our flag comes from the declaration macro of the variable a SENDINFO / SENDINFO_VECTORELEM /
SENDINFO_STRUCTELEM refers to: CNetworkVector/QAngle 1, ...XYZ 3, ...XY_SeparateZ 5, else 0.
The declaring class is found by walking DECLARE_CLASS bases from the send table's class.

usage: netvarflags.py [--all] [--files LIST]   (prints mismatches; --all prints every flagged prop)
"""
import argparse, collections, json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../..'))
DT = os.path.join(TREE, 'devtools/bytematch/bms/datatables/json/server_srv.json')
KIND = {'': 1, 'XYZ': 3, 'XY_SeparateZ': 5}

def vpc_files():
    out = []
    for line in open(os.path.join(TREE, 'game/server/server_bms.vpc'), encoding='latin-1'):
        m = re.search(r'\$File\s+"\$SRCDIR\\([^"]+)"', line)
        if m:
            out.append(m.group(1).replace('\\', '/'))
    return out

def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), s, flags=re.S)
    return re.sub(r'//[^\n]*', '', s)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--all', action='store_true')
    args = ap.parse_args()
    files = [f for f in subprocess.check_output(['git', 'ls-files', 'game/server', 'game/shared'], cwd=TREE, text=True).split()
             if f.endswith(('.h', '.cpp'))]
    built = set(vpc_files())
    decl = collections.defaultdict(dict)    # class -> var -> flag
    bases = {}
    tables = []                             # (file, class, table, [(propname, var, kind)])
    sendfloat = {}
    cls_re = re.compile(r'\b(?:class|struct)\s+(?:DLL_EXPORT\s+)?(\w+)\b[^;{(]*\{')
    for f in files:
        try:
            s = strip_comments(open(os.path.join(TREE, f), encoding='latin-1').read())
        except OSError:
            continue
        # class spans: last class header before each position
        heads = [(m.start(), m.group(1)) for m in cls_re.finditer(s)]
        def owner(pos):
            c = None
            for p, n in heads:
                if p > pos:
                    break
                c = n
            return c
        for m in re.finditer(r'DECLARE_CLASS(?:_NOFRIEND|_GAMEROOT)?\s*\(\s*(\w+)\s*,\s*(\w+)\s*\)', s):
            bases.setdefault(m.group(1), m.group(2))
        for m in re.finditer(r'\bCNetwork(Vector|QAngle)(XYZ|XY_SeparateZ)?(?:ForDerived)?\s*\(\s*(\w+)\s*\)', s):
            if m.group(0).startswith('CNetworkVectorInternal'):
                continue
            c = owner(m.start())
            if c:
                decl[c][m.group(3)] = KIND[m.group(2) or '']
        for m in re.finditer(r'\bCNetwork(?:Var|Handle|String|Color32|Quaternion|Array)\w*\s*\(\s*[^,()]+(?:<[^>]*>)?\s*,\s*(\w+)', s):
            c = owner(m.start())
            if c:
                decl[c].setdefault(m.group(1), 0)
        if f not in built and not f.endswith('.h'):
            continue
        for m in re.finditer(r'(?:BEGIN_(?:NETWORK|SEND)_TABLE|IMPLEMENT_SERVERCLASS_ST)(?:_NOBASE)?\s*\(\s*(\w+)\s*,\s*(\w+)\s*\)(.*?)END_(?:NETWORK|SEND)_TABLE', s, re.S):
            props = []
            for pm in re.finditer(r'(SendProp\w*)\s*\(\s*SENDINFO(_VECTORELEM|_STRUCTELEM|_NAME|_NOCHECK)?\s*\(([^()]*)\)', m.group(3)):
                fn, kind, a = pm.group(1), pm.group(2) or '', [x.strip() for x in pm.group(3).split(',')]
                sendfloat[(m.group(2), a[0])] = fn
                if kind == '':
                    props.append((a[0], a[0], None))
                elif kind == '_VECTORELEM':
                    props.append(('%s[%s]' % (a[0], a[1]), a[0], None))
                elif kind == '_STRUCTELEM':
                    if len(a) == 3:
                        props.append(('%s.%s' % (a[1], a[2]), a[2], a[0]))
                    else:
                        props.append((a[0], a[0].split('.')[-1], '?'))
                elif kind == '_NAME':
                    props.append((a[1], None, None))
                else:
                    props.append((a[0], None, None))
            tables.append((f, m.group(1), m.group(2), props))

    def flag_of(cls, var, structcls):
        if var is None:
            return 0, 'nocheck'
        c, seen = (structcls if structcls not in (None, '?') else cls), set()
        while c and c not in seen:
            seen.add(c)
            if var in decl.get(c, {}):
                return decl[c][var], c
            c = bases.get(c)
        hits = {decl[k][var] for k in decl if var in decl[k]}
        if len(hits) == 1:
            return hits.pop(), '~global'
        return (0 if not hits else None), '?%s' % sorted(hits)

    retail = {}
    for t in json.load(open(DT))['sendtables']:
        for p in t['props']:
            b = p.get('builder')
            if not b or len(b['args']) < 2 or b['func']['name'] == 'SendPropExclude':
                continue
            retail[(t['name'], p['name'])] = (int(b['args'][1], 16) >> 20, b['func']['name'])
    ours = {}
    for f, cls, tab, props in tables:
        for name, var, sc in props:
            fl, where = flag_of(cls, var, sc)
            ours[(tab, name)] = (fl, where, f, cls)
    bad = 0
    for key in sorted(set(retail) | set(ours)):
        r = retail.get(key)
        o = ours.get(key)
        if r is None or o is None:
            continue
        if r[0] != o[0] or (args.all and r[0]):
            bad += r[0] != o[0]
            print('%s %-28s %-40s retail %d (%s) ours %s via %s  [%s %s]' % ('!!' if r[0] != o[0] else 'ok', key[0], key[1], r[0], r[1], o[0], o[1], o[3], o[2]))
    for f, cls, tab, props in tables:
        for name, var, sc in props:
            if ours[(tab, name)][0] == 1 and sendfloat.get((tab, name.split('[')[0])) == 'SendPropFloat':
                print('ERROR SendPropFloat on a plain CNetworkVector (dt_send.cpp Error() at startup): %s %s [%s]' % (tab, name, f))
    missing = [k for k in retail if retail[k][0] and k not in ours]
    print('# %d mismatches; %d flagged retail props not found in our tables' % (bad, len(missing)))
    for k in sorted(missing):
        print('-- missing', k[0], k[1], retail[k][0])

if __name__ == '__main__':
    main()
