#!/usr/bin/env python3
"""List request patches on every bms-* branch that touch the tier lane's paths.

Usage: reqscan.py [--all] [--show NAME] [--notes]
  Prints one line per distinct patch blob: name, branches carrying it, blob,
  and the lane files it touches. --all also lists patches outside the lane.
  --show NAME prints every blob of that file. --notes greps the non-patch
  request notes for lane mentions.
"""
import re
import subprocess
import sys
from collections import defaultdict

LANE = re.compile(r'^(tier0|tier1|mathlib|vstdlib|public/tier0|public/tier1|public/mathlib|'
                  r'public/vstdlib|utils/lzma|tier2|tier3|appframework|interfaces|public/interfaces|dmxloader|public/dmxloader|particles|'
                  r'vpklib|bitmap|ivp|vphysics|datacache|studiorender|scenefilecache|soundemittersystem|'
                  r'materialsystem/shaderapiempty)/')
REQ = 'devtools/bytematch/bms/requests/'


def git(*args):
    return subprocess.run(['git', *args], check=True, capture_output=True,
                          text=True, errors='surrogateescape').stdout


def files_of(patch):
    out = set()
    for line in patch.splitlines():
        m = re.match(r'^diff --git a/(\S+) b/(\S+)', line)
        if m:
            out.add(m.group(2))
            continue
        m = re.match(r'^\+\+\+ (?:b/)?(\S+)', line)
        if m and m.group(1) != '/dev/null':
            out.add(m.group(1))
    return out


def main():
    show_all = '--all' in sys.argv
    show = sys.argv[sys.argv.index('--show') + 1] if '--show' in sys.argv else None
    branches = git('branch', '--format=%(refname:short)', '--list', 'bms-*').split()
    blobs = defaultdict(lambda: [None, []])
    for b in branches:
        try:
            ls = git('ls-tree', '-r', b, REQ)
        except subprocess.CalledProcessError:
            continue
        for line in ls.splitlines():
            meta, path = line.split('\t', 1)
            blob = meta.split()[2]
            name = path[len(REQ):]
            blobs[blob][0] = name
            blobs[blob][1].append(b)
    if show:
        cands = [(blob, brs) for blob, (n, brs) in blobs.items() if n == show]
        for blob, brs in cands:
            print(f'### {show} {blob} on {" ".join(brs)}', flush=True)
            sys.stdout.buffer.write(subprocess.run(['git', 'cat-file', '-p', blob], check=True,
                                                   capture_output=True).stdout)
            sys.stdout.flush()
        return
    if '--notes' in sys.argv:
        pat = re.compile(r'bms-tier|tier[0-3]/|mathlib|vstdlib|appframework', re.I)
        for blob, (name, brs) in sorted(blobs.items(), key=lambda kv: kv[1][0]):
            if name.endswith('.patch'):
                continue
            hits = [f'  {i}: {l.strip()[:160]}' for i, l in
                    enumerate(git('cat-file', '-p', blob).splitlines(), 1) if pat.search(l)]
            if hits:
                print(f'=== {name} {blob[:8]} [{",".join(sorted(set(brs)))}]')
                print('\n'.join(hits[:8]))
        return
    rows = []
    for blob, (name, brs) in blobs.items():
        if not name.endswith('.patch'):
            continue
        fs = files_of(git('cat-file', '-p', blob))
        lane = sorted(f for f in fs if LANE.match(f))
        if lane or show_all:
            rows.append((name, blob[:8], ','.join(sorted(set(brs))), lane))
    for name, blob, brs, lane in sorted(rows):
        shown = ' '.join(lane[:6]) + (f' (+{len(lane) - 6})' if len(lane) > 6 else '')
        print(f'{name} {blob} [{brs}] : {shown}')


if __name__ == '__main__':
    main()
