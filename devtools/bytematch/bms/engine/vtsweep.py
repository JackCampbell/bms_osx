#!/usr/bin/env python3
"""Run vtdiff.py for every retail engine_srv class with vtables, using the manifest to pick a
defining engine TU; print only the classes whose vtables differ.

usage: vtsweep.py [--manifest engine.manifest.json] [--jobs N] > report.txt
"""
import os, re, json, argparse, subprocess, collections
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
RETAIL = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/engine_srv.json'
DEF_MANIFEST = '/Volumes/Storage/sco/bms-survey/engine-scratch/engine.manifest.json'


def mangled_class(name):
    m = re.match(r'_ZN(?:K)?(\d+)', name)
    if not m:
        return None
    n = int(m.group(1))
    return name[m.end():m.end() + n]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--manifest', default=DEF_MANIFEST)
    ap.add_argument('--jobs', type=int, default=4)
    a = ap.parse_args()
    classes = {c: v for c, v in json.load(open(RETAIL))['classes'].items() if v.get('tables') and '<' not in c}
    man = json.load(open(a.manifest))
    where = collections.defaultdict(collections.Counter)
    for o in man['objects']:
        p = o['path'] or ''
        if not p.endswith('.cpp') or not (p.startswith('engine/') or p.startswith('public/') or p.startswith('common/')):
            continue
        for f in o['functions']:
            c = mangled_class(f[2])
            if c in classes:
                where[c][p] += 1
    jobs = [(c, where[c].most_common(1)[0][0]) for c in sorted(classes) if where[c]]

    def run(job):
        c, src = job
        out = subprocess.run(['python3', os.path.join(HERE, 'vtdiff.py'), src, c, '--loose'], capture_output=True, text=True).stdout
        diff = [l for l in out.splitlines() if l.startswith(('+', '-')) and not l.startswith(('+++', '---'))]
        heads = [l for l in out.splitlines() if l.startswith('===')]
        bad = diff or any(re.search(r'retail (\d+) ours (\d+)', h) and len(set(re.search(r'retail (\d+) ours (\d+)', h).groups())) > 1 for h in heads)
        return c, src, out if bad else None

    with ThreadPoolExecutor(a.jobs) as ex:
        for c, src, out in ex.map(run, jobs):
            if out:
                print(f"##### {c} ({src})")
                print(out)


if __name__ == '__main__':
    main()
