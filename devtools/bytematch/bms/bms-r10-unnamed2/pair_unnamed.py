#!/usr/bin/env python3
"""Pair unnamed compiled functions with retail bodies.

Unique masked match of our unnamed STT_FUNCs against retail FDEs (stripped modules) or
.symtab ( _srv ). Prints extra.map rows for unique hits and a classification TSV.

usage:
  pair_unnamed.py client
  pair_unnamed.py server_srv
  pair_unnamed.py engine
"""
import collections, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
LINUX = os.path.normpath(os.path.join(HERE, '..', 'linux'))
sys.path.insert(0, LINUX)
from elftools.elf.elffile import ELFFile
import fnmatch_named as F

RETAIL_ROOT = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286'
RES = '/Volumes/Expansion/mac-ports/blackmesa-work/int14/int14-final-res'
OBJS = '/Volumes/Expansion/mac-ports/blackmesa-work/bms-r10-unnamed2/objs'
MAPS = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286'
TREE_MAPS = os.path.normpath(os.path.join(HERE, '..', 'maps'))
MIN_UNMASKED = 12

MODS = {
    'client': dict(retail=os.path.join(RETAIL_ROOT, 'bms/bin/client.so'),
                   obj='game_client_obj_int3-i3_client_bms', map='client', stripped=True),
    'server': dict(retail=os.path.join(RETAIL_ROOT, 'bms/bin/server.so'),
                   obj='game_server_obj_int3-i3_server_bms', map='server', stripped=True),
    'server_srv': dict(retail=os.path.join(RETAIL_ROOT, 'bms/bin/server_srv.so'),
                       obj='game_server_obj_int3-i3_srv_server_bms', map=None, stripped=False),
    'engine': dict(retail=os.path.join(RETAIL_ROOT, 'bin/engine.so'),
                   obj='engine_obj_int3-i3', map='engine', stripped=True),
    'engine_srv': dict(retail=os.path.join(RETAIL_ROOT, 'bin/engine_srv.so'),
                       obj='engine_obj_int3-i3_srv', map=None, stripped=False),
    'GameUI': dict(retail=os.path.join(RETAIL_ROOT, 'bin/GameUI.so'),
                   obj='gameui_obj_int3-i3', map='GameUI', stripped=True),
    'dedicated': dict(retail=os.path.join(RETAIL_ROOT, 'bin/dedicated.so'),
                      obj='dedicated_obj_int3-i3', map='dedicated', stripped=True),
}


def fdes(path):
    so = ELFFile(open(path, 'rb'))
    out = {}
    for e in so.get_dwarf_info().EH_CFI_entries():
        h = getattr(e, 'header', None)
        if h is not None and 'initial_location' in h:
            out[h['initial_location']] = h['address_range']
    return out


def map_files(name):
    files = []
    if name:
        for ext in ('.lnx.map.r3g', '.lnx.map.r3f', '.lnx.map.r3e', '.lnx.map.r3d',
                    '.lnx.map.r3c', '.lnx.map.r3b', '.lnx.map.r3', '.lnx.map', '.lnx.retail.map'):
            p = os.path.join(MAPS, name + ext)
            if os.path.exists(p):
                files.append(p)
                break
        for s in ('.lnx.extra.map', '.lnx.libs.extra.map'):
            p = os.path.join(TREE_MAPS, name + s)
            if os.path.exists(p):
                files.append(p)
    return files


def named_at(names):
    """addr -> set of names covering that address (any size)."""
    at = collections.defaultdict(set)
    for n, lst in names.items():
        for addr, size in lst:
            at[addr].add(n)
    return at


def unmasked(mask):
    return sum(mask)


def classify_name(n):
    if n.startswith('_GLOBAL__'):
        return 'startup'
    if any(x in n for x in ('.part.', '.isra.', '.constprop.', '.clone.')):
        return 'gcc-clone'
    if n.startswith('_ZThn') or n.startswith('_ZTv'):
        return 'thunk'
    if n.endswith('D0Ev') or n.endswith('D1Ev') or n.endswith('D2Ev'):
        return 'dtor'
    return 'named'


def load_ours(mod, unnamed):
    objdir = os.path.join(OBJS, MODS[mod]['obj'])
    byobj = collections.defaultdict(list)
    for r in unnamed:
        byobj[r['obj']].append(r['name'])
    out = {}
    for obj, want in byobj.items():
        path = os.path.join(objdir, obj)
        if not os.path.exists(path):
            continue
        want = set(want)
        for fn in F.obj_functions(path):
            if fn['name'] in want:
                out[(obj, fn['name'])] = fn
    return out


def pair(mod):
    spec = MODS[mod]
    rows = json.load(open(os.path.join(RES, mod + '.json')))
    unnamed = [r for r in rows if r['status'] == 'unnamed']
    maps = map_files(spec['map'])
    R = F.load_retail(spec['retail'], maps)
    at = named_at(R['names'])
    print(f'{mod}: {len(unnamed)} unnamed, maps={len(maps)}, named_retail={sum(len(v) for v in R["names"].values())}',
          file=sys.stderr)
    ours = load_ours(mod, unnamed)
    print(f'  loaded {len(ours)} / {len(unnamed)} bodies', file=sys.stderr)

    if spec['stripped']:
        retail_fn = fdes(spec['retail'])
        print(f'  FDEs {len(retail_fn)}', file=sys.stderr)
    else:
        retail_fn = {}
        for n, lst in R['names'].items():
            for addr, size in lst:
                retail_fn[addr] = size

    bysize = collections.defaultdict(list)
    for addr, size in retail_fn.items():
        bysize[size].append(addr)

    hits_of = {}
    for (obj, name), fn in ours.items():
        um = unmasked(fn['mask'])
        if um < MIN_UNMASKED:
            hits_of[(obj, name)] = ('weak', um, [])
            continue
        hits = []
        for addr in bysize.get(fn['size'], ()):
            rb = F.retail_bytes(R, addr, fn['size'])
            if rb is not None and F.masked_eq(rb, fn['code'], fn['mask']):
                hits.append(addr)
        if not hits:
            # search .text for a unique same-size match even without an FDE
            found = F.find_all(R['text'], fn['code'], fn['mask'], limit=3)
            addrs = [R['base'] + b for b in found]
            hits_of[(obj, name)] = ('text' if addrs else 'none', um, addrs)
        else:
            hits_of[(obj, name)] = ('fde', um, hits)

    # reverse index of unique fde/text hits
    claim = collections.defaultdict(list)
    for key, (kind, um, addrs) in hits_of.items():
        if kind in ('fde', 'text') and len(addrs) == 1:
            claim[addrs[0]].append(key)

    print('# ADDR\tNAME\tSIZE\tCONF\tMETHOD\tEVIDENCE')
    n_unique = n_alias = n_collide = n_none = n_weak = 0
    classed = []
    for r in unnamed:
        key = (r['obj'], r['name'])
        kind, um, addrs = hits_of.get(key, ('missing-obj', 0, []))
        fam = classify_name(r['name'])
        if kind == 'weak':
            n_weak += 1
            classed.append((r, 'weak-mask', '', f'unmasked={um}'))
            continue
        if kind == 'missing-obj':
            n_none += 1
            classed.append((r, 'missing-obj', '', 'object not in clone'))
            continue
        if len(addrs) != 1:
            n_none += 1
            why = 'no-hit' if not addrs else f'{len(addrs)}-hits'
            classed.append((r, why, '', f'{kind} um={um}'))
            continue
        addr = addrs[0]
        owners = claim[addr]
        mapnames = sorted(at.get(addr, ()))
        our_names = [n for _, n in owners]
        evidence = []
        if mapnames:
            if r['name'] in mapnames:
                evidence.append('already-mapped')
            else:
                evidence.append('mislabel:' + ','.join(mapnames[:3]))
        else:
            evidence.append('unnamed-fde')
        if len(owners) > 1:
            n_alias += 1
            evidence.append('alias:' + ','.join(our_names[:4]))
            method = 'masked-alias'
        else:
            n_unique += 1
            method = 'masked'
        evidence.append(f'{r["obj"]} {r["size"]}B um={um}')
        print(f'{addr:#010x}\t{r["name"]}\t{r["size"]}\t0.99\t{method}\t{" ".join(evidence)}')
        classed.append((r, method, hex(addr), ' '.join(evidence)))

    print(f'# unique={n_unique} alias={n_alias} none={n_none} weak={n_weak} of {len(unnamed)}',
          file=sys.stderr)
    return classed


def main():
    mods = sys.argv[1:] or ['client']
    for mod in mods:
        pair(mod)


if __name__ == '__main__':
    main()
