#!/usr/bin/env python3
"""ConVar/ConCommand constructor arguments of our TUs vs retail server_srv (datatables cpp dump).

usage: cvdiff2.py <source files or a list file>...
  Compares, for every ConVar/ConCommand defined in the files that retail also has: default value, flag set,
  help text, min/max arguments (ConVar) and callback name (ConCommand). These are the static initializer's
  constructor arguments, so any difference makes _GLOBAL__sub_I_<tu> differ. `#if` blocks are evaluated
  like ddiff.py (server_bms -D flags)."""
import glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from ddiff import preprocess, DUMP  # noqa: E402

DECL = re.compile(r'\b(ConVar|ConCommand)\s+(\w+)\s*\(')


def args_at(text, i):
    out, cur, depth, j = [], '', 0, i
    while j < len(text):
        c = text[j]
        if c == '"':
            k = j + 1
            while k < len(text) and text[k] != '"':
                k += 2 if text[k] == '\\' else 1
            cur += text[j:k + 1]; j = k + 1; continue
        if c == '(':
            depth += 1
        elif c == ')':
            if depth == 0:
                out.append(cur.strip()); return out
            depth -= 1
        elif c == ',' and depth == 0:
            out.append(cur.strip()); cur = ''; j += 1; continue
        cur += c; j += 1
    return out


def strval(a):
    parts = re.findall(r'"((?:[^"\\]|\\.)*)"', a)
    return ''.join(parts).replace('\t', '\\t').replace('\n', '\\n') if parts else None


def flags(a):
    s = set(x.strip().strip('()') for x in re.split(r'[|]', a)) - {'0', 'FCVAR_NONE', ''}
    return frozenset(s)


def num(a):
    a = a.strip().rstrip('fF')
    if a in ('true', 'false'):
        return a
    try:
        return round(float(a), 5)
    except ValueError:
        return a


def norm(kind, a):
    a = [x for x in a if x != '']
    if kind == 'ConVar':
        d = {'default': strval(a[1]) if len(a) > 1 else None}
        rest = a[2:]
        d['flags'] = flags(rest[0]) if rest and strval(rest[0]) is None else frozenset()
        rest = rest[1:] if rest and strval(rest[0]) is None else rest
        d['help'] = strval(rest[0]) if rest and strval(rest[0]) is not None else None
        rest = rest[1:] if rest and strval(rest[0]) is not None else rest
        d['minmax'] = tuple(num(x) for x in rest if not re.match(r'^\w*(Callback|Change\w*)$', x))[:4]
        return d
    d = {'cb': a[1].split('::')[-1] if len(a) > 1 else None}
    rest = a[2:]
    d['help'] = strval(rest[0]) if rest else None
    d['flags'] = flags(rest[1]) if len(rest) > 1 else frozenset()
    return d


def collect(text):
    res = {}
    for m in DECL.finditer(text):
        a = args_at(text, m.end())
        if not a or strval(a[0]) is None:
            continue
        res.setdefault(strval(a[0]), (m.group(1), norm(m.group(1), a)))
    return res


def main():
    files = []
    for x in sys.argv[1:]:
        files += open(x).read().split() if x.endswith('.lst') else [x]
    retail = {}
    for f in glob.glob(DUMP + '/*.cpp'):
        for k, v in collect(open(f, encoding='latin-1').read()).items():
            retail.setdefault(k, v)
    for path in files:
        t = open(path, encoding='latin-1').read()
        t = re.sub(r'/\*.*?\*/', '', t, flags=re.S)
        t = re.sub(r'(?m)//.*$', '', t)
        for name, (kind, ours) in collect(preprocess(t)).items():
            if name not in retail or retail[name][0] != kind:
                continue
            r = retail[name][1]
            diff = [k for k in r if r[k] != ours.get(k)]
            if diff:
                print('%s %s %s:' % (os.path.basename(path), kind, name))
                for k in diff:
                    print('    %-7s ours %r\n            retail %r' % (k, ours.get(k), r[k]))


if __name__ == '__main__':
    main()
