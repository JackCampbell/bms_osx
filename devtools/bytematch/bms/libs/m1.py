#!/usr/bin/env python3
"""Quick match of a few objects against a retail _srv module, one line per named function.

usage: m1.py <module> <obj.o|dir> [...] [-r regex] [-x]
  module: retail name without _srv.so (datacache, studiorender, materialsystem, ...)
  -r: only list functions whose demangled name matches; -x: list misses only
"""
import sys, os, re, json, subprocess, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin'


def main():
    args = sys.argv[1:]
    pat, misses = None, '-x' in args
    args = [a for a in args if a != '-x']
    if '-r' in args:
        i = args.index('-r'); pat = re.compile(args[i + 1]); del args[i:i + 2]
    mod, objs = args[0], args[1:]
    out = tempfile.NamedTemporaryFile(suffix='.json', delete=False).name
    summary = subprocess.run([sys.executable, os.path.join(HERE, '..', 'linux', 'fnmatch_named.py'), '--quiet',
                              '--no-search', '--json', out, f'{RETAIL}/{mod}_srv.so'] + objs,
                             capture_output=True, text=True).stdout.splitlines()
    print(summary[0] if summary else '')
    rows = [r for r in json.load(open(out)) if r['status'] != 'unnamed']
    os.unlink(out)
    dm = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(r['name'] for r in rows),
                        capture_output=True, text=True).stdout.split('\n')
    for r, n in zip(rows, dm):
        if misses and r['status'] == 'exact':
            continue
        if pat and not pat.search(n):
            continue
        print(f"  {r['status'][:5]:5} {r['size']:6} {(r['cls'] or ''):20} {n[:150]}")


if __name__ == '__main__':
    main()
