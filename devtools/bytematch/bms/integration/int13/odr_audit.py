#!/usr/bin/env python3
"""Find classes whose native size differs between translation units of one module.

usage: odr_audit.py <waf-out-dir> <out.txt> <module> [module ...]
Reconstructed units sometimes re-declare a class with i386-sized padding; with 64-bit
pointers a 'new' in such a unit allocates the wrong size. Re-runs every logged compile
command as a syntax check dumping record layouts, then reports names with several sizes.
"""
import collections, concurrent.futures, json, os, re, subprocess, sys
from pathlib import Path


def commands(root, module):
    seen = {}
    for log in root.glob('task-logs/%s/*.o.log' % module):
        with open(log, errors='replace') as stream:
            record = json.loads(stream.readline())
        source = record['inputs'][0]
        if source.endswith(('.cpp', '.mm')):
            current = seen.get(source)
            if current is None or log.stat().st_mtime > current[0]:
                seen[source] = (log.stat().st_mtime, record['command'])
    return [(source, command) for source, (_, command) in seen.items()]


def layouts(root, job):
    source, command = job
    command = [a for a in command if not a.startswith('-o') and a != '-c' and a != '-Werror=return-type']
    command += ['-fsyntax-only', '-w', '-Xclang', '-fdump-record-layouts-complete',
                '-Xclang', '-fdump-record-layouts-simple']
    process = subprocess.Popen(command, cwd=root, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                               text=True, errors='replace')
    found, name = {}, None
    for line in process.stdout:
        if line.startswith('Type: '):
            name = line[6:].strip()
        elif name and line.startswith('  Size:'):
            found[name] = int(line.split(':')[1])
            name = None
    process.wait()
    return source, found


def main():
    root = Path(sys.argv[1]).resolve()
    with open(sys.argv[2], 'w') as out:
        for module in sys.argv[3:]:
            sizes = collections.defaultdict(lambda: collections.defaultdict(list))
            jobs = commands(root, module)
            with concurrent.futures.ThreadPoolExecutor(4) as pool:
                for source, found in pool.map(lambda j: layouts(root, j), jobs):
                    short = source.split('bms-int-13/')[-1]
                    for name, size in found.items():
                        sizes[name][size].append(short)
            mismatched = {n: s for n, s in sizes.items() if len(s) > 1 and '<' not in n and '(' not in n}
            print(module, len(jobs), 'units', len(sizes), 'records', len(mismatched), 'with several sizes', flush=True)
            for name, bysize in sorted(mismatched.items()):
                out.write('%s %s\n' % (module, name))
                for size, files in sorted(bysize.items()):
                    out.write('    %6d bytes: %d units, e.g. %s\n' % (size // 8, len(files), ' '.join(sorted(files)[:6])))
            out.flush()


if __name__ == '__main__':
    main()
