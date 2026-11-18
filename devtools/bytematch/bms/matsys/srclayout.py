#!/usr/bin/env python3
"""Record layout (clang i386, our flags) of classes as seen by one TU.

usage: srclayout.py <build log> <tu.cpp> <class regex> [--fields-only]
Prints clang's -fdump-record-layouts block for every class whose name matches.
"""
import sys, os, re, subprocess, argparse
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from srcvt import compile_flags, CLANG, SYSROOT


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('log')
    ap.add_argument('tu')
    ap.add_argument('cls')
    a = ap.parse_args()
    tu = os.path.abspath(a.tu)
    rd = subprocess.run([CLANG, '-print-resource-dir'], capture_output=True, text=True).stdout.strip()
    cmd = [CLANG, '-target', 'i386-unknown-linux-gnu', '-std=gnu++11', '-nostdinc', '-w', '-Wno-everything',
           '-fsigned-char', '-fsyntax-only', '-ferror-limit=0', '-Wno-c++11-narrowing',
           '-Xclang', '-fdump-record-layouts']
    for d in ['usr/include/c++/4.8', 'usr/include/x86_64-linux-gnu/c++/4.8/32', 'usr/include/c++/4.8/backward']:
        cmd += ['-isystem', os.path.join(SYSROOT, d)]
    cmd += ['-isystem', os.path.join(rd, 'include')]
    for d in ['usr/include/x86_64-linux-gnu', 'usr/include']:
        cmd += ['-isystem', os.path.join(SYSROOT, d)]
    cmd += [f for f in compile_flags(a.log, tu) if not f.startswith('-include')] + [tu]
    p = subprocess.run(cmd, capture_output=True, text=True, cwd=os.path.dirname(tu))
    rx = re.compile(a.cls)
    blocks = p.stdout.split('*** Dumping AST Record Layout')
    seen = set()
    for b in blocks[1:]:
        lines = b.strip('\n').split('\n')
        m = re.search(r'\|\s+(?:class|struct|union)\s+(\S+)', lines[0] if lines else '')
        name = m.group(1) if m else ''
        if not rx.search(name) or name in seen:
            continue
        seen.add(name)
        print('\n'.join(lines))
        print()
    if not seen:
        errs = [l for l in p.stderr.splitlines() if 'error' in l]
        print('no match;', '\n'.join(errs[:10]))


if __name__ == '__main__':
    main()
