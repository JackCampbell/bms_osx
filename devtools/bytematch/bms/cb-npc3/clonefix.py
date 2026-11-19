#!/usr/bin/env python3
"""Rename GCC clone symbols (.part.N/.isra.N/.constprop.N) of an object to retail's numbering.

usage: clonefix.py <obj.o>      (rewrites the object in place with llvm-objcopy)
GCC numbers clones per TU, so the same function gets another suffix than in server_srv.so
whenever the TU's function set differs; the matcher pairs functions by name and would miss it.
Only local symbols without a retail namesake are renamed, to a retail clone of the same base
and kind that the object doesn't define.
"""
import os
import re
import subprocess
import sys

from elftools.elf.elffile import ELFFile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from fdiff import retail_image  # noqa: E402

OBJCOPY = '/opt/homebrew/opt/llvm/bin/llvm-objcopy'
CLONE = re.compile(r'\.(part|isra|constprop)\.\d+$')


def main():
    obj = sys.argv[1]
    with open(obj, 'rb') as f:
        st = ELFFile(f).get_section_by_name('.symtab')
        names = [(s.name, s['st_info']['bind']) for s in st.iter_symbols() if s['st_info']['type'] == 'STT_FUNC']
    ours = {n for n, _ in names}
    retail = {}
    for n in retail_image().names:
        if CLONE.search(n):
            retail.setdefault(CLONE.sub(r'.\1.', n), []).append(n)
    args = []
    for n, bind in names:
        if bind != 'STB_LOCAL' or not CLONE.search(n) or n in retail_image().names:
            continue
        cands = [r for r in retail.get(CLONE.sub(r'.\1.', n), []) if r not in ours]
        if len(cands) == 1:
            args += ['--redefine-sym', f'{n}={cands[0]}']
            ours.add(cands[0])
    if args:
        subprocess.check_call([OBJCOPY] + args + [obj])


if __name__ == '__main__':
    main()
