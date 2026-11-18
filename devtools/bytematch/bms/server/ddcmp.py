#!/usr/bin/env python3
"""Compare a class's datadesc / send table entries (macro + member, in order) between our .cpp
and the datatables lane's retail-order generated .cpp.

usage: ddcmp.py <our.cpp> <CLASS> [--gen GENERATED.cpp]
Default generated file: <datatables>/cpp/server_srv/<basename of our.cpp>.
"""
import argparse
import difflib
import os
import re

GEN = os.environ.get('BMS_DATATABLES_CPP',
                     '/Users/yashsingh/.t3/worktrees/source-engine/t3-ac42c64b-e6c90391940e16c9/devtools/bytematch/bms/datatables/cpp/server_srv')
ITEM = re.compile(r'(DEFINE_[A-Z0-9_]+|SendProp[A-Za-z0-9]*)\s*\(\s*(?:SENDINFO[A-Z0-9_]*\s*\(\s*)?"?([A-Za-z0-9_:]*)')


def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', '', s, flags=re.S)
    return re.sub(r'//[^\n]*', '', s)


def blocks(text, cls):
    text = strip_comments(text)
    out = {}
    for kind, start, end in (('datadesc', r'BEGIN_DATADESC(?:_NO_BASE)?\(\s*%s\s*\)', 'END_DATADESC'),
                             ('sendtable', r'IMPLEMENT_SERVERCLASS_ST(?:_NOBASE)?\(\s*%s\s*,', 'END_SEND_TABLE')):
        m = re.search(start % re.escape(cls), text)
        if not m:
            continue
        e = text.index(end, m.end())
        out[kind] = [f'{a}({b})' for a, b in ITEM.findall(text[m.end():e])]
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('ours')
    ap.add_argument('cls')
    ap.add_argument('--gen')
    a = ap.parse_args()
    gen = a.gen or os.path.join(GEN, os.path.basename(a.ours))
    o, r = blocks(open(a.ours, errors='replace').read(), a.cls), blocks(open(gen, errors='replace').read(), a.cls)
    for k in ('datadesc', 'sendtable'):
        if k not in o and k not in r:
            continue
        print(f'-- {k}: ours {len(o.get(k, []))} retail {len(r.get(k, []))}')
        for line in difflib.unified_diff(o.get(k, []), r.get(k, []), 'ours', 'retail', n=1, lineterm=''):
            print('  ' + line)


if __name__ == '__main__':
    main()
