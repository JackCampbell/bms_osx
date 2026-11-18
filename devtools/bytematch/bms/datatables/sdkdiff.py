#!/usr/bin/env python3
"""Compare the extracted tables against each other and against SDK 2013 MP 0d8dceea.

Writes to <out-dir>:
  send_vs_recv.json       server SendTables vs client RecvTables, ServerClass vs ClientClass
  sdk_tables.json         per network table: props added / removed / rebuilt vs the SDK table of the same name
  sdk_datamaps.json       per datamap: fields added / removed / retyped vs the SDK block for the same class
  convars_new.json        ConVar/ConCommand names absent from the SDK (game modules) or the 2018 leak (engine)
  crowbar_new_classes.md  classes declared in neither the SDK nor the 2018 leak, with every field
  summary.json            the counts quoted in the lane report

usage: sdkdiff.py <json-dir> <sdk-mp-src-dir> <leak-dir> <out-dir>
"""
import os
import re
import sys
import json
import collections

import sdkparse

GAME_MODULES = {'server_srv': 'server', 'client': 'client'}


def load(d, m):
    return json.load(open(os.path.join(d, m + '.json')))


def builder(p):
    b = (p.get('builder') or {}).get('func') or {}
    return b.get('name')


def norm_builder(n):
    """Builder families that map to the same prop type on both sides."""
    if not n:
        return None
    n = n.replace('Recv', 'Send').replace('InternalSendPropArray', 'SendPropArray')
    return {'SendPropModelIndex': 'SendPropInt', 'SendPropStringT': 'SendPropString',
            'SendPropAngle': 'SendPropFloat', 'SendPropQAngles': 'SendPropVector'}.get(n, n)


def multiset(names):
    return collections.Counter(n for n in names if n)


def mark_elements(props):
    """The prop right before a DPT_Array prop is that array's element template."""
    for a, b in zip(props, props[1:]):
        if b['type'] == 'DPT_Array':
            a['_element'] = True
    return props


def pname(p):
    """Prop name with the array-element template suffix removed (servers name it m_x, clients m_x[0])."""
    n = p['name']
    if p.get('_element'):
        n = re.sub(r'\[0\]$', '', n)
    return n


def send_vs_recv(srv, cl):
    st = {t['name']: t for t in srv['sendtables']}
    rt = {t['name']: t for t in cl['recvtables']}
    out = dict(only_server=sorted(st.keys() - rt.keys()), only_client=sorted(rt.keys() - st.keys()), tables={})
    for name in sorted(st.keys() & rt.keys()):
        s, r = st[name], rt[name]
        mark_elements(s['props'])
        mark_elements(r['props'])
        sp = [p for p in s['props'] if 'SPROP_EXCLUDE' not in p['flag_names']]
        a = multiset((pname(p), p['type']) for p in sp)
        b = multiset((pname(p), p['type']) for p in r['props'])
        d = {}
        if a - b:
            d['send_only'] = sorted('%s:%s' % k for k in (a - b).elements())
        if b - a:
            d['recv_only'] = sorted('%s:%s' % k for k in (b - a).elements())
        rp = {(pname(p), p['type']): p for p in r['props']}
        mism = []
        for p in sp:
            q = rp.get((pname(p), p['type']))
            if q and p['type'] == 'DPT_DataTable' and p.get('table') != q.get('table'):
                mism.append(dict(prop=p['name'], send_table=p.get('table'), recv_table=q.get('table')))
            elif q and p.get('inline_table') and q.get('inline_table') and \
                    p['inline_table']['nprops'] != q['inline_table']['nprops']:
                mism.append(dict(prop=p['name'], send_elements=p['inline_table']['nprops'],
                                 recv_elements=q['inline_table']['nprops']))
        if mism:
            d['mismatch'] = mism
        if d:
            out['tables'][name] = d
    sc = {c['name']: c['table'] for c in srv['serverclasses']}
    cc = {c['name']: c['table'] for c in cl['clientclasses']}
    out['serverclass_only'] = sorted(sc.keys() - cc.keys())
    out['clientclass_only'] = sorted(cc.keys() - sc.keys())
    out['class_table_mismatch'] = sorted((k, sc[k], cc[k]) for k in sc.keys() & cc.keys() if sc[k] != cc[k])
    return out


def sdk_index(blocks):
    tables = collections.defaultdict(list)
    maps = collections.defaultdict(list)
    for b in blocks:
        if b['kind'] in ('send', 'recv') and b['table']:
            tables[(b['kind'], b['table'])].append(b)
        elif b['kind'] in ('datadesc', 'pred') and b['cls']:
            maps[(b['kind'], b['cls'])].append(b)
    return tables, maps


def diff_table(t, side, sdk_tables):
    blks = sdk_tables.get((side, t['name']))
    if not blks:
        return None
    ents = [e for b in blks for e in b['entries']]

    def ekey(e):
        n = re.sub(r'\[0\]$', '', e['name'] or '')
        return ('exclude:' + n) if e['macro'] == 'SendPropExclude' else n

    def pkey(p):
        return ('exclude:' + p['name']) if 'SPROP_EXCLUDE' in p['flag_names'] else pname(p)
    sdk_names = set(ekey(e) for e in ents)
    ours = [p for p in mark_elements(t['props']) if p['name'] != 'baseclass']
    have = set(pkey(p) for p in ours)
    d = dict(sdk_file=os.path.relpath(blks[0]['file']).split('mp/src/')[-1])
    if have - sdk_names:
        d['added'] = sorted(have - sdk_names)
    if sdk_names - have:
        d['removed'] = sorted(sdk_names - have)
    by = {}
    for e in ents:
        by.setdefault(ekey(e), e)
    changed = []
    for p in ours:
        e = by.get(pkey(p))
        if not e or e['macro'] in ('SendPropArray', 'SendPropArray3', 'RecvPropArray', 'RecvPropArray3',
                                   'SendPropExclude') or 'SPROP_EXCLUDE' in p['flag_names']:
            continue
        a, b = norm_builder(builder(p)), norm_builder(e['macro'])
        raw = [int(x, 16) for x in (p.get('builder') or {}).get('args', [])]
        bits = None
        if side == 'send' and len(raw) > 3 and a in ('SendPropInt', 'SendPropFloat', 'SendPropVector',
                                                     'SendPropVectorXY'):
            bits = raw[3] - (1 << 32) if raw[3] & 0x80000000 else raw[3]
        if a and b and a != b and builder(p) != 'InternalSendPropArray':
            changed.append(dict(prop=p['name'], bms=builder(p), sdk=e['macro']))
        elif bits is not None and 'bits' in e and bits != e['bits']:
            changed.append(dict(prop=p['name'], bms_bits=bits, sdk_bits=e['bits']))
    if changed:
        d['changed'] = changed
    return d


def diff_map(m, side, sdk_maps):
    kind = m.get('kind') or 'datadesc'
    blks = [b for b in sdk_maps.get((kind, m['cls']), []) if b['side'] in (None, side)]
    if not blks:
        return None
    ents = [e for b in blks for e in b['entries']]
    sdk = {}
    for e in ents:
        sdk.setdefault(e['name'], e)
    ours = {f['name']: f for f in m['fields']}
    d = dict(sdk_file=os.path.relpath(blks[0]['file']).split('mp/src/')[-1])
    added = sorted(ours.keys() - sdk.keys())
    removed = sorted(sdk.keys() - ours.keys())
    if added:
        d['added'] = added
    if removed:
        d['removed'] = removed
    retyped = []
    for n in ours.keys() & sdk.keys():
        st = sdk[n].get('type')
        if st and st.startswith('FIELD_') and st != ours[n]['type'] and ours[n]['type'] != 'FIELD_VOID':
            retyped.append(dict(field=n, bms=ours[n]['type'], sdk=st))
    if retyped:
        d['retyped'] = sorted(retyped, key=lambda x: x['field'])
    return d


def bms_classes(mods):
    """class -> {module: [what]} for every C++ class named by the data."""
    out = collections.defaultdict(lambda: collections.defaultdict(set))
    for mn, mod in mods.items():
        for m in mod['datamaps']:
            out[m['cls']][mn].add(m.get('kind') or 'datadesc')
        for f in mod.get('factories', []):
            if f.get('cls'):
                out[f['cls']][mn].add('factory')
        for s in mod.get('serverclasses', []):
            mm = re.match(r'g_(.+)_ClassReg$', s.get('var_dm') or s.get('name_dm') or '')
            out[mm.group(1) if mm else s['name']][mn].add('serverclass')
        for c in mod.get('clientclasses', []):
            if c.get('cls'):
                out[c['cls']][mn].add('clientclass')
    return out


def class_md(cls, mods, where, tables_by_class):
    lines = ['## %s' % cls, '']
    for mn in sorted(where):
        mod = mods[mn]
        facts = []
        for f in mod.get('factories', []):
            if f.get('cls') == cls:
                facts.append('`%s` (sizeof %s)' % (f['classname'], f.get('size')))
        if facts:
            lines.append('- %s factories: %s' % (mn, ', '.join(facts)))
        for m in mod['datamaps']:
            if m['cls'] != cls:
                continue
            lines.append('- %s %s, base `%s`, %d fields:' % (mn, m.get('kind') or 'datadesc', m.get('base'),
                                                              len(m['fields'])))
            lines.append('')
            lines.append('  | field | type | offset | count | flags | key/input |')
            lines.append('  |---|---|---|---|---|---|')
            for f in m['fields']:
                fl = ' '.join(x.replace('FTYPEDESC_', '') for x in f['flag_names'])
                extra = f.get('external') or ''
                if f.get('func') and f['func'].get('name'):
                    extra += ' -> %s' % f['func']['name']
                if f.get('td'):
                    extra += ' td=%s' % f['td']
                lines.append('  | %s | %s | 0x%x | %d | %s | %s |' % (f['name'], f['type'].replace('FIELD_', ''),
                                                                       f['offset'], f['count'], fl, extra.strip()))
            lines.append('')
        for side, key in (('send', 'sendtables'), ('recv', 'recvtables')):
            for t in mod.get(key, []):
                if tables_by_class.get((mn, t['name'])) != cls:
                    continue
                lines.append('- %s %s `%s`, %d props:' % (mn, 'SendTable' if side == 'send' else 'RecvTable',
                                                          t['name'], t['nprops']))
                lines.append('')
                lines.append('  | prop | type | bits | offset | flags | builder |')
                lines.append('  |---|---|---|---|---|---|')
                for p in t['props']:
                    fl = ' '.join(x.replace('SPROP_', '') for x in p['flag_names'])
                    bits = p.get('bits', '')
                    extra = builder(p) or ''
                    if p.get('table'):
                        extra += ' %s' % p['table']
                    lines.append('  | %s | %s | %s | 0x%x | %s | %s |' % (p['name'], p['type'].replace('DPT_', ''),
                                                                          bits, p['offset'], fl, extra))
                lines.append('')
    return lines


def main():
    jd, sdk_src, leak, out = sys.argv[1:5]
    os.makedirs(out, exist_ok=True)
    mods = {m: load(jd, m) for m in ('server_srv', 'client', 'engine', 'engine_srv')}
    blocks, sdk_convars, sdk_classes = sdkparse.parse_tree(os.path.join(sdk_src, 'game'))
    _, pub_convars, pub_classes = sdkparse.parse_tree(os.path.join(sdk_src, 'public'))
    sdk_classes |= pub_classes
    sdk_convars |= pub_convars
    # The leak carries Valve's HL1:Source game code; Crowbar reuses many of its class names for new code,
    # so classes found only under hl1/ directories are reported separately.
    leak_classes, leak_convars, hl1_classes = set(), set(), set()
    for sub in ('game', 'public', 'engine', 'common', 'tier0', 'tier1', 'tier2', 'tier3', 'vstdlib', 'materialsystem',
                'datacache', 'vgui2', 'vguimatsurface', 'filesystem', 'inputsystem', 'soundsystem', 'replay'):
        p = os.path.join(leak, sub)
        if os.path.isdir(p):
            _, cv, cl = sdkparse.parse_tree(p, skip=r'/hl1(/|$)')
            leak_convars |= cv
            leak_classes |= cl
    for d, subdirs, _ in os.walk(os.path.join(leak, 'game')):
        if os.path.basename(d) == 'hl1':
            hl1_classes |= sdkparse.parse_tree(d)[2]
    tables, maps = sdk_index(blocks)
    summary = {}

    svr = send_vs_recv(mods['server_srv'], mods['client'])
    json.dump(svr, open(os.path.join(out, 'send_vs_recv.json'), 'w'), indent=1)
    summary['send_vs_recv'] = dict(common=len(set(t['name'] for t in mods['server_srv']['sendtables']) &
                                              set(t['name'] for t in mods['client']['recvtables'])),
                                   only_server=len(svr['only_server']), only_client=len(svr['only_client']),
                                   tables_with_differences=len(svr['tables']),
                                   serverclass_only=len(svr['serverclass_only']),
                                   clientclass_only=len(svr['clientclass_only']),
                                   class_table_mismatch=len(svr['class_table_mismatch']))

    td = {}
    for mn, side, key in (('server_srv', 'send', 'sendtables'), ('client', 'recv', 'recvtables')):
        res = {'in_sdk': {}, 'not_in_sdk': []}
        for t in mod_tables(mods[mn], key):
            d = diff_table(t, side, tables)
            if d is None:
                res['not_in_sdk'].append(t['name'])
            elif len(d) > 1:
                res['in_sdk'][t['name']] = d
        n_in = len(mod_tables(mods[mn], key)) - len(res['not_in_sdk'])
        summary['sdk_tables_' + mn] = dict(total=len(mod_tables(mods[mn], key)), in_sdk=n_in,
                                           in_sdk_changed=len(res['in_sdk']), not_in_sdk=len(res['not_in_sdk']),
                                           props_added=sum(len(d.get('added', [])) for d in res['in_sdk'].values()),
                                           props_removed=sum(len(d.get('removed', [])) for d in res['in_sdk'].values()),
                                           props_rebuilt=sum(len(d.get('changed', [])) for d in res['in_sdk'].values()))
        td[mn] = res
    json.dump(td, open(os.path.join(out, 'sdk_tables.json'), 'w'), indent=1)

    md = {}
    for mn, side in GAME_MODULES.items():
        res = {'in_sdk': {}, 'not_in_sdk': []}
        for m in mods[mn]['datamaps']:
            d = diff_map(m, side, maps)
            key = '%s %s' % (m['cls'], m.get('kind'))
            if d is None:
                res['not_in_sdk'].append(key)
            elif len(d) > 1:
                res['in_sdk'][key] = d
        summary['sdk_datamaps_' + mn] = dict(
            total=len(mods[mn]['datamaps']), not_in_sdk=len(res['not_in_sdk']), in_sdk_changed=len(res['in_sdk']),
            fields_added=sum(len(d.get('added', [])) for d in res['in_sdk'].values()),
            fields_removed=sum(len(d.get('removed', [])) for d in res['in_sdk'].values()),
            fields_retyped=sum(len(d.get('retyped', [])) for d in res['in_sdk'].values()))
        md[mn] = res
    json.dump(md, open(os.path.join(out, 'sdk_datamaps.json'), 'w'), indent=1)

    cv = {}
    for mn in mods:
        ref = (leak_convars | sdk_convars) if mn.startswith('engine') else sdk_convars
        names = [c['name'] for c in mods[mn]['convars'] if c.get('name')]
        new = sorted(set(n for n in names if n not in ref))
        cv[mn] = new
        summary['convars_' + mn] = dict(total=len(names), new=len(new),
                                        sk=sum(1 for n in new if n.startswith('sk_')))
    json.dump(cv, open(os.path.join(out, 'convars_new.json'), 'w'), indent=1)

    classes = bms_classes(mods)
    tables_by_class = {}
    import cppgen
    for mn, mod in mods.items():
        for side in ('send', 'recv'):
            if mod.get(side + 'tables'):
                cls_of, _ = cppgen.table_classes(mod, side)
                for tn, c in cls_of.items():
                    tables_by_class[(mn, tn)] = c
                    classes[c][mn].add(side + 'table')
    new_classes = sorted(c for c in classes if c not in sdk_classes and c not in leak_classes)
    valve_not_sdk = sorted(c for c in classes if c not in sdk_classes and c in leak_classes)
    hl1_names = sorted(c for c in new_classes if c in hl1_classes)
    lines = ['# Classes in Black Mesa data tables that neither SDK 2013 MP 0d8dceea nor the 2018 leak declares', '',
             'Generated by sdkdiff.py. %d classes; %d of them reuse a class name from Valve\'s HL1:Source code '
             '(marked). Offsets are retail (Linux i386).' % (len(new_classes), len(hl1_names)), '']
    for c in new_classes:
        md_lines = class_md(c, mods, classes[c], tables_by_class)
        if c in hl1_classes:
            md_lines[0] += ' (name also in HL1:Source)'
        lines += md_lines
    open(os.path.join(out, 'crowbar_new_classes.md'), 'w').write('\n'.join(lines) + '\n')
    summary['classes'] = dict(total=len(classes), crowbar_new=len(new_classes), valve_not_in_sdk=len(valve_not_sdk),
                              valve_not_in_sdk_list=valve_not_sdk, crowbar_new_with_hl1_name=hl1_names,
                              crowbar_new_by_module={mn: sum(1 for c in new_classes if mn in classes[c])
                                                     for mn in mods})
    summary['crowbar_new_classes'] = new_classes
    json.dump(summary, open(os.path.join(out, 'summary.json'), 'w'), indent=1)
    print(json.dumps({k: v for k, v in summary.items() if k not in ('crowbar_new_classes',)}, indent=1)[:6000])


def mod_tables(mod, key):
    return mod.get(key, [])


if __name__ == '__main__':
    main()
