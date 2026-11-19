#!/usr/bin/env python3
"""Classify, name and split the client manifest written by manifest_client.py.

usage: postprocess.py <manifest dir> --tus <client_tus.json> [--groups-out DIR]

Rewrites classification of matched SDK files (sdk-unchanged candidate: >= 90% of our object's own
functions carry a map name and >= 95% of those are byte-exact; else sdk-modified), maps Crowbar
slots to their client_bms.vpc stubs, marks Crowbar files that are game/shared (compiled into
server too; owned by the bms-cb-* server lanes) and writes client_sources.vpc,
client_link_order.txt, SUMMARY.md and crowbar-client-<group>.txt lists.
"""
import collections, glob, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../../..'))
VPC = os.path.join(TREE, 'game/client/client_bms.vpc')
BRIEFS = '/Volumes/Storage/sco/bms-survey/briefs'

TOPICS = [
    ('hud', r'hud|vgui|panel|menu|ui_|_ui|screen|chat|scoreboard|achievement|credits|overlay|loading|'
            r'subtitle|caption|crosshair|radial|controller|steaminput|gameui|binding|options|tooltip'),
    ('weapons', r'weapon|viewmodel|grenade|tripmine|satchel|crossbow|tau|gluon|hivehand|snark|rpg|shotgun|'
                r'glock|mp5|357|crowbar|ammo|muzzle|bolt|tracer|laser'),
    ('npc', r'npc|monster|alien|xen_|headcrab|zombie|vortigaunt|grunt|scientist|guard|marine|ichthy|'
            r'gargantua|gonarch|nihilanth|houndeye|bullsquid|tentacle|barnacle|snark|leech|controller|ragdoll|gib'),
]


def topic(t):
    text = ' '.join([t.get('suggested_path') or '', t.get('stub') or '', ' '.join(t['sample'])] +
                    [' '.join(v) for v in t['items'].values()]).lower()
    for name, pat in TOPICS:
        if re.search(pat, text):
            return name
    return 'world'


def main():
    d = sys.argv[1]
    gout = sys.argv[sys.argv.index('--groups-out') + 1] if '--groups-out' in sys.argv else None
    path = os.path.join(d, 'client.manifest.json')
    lines = open(path).read().split('\n')
    tus = [json.loads(l.strip().rstrip(',')) for l in lines if l.startswith('  {')]
    meta = {}
    for l in lines:
        m = re.match(r' "(\w+)": (.*),$', l)
        if m and m.group(1) != 'tus':
            meta[m.group(1)] = json.loads(m.group(2))
    stubs = {}
    for l in open(VPC):
        m = re.search(r'"(bms[\\/]init_(\d{4})_[^"]+\.cpp)"', l)
        if m:
            stubs[int(m.group(2))] = 'game/client/' + m.group(1).replace('\\', '/')
    owner = {}
    for f in glob.glob(os.path.join(BRIEFS, 'crowbar-server-*.txt')):
        lane = os.path.basename(f)[len('crowbar-server-'):-4]
        for l in open(f):
            if l.strip():
                owner[l.strip()] = lane
    sys.path.insert(0, HERE)
    from manifest_client import obj_paths
    paths = obj_paths()
    tusj = json.load(open(sys.argv[sys.argv.index('--tus') + 1]))
    free = [t for t in tus if t['classification'] == 'crowbar-new' and not t.get('object')
            and t['link_index'] not in stubs]

    def norm(s):
        return re.sub(r'[^a-z0-9]', '', s.lower().replace('dt_', '').replace('c_', ''))
    stubbed = [t for t in tus if t['classification'] == 'crowbar-new' and not t.get('object')
               and t['link_index'] in stubs]

    def neighbours(t):
        i = tus.index(t)
        p = next((u['path'] for u in reversed(tus[:i]) if u.get('path')), None)
        n = next((u['path'] for u in tus[i + 1:] if u.get('path')), None)
        return p, n
    placed = {t.get('object') for t in tus}
    for o in tusj['unplaced_objects']:
        if o['obj'].startswith('init_') or not o.get('has_init') or o['obj'] in placed:
            continue
        pick, why = None, None
        if not o.get('text'):
            op = paths.get(o['obj'], '')
            cands = []
            for t in free:
                p, n = neighbours(t)
                if p and n and os.path.dirname(p) == os.path.dirname(op) == os.path.dirname(n) and \
                        os.path.basename(p).upper() < os.path.basename(op).upper() < os.path.basename(n).upper():
                    cands.append(t)
            if len(cands) == 1:
                pick, why = cands[0], 'VPC order between its neighbours'
        if not pick and o.get('text'):
            lo, hi = (int(x, 16) for x in o['text'])
            ov = []
            for t in free + stubbed:
                fa = [int(f[0], 16) for f in t['functions']]
                n = sum(1 for x in fa if lo <= x <= hi)
                need = 0.8 if (t.get('suggested_score') or 0) >= 2 else 0.5
                if n and n >= need * len(fa):
                    ov.append((n, t))
            if ov:
                pick, why = max(ov, key=lambda x: x[0])[1], 'object .text range overlaps'
        if not pick:
            key = norm(os.path.splitext(o['obj'])[0])
            for t in free:
                hay = norm(' '.join(t['sample'] + sum(t['items'].values(), [])))
                if len(key) >= 6 and key in hay:
                    pick, why = t, 'object name in slot items'
                    break
        if pick:
            (free if pick in free else stubbed).remove(pick)
            pick['object'] = o['obj']
            pick['path'] = paths.get(o['obj'], o['obj'])
            pick['classification'] = 'sdk-modified'
            pick['placed_by'] = why
            for k in ('suggested_path', 'suggested_why', 'suggested_score'):
                pick.pop(k, None)
    totals = collections.defaultdict(collections.Counter)
    for t in tus:
        if t.get('object') and 'match' in t and t['classification'] in ('sdk-unchanged', 'sdk-modified'):
            m = t['match']
            if m['own'] and m['named'] / m['own'] >= 0.9 and m['named'] and m['exact'] / m['named'] >= 0.95:
                t['classification'] = 'sdk-unchanged'
            else:
                t['classification'] = 'sdk-modified'
        if t['classification'] == 'crowbar-new' and not t.get('object') and t['link_index'] not in stubs \
                and t['n_functions'] <= 1 and not t['items']:
            t['classification'] = 'init-only'
        if t['classification'] == 'crowbar-new':
            t['stub'] = stubs.get(t['link_index'])
            p, n = neighbours(t)
            dp, dn = (os.path.dirname(x) if x else None for x in (p, n))
            t['dir_basis'] = f'between {p} and {n}'
            sp = t.get('suggested_path') or ''
            if sp.startswith('game/shared/') or (dp and dn and dp.startswith('game/shared') and dn.startswith('game/shared')):
                t['shared'] = True
                t['server_lane'] = owner.get(sp)
            elif dp == dn and dp and not sp:
                t['suggested_dir'] = dp
            t['topic'] = topic(t)
        totals[t['classification']].update(files=1, functions=t['n_functions'], bytes=t['bytes'])
    meta['totals'] = {k: dict(v) for k, v in totals.items()}
    with open(path, 'w') as fp:
        fp.write('{\n')
        for k, v in meta.items():
            fp.write(f' {json.dumps(k)}: {json.dumps(v)},\n')
        fp.write(' "tus": [\n' + ',\n'.join('  ' + json.dumps(t) for t in tus) + '\n ]\n}\n')

    def label(t):
        return t.get('path') or t.get('suggested_path') or t.get('stub') or f'?/init_{t["link_index"]:04d}.cpp'
    with open(os.path.join(d, 'client_sources.vpc'), 'w') as fp:
        fp.write('// client.so TUs in link order (.init_array index); "// ?" = path not known from the binary\n')
        for t in tus:
            if t['classification'] == 'library-member':
                continue
            note = ''
            if t['classification'] == 'crowbar-new':
                note = f'  // ? {t.get("suggested_why") or "no server counterpart"}; stub {t.get("stub")}'
            fp.write(f'\t$File\t"{label(t)}"{note}\n')
    with open(os.path.join(d, 'client_link_order.txt'), 'w') as fp:
        for t in tus:
            fp.write(f'{t["link_index"]:4d} {t["classification"]:15s} {t["n_functions"]:5d} {t["bytes"]:8d} {label(t)}\n')
    cb = [t for t in tus if t['classification'] == 'crowbar-new']
    client_side = [t for t in cb if not t.get('shared')]
    shared = [t for t in cb if t.get('shared')]
    by = collections.defaultdict(list)
    for t in client_side:
        by[t['topic']].append(t)
    by['npc-weapons'] = by.pop('npc', []) + by.pop('weapons', [])
    world = sorted(by.pop('world', []), key=lambda t: t['link_index'])
    half, acc = sum(t['bytes'] for t in world) / 2, 0
    for t in world:
        by['world-a' if acc < half else 'world-b'].append(t)
        acc += t['bytes']
    groups = {k: sorted(v, key=lambda t: t['link_index']) for k, v in by.items() if v}
    gb = {k: sum(t['bytes'] for t in v) for k, v in groups.items()}
    with open(os.path.join(d, 'SUMMARY.md'), 'w') as fp:
        fp.write('# client.so source manifest (build 26713286)\n\n| class | files | functions | bytes |\n|---|---:|---:|---:|\n')
        for k, v in sorted(totals.items(), key=lambda kv: -kv[1]['bytes']):
            fp.write(f'| {k} | {v["files"]} | {v["functions"]} | {v["bytes"]} |\n')
        fp.write(f'\nCrowbar-new: {len(client_side)} client-side TUs, {len(shared)} game/shared TUs '
                 f'(compiled into the server too; owner = bms-cb-* server lane list).\n\n'
                 '| group | files | functions | bytes |\n|---|---:|---:|---:|\n')
        for k, v in sorted(groups.items()):
            fp.write(f'| {k} | {len(v)} | {sum(t["n_functions"] for t in v)} | {gb[k]} |\n')
        fp.write('\n## game/shared Crowbar TUs and their server lane\n\n')
        for t in shared:
            fp.write(f'- {t["link_index"]}: {t.get("suggested_path") or t.get("stub") or t["dir_basis"]} ({t.get("server_lane") or "no server list"}), '
                     f'{t["n_functions"]} fns, {t["bytes"]} B\n')
    if gout:
        for k, v in groups.items():
            with open(os.path.join(gout, f'crowbar-client-{k}.txt'), 'w') as fp:
                for t in v:
                    name = t.get('suggested_path') or t.get('stub') or f'game/client/bms/init_{t["link_index"]:04d}.cpp'
                    fp.write(f'{name}\t# link {t["link_index"]}, stub {t.get("stub")}, {t["n_functions"]} fns, '
                             f'{t["bytes"]} B; {", ".join(t["sample"][:2]) or ", ".join(sum(t["items"].values(), [])[:2])}\n')
    print({k: dict(v) for k, v in totals.items()})
    print('groups', {k: (len(v), gb[k]) for k, v in groups.items()}, 'shared', len(shared), sum(t['bytes'] for t in shared))


if __name__ == '__main__':
    main()
