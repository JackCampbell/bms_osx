#!/usr/bin/env python3
"""Add translation units to a VPC-generated linux makefile (the makefiles are git-ignored,
so files this lane adds to a .vpc must be patched in until the build lane regenerates them).

usage: addtu.py <makefile> <after.cpp> <new.cpp> [<new.cpp> ...]
Inserts the new files into CPPFILES after <after.cpp> (in the given order) and appends a
compile rule for each, modelled on the rule for <after.cpp>. Idempotent."""
import os
import re
import sys


def main():
    mak, after, new = sys.argv[1], sys.argv[2], sys.argv[3:]
    text = open(mak).read()
    stem = os.path.splitext(os.path.basename(after))[0]
    rule = re.search(r'ifneq \(clean[^\n]*\n-include \$\(OBJ_DIR\)/%s\.P\nendif\n\n'
                     r'\$\(OBJ_DIR\)/%s\.o : .*?(?:\n\n|\n*\Z)' % (re.escape(stem), re.escape(stem)), text, re.S)
    if not rule:
        sys.exit('no rule for %s in %s' % (after, mak))
    prev = after
    for f in new:
        if re.search(r'^    %s \\$' % re.escape(f), text, re.M):
            prev = f
            continue
        text = re.sub(r'^(    %s \\\n)' % re.escape(prev), r'\1    %s \\\n' % f, text, count=1, flags=re.M)
        nstem = os.path.splitext(os.path.basename(f))[0]
        r = rule.group(0).rstrip('\n') + '\n\n'
        r = r.replace('/%s.P' % stem, '/%s.P' % nstem).replace('/%s.o' % stem, '/%s.o' % nstem)
        r = r.replace('$(PWD)/%s ' % after, '$(PWD)/%s ' % f)
        text = text.rstrip('\n') + '\n\n' + r
        prev = f
    open(mak, 'w').write(text)


if __name__ == '__main__':
    main()
