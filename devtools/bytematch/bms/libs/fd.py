#!/usr/bin/env python3
"""Side-by-side disassembly of every object function matching a regex vs retail (by name).

usage: fd.py [-a] <retail.so> <obj.o|dir> <symbol-regex> [max_lines]
  Skips functions that already match unless -a. Regex is tried on mangled and demangled names.
"""
import sys, os, re, itertools, subprocess
import capstone
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'linux'))
from fnmatch_named import load_retail, obj_functions, retail_bytes, masked_eq, iter_objs

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def dis(code):
    return [f"{i.mnemonic} {i.op_str}" for i in cs.disasm(code, 0)]


def norm(s):
    """Hide fields that relocations and code placement change."""
    s = re.sub(r'\[ebx(?: [+-] (?:0x[0-9a-f]+|\d+))?\]', '[ebx+G]', s)
    if re.match(r'(call|j\w+) ', s):
        s = re.sub(r' (0x[0-9a-f]+|\d+)$', ' T', s)
    if s.startswith('add ebx, '):
        s = 'add ebx, G'
    return s


def main():
    args = sys.argv[1:]
    show_all = '-a' in args
    args = [a for a in args if a != '-a']
    R = load_retail(args[0])
    pat = re.compile(args[2])
    lim = int(args[3]) if len(args) > 3 else 120
    fns = [fn for o in iter_objs([args[1]]) for fn in obj_functions(o)]
    names = [fn['name'] for fn in fns]
    dm = dict(zip(names, subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(names),
                                         capture_output=True, text=True).stdout.split('\n')))
    seen = set()
    for fn in fns:
        if fn['name'] in seen or not (pat.search(fn['name']) or pat.search(dm.get(fn['name'], ''))):
            continue
        seen.add(fn['name'])
        for addr, size in R['names'].get(fn['name'], [])[:1]:
            rb = retail_bytes(R, addr, size)
            if not show_all and size == fn['size'] and masked_eq(rb, fn['code'], fn['mask']):
                continue
            a, b = dis(fn['code']), dis(rb)
            print(f"== {dm.get(fn['name'])} ours={fn['size']} retail={size} @{addr:#x}")
            for x, y in itertools.islice(itertools.zip_longest(a, b, fillvalue=''), lim):
                print(f"{'  ' if norm(x) == norm(y) else '* '}{x:52.52} | {y}")


if __name__ == '__main__':
    main()
