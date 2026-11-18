#!/usr/bin/env python3
"""List compile and link failures in build_tree.sh logs.

usage: failures.py <logs dir | log ...> [-v]
Per log: failed objects (make's "*** [...o]" lines), the first compiler error of each failing
source file, and link errors (undefined references grouped by symbol). -v prints every error line.
"""
import os, re, sys, collections

ERR = re.compile(r'^(/workspace/src/\S+?):(\d+):(?:\d+:)? (?:fatal )?error: (.*)$')
FAILOBJ = re.compile(r'^make: \*\*\* \[\S+: (\S+\.o)\]')
UNDEF = re.compile(r"undefined reference to [`'](.+)'")
LINKFAIL = re.compile(r'collect2: error|ld returned|cannot find -l\S+|cannot find \S+')


def scan(path, verbose):
    objs, errs, undef, link = [], collections.OrderedDict(), collections.Counter(), []
    for line in open(path, errors='replace'):
        line = line.rstrip('\n')
        m = FAILOBJ.match(line)
        if m:
            objs.append(os.path.basename(m.group(1)))
            continue
        m = ERR.match(line)
        if m:
            f = m.group(1).replace('/workspace/src/', '')
            if verbose or f not in errs:
                errs.setdefault(f, []).append('%s: %s' % (m.group(2), m.group(3)))
            continue
        m = UNDEF.search(line)
        if m:
            undef[m.group(1)] += 1
            continue
        if LINKFAIL.search(line):
            link.append(line.strip())
    return objs, errs, undef, link


def main():
    args = [a for a in sys.argv[1:] if a != '-v']
    verbose = '-v' in sys.argv
    logs = []
    for a in args:
        if os.path.isdir(a):
            logs += sorted(os.path.join(a, f) for f in os.listdir(a) if f.endswith('.log') and f != 'build.log')
        else:
            logs.append(a)
    for p in logs:
        objs, errs, undef, link = scan(p, verbose)
        if not (objs or errs or undef or link):
            continue
        print('== %s: %d failed objects' % (os.path.basename(p), len(objs)))
        for f, lines in errs.items():
            for l in (lines if verbose else lines[:1]):
                print('  %s:%s' % (f, l))
        if undef:
            print('  undefined references (%d symbols): %s' % (len(undef), ', '.join(list(undef)[:15])))
        for l in sorted(set(link))[:8]:
            print('  ' + l)


if __name__ == '__main__':
    main()
