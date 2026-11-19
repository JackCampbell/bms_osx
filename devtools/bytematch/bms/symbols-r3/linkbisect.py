"""Find the inputs that make a compiled-reference link fail (e.g. ld 2.22's elflink.c assertion under
--emit-relocs): bisect the object list of $WORK/cref/<var>/link_<mod>.sh, archives kept.

usage: python linkbisect.py <module>   prints the culprit objects"""
import os, re, subprocess, sys
import r3env
import cref

mod = sys.argv[1]
lines = open(os.path.join(cref.ROOT, f'link_{mod}.sh')).read().splitlines()
cd = next(l for l in lines if l.startswith('cd '))
link = lines[-1]
head, _, tail = link.partition(' -static-libgcc ')
objs, _, archives = tail.partition(' -Wl,--start-group ')
objs = objs.split()
archives = ' -Wl,--start-group ' + archives if archives else ''


def ok(sub, tag):
    sh = os.path.join(cref.ROOT, f'bisect_{mod}.sh')
    out = f'/work/bisect_{mod}.so'
    open(sh, 'w').write(f'set -e\n{cd}\ng++-4.8 -m32 -shared -o {out} -Wl,--emit-relocs -static-libgcc '
                        f'{" ".join(sub)}{archives}\n')
    r = subprocess.run(['docker', 'run', '--rm', '--name', f'bms-sym3-bisect-{os.getpid()}', '--platform', 'linux/amd64',
                        '-v', f'{cref.ROOT}:/work', os.environ['IMAGE'], 'bash', f'/work/bisect_{mod}.sh'],
                       capture_output=True, text=True)
    good = 'assertion fail' not in r.stderr
    print(f'{tag}: {len(sub)} objects -> {"ok" if good else "assertion"}', flush=True)
    return good


def find(cands, keep, depth=0):
    """Minimal culprits among cands, the rest of keep always linked."""
    if len(cands) == 1:
        return cands
    h = len(cands) // 2
    a, b = cands[:h], cands[h:]
    out = []
    if not ok(keep + a, f'{"  " * depth}first half'):
        out += find(a, keep, depth + 1)
    if not ok(keep + b, f'{"  " * depth}second half'):
        out += find(b, keep, depth + 1)
    return out


if ok([], 'archives only') is False:
    print('archives alone fail')
else:
    print('culprits:', find(objs, []))
try:
    os.remove(os.path.join(cref.ROOT, f'bisect_{mod}.so'))
except OSError:
    pass
