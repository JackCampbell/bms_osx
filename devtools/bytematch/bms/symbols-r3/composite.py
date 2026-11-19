"""Composite object snapshot for the round-3 compiled references.

Every object a module (or one of its static libraries) links comes from the lane that owns the file,
from that lane's newest build of the module; integration 2 and the bms-build r3 build fill the gaps.
The result has cref.py's snapshot layout ($WORK/cref/<var>/src/<projdir>/{<makefile>,obj_<var>/}), so
`r3run.py link` links it unchanged.

usage: python composite.py <module> ... | all      writes SOURCES.tsv (object -> lane dir) next to src/"""
import collections, os, shutil, sys, time
import r3env
import bmscfg, cref

WT = '/Users/yashsingh/.t3/worktrees/source-engine'
L = {
    'client-r2': 't3-d30b64f1-24ed7222c403e400', 'ccl-hud': 't3-50d9a7f0-6b1bf00d70a5f273',
    'ccl-npc-weapons': 't3-6dcde626-1962d83ff9f693c8', 'ccl-shared': 't3-dedf6c65-5ab520cd1c717a75',
    'ccl-world-a-r2': 't3-c92729c0-d404b8dbcb3ce600', 'ccl-world-b': 't3-cba94ea6-1d66ccdbcfd9eb2b',
    'engine-r3': 't3-6f6702f0-06d56a23863f86d0', 'ui-r2': 't3-345239ee-da4a4081615b0e6d',
    'gameui-basemod': 't3-6375eb8a-e7a4e66d10f91ce0', 'render-r2': 't3-9a8700d0-9dd11425985fa8c2',
    'render-gb': 't3-a5be0bfd-d3f2781d60e46301', 'int-3': 't3-e8d26d9d-48d50b6e9f8e0cf4',
    'int-2': 't3-87417d3f-5827477f5fc33738', 'tier-r3': 't3-65fa63c6-12758fe39596bf97',
    'build': 't3-70396778-da9f99cbb637cc97',
}
BRIEFS = '/Volumes/Storage/sco/bms-survey/briefs'
CCL = {'hud': ('ccl-hud', 'obj_hud'), 'npc-weapons': ('ccl-npc-weapons', 'obj_ccl'),
       'shared': ('ccl-shared', 'obj_ccls'), 'world-a': ('ccl-world-a-r2', 'obj_ccl'),
       'world-b': ('ccl-world-b', 'obj_cclb')}

# Where each module's makefile comes from (the owner's generated makefile).
MAKEFILE_FROM = {'client': 'client-r2', 'engine': 'engine-r3', 'GameUI': 'gameui-basemod', 'GameUI2': 'ui-r2',
                 'ServerBrowser': 'ui-r2', 'vgui2': 'ui-r2', 'vguimatsurface': 'ui-r2', 'inputsystem': 'ui-r2',
                 'launcher': 'int-2', 'filesystem_stdio': 'int-3', 'shaderapidx9': 'render-r2',
                 'stdshader_dx9': 'render-r2', 'stdshader_dbg': 'render-r2', 'libtogl': 'render-r2',
                 'replay': 'int-2'}
LIB_MAKEFILES = 'int-2'

# projdir -> candidate (lane, objdir) in priority order, before the integration fallbacks.
PROJ = {
    'game/client': [('client-r2', 'obj_r12_client_bms')],
    'engine': [('engine-r3', 'obj_cC1')],
    'gameui': [('ui-r2', 'obj_ui10'), ('gameui-basemod', 'obj_gbm1')],
    'gameui2': [('ui-r2', 'obj_ui10')],
    'serverbrowser': [('ui-r2', 'obj_ui10')],
    'vgui2/src': [('ui-r2', 'obj_ui10')],
    'vguimatsurface': [('ui-r2', 'obj_ui10')],
    'inputsystem': [('ui-r2', 'obj_ui10')],
    'vgui2/vgui_controls': [('ui-r2', 'obj_ui10')],
    'vgui2/matsys_controls': [('ui-r2', 'obj_ui10')],
    'vgui2/vgui_surfacelib': [('ui-r2', 'obj_ui10')],
    'materialsystem/shaderapidx9': [('render-r2', 'obj_r')],
    'togl': [('render-r2', 'obj_r')],
    'filesystem': [('int-3', 'obj_int3-i3')],
    'tier1': [('tier-r3', 'obj_m6')], 'mathlib': [('tier-r3', 'obj_m6')], 'tier2': [('tier-r3', 'obj_m6')],
    'tier3': [('tier-r3', 'obj_m6')], 'vstdlib': [('tier-r3', 'obj_m6')], 'appframework': [('tier-r3', 'obj_m6')],
    'interfaces': [('tier-r3', 'obj_m6')], 'particles': [('tier-r3', 'obj_tdmx')],
    'dmxloader': [('tier-r3', 'obj_tdmx')],
}
STDSHADER = {'stdshader_dx9': ('_stdshader_dx9', [('render-r2', 'obj_r')]),
             'stdshader_dbg': ('_stdshader_dbg', [('render-r2', 'obj_rd')])}


def ccl_owner():
    """client object basename -> (lane, objdir) from the bms-ccl-* ownership lists (latest owner wins)."""
    own = {}
    for tag, lane in CCL.items():
        for line in open(f'{BRIEFS}/crowbar-client-{tag}.txt'):
            p = line.split('#', 1)[0].strip()
            if p:
                own[os.path.splitext(os.path.basename(p))[0] + '.o'] = lane
            m = line.split('[moved to bms-ccl-', 1)
            if len(m) == 2 and p:
                to = m[1].split()[0]
                own[os.path.splitext(os.path.basename(p))[0] + '.o'] = CCL[to.replace('-r2', '')]
    return own


def candidates(mod, projdir, obj, ccl):
    if projdir == 'game/client' and obj in ccl:
        yield ccl[obj]
    if projdir == 'materialsystem/stdshaders':
        suffix, c = STDSHADER[mod]
        if mod == 'stdshader_dx9' and obj.startswith('gb'):
            yield ('render-gb', 'obj_r')
        yield from c
        yield ('int-2', f'obj_int2-i3{suffix}')
        yield ('build', f'obj_r3{suffix}')
        return
    yield from PROJ.get(projdir, [])
    yield ('int-2', 'obj_int2-i3_client_bms' if projdir == 'game/client' else 'obj_int2-i3')
    yield ('build', 'obj_r3')


def valid(path):
    """A complete ELF object: lanes may be compiling it while we copy (truncated or not yet written)."""
    from elftools.elf.elffile import ELFFile
    try:
        size = os.path.getsize(path)
        with open(path, 'rb') as f:
            e = ELFFile(f)
            return all(s['sh_type'] == 'SHT_NOBITS' or s['sh_offset'] + s['sh_size'] <= size for s in e.iter_sections())
    except Exception:
        return False


def build(mods):
    var = cref.VAR
    snap = cref.SNAP
    libidx = cref.lib_projects(os.path.join(WT, L[LIB_MAKEFILES]))
    ccl = ccl_owner()
    rows = []
    for mod in mods:
        projdir, mak = bmscfg.CREF[mod]
        src_root = os.path.join(WT, L[MAKEFILE_FROM[mod]])
        p = cref.parse(src_root, projdir, mak)
        os.makedirs(os.path.join(snap, projdir), exist_ok=True)
        shutil.copy2(os.path.join(src_root, projdir, mak), os.path.join(snap, projdir, mak))
        jobs = [(mod, projdir, p['objs'])]
        for item in p['libs']:
            b = cref.ALIASES.get(os.path.basename(item), os.path.basename(item))
            if b not in libidx:
                continue
            lp, lm = libidx[b]
            q = cref.parse(os.path.join(WT, L[LIB_MAKEFILES]), lp, lm)
            os.makedirs(os.path.join(snap, lp), exist_ok=True)
            shutil.copy2(os.path.join(WT, L[LIB_MAKEFILES], lp, lm), os.path.join(snap, lp, lm))
            jobs.append((mod, lp, q['objs']))
        for m, pd, objs in jobs:
            dst = os.path.join(snap, pd, f'obj_{var}')
            os.makedirs(dst, exist_ok=True)
            got = collections.Counter()
            for o in objs:
                for lane, od in candidates(m, pd, o, ccl):
                    s = os.path.join(WT, L[lane], pd, od, o)
                    if os.path.exists(s) and valid(s):
                        shutil.copy2(s, os.path.join(dst, o))
                        if not valid(os.path.join(dst, o)):
                            continue
                        rows.append((m, pd, o, lane, od, time.strftime('%m-%d %H:%M', time.localtime(os.path.getmtime(s)))))
                        got[f'{lane}/{od}'] += 1
                        break
                else:
                    rows.append((m, pd, o, '-', '-', '-'))
                    got['missing'] += 1
            print(f'{m}: {pd}: {len(objs)} objects: ' + ', '.join(f'{k} {v}' for k, v in got.most_common()), flush=True)
    path = os.path.join(cref.ROOT, 'SOURCES.tsv')
    old = [l for l in open(path)] if os.path.exists(path) else []
    keep = [l for l in old if l.split('\t')[0] not in mods]
    with open(path, 'w') as fp:
        fp.writelines(keep)
        for r in rows:
            fp.write('\t'.join(r) + '\n')
    heads = {k: os.popen(f'git -C {WT}/{v} rev-parse --short HEAD 2>/dev/null').read().strip() for k, v in L.items()}
    with open(os.path.join(cref.ROOT, 'SNAPSHOT.txt'), 'a') as fp:
        fp.write(f'{time.strftime("%Y-%m-%d %H:%M")} {" ".join(mods)}; lane heads: '
                 + ' '.join(f'{k}={v}' for k, v in heads.items()) + '\n')


if __name__ == '__main__':
    a = sys.argv[1:]
    build(r3env.MODULES[:-1] if a == ['all'] else a)
