"""Functions the target and literal checks remove from exact, per owning lane.

For every module, each object comes from the lane that owns its source file (COMMON.md Lanes), from that
lane's newest build of it (as bms-server-r2's latest_objs.txt picks them); integration 3's build fills the
gaps. Static libraries come from builds of the module's own configuration (`obj_*_srv` for the _srv
modules, never for the others). fnmatch_named.py then runs on the staged set with no checks (off), the
target check only (tgt), both (on, the default metric) and, for mapped modules, the target check with
every map tier (low). Target drops are off - tgt, literal drops tgt - on. mapcheck then looks for each
drop in a mapped module at other retail addresses: where our function passes every check somewhere else,
the map label is the suspect, not the source.

usage: python strict.py stage|run|mapcheck|report|write [module ...]      (default: all modules below)
       python strict.py verify <module> ADDR[=NAME] ... [--map=FILE] [--obj=PATH]   (check map corrections)"""
import collections, json, os, re, shutil, subprocess, sys

import r3env  # noqa: F401  (round-2 cref with the deduplicating makefile parser)
import cref

HERE = os.path.dirname(os.path.abspath(__file__))
WT = '/Users/yashsingh/.t3/worktrees/source-engine'
SELF = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
WORK = os.environ.get('STRICT_WORK', '/Volumes/Expansion/mac-ports/blackmesa-work/symbols-r3/strict')
OUT = os.environ.get('STRICT_OUT', '/Volumes/Storage/sco/bms-survey/symbols-r3-scratch/strict')
BRIEFS = '/Volumes/Storage/sco/bms-survey/briefs'
LNX = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286'
MAPS = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286'
FN = os.path.join(HERE, '..', 'linux', 'fnmatch_named.py')
PY = sys.executable
INT3 = 'bms-int-3'
# Integration 3's objects and makefiles (638ad20a), copied before integration 4 reused its worktree.
INT3_TREE = '/Volumes/Expansion/mac-ports/blackmesa-work/symbols-r3/int3snap/tree'
# Integration 3's last merge of every lane head (catch-up round 2): an owner-lane object older than this
# carries source integration 3 already has, so integration 3's build of the file is preferred.
INT3_MERGED = int(os.environ.get('STRICT_MERGED', 1795062600))     # 2026-11-18 22:30 local
# Integration 4's client makefile (bms-int-4 1d5bde5e, 09:29): generated from the merged client_bms.vpc, so it lists
# every lane's real files where integration 3's still has init_NNNN placeholders.
CLIENT_MAK_ROOT = os.environ.get('STRICT_CLIENT_MAK', '/Volumes/Expansion/mac-ports/blackmesa-work/symbols-r3/int4mak')
# Newer integration snapshots (STRICT_INT_TREES, newest first) stand in for integration 3: their objects compete with
# integration 3's by mtime, and their makefiles are used where they have one.
INT_TREES = os.environ.get('STRICT_INT_TREES', '').split() + [INT3_TREE]


def mak_root(projdir, mak):
    return next(t for t in INT_TREES + [INT3_TREE] if t == INT3_TREE or os.path.exists(os.path.join(t, projdir, mak)))
MAP_TAGS = [t for t in os.environ.get('STRICT_MAPS', 'r3d r3c r3b r3').split()]

# module: retail binary, (projdir, makefile), name map (None: the retail .symtab), engine variant
MODULES = {
    'server_srv': ('bms/bin/server_srv.so', ('game/server', 'server_linux32_srv_bms.mak'), None),
    'engine_srv': ('bin/engine_srv.so', ('engine', 'engine_linux32_srv.mak'), None),
    'engine': ('bin/engine.so', ('engine', 'engine_linux32.mak'), 'engine.lnx.map.r3b'),
    'client': ('bms/bin/client.so', ('game/client', 'client_linux32_bms.mak'), 'client.lnx.map.r3b'),
    'shaderapidx9': ('bin/shaderapidx9.so', ('materialsystem/shaderapidx9', 'shaderapidx9_linux32.mak'),
                     'shaderapidx9.lnx.map.r3b'),
    'GameUI': ('bin/GameUI.so', ('gameui', 'GameUI_linux32.mak'), 'GameUI.lnx.map.r3b'),
    'GameUI2': ('bin/GameUI2.so', ('gameui2', 'GameUI2_linux32.mak'), 'GameUI2.lnx.map.r3b'),
    'ServerBrowser': ('bin/ServerBrowser.so', ('serverbrowser', 'ServerBrowser_linux32.mak'),
                      'ServerBrowser.lnx.map.r3b'),
    'vgui2': ('bin/vgui2.so', ('vgui2/src', 'vgui_dll_linux32.mak'), 'vgui2.lnx.map.r3b'),
    'vguimatsurface': ('bin/vguimatsurface.so', ('vguimatsurface', 'vguimatsurface_linux32.mak'),
                       'vguimatsurface.lnx.map.r3'),
    'inputsystem': ('bin/inputsystem.so', ('inputsystem', 'inputsystem_linux32.mak'), 'inputsystem.lnx.map.r3b'),
}
for _m, (_r, _p, _map) in list(MODULES.items()):
    if _map:
        _base = _map.rsplit('.', 1)[0]
        MODULES[_m] = (_r, _p, next((f'{_base}.{t}' for t in MAP_TAGS if os.path.exists(f'{MAPS}/{_base}.{t}')), _map))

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
    out[INT3] = INT3_TREE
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
    for f in ('hud_chat', 'hl2_clientmode', 'hud_itempickup'):          # TUs 517, 200, 302 (lane-ccl-npc-weapons.md)
        own[('client', f'game/client/bms/{f}.cpp')] = 'bms-ccl-npc-weapons'
    own[('client', 'game/client/bms/c_bms_player.cpp')] = 'bms-ccl-world-a-r2'
    own[('client', 'game/shared/bms/bm_playeranimstate.cpp')] = 'bms-ccl-world-a-r2'
    own[('client', 'game/client/bms/tentacle_spine_solver.cpp')] = 'bms-ccl-shared'      # TU 71 (f5ad602c)
    own[('client', 'game/client/bms/bms_proxyuimessage.cpp')] = 'bms-ccl-hud'           # 66df5c35
    own[('client', 'game/shared/func_movelinear_shared.cpp')] = 'bms-ccl-world-b'       # int4 6598d8c3
    basemod = subprocess.run(['git', '-C', SELF, 'diff', '--name-only', '--diff-filter=A', 'bms-xengine',
                              'bms-gameui-basemod', '--', 'gameui/'], capture_output=True, text=True).stdout.split()
    for p in basemod:
        if p.endswith('.cpp'):
            own[('any', p)] = 'bms-gameui-basemod'
    return own


def owner(own, side, path):
    if side == 'client' and CLIENT_SHARED_WEAPONS.search(path):          # from 23:07, over the brief lists
        return 'bms-ccl-npc-weapons'
    for key in ((side, path), ('any', path)):
        if key in own:
            return own[key]
    if side == 'client' and path.startswith('game/shared/bms/'):
        return 'bms-ccl-shared'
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


def vpc_files(text, projdir):
    out = set()
    for f in re.findall(r'\$File\s+"([^"]+\.cpp)"', text):
        f = f.replace('\\', '/')
        out.add(f[len('$SRCDIR/'):] if f.startswith('$SRCDIR/') else os.path.normpath(os.path.join(projdir, f)))
    return out


def client_objects(root, projdir, mak):
    """The client's objects: integration 3's makefile with the newest client lane's client_bms.vpc file list
    applied (lanes replace the makefile's init_NNNN placeholder TUs with the real files)."""
    objs = objects(root, projdir, mak)
    lanes = list(CLIENT_LANE.values()) + ['bms-client-r2']
    when = {b: subprocess.run(['git', '-C', SELF, 'log', '-1', '--format=%ct', b, '--', f'{projdir}/client_bms.vpc'],
                              capture_output=True, text=True).stdout.strip() for b in lanes}
    lane = max((b for b in lanes if when[b]), key=lambda b: int(when[b]))
    text = subprocess.run(['git', '-C', SELF, 'show', f'{lane}:{projdir}/client_bms.vpc'], capture_output=True,
                          text=True).stdout
    base = vpc_files(open(os.path.join(root, projdir, 'client_bms.vpc')).read(), projdir)
    files = vpc_files(text, projdir)
    keep = [(o, s) for o, s in objs if s not in base - files]
    removed, names = len(objs) - len(keep), {o for o, _ in keep}
    for f in sorted(files - base):
        o = os.path.splitext(os.path.basename(f))[0] + '.o'
        if o not in names:
            keep.append((o, f))
            names.add(o)
    print(f'client: {lane} client_bms.vpc: -{removed} +{len(keep) - len(objs) + removed} objects', flush=True)
    return keep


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


def srv_lib_projects(root):
    """archive basename -> (projdir, makefile) for every _srv-config static library makefile."""
    out = {}
    for dp, dn, fn in os.walk(root):
        dn[:] = [d for d in dn if not d.startswith(('obj_', '.git')) and d not in ('lib', 'thirdparty', 'external')]
        for f in fn:
            if f.endswith('_linux32_srv.mak'):
                text = open(os.path.join(dp, f), errors='replace').read(4096)
                if cref._var(text, 'CONFTYPE') == 'lib':
                    out.setdefault(os.path.basename(cref._var(text, 'OUTPUTFILE')), (os.path.relpath(dp, root), f))
    return out


def objdirs(wt, projdir, mod, lib=False):
    d = os.path.join(wt, projdir)
    if not os.path.isdir(d):
        return []
    out = []
    for n in os.listdir(d):
        p = os.path.join(d, n)
        if not n.startswith('obj_') or SKIP_DIR.match(n) or not os.path.isdir(p):
            continue
        if lib and n.endswith('_srv') != mod.endswith('_srv'):     # library built in the other configuration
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
    libidx = {False: cref.lib_projects(int3), True: srv_lib_projects(int3)}
    rows = []
    for mod in mods:
        retail, (projdir, mak), _ = MODULES[mod]
        root = int3 if os.path.exists(os.path.join(int3, projdir, mak)) else wts['bms-ui-r2']
        if mod == 'client' and os.path.exists(os.path.join(CLIENT_MAK_ROOT, projdir, mak)):
            root = CLIENT_MAK_ROOT
            jobs = [(projdir, objects(root, projdir, mak))]
        else:
            jobs = [(projdir, client_objects(root, projdir, mak) if mod == 'client' else objects(root, projdir, mak))]
        for item in cref.parse(root, projdir, mak)['libs']:
            b = cref.ALIASES.get(os.path.basename(item), os.path.basename(item))
            if b in libidx[mod.endswith('_srv')]:
                lp, lm = libidx[mod.endswith('_srv')][b]
                jobs.append((lp, objects(mak_root(lp, lm), lp, lm)))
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
                lanes = [l for l in (lane, builder) if l in wts and l != INT3]
                order = [(l, True) for l in lanes] + [(INT3, False)] + [(l, False) for l in lanes]
                for cand_lane, fresh in dict.fromkeys(order):
                    best = None
                    found = []
                    trees = INT_TREES if cand_lane == INT3 else [wts[cand_lane]]
                    for d in [d for t in trees for d in objdirs(t, pd, mod, lib=pd != projdir)]:
                        p = os.path.join(d, o)
                        if os.path.exists(p) and (not fresh or os.path.getmtime(p) >= INT3_MERGED):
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
        base = [PY, FN, '--quiet', '--no-search', '--linked', 'none'] + (['--retail-map', f'{MAPS}/{m}'] if m else [])
        tags = [('on', []), ('tgt', ['--no-check-literals']), ('off', ['--no-check-targets', '--no-check-literals'])]
        if m:
            tags.append(('low', ['--no-check-literals', '--high', '0']))
        for tag, extra in tags:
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
    lit_lane = collections.defaultdict(list)
    summary = []
    for mod in mods:
        rows = {}
        for tag in ('on', 'tgt', 'off'):
            rows[tag] = {(r['obj'], r['name']): r for r in json.load(open(os.path.join(OUT, f'{mod}-{tag}.json')))}
        ex = {t: {k for k, r in rows[t].items() if r['status'] == 'exact'} for t in rows}
        assert ex['on'] <= ex['tgt'] <= ex['off'], f'{mod}: a check added exact functions'
        drops = sorted(ex['off'] - ex['tgt'])
        lit = sorted(ex['tgt'] - ex['on'])
        named = sum(1 for r in rows['on'].values() if r['status'] != 'unnamed')
        summary.append((mod, named, len(ex['off']), len(ex['tgt']), len(ex['on']), len(drops), len(lit)))
        for keys, out in ((drops, by_lane), (lit, lit_lane)):
            for k in keys:
                path, lane, got = src.get((mod, k[0]), ('?', 'unowned', '?'))
                out[lane].append((mod, path, rows['on'][k]))
    json.dump(dict(targets=by_lane, literals=lit_lane), open(os.path.join(OUT, 'drops.json'), 'w'), indent=1)
    return summary, by_lane, lit_lane


def mapcheck(mods):
    """For each drop in a mapped module, retail addresses other than the labelled one where our function
    passes every check (masked bytes, targets, literals). <mod>-mapcheck.json: {"obj\\tname": {at, label,
    elsewhere: [(addr, labels, conf)], swap: (addr, our function named there) or None}}."""
    sys.path.insert(0, os.path.dirname(FN))
    import fnmatch_named as F
    for mod in mods:
        retail, _, m = MODULES[mod]
        if not m:
            continue
        rows = {}
        for tag in ('on', 'off'):
            rows[tag] = {(r['obj'], r['name']): r for r in json.load(open(os.path.join(OUT, f'{mod}-{tag}.json')))}
        drops = [k for k, r in rows['off'].items() if r['status'] == 'exact' and rows['on'][k]['status'] != 'exact']
        R = F.load_retail(f'{LNX}/{retail}', [f'{MAPS}/{m}'], targets=True)
        T = R['T']
        objpath = collections.defaultdict(list)            # the matcher's rows name objects by basename
        for dp, dn, fn in os.walk(os.path.join(WORK, mod)):
            for f in fn:
                objpath[f].append(os.path.join(dp, f))
        cache = {}

        def fnof(obj, name):
            for p in objpath[obj]:
                if p not in cache:
                    cache[p] = {f['name']: f for f in F.obj_functions(p, refs=True)}
                if name in cache[p]:
                    return cache[p][name]
            return None

        def passes(fn, addr):
            rb = F.retail_bytes(R, addr, fn['size'])
            return rb is not None and F.strict_exact(R, fn, addr, rb)

        out = {}
        for obj, name in drops:
            fn = fnof(obj, name)
            at = int(rows['on'][(obj, name)]['retail'], 16)
            hits = [R['base'] + o for o in F.find_all(R['text'], fn['code'], fn['mask'], limit=4096)]
            ok = [b for b in hits if b != at and passes(fn, b)]
            swap = None
            for b in ok:
                for other in T['raw'].get(b, ()):
                    o = next((g for (ob, nm), r in rows['off'].items() if nm == other
                              for g in [fnof(ob, nm)] if g is not None), None)
                    if o is not None and o['size'] == fn['size'] and passes(o, at):
                        swap = (hex(b), other)
            out[f'{obj}\t{name}'] = dict(at=hex(at), label=sorted(T['raw'].get(at, ())),
                                         conf=T['conf'].get((at, T['sizes'].get(at))),
                                         elsewhere=[(hex(b), sorted(T['raw'].get(b, ())),
                                                     T['conf'].get((b, T['sizes'].get(b)))) for b in ok],
                                         swap=swap)
        json.dump(out, open(os.path.join(OUT, f'{mod}-mapcheck.json'), 'w'), indent=1)
        n = collections.Counter('swap' if v['swap'] else 'elsewhere' if v['elsewhere'] else 'source'
                                for v in out.values())
        print(mod, len(drops), dict(n), flush=True)


def verify(mod, specs, mapfile=None, extra=()):
    """Check map corrections against the staged objects. Each spec is ADDR or ADDR=NAME (mangled). Prints the
    retail size and labels at ADDR, every staged function that passes every check there and, for NAME, its
    copies: size, whether it passes at ADDR, the target/literal misses when only the masked bytes agree, and
    the other retail addresses where it passes. --map=FILE replaces the module's map (e.g. a candidate .r3b);
    --obj=PATH adds an object (e.g. a lane's quick compile that staging skips)."""
    sys.path.insert(0, os.path.dirname(FN))
    import fnmatch_named as F
    retail, _, m = MODULES[mod]
    R = F.load_retail(f'{LNX}/{retail}', [mapfile or f'{MAPS}/{m}'], targets=True)
    T = R['T']
    rows = os.path.join(r3env.WORK, 'out-r3', f'{mod}.lnx.json')        # boundaries of unnamed functions too
    bounds = {int(r['address'], 16): r['size'] for r in json.load(open(rows))} if os.path.exists(rows) else {}
    bysize, byname = collections.defaultdict(list), collections.defaultdict(list)
    paths = [os.path.join(dp, f) for dp, dn, fn in os.walk(os.path.join(WORK, mod)) for f in fn if f.endswith('.o')]
    for p in paths + list(extra):
        for g in F.obj_functions(p, refs=True):
            g['obj'] = p if p in extra else os.path.relpath(p, os.path.join(WORK, mod))
            bysize[g['size']].append(g)
            byname[g['name']].append(g)
    for spec in specs:
        a, _, name = spec.partition('=')
        at = int(a, 16)
        size = T['sizes'].get(at) or bounds.get(at)
        print(f'{at:#x} retail {size} B, map: {", ".join(sorted(T["raw"].get(at, ()))) or "-"}')
        if size:
            rb = F.retail_bytes(R, at, size)
            ok = [g for g in bysize.get(size, []) if F.masked_eq(rb, g['code'], g['mask']) and F.strict_exact(R, g, at, rb)]
            for g in ok:
                print(f'   passes here: {g["name"]} ({g["obj"]})')
        for g in byname.get(name, []) if name else ():
            rb = F.retail_bytes(R, at, g['size'])
            here = rb is not None and F.masked_eq(rb, g['code'], g['mask'])
            verdict = 'passes' if here and F.strict_exact(R, g, at, rb) else 'masked-equal only' if here else 'differs'
            print(f'   {name} ({g["obj"]}, {g["size"]} B): {verdict} at {at:#x}')
            if here and verdict != 'passes':
                for x in F.target_misses(R, g, at, rb)[0] + (F.literal_misses(R, g, rb) or []):
                    print(f'      {x}')
            other = [R['base'] + o for o in F.find_all(R['text'], g['code'], g['mask'], limit=64)]
            other = [b for b in other if b != at and F.strict_exact(R, g, b, F.retail_bytes(R, b, g['size']))]
            if other:
                print('      also passes at ' + ', '.join(f'{b:#x} ({"/".join(sorted(T["raw"].get(b, ()))) or "-"})'
                                                    for b in other))
        if name and not byname.get(name):
            print(f'   {name}: not in the staged objects')


CXXFILT = '/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'
KIND = {'branch': 'call', 'gotoff': 'data', 'got': 'GOT slot', 'literal': 'literal'}


def demangle(names):
    names = sorted(set(names))
    out = subprocess.run([CXXFILT], input='\n'.join(names), capture_output=True, text=True).stdout.split('\n')
    return dict(zip(names, out))


def _lowrows(mods, src):
    """Target drops seen only when map names below the high tier count (the -low runs): not counted, worth a look."""
    out = collections.defaultdict(list)
    for mod in mods:
        p = os.path.join(OUT, f'{mod}-low.json')
        if not os.path.exists(p):
            continue
        tgt = {(r['obj'], r['name']): r for r in json.load(open(os.path.join(OUT, f'{mod}-tgt.json')))}
        for r in json.load(open(p)):
            if r['cls'] == 'wrong_target' and tgt[(r['obj'], r['name'])]['status'] == 'exact':
                path, lane, _ = src.get((mod, r['obj']), ('?', 'unowned', '?'))
                out[lane].append((mod, path, r))
    return out


def _verdicts(mods):
    """(mod, obj, name) -> map-check verdict for the drops in mapped modules (strict.py mapcheck)."""
    out = {}
    for mod in mods:
        p = os.path.join(OUT, f'{mod}-mapcheck.json')
        if not MODULES[mod][2] or not os.path.exists(p):
            continue
        for k, v in json.load(open(p)).items():
            obj, name = k.split('\t')
            if v['swap'] and len(v['elsewhere']) <= 2:
                out[(mod, obj, name)] = ('map', f"swapped with `{v['swap'][1]}` at {v['swap'][0]}")
            elif 1 <= len(v['elsewhere']) <= 2:
                out[(mod, obj, name)] = ('map', 'passes every check at ' + ', '.join(
                    f"{a} ({' = '.join(l) or 'unnamed'})" for a, l, c in v['elsewhere']))
            elif v['elsewhere']:
                out[(mod, obj, name)] = ('source', f"source (passes at {len(v['elsewhere'])} other addresses only "
                                                   f"because their call targets can't be decided)")
            else:
                out[(mod, obj, name)] = ('source', 'source')
    return out


def _fixed():
    """hand.tsv rows this lane added from mapcheck: [(module, address, name, evidence)]."""
    out = []
    for line in open(os.path.join(HERE, 'corrections', 'hand.tsv')):
        f = line.rstrip('\n').split('\t')
        if len(f) == 4 and f[3].startswith('strict.py mapcheck'):
            out.append((f[0], f[1], f[2], f[3].split(': ', 1)[1]))
    return out


def _session6(head='# Session 6'):
    """hand.tsv rows from one fold-in (after its `# Session N` comment): [(module, address, name, source)]."""
    out, on = [], False
    for line in open(os.path.join(HERE, 'corrections', 'hand.tsv')):
        if line.startswith('#'):
            on = line.startswith(head)
            continue
        f = line.rstrip('\n').split('\t')
        if on and len(f) == 4:
            out.append(tuple(f))
    return out


def _prefix_counts(sub='pre-fix'):
    """{module: (exact with both checks before the map fixes, after)} for modules rerun after fixing maps."""
    out = {}
    pre = os.path.join(OUT, sub)
    for mod in MODULES:
        p = os.path.join(pre, f'{mod}-on.json')
        if os.path.exists(p):
            before = sum(r['status'] == 'exact' for r in json.load(open(p)))
            after = sum(r['status'] == 'exact' for r in json.load(open(os.path.join(OUT, f'{mod}-on.json'))))
            out[mod] = (before, after)
    return out


CMP = os.environ.get('STRICT_CMP', '/Volumes/Storage/sco/bms-survey/symbols-r3-scratch/r3d/cmp')


def _cmp_counts(prev='r3c'):
    """{module: (exact with the previous map, with the current map)}: same objects."""
    out = {}
    for mod in MODULES:
        p = [os.path.join(CMP, f'{mod}-{prev}.json'), os.path.join(OUT, f'{mod}-on.json')]
        if all(os.path.exists(x) for x in p):
            out[mod] = tuple(sum(r['status'] == 'exact' for r in json.load(open(x))) for x in p)
    return out


def _lane_notes(path):
    """{lane: [lines]}: paragraphs starting with `**Status` that lanes added under their `## <lane>` heading,
    kept across rewrites."""
    out, lane = collections.defaultdict(list), None
    if not os.path.exists(path):
        return out
    keep = False
    for line in open(path).read().split('\n'):
        if line.startswith('## '):
            lane, keep = line[3:].strip(), False
        elif line.startswith('#'):
            lane, keep = None, False
        elif lane and line.startswith('**Status'):
            keep = True
        if keep and lane:
            if not line.strip():
                keep = False
                continue
            out[lane].append(line)
    return out


def write(mods, path):
    notes = _lane_notes(path)
    summary, by_lane, lit_lane = report(mods)
    src = {}
    for line in open(os.path.join(OUT, 'SOURCES.tsv')):
        mod, pd, o, p, lane, got, objpath = line.rstrip('\n').split('\t')
        src[(mod, o)] = (p, lane, got)
    low = _lowrows(mods, src)
    verdict = _verdicts(mods)
    groups = list(by_lane.values()) + list(lit_lane.values()) + list(low.values())
    names = [r['name'] for v in groups for _, _, r in v]
    for v in groups:
        for _, _, r in v:
            for t in r['targets']:
                if t['kind'] != 'literal':
                    for x in (t['ours'], t['retail']):
                        names += [y.split('+')[0].split('@')[0] for y in x.split(' = ')]
    fixed, s6 = _fixed(), _session6()
    s8, s9 = _session6('# Session 8'), _session6('# Session 9')
    names += [n for _, _, n, _ in fixed + s6 + s8 + s9 if n != '-']
    dm = demangle(names)

    def d(x):
        return ' = '.join(dm.get(y.split('+')[0].split('@')[0], y.split('+')[0].split('@')[0])
                          + (('+' + y.split('+', 1)[1]) if '+' in y else '') + ('@' + y.split('@', 1)[1] if '@' in y else '')
                          for y in x.split(' = '))

    def cell(t):
        if t['kind'] == 'literal':
            return f"`{t['ours']}` → `{t['retail']}`".replace('|', '\\|')
        return f"{KIND[t['kind']]}: `{d(t['ours'])}` → `{d(t['retail'])}` ({t['basis']})"

    def rows(v, check=True):
        seen = collections.OrderedDict()
        for mod, p, r in v:
            k = (p, r['name'])
            seen.setdefault(k, [[], r])[0].append(mod)
        out = []
        for (p, name), (ms, r) in sorted(seen.items()):
            ts = '<br>'.join(cell(t) for t in r['targets'][:4]) + ('<br>…' if len(r['targets']) > 4 else '')
            row = f"| {', '.join(sorted(set(ms)))} | `{p}` | `{dm.get(name, name)}` | {ts} |"
            if check:
                vs = sorted({verdict[(m, r['obj'], name)] for m in ms if (m, r['obj'], name) in verdict})
                row += ' ' + ('<br>'.join(('**map label?** ' if k == 'map' else '') + t for k, t in vs)
                              if vs else 'symtab') + ' |'
            out.append(row)
        return out

    def nmap(lane, store):
        return len({(p, r['name']) for m, p, r in store.get(lane, [])
                    if verdict.get((m, r['obj'], r['name']), ('',))[0] == 'map'})

    L = ['# Functions the strict metric removes from exact (target and literal checks)', '',
         'Generated by `bms-symbols-r3:devtools/bytematch/bms/symbols-r3/strict.py` (`stage`, `run`, `mapcheck`, '
         "`write`). Maps: `.r3d` (2026-11-20). `client` was restaged from integration 4's rebuilt objects "
         "(`bms-int-4` `07ad4fb82` snapshot, 659 client objects + client static libs, with newer `bms-ccl-shared` "
         "and `bms-ccl-hud` objects); the other ten modules keep the 2026-11-19 09:37-09:40 staging from "
         "integration 3's objects (`bms-int-3` `638ad20a`) plus newer owner-lane builds (per-object source in "
         '`symbols-r3-scratch/r3d/strict/SOURCES.tsv`). Static libraries come from builds of the module\'s own '
         'configuration (`obj_*_srv` only for the `_srv` modules). Retail: `server_srv`/`engine_srv` by their '
         '`.symtab`; stripped modules through the `.r3d` maps, with a map name counted as a call target only at '
         'the high tier (>= 0.9).', '',
         '- **Target drops**: the masked bytes equal retail\'s, but a call, jump, GOTOFF or GOT-slot field points '
         'at another symbol (or offset). Each row: what ours calls or reads → what retail calls or reads there, '
         'with the evidence for the retail name (`symtab`, `plt`, `got` = GOT slot relocation, `offset` = same '
         'symbol at another offset, `map:<confidence>`).',
         '- **Literal drops**: masked bytes and targets equal, but a string literal or constant (`.LC` pools: '
         'strings, float/double/SSE constants) it reads differs. Each row: ours → retail; strings quoted, '
         'constants as values.',
         '- **Map check** (last column, stripped modules): `strict.py mapcheck` searches retail for other '
         'addresses where our function passes every check. `source` means nowhere else, so the source differs. '
         '**map label?** means it passes at one or two other addresses (or swaps with another label), so the map '
         'is the suspect. `symtab`: retail names it in `.symtab`, no map involved.',
         '- Rows are per function, with the modules it appears in (static libraries are linked into several).', '',
         '## Summary', '',
         '| module | named | exact, no checks | exact, target check | exact, both (metric) | target drops | literal drops |',
         '|---|---|---|---|---|---|---|']
    for mod, named, off, tgt, on, n, lit in summary:
        L.append(f'| {mod} | {named} | {off} | {tgt} | {on} | {n} | {lit} |')
    lanes = sorted(set(by_lane) | set(lit_lane) | set(low),
                   key=lambda l: (-len(by_lane.get(l, [])) - len(lit_lane.get(l, [])), l))
    L += ['', '| lane | target drops | literal drops | of these, map label suspects | not counted: low-confidence map name |',
          '|---|---|---|---|---|']
    for lane in lanes:
        n = len({(p, r['name']) for _, p, r in by_lane.get(lane, [])})
        nl = len({(p, r['name']) for _, p, r in lit_lane.get(lane, [])})
        m = len({(p, r['name']) for _, p, r in low.get(lane, [])})
        L.append(f'| {lane} | {n} | {nl} | {nmap(lane, by_lane) + nmap(lane, lit_lane)} | {m} |')
    if s9:
        cmp9 = _cmp_counts('r3c')
        L += ['', '## Map labels fixed in session 9 (`.r3d`, 2026-11-20)', '',
              'Every post-10:10 Nov 19 `symbols-corrections.md` row plus `bms-headers-r2 b68a70e1` / `bms-ui-r2 '
              '815a0fcc` `IInputSystem` slot 39/40 renames, each checked against lane objects (`engine` against '
              '`bms-engine-r3` `obj_h2`; `client` against `int4snap` + `client-r2` s16 + `ccl-shared`; `GameUI` '
              'against staged `cvarslider.o`). `client` was also rerun on integration 4\'s rebuilt objects '
              '(`CREF_VAR=i4`: own bytes named 93.6% → 96.1%, high-tier 72.8% → 78.9%, `cref-exact` 14,569 → 15,558), '
              'which automatically picked up `QueuePanel`, `StaticImage`, `C_PointCamera` virtuals, `GetFog*`, '
              '`BuildWorldRenderLists(int)`, `CUtlSortVector::FindLessOrEqual`, and `C_EnvCrossbowTracerEffect`. '
              'Note on engine `GAME_HEADER`/`SAVE_HEADER` `DataMapInit`: verified strict-exact with '
              '`bms-engine-r3` `obj_h2/host_saverestore.o` (after `ef2d1425`): `0x4098c0` reads `"GAME_HEADER"` and '
              '`0x4099b0` reads `"SAVE_HEADER"`, so `.r3c`\'s `hand.tsv` entries were already right (the raw '
              '`out/engine.lnx.json` pipeline had them swapped) and are kept. Effect on the staged objects (exact '
              'under the metric, `.r3c` → `.r3d`, same objects and matcher): '
              + ', '.join(f'{m} {a} → {b}' for m, (a, b) in sorted(cmp9.items()))
              + ' (`inputsystem` −2 is expected on the pre-`815a0fcc` staged objects because slots 39/40 were renamed).', '',
              '| module | address | name now | source and evidence |', '|---|---|---|---|']
        for mod, a, n, ev in s9:
            L.append(f"| {mod} | {a} | {'`' + dm.get(n, n) + '`' if n != '-' else '(label removed)'} | {ev} |")
    if s8:
        L += ['', '## Map labels fixed in session 8 (`.r3c`, 2026-11-19 10:30)', '',
              'The `symbols-corrections.md` rows added after session 6, each checked with `strict.py verify` '
              'against the lanes\' newest objects (column 4 says whether ours passes every check there or what the '
              'evidence is). Render\'s rows come with bms-render-r2 7422091b\'s fix files (libtogl `GLMContext::'
              'EndFrame`, nihishield\'s swapped pair, five clone numbers). engine\'s and client\'s round-3 rows were '
              'rebuilt from the int3+lanes staged reference with a literal tie-break for byte-identical `cref-exact` '
              'copies. Effect on the 09:40 staged objects (`.r3b` → `.r3c`): client 24007 → 25002, engine '
              '17371 → 17447, shaderapidx9 2907 → 2902.', '',
              '| module | address | name now | source and evidence |', '|---|---|---|---|']
        for mod, a, n, ev in s8:
            L.append(f"| {mod} | {a} | {'`' + dm.get(n, n) + '`' if n != '-' else '(label removed)'} | {ev} |")
    if s6:
        L += ['', '## Map labels fixed in session 6 (`.r3b`, 08:2x)', '',
              'The `symbols-corrections.md` rows not yet in the maps, each checked with `strict.py verify` (our '
              'function passes every check at the address) where an object of ours has it, otherwise by its callers '
              'or the lane\'s evidence (column 4). Rebuilt with `R3_TAG=r3b r3post.py`; engine, vgui2, ServerBrowser '
              'and inputsystem get their first `.r3b`. C1/C2 and D1/D2 twins are no longer written at one address '
              'when the twin has its own address (classes with a virtual base, e.g. every vgui panel): 432 client, '
              '460 engine and 624 GameUI aliases dropped. Effect on the staged objects (exact under the metric, old '
              'map → new map, same objects, no function lost): GameUI 8139 → 8147, ServerBrowser 4837 → 4838, '
              'client 23879 → 23888, engine 17292 → 17298, inputsystem 592 → 594, shaderapidx9 2955 → 2957, '
              'vgui2 1381 → 1383.', '',
              '| module | address | name now | source and evidence |', '|---|---|---|---|']
        for mod, a, n, ev in s6:
            L.append(f"| {mod} | {a} | {'`' + dm.get(n, n) + '`' if n != '-' else '(label removed)'} | {ev} |")
    if fixed:
        L += ['', '## Map label errors the checks found (session 4, fixed in the `.r3b` maps)', '',
              'Found by `mapcheck`: our function passes every check at the new address and not at the old label '
              '(a string, constant or call target tells the byte-identical copies apart). Added to '
              '`symbols-r3/corrections/hand.tsv` and rebuilt with `R3_TAG=r3b r3post.py client GameUI2`; thunks '
              'follow their targets. Effect on the 06:18 objects (exact under the metric, old map → fixed map): '
              'client 23222 → 23249, GameUI2 3831 → 3834.', '',
              '| module | address | name now | evidence |', '|---|---|---|---|']
        for mod, a, n, ev in fixed:
            L.append(f"| {mod} | {a} | {'`' + dm.get(n, n) + '`' if n != '-' else '(no name of ours)'} | {ev} |")
    L += ['', '## Notes', '',
          '- `symtab`, `plt`, `got` and `offset` target rows are certain: retail names the target itself. `map:` '
          'rows in stripped modules rest on the map label of the target (high tier: 97% precision) and of the caller.',
          '- Literal rows are certain for the function at that address; in stripped modules the map check says '
          'whether the address is really that function.',
          '- Matcher fixes at 07:45 (bms-server-r2 session 16 reports): an address where one object ends and the next '
          'starts also counts as the end of the first when the code uses it as an end pointer (a `lea` stepped by '
          '`sub`/`add` or compared, as in array destructors\' loops; an object address passed on keeps its one '
          'name, so renamed statics in initializers stay rows), a file-static function with several '
          'same-named retail copies (`__tcf_0`, clones) pairs with the copy nearest its own unit first, and COMDAT '
          'copies follow the link (strong over weak, objects retail links over archive members it didn\'t pull, '
          'such as choreoobjects\' `sceneimage.o`). That removed the props and triggers `__tcf_0` rows and the five '
          'scene-image misses. baseviewmodel_shared\'s `__tcf_0` stays: retail\'s own helper (0x2b5910) bounds a '
          '17-element `DT_BaseViewModel` `g_SendProps` (`cmp $-0x594`), ours 16 (`-0x540`), so the send table '
          'lacks a prop (its `ServerClassInit` misses by size too); the only byte-equal helpers belong to other '
          'units\' 16-prop tables, hence the odd target. Side effects on server_srv: `CBaseCombatCharacter::'
          'OnNavAreaChanged` now takes basecombatcharacter.o\'s strong definition (exact); `CUtlVector<int>::'
          'GrowVector` loses its exact pick, which came only from sceneimage.o\'s copy (the first linked copy, '
          'behaviortreenode_npc_interrupter.o\'s, is 229 bytes against retail\'s 245). client +10: strong definitions '
          'in the lane objects now win over sceneimage.o\'s and client_link_standins.o\'s weak copies '
          '(`CSceneTokenProcessor`, `CInput` Steam Input methods, `CSteamID` parsers).',
          '- `__FILE__`-style path literals (`../../`) are real differences in how the file was named on the '
          'compile line or in the source.',
          '- One unresolved label: client 0x3eca30 (`CMaterialProxyRenderColor` D1/D2, map 0.80) calls '
          '`operator delete`, so it is a deleting destructor; it sits between `CProxyMaterialCountdown`\'s factory '
          'and `Init`, so probably that class\'s D0. Tiny destructors match at hundreds of addresses, so mapcheck '
          'can\'t place ours; bms-ccl-world-a-r2 should check before changing the source.',
          '- Round-3 `cref-exact` pairs byte-identical copies by masked bytes only, so it can mislabel copies '
          'that differ only in a string (message maps, `ClientClassInit`s). Session 8 adds a literal tie-break '
          '(engine\'s `.r3c` uses it; the other modules get it at their next rerun).',
          '- Not in the list: BlackMesaUI (Qt project, no objects), and client `imageutils.o` and `CharacterFile.o` '
          '(no build has them).',
          '- client 0x67ff70/0x680360/0x67ff30 (session 8): bms-ccl-world-b\'s `CNewRenderer::AddCodeLight`/'
          '`RemoveCodeLight`/`FreeCodePointLight` pass every check there (two of three), so bms-ccl-world-a-r2\'s '
          'charger (`C_PropChargerBase::CreateDynamicLight`/`DestroyDynamicLight`) should call those, not '
          '`CDeferredLightManager::UpdateLight`/`RemoveLight`/`FreeLight` (undefined in integration 3\'s client link).']
    for lane in lanes:
        L += ['', f'## {lane}']
        if notes.get(lane):
            L += [''] + notes[lane]
        if by_lane.get(lane):
            L += ['', '### Target drops', '', '| module | file | function | wrong → expected target | map check |',
                  '|---|---|---|---|---|'] + rows(by_lane[lane])
        if lit_lane.get(lane):
            L += ['', '### Literal drops', '', '| module | file | function | ours → retail | map check |',
                  '|---|---|---|---|---|'] + rows(lit_lane[lane])
        if low.get(lane):
            L += ['', 'Not counted (the retail name is a map name below 0.9, so check it before changing source):', '',
                  '| module | file | function | ours → retail (map) |', '|---|---|---|---|'] + rows(low[lane], False)
    open(path, 'w').write('\n'.join(L) + '\n')
    print(path)


if __name__ == '__main__':
    cmd, mods = sys.argv[1], sys.argv[2:] or list(MODULES)
    if cmd == 'stage':
        stage(mods)
    elif cmd == 'run':
        run(mods)
    elif cmd == 'mapcheck':
        mapcheck(mods)
    elif cmd == 'verify':
        mp = next((x.split('=', 1)[1] for x in mods if x.startswith('--map=')), None)
        extra = [x.split('=', 1)[1] for x in mods if x.startswith('--obj=')]
        verify(mods[0], [x for x in mods[1:] if not x.startswith('--')], mp, extra)
    elif cmd == 'write':
        write(list(MODULES), '/Volumes/Storage/sco/bms-survey/strict-target-misses.md')
    elif cmd == 'report':
        s, b, l = report(mods)
        for row in s:
            print('%-15s named %6d exact: no checks %6d targets %6d targets+literals %6d '
                  'target drops %4d literal drops %4d' % row)
        for lane in sorted(set(b) | set(l), key=lambda x: -len(b.get(x, []))):
            print(lane, 'targets', len(b.get(lane, [])), 'literals', len(l.get(lane, [])))
