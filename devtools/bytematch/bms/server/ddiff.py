#!/usr/bin/env python3
"""Datadesc entries of our classes vs retail server_srv (datatables cpp dump), in order.

usage: ddiff.py [--all] [--class REGEX] <source.cpp|.h> [...]
  For every BEGIN_DATADESC / BEGIN_DATADESC_NO_BASE / BEGIN_SIMPLE_DATADESC block in the files, finds retail's
  block for the same class and prints the entry counts and a diff of entry keys (member name, input name for
  DEFINE_INPUTFUNC, function name for DEFINE_FUNCTION/THINKFUNC). Only classes that differ are printed unless
  --all. `#if` blocks are evaluated with the server_bms command line's -D flags (unknown macros are 0).
  The count is the immediate DataMapInit<T> stores, so a count mismatch alone makes that function differ."""
import difflib, glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
DUMP = os.path.join(HERE, '../datatables/cpp/server_srv')
DEFINED = {'GAME_DLL', 'HL2_DLL', 'GLOWS_ENABLE', 'NEXT_BOT', 'USE_NAV_MESH', 'LINUX', '_LINUX', 'POSIX', '_POSIX',
           'GNUC', 'COMPILER_GCC', 'NDEBUG', 'SWDS', 'VECTOR', 'DEV_BUILD', 'USE_SDL', 'SOURCE1', 'VPC'}
BEGIN = re.compile(r'BEGIN_(?:DATADESC|DATADESC_NO_BASE|SIMPLE_DATADESC|SIMPLE_DATADESC_INSIDE_NAMESPACE)\s*\(\s*([\w:]+)')


def cond(expr):
    e = re.sub(r'//.*', '', expr).strip()
    e = re.sub(r'defined\s*\(\s*(\w+)\s*\)', lambda m: '1' if m.group(1) in DEFINED else '0', e)
    e = re.sub(r'defined\s+(\w+)', lambda m: '1' if m.group(1) in DEFINED else '0', e)
    e = re.sub(r'\b[A-Za-z_]\w*\b', lambda m: '1' if m.group(0) in DEFINED else '0', e)
    e = e.replace('&&', ' and ').replace('||', ' or ').replace('!', ' not ')
    try:
        return bool(eval(e))
    except Exception:
        return False


def preprocess(text):
    out, stack = [], []          # stack of (active, taken)
    for line in text.split('\n'):
        s = line.strip()
        m = re.match(r'#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)', s)
        live = all(a for a, _ in stack)
        if not m:
            out.append(line if live else '')
            continue
        d, rest = m.group(1), m.group(2)
        if d in ('if', 'ifdef', 'ifndef'):
            v = cond(rest) if d == 'if' else ((rest.split()[0] in DEFINED) == (d == 'ifdef'))
            stack.append((v, v))
        elif d == 'elif' and stack:
            a, t = stack.pop()
            v = (not t) and cond(rest)
            stack.append((v, t or v))
        elif d == 'else' and stack:
            a, t = stack.pop()
            stack.append((not t, True))
        elif d == 'endif' and stack:
            stack.pop()
        out.append('')
    return '\n'.join(out)


def blocks(text):
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    text = re.sub(r'//[^\n]*', '', text)
    text = re.sub(r'(?m)^\s*#.*$', '', text)
    res = {}
    for m in BEGIN.finditer(text):
        end = text.find('END_DATADESC', m.end())
        body = text[m.end():end]
        keys = []
        for e in re.finditer(r'\b(DEFINE_\w+)\s*\(([^;]*?)\)\s*,?\s*(?=DEFINE_|$)', body + ' ', flags=re.S):
            kind, args = e.group(1), [a.strip() for a in e.group(2).split(',')]
            if kind == 'DEFINE_INPUTFUNC':
                key = 'input ' + (args[1] if len(args) > 1 else args[0])
            elif kind in ('DEFINE_FUNCTION', 'DEFINE_THINKFUNC', 'DEFINE_ENTITYFUNC', 'DEFINE_USEFUNC'):
                key = 'func ' + args[-1].split('::')[-1]
            elif kind == 'DEFINE_PRED_FIELD':
                continue
            else:
                key = args[0]
            keys.append(key)
        res.setdefault(m.group(1).split('::')[-1], keys)
    return res


def main():
    a = sys.argv[1:]
    show_all = '--all' in a
    a = [x for x in a if x != '--all']
    crx = None
    if '--class' in a:
        i = a.index('--class'); crx = re.compile(a[i + 1]); del a[i:i + 2]
    retail = {}
    for f in sorted(glob.glob(DUMP + '/*.cpp')):
        for k, v in blocks(open(f, encoding='latin-1').read()).items():
            retail.setdefault(k, v)
    for path in a:
        ours = blocks(preprocess(open(path, encoding='latin-1').read()))
        for cls, keys in ours.items():
            if crx and not crx.search(cls):
                continue
            r = retail.get(cls)
            if r is None:
                if show_all:
                    print('%s %s: not in retail' % (path, cls))
                continue
            if r == keys and not show_all:
                continue
            print('== %s %s: ours %d retail %d' % (os.path.basename(path), cls, len(keys), len(r)))
            for l in list(difflib.unified_diff(keys, r, lineterm='', n=0))[2:]:
                if not l.startswith('@@'):
                    print('   ' + l)


if __name__ == '__main__':
    main()
