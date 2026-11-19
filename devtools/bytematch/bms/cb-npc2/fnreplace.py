#!/usr/bin/env python3
"""Replace or delete whole function definitions in a .cpp by qualified name.

usage: fnreplace.py FILE.cpp EDITS.py
EDITS.py defines EDITS = [(qualified_name_regex, new_text_or_None), ...]; the definition whose
signature line matches (from the line start to the matching closing brace at column 0) is replaced,
together with the comment banner directly above it when new_text is None.
"""
import re
import sys


def find(src, rx):
    m = re.search(r'(?m)^[^\n;{}]*?\b' + rx + r'\s*\([^;{]*?\)\s*(?:const\s*)?\n?\{', src)
    if not m:
        raise SystemExit('not found: ' + rx)
    start = m.start()
    end = src.index('\n}\n', m.end()) + 3
    return start, end


def main():
    path, edits = sys.argv[1:3]
    src = open(path).read()
    ns = {}
    exec(open(edits).read(), ns)
    for rx, new in ns['EDITS']:
        start, end = find(src, rx)
        if new is None:
            banner = re.search(r'(?:\n//-+\n(?://.*\n)*//-+\n|\n//-+\n)$', src[:start])
            if banner:
                start = banner.start() + 1
            while src[end:end + 1] == '\n':
                end += 1
            src = src[:start] + src[end:]
        else:
            src = src[:start] + new.strip('\n') + '\n' + src[end:]
    open(path, 'w').write(src)


if __name__ == '__main__':
    main()
