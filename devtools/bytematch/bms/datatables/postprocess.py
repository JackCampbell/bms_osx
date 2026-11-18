#!/usr/bin/env python3
"""Name and classify raw extract.py output and write the per-module JSON.

- Stripped modules with a symbol-rich twin (server.so <- server_srv.so,
  engine.so <- engine_srv.so) get symbol names by aligning identical records
  (tables by name, props by index, ConVars by name, ...). A name is taken only
  when every aligned record agrees on it.
- client.so has no twin. Builder functions are named from the server builder
  used for the same table/prop (SendPropX -> RecvPropX). Default proxies come
  from the builders' default arguments, which GCC materializes at each call
  site. Other proxies get a `guess` from the server proxy on the same prop.
- Client datamaps are split into prediction maps and datadescs by flags.

usage: postprocess.py <raw-dir> <out-dir> <sdk-mp-src-game-dir>
"""
import os
import re
import sys
import json
import collections
import subprocess

import sdkparse

CXXFILT = '/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'
MODULES = ['server_srv', 'server', 'client', 'engine_srv', 'engine']
TWINS = {'server': 'server_srv', 'engine': 'engine_srv'}

SEND_TO_RECV = {
    'SendPropInt': 'RecvPropInt', 'SendPropFloat': 'RecvPropFloat', 'SendPropVector': 'RecvPropVector',
    'SendPropVectorXY': 'RecvPropVectorXY', 'SendPropString': 'RecvPropString', 'SendPropStringT': 'RecvPropString',
    'SendPropDataTable': 'RecvPropDataTable', 'SendPropBool': 'RecvPropBool', 'SendPropEHandle': 'RecvPropEHandle',
    'SendPropTime': 'RecvPropTime', 'SendPropArray3': 'RecvPropArray3', 'InternalSendPropArray': 'InternalRecvPropArray',
    'SendPropIntWithMinusOneFlag': 'RecvPropIntWithMinusOneFlag', 'SendPropPredictableId': 'RecvPropPredictableId',
    'SendPropUtlVector': 'RecvPropUtlVector', 'SendPropAngle': 'RecvPropFloat', 'SendPropQAngles': 'RecvPropVector',
}
# Recv builder -> (index of the proxy argument after the hidden return slot, default proxy name)
RECV_DEFAULT_PROXY = {
    'RecvPropFloat': (4, 'RecvProxy_FloatToFloat'), 'RecvPropVector': (4, 'RecvProxy_VectorToVector'),
    'RecvPropVectorXY': (4, 'RecvProxy_VectorXYToVectorXY'), 'RecvPropString': (4, 'RecvProxy_StringToString'),
    'RecvPropDataTable': (4, 'DataTableRecvProxy_StaticDataTable'), 'RecvPropEHandle': (3, 'RecvProxy_IntToEHandle'),
    'RecvPropIntWithMinusOneFlag': (3, 'RecvProxy_IntSubOne'),
}
RECVINT_BY_SIZE = {1: 'RecvProxy_Int32ToInt8', 2: 'RecvProxy_Int32ToInt16', 4: 'RecvProxy_Int32ToInt32',
                   8: 'RecvProxy_Int64ToInt64'}
SEND_PROXY_COUNTERPART = {
    'SendProxy_FloatToFloat': 'RecvProxy_FloatToFloat', 'SendProxy_VectorToVector': 'RecvProxy_VectorToVector',
    'SendProxy_StringToString': 'RecvProxy_StringToString', 'SendProxy_EHandleToInt': 'RecvProxy_IntToEHandle',
    'SendProxy_PredictableIdToInt': 'RecvProxy_IntToPredictableId', 'SendProxy_IntAddOne': 'RecvProxy_IntSubOne',
    'SendProxy_ShortAddOne': 'RecvProxy_ShortSubOne', 'SendProxy_SimulationTime': 'RecvProxy_SimulationTime',
}


def demangle(names):
    names = sorted(set(n for n in names if n))
    if not names:
        return {}
    out = subprocess.run([CXXFILT], input='\n'.join(names), capture_output=True, text=True).stdout.split('\n')
    return dict(zip(names, out))


def short(dm):
    """'ns::Cls::Fn(args) const' -> 'ns::Cls::Fn'."""
    if not dm:
        return None
    depth, cut = 0, len(dm)
    for i, c in enumerate(dm):
        if c in '<':
            depth += 1
        elif c in '>':
            depth -= 1
        elif c == '(' and depth == 0:
            cut = i
            break
    return dm[:cut]


def funcs(o, path=()):
    """Yield (path, func-dict) for every function reference in a record."""
    if isinstance(o, dict):
        if 'addr' in o and path and path[-1] in ('proxy', 'dt_proxy', 'array_length_proxy', 'func', 'callback',
                                                 'completion', 'create_fn', 'create_event_fn', 'callbacks'):
            yield path, o
            return
        for k, v in o.items():
            yield from funcs(v, path + (k,))
    elif isinstance(o, list):
        for i, v in enumerate(o):
            yield from funcs(v, path + ((path[-1] if path else ''),))


def aligned_pairs(a, b):
    """Records of module a and its twin b that describe the same object."""
    def by(lst, key):
        out = collections.defaultdict(list)
        for r in lst:
            out[key(r)].append(r)
        return {k: v[0] for k, v in out.items() if len(v) == 1}
    for kind, key in (('sendtables', lambda r: r['name']), ('recvtables', lambda r: r['name']),
                      ('datamaps', lambda r: (r['cls'], r.get('base'), len(r['fields']))),
                      ('convars', lambda r: (r['name'], r['kind'])), ('factories', lambda r: r['classname']),
                      ('serverclasses', lambda r: r['name']), ('clientclasses', lambda r: r['name'])):
        A, B = by(a.get(kind, []), key), by(b.get(kind, []), key)
        for k in A.keys() & B.keys():
            yield kind, A[k], B[k]


def twin_names(dst, src):
    votes = collections.defaultdict(collections.Counter)
    for kind, x, y in aligned_pairs(dst, src):
        fx, fy = list(funcs(x)), list(funcs(y))
        if len(fx) != len(fy):
            continue
        for (px, ox), (py, oy) in zip(fx, fy):
            if px == py and 'sym' in oy and ox['addr'] not in ('import',):
                votes[ox['addr']][oy['sym']] += 1
        for k in ('sym', 'var_sym'):
            if y.get(k) and not x.get(k):
                x[k] = y[k]
                x[k + '_from'] = 'twin'
    names = {a: c.most_common(1)[0][0] for a, c in votes.items() if len(c) == 1}
    n = 0
    for _, o in funcs(dst):
        if 'sym' not in o and o['addr'] in names:
            o['sym'] = names[o['addr']]
            o['sym_from'] = 'twin'
            n += 1
    # initializer (source file) names: align by the ConVar/datamap/table names each initializer builds
    def content(mod):
        c = collections.defaultdict(set)
        for kind in ('convars', 'datamaps', 'sendtables', 'factories'):
            for r in mod.get(kind, []):
                t = r.get('tu')
                if t:
                    c[t['init']].add((kind, r.get('name') or r.get('cls') or r.get('classname')))
        return c
    cd, cs = content(dst), content(src)
    inv = collections.defaultdict(set)
    for i, items in cs.items():
        for it in items:
            inv[it].add(i)
    init_map = {}
    for i, items in cd.items():
        cnt = collections.Counter(j for it in items for j in inv.get(it, ()))
        if cnt:
            j, hits = cnt.most_common(1)[0]
            if hits >= max(1, len(items) // 2):
                init_map[i] = j
    src_names = src.get('init_names') or []

    def fix(t):
        if t and 'fn' not in t and t['init'] in init_map and init_map[t['init']] < len(src_names):
            fn = src_names[init_map[t['init']]]
            t['fn'] = fn
            t['fn_from'] = 'twin'
            if fn.startswith('_GLOBAL__sub_I_'):
                t['file'] = fn[len('_GLOBAL__sub_I_'):]
    for kind in ('convars', 'datamaps', 'sendtables', 'recvtables', 'factories', 'serverclasses', 'clientclasses'):
        for r in dst.get(kind, []):
            fix(r.get('tu'))
    return n, len(init_map)


def name_client(cl, srv, sdk_blocks):
    sp = {}
    for t in srv['sendtables']:
        for p in t['props']:
            sp[(t['name'], p['name'])] = p
    builder_votes = collections.defaultdict(collections.Counter)
    proxy_votes = collections.defaultdict(collections.Counter)
    for t in cl['recvtables']:
        for p in t['props']:
            b = (p.get('builder') or {}).get('func') or {}
            q = sp.get((t['name'], p['name']))
            if not q or not b:
                continue
            qb = short(q['builder']['func'].get('sym_dm')) if q.get('builder', {}).get('func') else None
            if qb in SEND_TO_RECV:
                builder_votes[b['addr']][SEND_TO_RECV[qb]] += 1
            pr = p.get('proxy') or p.get('dt_proxy')
            qp = q.get('proxy') or q.get('dt_proxy')
            if pr and qp and qp.get('sym_dm'):
                proxy_votes[pr['addr']][short(qp['sym_dm'])] += 1
    bnames = {}
    for a, c in builder_votes.items():
        n, k = c.most_common(1)[0]
        if k >= 0.6 * sum(c.values()):
            bnames[a] = n
    # default proxies from builder default arguments
    pnames = {}
    raw_default = collections.defaultdict(collections.Counter)
    int_default = collections.defaultdict(collections.Counter)
    for t in cl['recvtables']:
        for p in t['props']:
            b = p.get('builder') or {}
            bn = bnames.get((b.get('func') or {}).get('addr'))
            if not bn:
                continue
            args = [int(x, 16) for x in b.get('args', [])]
            if bn in RECV_DEFAULT_PROXY and len(args) > RECV_DEFAULT_PROXY[bn][0]:
                raw_default[bn][args[RECV_DEFAULT_PROXY[bn][0]]] += 1
            if bn == 'RecvPropInt' and len(args) > 4 and args[4] == 0 and p.get('proxy'):
                int_default[args[2]][p['proxy']['addr']] += 1
    for bn, c in raw_default.items():
        v, k = c.most_common(1)[0]
        if k >= 3:
            pnames['0x%x' % (v - 0x10000000)] = RECV_DEFAULT_PROXY[bn][1]
    for size, c in int_default.items():
        if size in RECVINT_BY_SIZE and len(c) == 1:
            pnames[next(iter(c))] = RECVINT_BY_SIZE[size]
    # explicit proxies named in the SDK's client tables for the same table and prop
    sdk_votes = collections.defaultdict(collections.Counter)
    sdk_recv = {}
    for blk in sdk_blocks:
        if blk['kind'] == 'recv' and blk['table']:
            for e in blk['entries']:
                if e.get('proxy') and e.get('name'):
                    sdk_recv.setdefault((blk['table'], e['name']), e['proxy'])
    for t in cl['recvtables']:
        for p in t['props']:
            pr = p.get('proxy') or p.get('dt_proxy')
            n = sdk_recv.get((t['name'], p['name']))
            if pr and n:
                sdk_votes[pr['addr']][n] += 1
    sdk_names = {}
    for a, c in sdk_votes.items():
        n, k = c.most_common(1)[0]
        if a not in pnames and k >= 0.6 * sum(c.values()):
            sdk_names[a] = n
    standard = re.compile(r'SendProxy_(U?Int\d+ToInt\d+|FloatToFloat|VectorToVector|DataTableToDataTable|'
                          r'StringToString|StringT_To_String|AngleToFloat|Color32ToInt32?|Empty)$')
    guesses = {}
    for a, c in proxy_votes.items():
        if a in pnames or a in sdk_names:
            continue
        mapped = collections.Counter()
        for n, k in c.items():
            if n in SEND_PROXY_COUNTERPART:
                mapped[SEND_PROXY_COUNTERPART[n]] += k
            elif n and not standard.match(n):
                mapped[n.replace('SendProxy_', 'RecvProxy_')] += k
        g = dict(server_proxies=dict(c))
        if mapped:
            g['guess'] = mapped.most_common(1)[0][0]
        guesses[a] = g
    nb = ng = nd = ns = 0
    for t in cl['recvtables']:
        for p in t['props']:
            for q in [p] + ([p['array_prop']] if 'array_prop' in p else []):
                b = (q.get('builder') or {}).get('func')
                if b and b['addr'] in bnames:
                    b['name'] = bnames[b['addr']]
                    b['name_from'] = 'server correlation'
                    nb += 1
                for k in ('proxy', 'dt_proxy'):
                    pr = q.get(k)
                    if not pr:
                        continue
                    if pr['addr'] in pnames:
                        pr['name'] = pnames[pr['addr']]
                        pr['name_from'] = 'builder default argument'
                        nd += 1
                    elif pr['addr'] in sdk_names:
                        pr['name'] = sdk_names[pr['addr']]
                        pr['name_from'] = 'SDK 2013 MP client table'
                        ns += 1
                    elif pr['addr'] in guesses:
                        pr.update(guesses[pr['addr']])
                        ng += 1
    return dict(builders=bnames, default_proxies=pnames, sdk_proxies=sdk_names, proxy_guesses=len(guesses),
                named_builders=nb, named_defaults=nd, named_from_sdk=ns, guessed=ng)


def classify_maps(mod):
    """Without symbols, a map is a prediction map if any field in its baseMap tree uses a prediction-only
    flag (FTYPEDESC_INSENDTABLE/PRIVATE/NOERRORCHECK/OVERRIDE) or a tolerance; m_PredMap only links to
    other m_PredMaps."""
    maps = [m for m in mod['datamaps'] if not m.get('kind')]
    if not maps:
        return collections.Counter(m['kind'] for m in mod['datamaps'])
    parent = {m['addr']: m['addr'] for m in maps}

    def find(a):
        while parent[a] != a:
            parent[a] = parent[parent[a]]
            a = parent[a]
        return a
    for m in maps:
        b = m.get('base_addr')
        if b in parent:
            parent[find(m['addr'])] = find(b)
    pred_roots = {find(m['addr']) for m in maps
                  if any(f['flags'] & 0x780 or 'tolerance' in f for f in m['fields'])}
    for m in maps:
        m['kind'] = 'pred' if find(m['addr']) in pred_roots else 'datadesc'
        m['kind_from'] = 'flags of baseMap tree'
    return collections.Counter(m['kind'] for m in mod['datamaps'])


def add_short_names(mod):
    syms = set()
    for _, o in funcs(mod):
        if 'sym' in o:
            syms.add(o['sym'])
    for kind in ('convars', 'datamaps', 'sendtables', 'recvtables', 'serverclasses'):
        for r in mod.get(kind, []):
            for k in ('sym', 'var_sym'):
                if r.get(k):
                    syms.add(r[k])
            for f in r.get('fields', []):
                if f.get('ops', {}).get('sym'):
                    syms.add(f['ops']['sym'])
    dm = demangle(syms)
    for _, o in funcs(mod):
        o.pop('sym_dm', None)
        if 'sym' in o and 'name' not in o:
            o['name'] = short(dm.get(o['sym'], o['sym']))
            if o['sym'] in ('<ret0>',):
                o['name'] = None

    def record(o):
        for k in ('sym', 'var_sym'):
            o.pop(k + '_dm', None)
            if isinstance(o.get(k), str):
                d = dm.get(o[k], o[k])
                o[('name' if k == 'sym' else 'var') + '_dm'] = short(d) if k == 'sym' else d
    for kind in ('convars', 'datamaps', 'sendtables', 'recvtables', 'serverclasses'):
        for r in mod.get(kind, []):
            record(r)
            for f in r.get('fields', []):
                if 'ops' in f:
                    record(f['ops'])


def dump(mod, path):
    """One record per line so that git diffs stay readable."""
    with open(path, 'w') as f:
        f.write('{\n')
        items = list(mod.items())
        for i, (k, v) in enumerate(items):
            f.write(json.dumps(k) + ': ')
            if isinstance(v, list) and v and isinstance(v[0], dict):
                f.write('[\n' + ',\n'.join(json.dumps(r, separators=(',', ':')) for r in v) + '\n]')
            else:
                f.write(json.dumps(v, separators=(',', ':')))
            f.write(',\n' if i + 1 < len(items) else '\n')
        f.write('}\n')


def strip_addrs(o):
    if isinstance(o, dict):
        return {k: strip_addrs(v) for k, v in o.items()
                if k not in ('addr', 'base_addr', 'sym', 'sym_from', 'var_sym', 'var_sym_from', 'name_dm', 'var_dm',
                             'caller', 'args', 'tu', 'list_index', 'inline_pc', 'extra_data', 'kind_from')}
    if isinstance(o, list):
        return [strip_addrs(v) for v in o]
    return o


def twin_diff(a, b):
    """Records that differ between a stripped module and its symbol-rich twin, ignoring addresses."""
    out = {}
    for kind in ('sendtables', 'recvtables', 'datamaps', 'convars', 'factories', 'serverclasses', 'clientclasses'):
        key = (lambda r: r.get('name') or r.get('cls') or r.get('classname') or r.get('var_sym'))
        A = collections.defaultdict(list)
        B = collections.defaultdict(list)
        for r in a.get(kind, []):
            A[key(r)].append(json.dumps(strip_addrs(r), sort_keys=True))
        for r in b.get(kind, []):
            B[key(r)].append(json.dumps(strip_addrs(r), sort_keys=True))
        diff = dict(only_stripped=sorted(str(k) for k in A.keys() - B.keys()),
                    only_twin=sorted(str(k) for k in B.keys() - A.keys()),
                    changed=sorted(str(k) for k in A.keys() & B.keys() if sorted(A[k]) != sorted(B[k])),
                    same=sum(1 for k in A.keys() & B.keys() if sorted(A[k]) == sorted(B[k])))
        out[kind] = diff
    return out


def main():
    raw, out, sdk = sys.argv[1], sys.argv[2], sys.argv[3]
    os.makedirs(out, exist_ok=True)
    mods = {m: json.load(open(os.path.join(raw, m + '.json'))) for m in MODULES}
    stats = {}
    for dst, src in TWINS.items():
        stats[dst] = dict(zip(('funcs_named', 'inits_mapped'), twin_names(mods[dst], mods[src])))
    sdk_blocks, _, _ = sdkparse.parse_tree(sdk)
    stats['client'] = name_client(mods['client'], mods['server_srv'], sdk_blocks)
    for m in MODULES:
        stats.setdefault(m, {})['map_kinds'] = dict(classify_maps(mods[m]))
        add_short_names(mods[m])
        mods[m]['module'] = os.path.basename(mods[m]['module'])
    # server.so is server_srv.so's listen-server twin: keep it in scratch, commit only the differences
    dump(mods['server'], os.path.join(raw, 'server.named.json'))
    dump(twin_diff(mods['server'], mods['server_srv']), os.path.join(out, 'server_vs_server_srv.json'))
    for m in MODULES:
        if m != 'server':
            dump(mods[m], os.path.join(out, m + '.json'))
    json.dump(stats, open(os.path.join(out, 'naming_stats.json'), 'w'), indent=1)
    print(json.dumps({k: {kk: vv for kk, vv in v.items() if kk not in ('builders', 'default_proxies', 'sdk_proxies')}
                      for k, v in stats.items()}, indent=1))


if __name__ == '__main__':
    main()
