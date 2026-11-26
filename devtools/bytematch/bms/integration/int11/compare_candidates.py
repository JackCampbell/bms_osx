#!/usr/bin/env python3
"""Compare two behavior/candidates.py lists function by function.
usage: compare_candidates.py <old.md> <new.md>
Key = (lane, module, mangled name, retail address, tier C or not). Prints cleared, new and changed rows."""
import re, sys, collections

ROW = re.compile(r'^- \[(\w)\] `(.*)` — (\S+) \((\S+), `(.*)` retail (\S+), (\S+); (.*)\)$')


def load(p):
    out, lane, last = collections.OrderedDict(), None, None
    for line in open(p):
        line = line.rstrip('\n')
        if line.startswith('# lane '):
            lane = line.split()[2]
            continue
        m = ROW.match(line)
        if m:
            tier, dem, src, mod, mangled, retail, cls, why = m.groups()
            key = (lane, mod, mangled, retail, tier == 'C')
            while key in out:
                key = key + ('dup',)
            last = out[key] = dict(tier=tier, dem=dem, src=src, why=why, cls=cls, ours='', retail='')
        elif line.startswith('    - ours only: ') and last:
            last['ours'] = line[17:]
        elif line.startswith('    - retail only: ') and last:
            last['retail'] = line[19:]
    return out


o, n = load(sys.argv[1]), load(sys.argv[2])
cleared = [k for k in o if k not in n]
new = [k for k in n if k not in o]
kept = [k for k in o if k in n]
changed = [k for k in kept if (o[k]['tier'], o[k]['ours'], o[k]['retail']) != (n[k]['tier'], n[k]['ours'], n[k]['retail'])]
print('old %d, new %d: cleared %d, remaining %d (signals changed %d), newly listed %d' % (
    len(o), len(n), len(cleared), len(kept), len(changed), len(new)))
for lane in ('client-libs', 'crowbar-game', 'valve-game'):
    c = lambda s: sum(1 for k in s if k[0] == lane)
    print('| %s | %d | %d | %d | %d | %d |' % (lane, c(o), c(cleared), c(kept), c(new), c(n)))
for title, keys, d in (('CLEARED', cleared, o), ('NEW', new, n)):
    print('\n## %s' % title)
    for k in keys:
        r = d[k]
        print('- %s [%s] %s `%s` retail %s (%s)' % (k[0], r['tier'], k[1], r['dem'][:110], k[3], r['why']))
        if title == 'NEW' and (r['ours'] or r['retail']):
            print('    ours only: %s\n    retail only: %s' % (r['ours'][:600], r['retail'][:600]))
print('\n## CHANGED SIGNALS')
for k in changed:
    print('- %s %s `%s` retail %s: [%s] -> [%s]' % (k[0], k[1], n[k]['dem'][:110], k[3], o[k]['tier'], n[k]['tier']))
    print('    old ours: %s\n    new ours: %s\n    old retail: %s\n    new retail: %s' % (
        o[k]['ours'][:400], n[k]['ours'][:400], o[k]['retail'][:400], n[k]['retail'][:400]))
