#!/usr/bin/env python3
"""Join -gl_trace_draw_states records with the libmtlspy pipeline builds that finished before each one's
GL_DRAW_STATE_DONE (ToGL waits for the driver after a new combination).

usage: draw_states.py <stdout.log> [--json OUT] [--cold MS]
Per combination: phase, pair, state, sampler/clip extra, builds (game threads only), cold builds (>= --cold ms).
Summary: which state fields differ between a pair's combination that built a cold pipeline and the closest
earlier combination of the same pair (the fields the Metal pipeline key depends on).
"""
import argparse, collections, json, re
from pathlib import Path

FIELDS = ['mode', 'c0', 'c1', 'c2', 'c3', 'depthfmt', 'samples', 'vmask', 'cmask', 'bsrc', 'bdst', 'beq',
          'depthfunc', 'depthwrite', 'stencil', 'alpha', 'srgb', 'cull'] + ['a%d' % i for i in range(16)] + \
         ['l%d' % i for i in range(16)]
wall = re.compile(r'^\s*(\d+\.\d+)\s+(.*)')
ds = re.compile(r'GL_DRAW_STATE t=(\S+) n=(\d+) preloaded=(\d) (\S+) (\d+) (\d+) (\S+) (\d+) (\d+) \| ([0-9a-f ]+) \| (.*)')
done = re.compile(r'GL_DRAW_STATE_DONE t=(\S+) ms=(\S+)')
rps = re.compile(r'MTLSPY rps t=(\S+) ms=(\S+) tid=\d+ thread=(\S+) (?:ok|hit)=\d+ (?:opts=\S+ |plain )?vs=(\S+) fs=(\S+) (.*)')


def parse(log, cold):
    rows = [(float(m[1]), m[2]) for l in Path(log).read_text(errors='replace').splitlines() if (m := wall.match(l))]
    marks = {}
    for t, e in rows:
        for k in ('R9_MENU_BEGIN', 'R9_MAP_REQUEST', 'R9_WALK_START', 'R9_WALK_END'):
            if k in e and not e.lstrip().startswith('alias') and k not in marks:
                marks[k] = t

    def phase(t):
        if 'R9_WALK_START' in marks and marks['R9_WALK_START'] <= t <= marks.get('R9_WALK_END', 1e9): return 'walk'
        if 'R9_MAP_REQUEST' in marks and t >= marks['R9_MAP_REQUEST']: return 'map'
        if 'R9_MENU_BEGIN' in marks and t >= marks['R9_MENU_BEGIN']: return 'menu'
        return 'startup'
    combos, current, outside = [], None, collections.Counter()
    for t, e in rows:
        if (m := ds.search(e)):
            state = m[10].split()
            current = dict(t=t, phase=phase(t), preloaded=int(m[3]), pair=(m[4], int(m[5]), int(m[6]), m[7], int(m[8]), int(m[9])),
                           state=' '.join(state), fields=dict(zip(FIELDS, state)), extra=m[11].strip(), builds=[])
            combos.append(current)
        elif done.search(e):
            current = None
        elif (m := rps.search(e)) and 'preload' not in m[3]:
            b = dict(ms=float(m[2]), vs=m[4], fs=m[5], desc=re.sub(r' archives=\d+', '', m[6]))
            if current is not None:
                current['builds'].append(b)
            elif float(m[2]) >= cold:
                outside[phase(t)] += 1
    return combos, outside


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('log')
    ap.add_argument('--json', type=Path)
    ap.add_argument('--cold', type=float, default=5.0)
    a = ap.parse_args()
    combos, outside = parse(a.log, a.cold)
    per_phase = collections.defaultdict(collections.Counter)
    diff = collections.Counter()
    nodiff = collections.Counter()
    seen = collections.defaultdict(list)
    for c in combos:
        cb = [b for b in c['builds'] if b['ms'] >= a.cold]
        c['cold'] = len(cb)
        c['cold_ms'] = round(sum(b['ms'] for b in cb), 3)
        p = per_phase[c['phase']]
        p['combos'] += 1
        p['with_cold'] += bool(cb)
        p['cold_builds'] += len(cb)
        p['cold_ms'] += c['cold_ms']
        p['first_of_pair'] += not seen[c['pair']]
        p['cold_first_of_pair'] += bool(cb) and not seen[c['pair']]
        p['preloaded_pair_cold'] += bool(cb) and c['preloaded']
        if seen[c['pair']]:
            other = min(seen[c['pair']], key=lambda o: sum(o['fields'].get(k) != v for k, v in c['fields'].items())
                        + (o['extra'] != c['extra']))
            d = tuple(k for k in FIELDS if c['fields'].get(k) != other['fields'].get(k))
            d += ('extra',) if c['extra'] != other['extra'] else ()
            (diff if cb else nodiff)[d] += 1
        seen[c['pair']].append(c)
    print('phases:', {k: dict(v) for k, v in per_phase.items()})
    print('cold builds outside any traced combination (worker excluded):', dict(outside))
    print('field differences from the closest earlier combination of the same pair, combos WITH a cold build:')
    for d, n in diff.most_common(25):
        print('  %4d %s' % (n, d))
    print('... and WITHOUT a cold build:')
    for d, n in nodiff.most_common(25):
        print('  %4d %s' % (n, d))
    if a.json:
        a.json.write_text(json.dumps(combos, indent=0))


main()
