#!/usr/bin/env python3
"""Diff one function's source text between our tree and a reference tree, by Class::name.

usage: fnsrcdiff.py <our root> <ref root> <result.json> [obj regex]
For each non-exact function in the fnmatch_named JSON, demangle to Class::name, find the definition
in every .cxx/.cpp/.hxx/.h under each root (CR stripped, whitespace-insensitive), and print the number
of differing lines (or 'nf' when one side lacks it). Add -v to print the diffs.
"""
import sys, os, re, json, subprocess, difflib

def demangle(n):
    return subprocess.run(['c++filt', n], capture_output=True, text=True).stdout.strip()

def index(root):
    files = []
    for d, _, fs in os.walk(root):
        if '/obj_' in d or '/.git' in d:
            continue
        for f in fs:
            if f.endswith(('.cxx', '.cpp', '.hxx', '.h', '.inl')):
                files.append(os.path.join(d, f))
    return files

def body(text, qual):
    cls, _, name = qual.rpartition('::')
    pat = re.compile(r'(^|\n)[^\n;{}]*\b' + re.escape(qual) + r'\s*\(', re.S)
    for m in pat.finditer(text):
        i = text.find('{', m.end())
        semi = text.find(';', m.end())
        if i < 0 or (0 <= semi < i):
            continue
        depth = 0
        for j in range(i, len(text)):
            c = text[j]
            if c == '{':
                depth += 1
            elif c == '}':
                depth -= 1
                if depth == 0:
                    return text[m.start():j + 1]
    return None

def find(files, cache, qual):
    for f in files:
        if f not in cache:
            try:
                cache[f] = open(f, errors='replace').read().replace('\r', '')
            except OSError:
                cache[f] = ''
        if qual.split('::')[-1] not in cache[f]:
            continue
        b = body(cache[f], qual)
        if b:
            return f, b
    return None, None

def norm(b):
    return [re.sub(r'\s+', ' ', l).strip() for l in b.split('\n') if l.strip()]

def main():
    a = [x for x in sys.argv[1:] if x != '-v']
    verbose = '-v' in sys.argv
    ours, ref, res = a[:3]
    rx = re.compile(a[3]) if len(a) > 3 else None
    fo, fr = index(ours), index(ref)
    co, cr = {}, {}
    rows = json.load(open(res))
    for r in rows:
        if r['status'] in ('exact', 'unnamed') or (rx and not rx.search(r['obj'])):
            continue
        d = demangle(r['name'])
        qual = d.split('(')[0]
        if qual.startswith('void ') or ' ' in qual:
            qual = qual.split(' ')[-1]
        po, bo = find(fo, co, qual)
        pr, br = find(fr, cr, qual)
        if not bo or not br:
            print(f"{'nf':>5} {r['size']:6d} {r['obj']:32s} {qual}")
            continue
        diff = [l for l in difflib.unified_diff(norm(br), norm(bo), lineterm='', n=0) if l[:1] in '+-' and l[:3] not in ('+++', '---')]
        print(f"{len(diff):5d} {r['size']:6d} {r['obj']:32s} {qual}")
        if verbose and diff:
            print('\n'.join('      ' + l for l in diff[:40]))

main()
