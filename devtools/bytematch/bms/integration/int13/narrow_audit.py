#!/usr/bin/env python3
"""Report implicit pointer-width to 32-bit conversions in the Darwin build.

usage: narrow_audit.py <waf-out-dir> <out.txt> [regex-of-source-paths]
Re-runs every logged compile command (client roles only) as a syntax check with only
-Wshorten-64-to-32 and keeps the warnings whose source type holds a pointer or handle.
"""
import concurrent.futures, json, os, re, subprocess, sys
from pathlib import Path

POINTERISH = re.compile(os.environ.get('NARROW_TYPES') or
                        r"'(?:[\w:]*(?:VPANEL|HANDLE|uintp|intp|ptrdiff_t|uintptr_t|intptr_t|"
                        r"Handle_t|Iterator_t)[\w:]*)'")


def commands(root, match):
    seen = {}
    for log in root.glob('task-logs/*/*.o.log'):
        if log.parent.name.endswith('_srv'):
            continue
        with open(log, errors='replace') as stream:
            record = json.loads(stream.readline())
        source = record['inputs'][0]
        if re.search(match, source):
            current = seen.get((log.parent.name, source))
            if current is None or log.stat().st_mtime > current[0]:
                seen[log.parent.name, source] = (log.stat().st_mtime, record['command'])
    return [command for _, command in seen.values()]


def check(root, command):
    command = [a for a in command if not a.startswith('-o') and a != '-c' and a != '-Werror=return-type']
    command += ['-fsyntax-only', '-Wno-everything', '-Wshorten-64-to-32', '-ferror-limit=0']
    result = subprocess.run(command, cwd=root, capture_output=True, text=True, errors='replace')
    lines = result.stderr.split('\n')
    found = []
    for i, line in enumerate(lines):
        if 'shorten-64-to-32' in line and POINTERISH.search(line):
            snippet = lines[i + 1].split('|', 1)[-1].strip() if i + 1 < len(lines) else ''
            found.append((line.replace(str(root), ''), snippet))
    return found


def main():
    root = Path(sys.argv[1]).resolve()
    match = sys.argv[3] if len(sys.argv) > 3 else '.'
    jobs = commands(root, match)
    print(len(jobs), 'translation units', flush=True)
    results = {}
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        for found in pool.map(lambda c: check(root, c), jobs):
            for line, snippet in found:
                line = re.sub(r'^(\.\./)+(\.\./)?worktrees/[^/]+/', '', line)
                results[line] = snippet
    with open(sys.argv[2], 'w') as out:
        for line, snippet in sorted(results.items()):
            out.write(line.replace(' [-Wshorten-64-to-32]', '') + '\n    ' + snippet[:200] + '\n')
    print(len(results), 'conversions')


if __name__ == '__main__':
    main()
