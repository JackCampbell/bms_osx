#!/usr/bin/env python3
"""Diff our send tables against retail's (datatables cpp/server_srv/*.cpp, generated from the binary).

Each SendProp line is normalized (whitespace, comments, trailing commas, default arguments the
generator leaves out are not added), so remaining differences are real: flags, bits, ranges,
proxies, priorities, missing or extra props.

usage: tablediff.py DT_Name [...]     (or --all to diff every table found in both)
"""
import difflib, glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../..'))
RETAIL = os.path.join(TREE, 'devtools/bytematch/bms/datatables/cpp/server_srv')
TAB_RE = re.compile(r'(?:BEGIN_(?:NETWORK|SEND)_TABLE(?:_NOBASE)?|IMPLEMENT_SERVERCLASS_ST(?:_NOBASE)?)\s*\(\s*(\w+)\s*,\s*(\w+)\s*\)(.*?)END_(?:NETWORK|SEND)_TABLE', re.S)

def strip(s):
    s = re.sub(r'/\*.*?\*/', '', s, flags=re.S)
    return re.sub(r'//[^\n]*', '', s)

def props(body):
    body = strip(body)
    out, depth, cur = [], 0, ''
    for ch in body:
        if ch == '(':
            depth += 1
        elif ch == ')':
            depth -= 1
        cur += ch
        if depth == 0 and ch in ',\n':
            t = re.sub(r'\s+', '', cur).rstrip(',')
            if t and not t.startswith('#'):
                out.append(t)
            cur = ''
    t = re.sub(r'\s+', '', cur).rstrip(',')
    if t:
        out.append(t)
    return [norm(p) for p in out if p.startswith(('SendProp', 'RecvProp'))]

def int_defines():
    d = {}
    for root in ('public', 'game/shared', 'game/server'):
        for f in glob.glob(os.path.join(TREE, root, '**/*.h'), recursive=True):
            try:
                for m in re.finditer(r'^\s*#define\s+(\w+)\s+\(?\s*(\d+)\s*\)?\s*(?://.*)?$', open(f, encoding='latin-1').read(), re.M):
                    d.setdefault(m.group(1), m.group(2))
            except OSError:
                pass
    return d

DEFS = None

def norm(p):
    global DEFS
    if DEFS is None:
        DEFS = int_defines()
    p = re.sub(r'SendPropModelIndex\((SENDINFO\w*\([^()]*\))\)', r'SendPropInt(\1,13,0)', p)
    p = re.sub(r'\b[A-Z_][A-Z0-9_]+\b', lambda m: DEFS.get(m.group(0), m.group(0)), p)
    p = re.sub(r'(?<![\w.])(-?\d+\.\d*|-?\.\d+)f?\b', lambda m: repr(float(m.group(1))), p)
    p = re.sub(r'(?<![\w.])(-?\d+)f\b', lambda m: repr(float(m.group(1))), p)
    def sortflags(m):
        return '|'.join(sorted(m.group(0).split('|')))
    p = re.sub(r'[\w]+(?:\|[\w]+)+', sortflags, p)
    p = re.sub(r'^(SendPropInt\(SENDINFO\w*\([^()]*\),\d+),0\)$', r'\1)', p)
    return p

def tables(paths):
    res = {}
    for f in paths:
        try:
            s = open(f, encoding='latin-1').read()
        except OSError:
            continue
        for m in TAB_RE.finditer(strip(s)):
            res.setdefault(m.group(2), (f, props(m.group(3))))
    return res

def main():
    retail = tables(glob.glob(os.path.join(RETAIL, '*.cpp')))
    ours = tables(glob.glob(os.path.join(TREE, 'game/server/**/*.cpp'), recursive=True) +
                  glob.glob(os.path.join(TREE, 'game/shared/**/*.cpp'), recursive=True))
    names = sorted(set(retail) & set(ours)) if sys.argv[1:] == ['--all'] else sys.argv[1:]
    for n in names:
        if n not in retail or n not in ours:
            print('## %s: %s' % (n, 'not in retail' if n not in retail else 'not in our tree'))
            continue
        a, b = ours[n][1], retail[n][1]
        if a == b:
            continue
        print('## %s  ours %s  retail %s' % (n, os.path.relpath(ours[n][0], TREE), os.path.basename(retail[n][0])))
        for l in difflib.unified_diff(a, b, 'ours', 'retail', n=0, lineterm=''):
            if not l.startswith(('---', '+++', '@@')):
                print('  ' + l)

if __name__ == '__main__':
    main()
