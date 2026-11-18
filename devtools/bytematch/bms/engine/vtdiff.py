#!/usr/bin/env python3
"""Diff a class's retail vtables (layouts lane extraction) against ours (clang, via layout.sh).

usage: vtdiff.py <engine/file.cpp> <Class> [--module engine_srv]
Prints a unified diff per vtable (primary first), with function names stripped of return types
and class qualifiers so only slot order and signatures are compared.
"""
import sys, os, re, json, subprocess, difflib, argparse

HERE = os.path.dirname(os.path.abspath(__file__))
RETAIL = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail'


def norm(s):
    s = re.sub(r'^non-virtual thunk to ', '', s)
    s = re.sub(r'\s*\[(this adjustment|return adjustment)[^\]]*\]', '', s)
    s = re.sub(r'\s*\((complete|deleting) dtor\)|\s*\[(complete|deleting)\]', '', s)
    s = re.sub(r'\bconst (\w+)\s*([*&])', r'\1 const\2', s)
    s = re.sub(r'\b(\w+)_t\b', lambda m: m.group(0), s)
    s = re.sub(r'\s*\[(pure|deleted)\]', '', s)
    m = re.search(r'([A-Za-z_~][\w:<>, ]*::)?(~?[\w]+|operator\S+)\(.*$', s)
    if s == '__cxa_pure_virtual':
        return s
    if m:
        s = m.group(0)
        s = re.sub(r'^[\w:<>, ]*::(?=~?\w+\()', '', s)
    s = s.replace('struct ', '').replace('class ', '').replace('enum ', '')
    s = re.sub(r'\s+', ' ', s).replace('* ', '*').replace(' *', '*').replace(' &', '&')
    return s.strip()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('src')
    ap.add_argument('cls')
    ap.add_argument('--module', default='engine_srv')
    ap.add_argument('--loose', action='store_true', help='compare name/arity only; pure virtuals match anything')
    a = ap.parse_args()
    r = json.load(open(os.path.join(RETAIL, a.module + '.json')))['classes'][a.cls]
    out = subprocess.run([os.path.join(HERE, 'layout.sh'), a.src, a.cls], env=dict(os.environ, VTABLE='1'),
                         capture_output=True, text=True).stdout
    ours, cur = [], None
    for line in out.splitlines():
        if line.startswith('---'):
            cur = []
            ours.append(cur)
        elif cur is not None:
            cur.append(norm(line.split(' ', 1)[1]))
    for i, t in enumerate(r['tables']):
        rs = [norm(x) for x in t['slots']]
        os_ = ours[i] if i < len(ours) else []
        if a.loose:
            def key(x):
                m = re.match(r'(~?[\w]+|operator\S+)\((.*)\)', x)
                if not m:
                    return x
                args = m.group(2).strip()
                n = 0 if args in ('', 'void') else args.count(',') + 1 - len(re.findall(r'<[^<>]*,[^<>]*>', args))
                return f"{m.group(1)}/{n}"
            os_ = [key(x) for x in os_]
            rs = [o if r == '__cxa_pure_virtual' and j < len(os_) else key(r) for j, (r, o) in enumerate(zip(rs + [None] * max(0, len(os_) - len(rs)), os_ + [None] * max(0, len(rs) - len(os_)))) if r is not None]
        print(f"=== table {i} offset_to_top {t['offset_to_top']}: retail {len(rs)} ours {len(os_)}")
        for l in difflib.unified_diff(os_, rs, 'ours', 'retail', lineterm='', n=1):
            print(l)


if __name__ == '__main__':
    main()
