#!/usr/bin/env python3
"""Per-TU match of the lane's objects against the retail functions the manifest assigns to each TU.

usage: tumatch.py [--list] [--json out] [--tu SUBSTR] [--objdir DIR]

The lane's TU list is briefs/crowbar-server-npc1.txt. A retail function counts as exact when an
object in OBJDIR defines the same symbol with relocation-masked bytes identical to retail
(fnmatch_named's rules). "own" is the TU's own .text, "tail" the COMDAT functions the manifest puts
after it (template/inline instances may also come from other TUs' objects, so every object is searched).
"""
import argparse, collections, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'linux'))
sys.path.insert(0, os.path.join(HERE, '..', 'server'))
from fnmatch_named import (load_retail, obj_functions, retail_bytes, masked_eq, classify,  # noqa: E402
                           strict_exact, target_misses, literal_misses)
import mf  # noqa: E402

TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
LIST = os.environ.get('TULIST', '/Volumes/Storage/sco/bms-survey/briefs/crowbar-server-npc1.txt')
# Moved to other lanes (COMMON.md Lanes) but still in the brief's list: the gonarch to bms-cb-weapons2
# (03:10), the alien slave to bms-cb-ai-r3 (03:36), the mortar, assassin and gargantua to bms-cb-npc2-r2 (03:40).
EXCLUDE = {'game/server/bms/' + f + '.cpp' for f in (
    'npc_gonarch', 'npc_alien_slave', 'npc_gonarcMortar', 'npc_human_assassin', 'npc_gargantua')}
# The manifest puts npc_grunt_snark_grenade.cpp's text after the mortar's (it credits the snark grenade TU with only
# its static initializer); bms-cb-npc2-r2 excludes these 16 functions (2,606 B) from npc_gonarcMortar.cpp.
REASSIGN = {'game/server/bms/npc_gonarcMortar.cpp': (
    ('CItem_SnarkGrenade', 'game/server/bms/npc_grunt_snark_grenade.cpp'),
    ('HazardousEnvironmentCombatUnit', 'game/server/bms/npc_hecu_marine.cpp'))}
# GCC's clone suffix numbers (.part.N, .isra.N, .constprop.N) are a per-TU counter, not part of the name.
CLONE = re.compile(r'\.(part|isra|constprop)\.\d+')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--list', action='store_true', help='print every function with its status')
    ap.add_argument('--misses', action='store_true', help='print only missing/differing functions')
    ap.add_argument('--json')
    ap.add_argument('--tu', default='')
    ap.add_argument('--objdir', default=os.path.join(TREE, 'game', 'server', 'obj_npc1'))
    ap.add_argument('--masked-only', action='store_true',
                    help='old metric: relocation-masked bytes only (no target/literal checks)')
    a = ap.parse_args()
    files = [l.strip() for l in open(LIST) if l.strip() and l.strip() not in EXCLUDE]
    R = load_retail(RETAIL, targets=not a.masked_only)
    ours = {}
    for fn in sorted(os.listdir(a.objdir)):
        if fn.endswith('.o'):
            for f in obj_functions(os.path.join(a.objdir, fn), refs=not a.masked_only):
                ours.setdefault(f['name'], []).append((fn, f))
                if CLONE.search(f['name']):
                    ours.setdefault(CLONE.sub(r'.\1', f['name']), []).append((fn, f))
    d = mf.load()
    bytu = {t['file']: t for t in d['tus']}
    for src, rules in REASSIGN.items():
        keep = []
        for f in bytu[src]['functions']:
            dst = next((tu for key, tu in rules if key in f['dem']), None)
            (bytu[dst]['functions'] if dst else keep).append(f)
        bytu[src]['functions'] = keep
    tot = collections.Counter()
    out = []
    for t in d['tus']:
        if t['file'] not in files or a.tu not in t['file']:
            continue
        c = collections.Counter()
        rows = []
        for f in t['functions']:
            ph = 'own' if f['phase'] == 'text' else 'tail'
            rb = retail_bytes(R, f['srv'], f['size'])
            st, cls = 'missing', ''
            masked_hit = False
            for objn, of in ours.get(f['name'], []) or ours.get(CLONE.sub(r'.\1', f['name']), []):
                if of['size'] == f['size'] and masked_eq(rb, of['code'], of['mask']):
                    masked_hit = True
                    if a.masked_only or strict_exact(R, of, f['srv'], rb):
                        st = 'exact'
                        cls = ''
                        break
                    st = 'diff'
                    tm, _ = target_misses(R, of, f['srv'], rb)
                    cls = 'wrong_target' if tm else 'wrong_literal'
                elif not masked_hit:
                    st = 'diff'
                    cls = ('sizediff_' if of['size'] != f['size'] else '') + classify(of['code'], rb) + f' ours={of["size"]}'
            c[ph + '_n'] += 1
            c[ph + '_b'] += f['size']
            if masked_hit:
                c['masked_x'] += 1
                c['masked_xb'] += f['size']
            if st == 'exact':
                c[ph + '_x'] += 1
                c[ph + '_xb'] += f['size']
            rows.append(dict(srv=hex(f['srv']), size=f['size'], phase=ph, status=st, cls=cls, name=f['dem']))
        tot.update(c)
        full = c['own_n'] == c['own_x'] and c['tail_n'] == c['tail_x']
        print(f"{t['file'][len('game/server/bms/'):]:32} own {c['own_x']:4}/{c['own_n']:<4} {c['own_xb']:7}/{c['own_b']:<7} "
              f"tail {c['tail_x']:4}/{c['tail_n']:<4} {c['tail_xb']:6}/{c['tail_b']:<6}{'  FULL' if full else ''}")
        if a.list or a.misses:
            for r in rows:
                if a.list or r['status'] != 'exact':
                    print(f"    {r['srv']} {r['size']:6} {r['phase']:4} {r['status']:7} {r['cls']:28} {r['name']}")
        out.append(dict(file=t['file'], counts=dict(c), rows=rows))
    n = tot['own_n'] + tot['tail_n']; x = tot['own_x'] + tot['tail_x']
    b = tot['own_b'] + tot['tail_b']; xb = tot['own_xb'] + tot['tail_xb']
    extra = '' if a.masked_only else f" | masked-only {tot['masked_x']}/{n} ({tot['masked_xb']}/{b} B)"
    print(f"TOTAL own {tot['own_x']}/{tot['own_n']} fns {tot['own_xb']}/{tot['own_b']} B | "
          f"all {x}/{n} fns ({100.0 * x / max(n, 1):.1f}%) {xb}/{b} B ({100.0 * xb / max(b, 1):.1f}%) | "
          f"full TUs {sum(1 for o in out if o['counts'].get('own_n',0)==o['counts'].get('own_x',0) and o['counts'].get('tail_n',0)==o['counts'].get('tail_x',0))}/{len(out)}{extra}")
    if a.json:
        json.dump(out, open(a.json, 'w'), indent=0)


if __name__ == '__main__':
    main()
