"""Functions the target check removes from exact, per owning lane.

For every module, each object comes from the lane that owns its source file (COMMON.md Lanes), from that
lane's newest build of it (as bms-server-r2's latest_objs.txt picks them); integration 3's build fills the
gaps. fnmatch_named.py then runs twice on the staged set: with the default target check, and with
--no-check-targets. Functions exact only without the check are the drops; --check-literals is run too
and reported separately.

usage: python strict.py stage|run|report [module ...]      (default: all modules below)"""
import collections, json, os, re, shutil, subprocess, sys

import r3env  # noqa: F401  (round-2 cref with the deduplicating makefile parser)
import cref

HERE = os.path.dirname(os.path.abspath(__file__))
WT = '/Users/yashsingh/.t3/worktrees/source-engine'
SELF = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
WORK = '/Volumes/Expansion/mac-ports/blackmesa-work/symbols-r3/strict'
OUT = '/Volumes/Storage/sco/bms-survey/symbols-r3-scratch/strict'
BRIEFS = '/Volumes/Storage/sco/bms-survey/briefs'
LNX = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286'
MAPS = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286'
FN = os.path.join(HERE, '..', 'linux', 'fnmatch_named.py')
PY = sys.executable
INT3 = 'bms-int-3'

# module: retail binary, (projdir, makefile), name map (None: the retail .symtab), engine variant
MODULES = {
    'server_srv': ('bms/bin/server_srv.so', ('game/server', 'server_linux32_srv_bms.mak'), None),
    'engine_srv': ('bin/engine_srv.so', ('engine', 'engine_linux32_srv.mak'), None),
    'engine': ('bin/engine.so', ('engine', 'engine_linux32.mak'), 'engine.lnx.map.r3'),
    'client': ('bms/bin/client.so', ('game/client', 'client_linux32_bms.mak'), 'client.lnx.map.r3b'),
    'shaderapidx9': ('bin/shaderapidx9.so', ('materialsystem/shaderapidx9', 'shaderapidx9_linux32.mak'),
                     'shaderapidx9.lnx.map.r3b'),
    'GameUI': ('bin/GameUI.so', ('gameui', 'GameUI_linux32.mak'), 'GameUI.lnx.map.r3b'),
    'GameUI2': ('bin/GameUI2.so', ('gameui2', 'GameUI2_linux32.mak'), 'GameUI2.lnx.map.r3'),
    'ServerBrowser': ('bin/ServerBrowser.so', ('serverbrowser', 'ServerBrowser_linux32.mak'),
                      'ServerBrowser.lnx.map.r3'),
    'vgui2': ('bin/vgui2.so', ('vgui2/src', 'vgui_dll_linux32.mak'), 'vgui2.lnx.map.r3'),
    'vguimatsurface': ('bin/vguimatsurface.so', ('vguimatsurface', 'vguimatsurface_linux32.mak'),
                       'vguimatsurface.lnx.map.r3'),
    'inputsystem': ('bin/inputsystem.so', ('inputsystem', 'inputsystem_linux32.mak'), 'inputsystem.lnx.map.r3'),
}

# Ownership (COMMON.md Lanes), most specific first.
SERVER_LISTS = ['world', 'ai', 'npc1', 'npc2', 'weapons', 'weapons2', 'npc3', 'weapons3']   # later lists win
SERVER_LANE = {'world': 'bms-cb-world-r2', 'ai': 'bms-cb-ai-r3', 'npc1': 'bms-cb-npc1-r2', 'npc2': 'bms-cb-npc2-r2',
               'weapons': 'bms-cb-weapons-r3', 'weapons2': 'bms-cb-weapons2', 'npc3': 'bms-cb-npc3',
               'weapons3': 'bms-cb-weapons3'}
SERVER_MOVES = {
    'game/server/bms/npc_gonarcMortar.cpp': 'bms-cb-npc2-r2', 'game/server/bms/npc_human_assassin.cpp': 'bms-cb-npc2-r2',
    'game/server/bms/npc_gargantua.cpp': 'bms-cb-npc2-r2', 'game/server/bms/npc_alien_slave.cpp': 'bms-cb-ai-r3',
    'game/server/bms/npc_gonarch.cpp': 'bms-cb-weapons2',
}
for _f in ('bms_mp_statistics', 'env_xen_portal', 'bms_pickup_controller', 'misc_marionettist', 'env_tram_screen',
           'bms_tracerbullet'):
    SERVER_MOVES[f'game/server/bms/{_f}.cpp'] = 'bms-cb-weapons2'
CLIENT_LANE = {'hud': 'bms-ccl-hud', 'npc-weapons': 'bms-ccl-npc-weapons', 'shared': 'bms-ccl-shared',
               'world-a': 'bms-ccl-world-a-r2', 'world-b': 'bms-ccl-world-b'}
CLIENT_SHARED_WEAPONS = re.compile(r'game/shared/bms/(weapon_[^/]*|bms_weapon_base[^/]*|bms_weapon_parser|'
                                   r'bms_viewmodel)\.cpp$')
PREFIX = [
    ('engine/', 'bms-engine-r3'),
    ('materialsystem/stdshaders/gb', 'bms-render-gb'),
    ('materialsystem/', 'bms-render-r2'), ('togl/', 'bms-render-r2'),
    ('gameui/', 'bms-ui-r2'), ('gameui2/', 'bms-ui-r2'), ('vgui2/', 'bms-ui-r2'), ('vguimatsurface/', 'bms-ui-r2'),
    ('serverbrowser/', 'bms-ui-r2'), ('inputsystem/', 'bms-ui-r2'), ('blackmesaui/', 'bms-ui-r2'),
    ('game/client/', 'bms-client-r2'), ('game/server/', 'bms-server-r2'), ('game/shared/', 'bms-server-r2'),
    ('public/', 'bms-headers-r2'), ('common/', 'bms-headers-r2'),
]
for _d in ('tier0', 'tier1', 'tier2', 'tier3', 'mathlib', 'vstdlib', 'appframework', 'dmxloader', 'particles',
           'datacache', 'studiorender', 'soundemittersystem', 'scenefilecache', 'vphysics', 'ivp', 'dedicated',
           'utils/lzma', 'interfaces'):
    PREFIX.append((_d + '/', 'bms-tier-r3'))


def worktrees():
    out, path = {}, None
    for line in subprocess.run(['git', '-C', SELF, 'worktree', 'list', '--porcelain'], capture_output=True,
                               text=True).stdout.splitlines():
        if line.startswith('worktree '):
            path = line.split(' ', 1)[1]
        elif line.startswith('branch refs/heads/'):
            out[line[len('branch refs/heads/'):]] = path
    return out


def _list(path):
    for line in open(path):
        p = line.split('#', 1)[0].strip()
        if p:
            yield p


def owners():
    own = {}
    for tag in SERVER_LISTS:
        for p in _list(f'{BRIEFS}/crowbar-server-{tag}.txt'):
            own[('server', p)] = SERVER_LANE[tag]
    for p, lane in SERVER_MOVES.items():
        own[('server', p)] = lane
    for tag, lane in CLIENT_LANE.items():
        for line in open(f'{BRIEFS}/crowbar-client-{tag}.txt'):
            p = line.split('#', 1)[0].strip()
            if not p:
                continue
            m = line.split('[moved to bms-ccl-', 1)
            own[('client', p)] = CLIENT_LANE[m[1].split()[0].replace('-r2', '')] if len(m) == 2 else lane
    own[('client', 'game/client/hl2/hud_weaponselection.cpp')] = 'bms-ccl-npc-weapons'
    own[('client', 'game/client/bms/c_bms_player.cpp')] = 'bms-ccl-world-a-r2'
    own[('client', 'game/shared/bms/bm_playeranimstate.cpp')] = 'bms-ccl-world-a-r2'
    basemod = subprocess.run(['git', '-C', SELF, 'diff', '--name-only', '--diff-filter=A', 'bms-xengine',
                              'bms-gameui-basemod', '--', 'gameui/'], capture_output=True, text=True).stdout.split()
    for p in basemod:
        if p.endswith('.cpp'):
            own[('any', p)] = 'bms-gameui-basemod'
    return own


def owner(own, side, path):
    for key in ((side, path), ('any', path)):
        if key in own:
            return own[key]
    if side == 'client' and path.startswith('game/shared/bms/'):
        return 'bms-ccl-npc-weapons' if CLIENT_SHARED_WEAPONS.search(path) else 'bms-ccl-shared'
    if side == 'client' and path.startswith('game/shared/'):
        return 'bms-client-r2'
    for pre, lane in PREFIX:
        if path.startswith(pre):
            return lane
    return 'unowned'


def objects(root, projdir, mak):
    """[(object, source path from the tree root)] of one makefile."""
    text = open(os.path.join(root, projdir, mak), errors='replace').read()
    out = {}
    for o, src in re.findall(r'^\$\(OBJ_DIR\)/(\S+\.o) : \$\(abspath (\S+)\)', text, re.M):
        out.setdefault(o, os.path.normpath(os.path.join(projdir, src)))
    return list(out.items())


def valid(path):
    from elftools.elf.elffile import ELFFile
    try:
        size = os.path.getsize(path)
        with open(path, 'rb') as f:
            e = ELFFile(f)
            return all(s['sh_type'] == 'SHT_NOBITS' or s['sh_offset'] + s['sh_size'] <= size for s in e.iter_sections())
    except Exception:
        return False


SKIP_DIR = re.compile(r'^obj_(logs|.*(probe|dump|link))')


def objdirs(wt, projdir, mod):
    d = os.path.join(wt, projdir)
    if not os.path.isdir(d):
        return []
    out = []
    for n in os.listdir(d):
        p = os.path.join(d, n)
        if not n.startswith('obj_') or SKIP_DIR.match(n) or not os.path.isdir(p):
            continue
        if projdir == 'engine':                                   # engine.so and engine_srv share the projdir
            if os.path.exists(os.path.join(p, 'cl_main.o')) != (mod == 'engine'):
                continue
        if projdir == 'game/server' and n.endswith('_srv') is False and 'int3' in n:
            continue
        out.append(p)
    return out


def stage(mods):
    wts = worktrees()
    own = owners()
    int3 = wts[INT3]
    libidx = cref.lib_projects(int3)
    rows = []
    for mod in mods:
        retail, (projdir, mak), _ = MODULES[mod]
        root = int3 if os.path.exists(os.path.join(int3, projdir, mak)) else wts['bms-ui-r2']
        jobs = [(projdir, objects(root, projdir, mak))]
        for item in cref.parse(root, projdir, mak)['libs']:
            b = cref.ALIASES.get(os.path.basename(item), os.path.basename(item))
            if b in libidx:
                lp, lm = libidx[b]
                jobs.append((lp, objects(int3, lp, lm)))
        dst = os.path.join(WORK, mod)
        subprocess.run(['rm', '-rf', dst])
        side = 'server' if mod == 'server_srv' else 'client'
        n = collections.Counter()
        for pd, objs in jobs:
            os.makedirs(os.path.join(dst, pd), exist_ok=True)
            for o, src in objs:
                lane = owner(own, side, src)
                builder = owner({}, side, pd + '/x.cpp')          # the lane that builds the whole project
                pick = None
                for cand_lane in dict.fromkeys([l for l in (lane, builder) if l in wts] + [INT3]):
                    best = None
                    found = []
                    for d in objdirs(wts[cand_lane], pd, mod):
                        p = os.path.join(d, o)
                        if os.path.exists(p):
                            found.append((os.path.getmtime(p), p))
                    for _, p in sorted(found, reverse=True):     # lanes are compiling: copy, then check the copy
                        shutil.copy2(p, os.path.join(dst, pd, o))
                        if valid(os.path.join(dst, pd, o)):
                            best = p
                            break
                    if best:
                        pick = (cand_lane, best)
                        break
                if pick is None:
                    if os.path.exists(os.path.join(dst, pd, o)):
                        os.unlink(os.path.join(dst, pd, o))
                    rows.append((mod, pd, o, src, lane, '-', '-'))
                    n['missing'] += 1
                    continue
                rows.append((mod, pd, o, src, lane, pick[0], pick[1]))
                n['own lane' if pick[0] == lane else 'int-3' if pick[0] == INT3 else 'project builder'] += 1
        print(f'{mod}: ' + ', '.join(f'{k} {v}' for k, v in n.most_common()), flush=True)
    path = os.path.join(OUT, 'SOURCES.tsv')
    old = [l for l in open(path)] if os.path.exists(path) else []
    with open(path, 'w') as fp:
        fp.writelines(l for l in old if l.split('\t')[0] not in mods)
        for r in rows:
            fp.write('\t'.join(r) + '\n')


def run(mods):
    procs = []
    for mod in mods:
        retail, _, m = MODULES[mod]
        base = [PY, FN, '--quiet', '--no-search'] + (['--retail-map', f'{MAPS}/{m}'] if m else [])
        for tag, extra in (('on', []), ('off', ['--no-check-targets']), ('lit', ['--check-literals'])):
            out = os.path.join(OUT, f'{mod}-{tag}')
            cmd = base + extra + ['--json', out + '.json', f'{LNX}/{retail}', os.path.join(WORK, mod)]
            procs.append((out, subprocess.Popen(cmd, stdout=open(out + '.txt', 'w'), stderr=subprocess.STDOUT)))
            while sum(p.poll() is None for _, p in procs) >= 3:
                procs[[p.poll() is None for _, p in procs].index(True)][1].wait()
    for out, p in procs:
        p.wait()
        print(out, open(out + '.txt').readline().strip())


def report(mods):
    src = {}
    for line in open(os.path.join(OUT, 'SOURCES.tsv')):
        mod, pd, o, path, lane, got, objpath = line.rstrip('\n').split('\t')
        src[(mod, o)] = (path, lane, got)
    by_lane = collections.defaultdict(list)
    lit_lane = collections.Counter()
    summary = []
    for mod in mods:
        rows = {}
        for tag in ('on', 'off', 'lit'):
            rows[tag] = {(r['obj'], r['name']): r for r in json.load(open(os.path.join(OUT, f'{mod}-{tag}.json')))}
        ex = {t: {k for k, r in rows[t].items() if r['status'] == 'exact'} for t in rows}
        drops = sorted(ex['off'] - ex['on'])
        lit = sorted(ex['on'] - ex['lit'])
        assert not ex['on'] - ex['off'], f'{mod}: the check added exact functions'
        named = sum(1 for r in rows['on'].values() if r['status'] != 'unnamed')
        summary.append((mod, named, len(ex['off']), len(ex['on']), len(drops), len(lit)))
        for k in drops:
            r = rows['on'][k]
            path, lane, got = src.get((mod, k[0]), ('?', 'unowned', '?'))
            by_lane[lane].append((mod, path, r))
        for k in lit:
            lit_lane[src.get((mod, k[0]), ('?', 'unowned', '?'))[1]] += 1
    json.dump({l: [(m, p, r) for m, p, r in v] for l, v in by_lane.items()},
              open(os.path.join(OUT, 'drops.json'), 'w'), indent=1)
    return summary, by_lane, lit_lane


CXXFILT = '/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'
KIND = {'branch': 'call', 'gotoff': 'data', 'got': 'GOT slot', 'literal': 'literal'}


def demangle(names):
    names = sorted(set(names))
    out = subprocess.run([CXXFILT], input='\n'.join(names), capture_output=True, text=True).stdout.split('\n')
    return dict(zip(names, out))


def _lowrows(mods, src):
    """Drops seen only when map names below the high tier count (the -low runs): not counted, worth a look."""
    out = collections.defaultdict(list)
    for mod in mods:
        p = os.path.join(OUT, f'{mod}-low.json')
        if not os.path.exists(p):
            continue
        on = {(r['obj'], r['name']): r for r in json.load(open(os.path.join(OUT, f'{mod}-on.json')))}
        for r in json.load(open(p)):
            if r['cls'] == 'wrong_target' and on[(r['obj'], r['name'])]['status'] == 'exact':
                path, lane, _ = src.get((mod, r['obj']), ('?', 'unowned', '?'))
                out[lane].append((mod, path, r))
    return out


def write(mods, path):
    summary, by_lane, lit_lane = report(mods)
    src = {}
    for line in open(os.path.join(OUT, 'SOURCES.tsv')):
        mod, pd, o, p, lane, got, objpath = line.rstrip('\n').split('\t')
        src[(mod, o)] = (p, lane, got)
    low = _lowrows(mods, src)
    names = [r['name'] for v in list(by_lane.values()) + list(low.values()) for _, _, r in v]
    for v in list(by_lane.values()) + list(low.values()):
        for _, _, r in v:
            for t in r['targets']:
                for x in (t['ours'], t['retail']):
                    names += [y.split('+')[0].split('@')[0] for y in x.split(' = ')]
    dm = demangle(names)

    def d(x):
        return ' = '.join(dm.get(y.split('+')[0].split('@')[0], y.split('+')[0].split('@')[0])
                          + (('+' + y.split('+', 1)[1]) if '+' in y else '') + ('@' + y.split('@', 1)[1] if '@' in y else '')
                          for y in x.split(' = '))

    def rows(v):
        seen = collections.OrderedDict()
        for mod, p, r in v:
            k = (p, r['name'])
            seen.setdefault(k, [[], r])[0].append(mod)
        out = []
        for (p, name), (ms, r) in sorted(seen.items()):
            ts = '<br>'.join(f"{KIND[t['kind']]}: `{d(t['ours'])}` → `{d(t['retail'])}` ({t['basis']})"
                             for t in r['targets'][:4]) + ('<br>…' if len(r['targets']) > 4 else '')
            out.append(f"| {', '.join(sorted(set(ms)))} | `{p}` | `{dm.get(name, name)}` | {ts} |")
        return out

    L = ['# Functions the target check removes from exact', '',
         'Generated by `bms-symbols-r3:devtools/bytematch/bms/symbols-r3/strict.py` (`stage`, `run`, `write`). Each '
         "object is the owning lane's newest build of the file (the project's builder, then integration 3, fill gaps; "
         'per-object source in `symbols-r3-scratch/strict/SOURCES.tsv`), staged 2026-11-19 06:00-06:40. '
         'Retail: `server_srv`/`engine_srv` by their `.symtab`; stripped modules through the `.r3b` maps '
         '(`.r3` where no `.r3b` exists), with a map name counted only at the high tier (>= 0.9).', '',
         'Each row: what ours calls or reads (the wrong target) → what retail calls or reads there (the expected '
         'target), and the evidence for the retail name (`symtab`, `plt`, `got` = GOT slot relocation, `offset` = '
         'same symbol at another offset, `map:<confidence>`). The masked bytes of every function listed are '
         'identical to retail; only the target differs. Rows are per function, with the modules it appears in '
         '(static libraries are linked into several).', '',
         '## Summary', '',
         '| module | named | exact without the check | exact with the check | dropped | would also drop with `--check-literals` |',
         '|---|---|---|---|---|---|']
    for mod, named, off, on, n, lit in summary:
        L.append(f'| {mod} | {named} | {off} | {on} | {n} | {lit} |')
    L += ['', '| lane | functions dropped (distinct) | not counted: low-confidence map name | would also drop with `--check-literals` |',
          '|---|---|---|---|']
    lanes = sorted(set(by_lane) | set(low), key=lambda l: (-len(by_lane.get(l, [])), l))
    for lane in lanes:
        n = len({(p, r['name']) for _, p, r in by_lane.get(lane, [])})
        m = len({(p, r['name']) for _, p, r in low.get(lane, [])})
        L.append(f'| {lane} | {n} | {m} | {lit_lane.get(lane, 0)} |')
    L += ['', '## Notes', '',
          '- `symtab`, `plt`, `got` and `offset` rows are certain: retail names the target itself. `map:` rows in '
          'stripped modules rest on the map label of the target (high tier: 97% precision) and of the caller.',
          '- Rows that look like map label errors rather than source differences (symbols lane to check): '
          "`CMaterialProxyRenderColor`'s D1/D2 call `operator delete` in retail, so the map's D1/D2 there are "
          'really the deleting destructor; `CClientTools::GetClassname`/`GetModelName` each call what the map '
          'names the other one (likely a swapped pair); `vgui::ListViewItem::GetKBMap` '
          '(`FindOrAddPanelKeyBindingMap` vs `FindOrAddPanelMessageMap`); GameUI2 `CVTFTexture` D0 (GameUI2 is '
          'mapped from whole archives).',
          '- Server `__tcf_0` rows (props, triggers, baseviewmodel_shared): no retail atexit helper of any number '
          'matches with the right targets, so the file\'s set of statics with destructors differs from retail\'s.',
          '- Not in the list: BlackMesaUI (Qt project, no objects), and 4 TUs no lane has built (client '
          '`newpostprocess`, `newrenderer`; GameUI/GameUI2 `common/crypto.cpp`).']
    for lane in lanes:
        L += ['', f'## {lane}', '']
        if by_lane.get(lane):
            L += ['| module | file | function | wrong → expected target |', '|---|---|---|---|'] + rows(by_lane[lane])
        if low.get(lane):
            L += ['', 'Not counted (the retail name is a map name below 0.9, so check it before changing source):', '',
                  '| module | file | function | ours → retail (map) |', '|---|---|---|---|'] + rows(low[lane])
    open(path, 'w').write('\n'.join(L) + '\n')
    print(path)


if __name__ == '__main__':
    cmd, mods = sys.argv[1], sys.argv[2:] or list(MODULES)
    if cmd == 'stage':
        stage(mods)
    elif cmd == 'run':
        run(mods)
    elif cmd == 'write':
        write(list(MODULES), '/Volumes/Storage/sco/bms-survey/strict-target-misses.md')
    elif cmd == 'report':
        s, b, l = report(mods)
        for row in s:
            print('%-15s named %6d exact unchecked %6d checked %6d drops %4d literal-only %4d' % row)
        for lane, v in sorted(b.items(), key=lambda x: -len(x[1])):
            print(lane, len(v), 'literal-only:', l.get(lane, 0))
