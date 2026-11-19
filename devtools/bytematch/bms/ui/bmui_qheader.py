#!/usr/bin/env python3
"""Emit the Qt declaration block of a BlackMesaUI class from its retail meta object (qtmeta.py
output) and the exported (demangled) symbol names in crowbar/BlackMesaUI/functions.tsv:
Q_PROPERTY lines, signals, slots and Q_INVOKABLE methods in meta-object order, with the parameter
types and constness of the exported symbols (inline setters, which are not exported, take
'const T &value').

usage: bmui_qheader.py <qtmeta output> <Class>     (prints the declarations)
"""
import sys, re, os

HERE = os.path.dirname(os.path.abspath(__file__))
meta_path, cls = sys.argv[1], sys.argv[2]

exported = {}
for line in open(os.path.join(HERE, 'crowbar', 'BlackMesaUI', 'functions.tsv')):
    parts = line.rstrip('\n').split('\t')
    if len(parts) < 6:
        continue
    dm = parts[5]
    m = re.match(re.escape(cls) + r'::(\w+)\((.*)\)( const)?$', dm)
    if m:
        exported.setdefault(m.group(1), (m.group(2), bool(m.group(3))))


def cpp_type(t):
    t = t.replace('QString const&', 'const QString &').replace(cls + '::', '')
    t = re.sub(r'(\w[\w:<>, ]*?) const&', r'const \1 &', t)
    t = t.replace('QMap<QString, QVariant>', 'QVariantMap').replace('QList<QVariant>', 'QVariantList')
    return t


def params(name, names, metatypes, setter=False):
    if name in exported:
        types = [cpp_type(x.strip()) for x in split_args(exported[name][0])] if exported[name][0] else []
    elif setter:
        types = ['const %s &' % metatypes[0]]
    else:
        types = metatypes
    out = []
    for t, n in zip(types, names):
        out.append(('%s%s' % (t, n)) if t.endswith('&') or t.endswith('*') else '%s %s' % (t, n))
    return ', '.join(out)


def split_args(s):
    depth, cur, out = 0, '', []
    for c in s:
        if c in '<(':
            depth += 1
        elif c in '>)':
            depth -= 1
        if c == ',' and depth == 0:
            out.append(cur)
            cur = ''
        else:
            cur += c
    out.append(cur)
    return out


methods, props = [], []
for line in open(meta_path):
    m = re.match(r'\s+(signal|slot|method)\s+(\w+)\s+(.+?) (\w+)\((.*)\)', line)
    if m:
        kind, access, ret, name, args = m.groups()
        a = [x.strip() for x in args.split(', ')] if args else []
        types = [x.rsplit(' ', 1)[0] for x in a]
        names = [x.rsplit(' ', 1)[1] for x in a]
        methods.append((kind, access, ret, name, types, names))
    m = re.match(r'\s+property (.+?) (\w+)\s+flags=(0x[0-9a-f]+)', line)
    if m:
        props.append((m.group(1), m.group(2), int(m.group(3), 16)))

for t, n, f in props:
    w = ' WRITE set%s%s' % (n[0].upper(), n[1:]) if f & 2 else ''
    print('\tQ_PROPERTY( %s %s READ %s%s NOTIFY %sChanged )' % (t, n, n, w, n))
print()
section = None
for kind, access, ret, name, types, names in methods:
    sec = {'signal': 'signals', 'slot': '%s slots' % access, 'method': '%s' % access}[kind]
    if sec != section:
        print('\n%s:' % sec)
        section = sec
    const = ' const' if name in exported and exported[name][1] else ''
    p = params(name, names, types, setter=(kind == 'slot' and name.startswith('set') and len(types) == 1))
    inv = 'Q_INVOKABLE ' if kind == 'method' else ''
    print('\t%s%s %s( %s )%s;' % (inv, ret, name, p, const) if p else '\t%s%s %s()%s;' % (inv, ret, name, const))
