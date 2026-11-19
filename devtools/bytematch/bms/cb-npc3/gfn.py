#!/usr/bin/env python3
"""Print functions from a gdec.sh/nsc.py decompile by header regex.

usage: gfn.py <decompile.c> <regex> [<regex> ...]
       gfn.py <decompile.c> --list
Headers look like `// ==== 0xADDR Class::Name(args)`; each regex is searched in the header.
"""
import re
import sys


DT_REL = 0x123dc   # server_srv.so .rel.dyn: Ghidra prints `this + off` as `&__DT_REL[i].r_xxx + this`


def dtrel(m):
    off = DT_REL + int(m.group(1), 16) * 8 + (4 if m.group(2) == 'r_info' else 0)
    return '%s + 0x%x' % (m.group(3), off)


def main():
    text = open(sys.argv[1], errors='replace').read()
    text = re.sub(r'\(int\)&__DT_REL\[0x([0-9a-f]+)\]\.(r_offset|r_info) \+ (\w+)', dtrel, text)
    # inlined ConVar::GetFloat / GetInt: `if (cv.m_pParent == &cv) x = cv.m_Value ^ key; else x = cv.vcall();`
    cv = re.compile(r'if \(\(undefined1 \*\)(\w+)\._28_4_ == \1\)\s*\{\s*([^=;{}]+?) = [^;{}]*\1\._(44|48)_4_[^;{}]*;\s*\}'
                    r'\s*else\s*\{[^{}]*?\}')
    text = cv.sub(lambda m: '%s = %s.%s();' % (m.group(2), m.group(1), 'GetFloat' if m.group(3) == '44' else 'GetInt'), text)
    cv2 = re.compile(r'if \(\(undefined1 \*\)\w+ == (\w+)\)\s*\{\s*([^=;{}]+?) = [^;{}]*\1\._(44|48)_4_[^;{}]*;\s*\}'
                     r'\s*else\s*\{[^{}]*?\}')
    text = cv2.sub(lambda m: '%s = %s.%s();' % (m.group(2), m.group(1), 'GetFloat' if m.group(3) == '44' else 'GetInt'), text)
    text = re.sub(r'(?m)^\s*\w+ = (?:\(\w+ \*\))?\w+\._28_4_;\n', '', text)
    text = re.sub(r'\(int\)(fVar\d+)', r'\1', text)
    parts = re.split(r'(?m)^(?=// ==== 0x)', text)
    if sys.argv[2] == '--list':
        for p in parts:
            if p.startswith('// ===='):
                print(p.splitlines()[0][8:], len(p.splitlines()))
        return
    rxs = [re.compile(r) for r in sys.argv[2:]]
    for p in parts:
        if p.startswith('// ====') and any(r.search(p.splitlines()[0]) for r in rxs):
            sys.stdout.write(p)


if __name__ == '__main__':
    main()
