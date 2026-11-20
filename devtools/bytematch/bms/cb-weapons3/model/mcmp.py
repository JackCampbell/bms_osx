#!/usr/bin/env python3
"""mcmp.py <model.o> <retail-mangled-name> [variant-regex] [-v NAME]: score each model function against one
retail function (symbolic lines from fdiff.py; internal branch targets blanked). Prints size and the number of
differing lines per variant, best first; -v NAME prints the diff for that variant."""
import difflib, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from fdiff import Obj, retail_image, retail_lines  # noqa: E402

args = sys.argv[1:]
show = None
if '-v' in args:
    i = args.index('-v'); show = args[i + 1]; del args[i:i + 2]
obj, rname = args[0], args[1]
rx = re.compile(args[2] if len(args) > 2 else '.')
im = retail_image()
addr, rsize = im.names[rname]
rl = [k for _, _, k in retail_lines(im, addr, rsize)]
o = Obj(obj)
res = []
for name, shndx, start, size in o.funcs:
    if not rx.search(name):
        continue
    ol = [k for _, _, k in o.lines(shndx, start, size)]
    sm = difflib.SequenceMatcher(None, ol, rl, autojunk=False)
    nd = sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in sm.get_opcodes() if t != 'equal')
    res.append((nd, size, name))
    if show and show in name:
        for l in difflib.unified_diff(ol, rl, 'ours', 'retail', n=2, lineterm=''):
            print(l)
for nd, size, name in sorted(res):
    print(f'{nd:5} diff  size {size:5} (retail {rsize})  {name}')
