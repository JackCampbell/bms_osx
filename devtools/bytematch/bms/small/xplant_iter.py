#!/usr/bin/env python3
"""Apply a function-transplant plan (lines: <our file> <Qualified::name>...) from a reference
tree, build the phys group, and drop functions whose transplanted bodies fail to compile, until
everything builds. Leaves the surviving transplants applied and prints the final plan.

usage: xplant_iter.py <plan.txt> <ref_root> <variant>
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
sys.path.insert(0, HERE)
import fnxplant  # noqa: E402


def load(plan):
    out = {}
    for l in open(plan):
        p = l.split()
        if len(p) > 1:
            out[p[0]] = set(p[1:])
    return out


def apply(plan, ref):
    for f, names in plan.items():
        subprocess.run(['git', 'checkout', '--', f], cwd=ROOT, check=True)
        if names:
            subprocess.run([sys.executable, os.path.join(HERE, 'fnxplant.py'), 'apply', f,
                            os.path.join(ref, f[len('ivp/'):])] + sorted(names), cwd=ROOT, check=True)


def errors():
    errs = {}
    logdir = os.path.join(ROOT, 'obj_logs')
    for lf in os.listdir(logdir):
        if not lf.startswith('build_ivp') or not lf.endswith('_%s.log' % VAR):
            continue
        for l in open(os.path.join(logdir, lf), errors='replace'):
            m = re.match(r'/workspace/src/(ivp/[^:]*?):(\d+):\d+: error', l)
            if m:
                f = os.path.normpath(m.group(1))
                errs.setdefault(f, set()).add(int(m.group(2)))
    return errs


def main():
    global VAR
    plan_path, ref, VAR = sys.argv[1:4]
    plan = load(plan_path)
    for it in range(8):
        apply(plan, ref)
        subprocess.run(['bash', os.path.join(HERE, 'build.sh'), VAR, 'phys'], cwd=ROOT,
                       env=dict(os.environ, JOBS=os.environ.get('JOBS', '3')))
        errs = errors()
        bad = {f: ls for f, ls in errs.items() if f in plan}
        other = {f: ls for f, ls in errs.items() if f not in plan}
        print('iteration', it, 'errors in', sorted(bad), 'other', sorted(other), flush=True)
        if not bad:
            break
        for f, lines in bad.items():
            src = open(os.path.join(ROOT, f), encoding='latin-1').read()
            lpos = [0]
            for l in src.split('\n'):
                lpos.append(lpos[-1] + len(l) + 1)
            drop = set()
            for n, s, e in fnxplant.defs(src):
                if n in plan[f] and any(s <= lpos[ln - 1] < e for ln in lines):
                    drop.add(n)
            if not drop:
                drop = set(plan[f])  # error outside the transplanted bodies: give up on the file
            plan[f] -= drop
            print('  drop', f, sorted(drop), flush=True)
    with open(plan_path + '.final', 'w') as fh:
        for f, names in sorted(plan.items()):
            if names:
                fh.write(f + ' ' + ' '.join(sorted(names)) + '\n')
    print(open(plan_path + '.final').read())


if __name__ == '__main__':
    main()
