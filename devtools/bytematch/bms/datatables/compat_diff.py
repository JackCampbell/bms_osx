#!/usr/bin/env python3
"""Compare two extract.py output directories, ignoring ELF addresses and initializer provenance."""

import argparse
import collections
import json
import math
from pathlib import Path

from postprocess import classify_maps


# Function symbols, when available, are compared separately from registration data.
CALLABLES = {
    'proxy', 'dt_proxy', 'array_length_proxy', 'callback', 'completion',
    'create_fn', 'create_event_fn', 'func', 'callbacks',
}
METADATA = {
    'addr', 'base_addr', 'sym', 'sym_dm', 'var_sym', 'var_sym_dm', 'tu',
    'builder', 'flag_names', 'list_index', 'kind_from', 'cls_note',
}
KEYS = {
    'sendtables': ('name',),
    'recvtables': ('name',),
    'datamaps': ('cls', 'kind'),
    'convars': ('name', 'kind'),
    'factories': ('classname',),
    'serverclasses': ('name',),
    'clientclasses': ('name',),
}
BOUNDS = (
    ('has_min', 'min'), ('has_max', 'max'),
    ('has_comp_min', 'comp_min'), ('has_comp_max', 'comp_max'),
)


def normalized(value):
    if isinstance(value, list):
        return [normalized(item) for item in value]
    if isinstance(value, float) and math.isnan(value):
        return 'NaN'
    if not isinstance(value, dict):
        return value
    excluded = METADATA | {'extra_data'}
    # RecvProp constructors leave this storage untouched for non-string props.
    if value.get('type') != 'DPT_String':
        excluded.add('string_size')
    for has_bound, bound in BOUNDS:
        if value.get(has_bound) is False:
            excluded.add(bound)
    result = {}
    for key, item in value.items():
        if key in excluded or key == 'parent_array' and item is None:
            continue
        if key in CALLABLES:
            if isinstance(item, list):
                result[key] = len(item)
            elif item:
                result[key] = {k: item[k] for k in ('virtual', 'vtable_offset', 'adj') if k in item}
            else:
                result[key] = None
        else:
            result[key] = normalized(item)
    if value.get('extra_data') is not None:
        result['has_extra_data'] = True
    return result


def changes(retail, rebuilt, path=()):
    if retail == rebuilt:
        return
    if isinstance(retail, dict) and isinstance(rebuilt, dict):
        for key in sorted(retail.keys() | rebuilt.keys()):
            if key not in retail or key not in rebuilt:
                yield [(*path, key), retail.get(key), rebuilt.get(key)]
            else:
                yield from changes(retail[key], rebuilt[key], (*path, key))
    elif isinstance(retail, list) and isinstance(rebuilt, list) and len(retail) == len(rebuilt):
        for index, (left, right) in enumerate(zip(retail, rebuilt)):
            yield from changes(left, right, (*path, index))
    else:
        yield [path, retail, rebuilt]


def describe(record):
    return {key: record[key] for key in ('addr', 'sym', 'var_sym', 'tu') if record.get(key)}


def group(records, keys):
    by_key = collections.defaultdict(list)
    for record in records:
        if not record.get('lazy_static'):
            by_key[tuple(record.get(key) for key in keys)].append(record)
    return by_key


def pair(left, right):
    """Pair equal duplicate records first, then pair the remaining records in extractor order."""
    remaining = []
    right = [(record, normalized(record)) for record in right]
    for record in left:
        value = normalized(record)
        for i, (other, other_value) in enumerate(right):
            if value == other_value:
                yield record, right.pop(i)[0], []
                break
        else:
            remaining.append((record, value))
    for (record, value), (other, other_value) in zip(remaining, right):
        yield record, other, list(changes(value, other_value))
    for record, value in remaining[len(right):]:
        yield record, None, [[(), value, None]]
    for record, value in right[len(remaining):]:
        yield None, record, [[(), None, value]]


def callable_deltas(left, right, addresses, path=()):
    if isinstance(left, list) and isinstance(right, list):
        # A structural difference may shift indices. Compare functions on corresponding props.
        for i, (a, b) in enumerate(zip(left, right)):
            if a.get('name') == b.get('name'):
                yield from callable_deltas(a, b, addresses, (*path, i))
    elif isinstance(left, dict) and isinstance(right, dict):
        for key in sorted(left.keys() & right.keys() - METADATA):
            a, b = left[key], right[key]
            if key in CALLABLES:
                aa = a if isinstance(a, list) else [a]
                bb = b if isinstance(b, list) else [b]
                for i, (x, y) in enumerate(zip(aa, bb)):
                    if not x or not y:
                        continue
                    symbols = []
                    for value, mapping in zip((x, y), addresses):
                        address = value.get('addr')
                        symbols.append(mapping.get(address, set()) | ({value['sym']} if value.get('sym') else set()))
                    status = 'unresolved' if not all(symbols) else 'same' if symbols[0] & symbols[1] else 'different'
                    yield status, [(*path, key, *([i] if isinstance(a, list) else [])),
                                   x.get('addr'), y.get('addr'), *map(sorted, symbols)]
            elif isinstance(a, (dict, list)):
                yield from callable_deltas(a, b, addresses, (*path, key))


def load_symbols(path):
    symbols = collections.defaultdict(set)
    if path and path.is_file():
        for line in path.read_text().splitlines():
            if not line.strip() or line.lstrip().startswith('#'):
                continue
            address, symbol, *_ = line.split()
            symbols[hex(int(address, 16))].add(symbol)
    return symbols


def compare(left, right, addresses):
    result = {}
    for module in (left, right):
        classify_maps(module)
    for kind, keys in KEYS.items():
        a = group(left[kind], keys)
        b = group(right[kind], keys)
        delta = []
        call_counts = collections.Counter()
        calls = []
        for key in sorted(a.keys() | b.keys(), key=repr):
            for record, other, diff in pair(a[key], b[key]):
                if diff:
                    delta.append([key, describe(record or {}), describe(other or {}), diff])
                for status, detail in callable_deltas(record, other, addresses):
                    call_counts[status] += 1
                    if status != 'same':
                        calls.append([status, key, detail])
        result[kind] = dict(retail=sum(map(len, a.values())), rebuilt=sum(map(len, b.values())),
                            delta=delta, callable_counts=call_counts, callable_deltas=calls)
        if kind in {'serverclasses', 'clientclasses'}:
            order = [[item['name'] for item in module[kind]] for module in (left, right)]
            if order[0] != order[1]:
                result[kind]['order'] = order
    result['lazy_static_symbols'] = [sorted(r['var_sym'] for r in module['convars'] if r.get('lazy_static'))
                                     for module in (left, right)]
    result['initializer_errors'] = [module['init_errors'] for module in (left, right)]
    return result


def link_classes(server, client):
    """Mirror CGameServer::AssignClassIds and CBaseClientState::LinkClasses."""
    by_name = {}
    duplicates = []
    for cls in client['clientclasses']:
        name = cls['name'].lower()
        if name in by_name:
            duplicates.append(cls['name'])
        by_name.setdefault(name, cls)
    rows = []
    for class_id, sent in enumerate(server['serverclasses']):
        received = by_name.get(sent['name'].lower())
        rows.append(dict(id=class_id, name=sent['name'], send_table=sent['table'],
                         recv_table=received['table'] if received else None,
                         table_matches=received is not None and
                         sent['table'].lower() == received['table'].lower()))
    return dict(classes=rows, duplicate_client_names=duplicates)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('retail', type=Path)
    parser.add_argument('rebuilt', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--retail-symbols', type=Path, help='optional <module>.map files, ADDR SYMBOL per line')
    parser.add_argument('--rebuilt-symbols', type=Path, help='optional <module>.map files, ADDR SYMBOL per line')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    for path in sorted(args.retail.glob('*.json')):
        counterpart = args.rebuilt / path.name
        if not counterpart.is_file():
            print(f'{path.stem}: missing rebuilt extraction')
            continue
        maps = [load_symbols(directory / (path.stem + '.map') if directory else None)
                for directory in (args.retail_symbols, args.rebuilt_symbols)]
        result = compare(json.loads(path.read_text()), json.loads(counterpart.read_text()), maps)
        (args.output / path.name).write_text(json.dumps(result, indent=1) + '\n')
        print(f'{path.stem}: ' + ', '.join(
            f'{kind} {len(data["delta"])}/{data["retail"]} changed'
            + (', order differs' if 'order' in data else '')
            for kind, data in result.items() if kind in KEYS and (data['retail'] or data['rebuilt'])))

    for module in ('server', 'server_srv'):
        pairs = [(root / (module + '.json'), root / 'client.json')
                 for root in (args.retail, args.rebuilt)]
        if not all(path.is_file() for pair in pairs for path in pair):
            continue
        retail, rebuilt = [link_classes(*(json.loads(path.read_text()) for path in pair))
                           for pair in pairs]
        path = args.output / (module + '.class-ids.json')
        path.write_text(json.dumps(dict(retail=retail, rebuilt=rebuilt, equal=retail == rebuilt),
                                   indent=1) + '\n')


if __name__ == '__main__':
    main()
