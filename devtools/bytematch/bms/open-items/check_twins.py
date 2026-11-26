#!/usr/bin/env python3
"""Compare stripped Linux modules with their symbolled twins using round-4 semfp.

Run with the survey's behavior directory on PYTHONPATH and BMS_LINUX_TOOLS
pointing at devtools/bytematch/bms/linux. Arguments are build game directory,
retail depot, strict report.py result directory and the symbol survey map directory.
"""
import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path
import re

import semfp
from semfp import fm
import plan
import report


PAIRS = {
    'engine': ('engine_srv', 'bin'),
    'client': ('server_srv', 'bms/bin'),
}


class Binary(semfp.Bin):
    def name_at(self, address):
        names = self.T['at'].get(address)
        if names and address not in self.T['plt']:
            return min(names, key=lambda name: (name.startswith('_ZL'), len(name), name))
        name = super().name_at(address)
        if not name.startswith('addr:'):
            return name
        code = self.code(address, 4)
        if code and code[0] == 0x8b and code[2:] == b'\x24\xc3':
            # mov reg, [esp]; ret. Recover GCC's stripped PIC thunks so
            # semfp can resolve GOT loads made through the returned register.
            registers = {0x04: 'ax', 0x0c: 'cx', 0x14: 'dx', 0x1c: 'bx',
                         0x2c: 'bp', 0x34: 'si', 0x3c: 'di'}
            register = registers.get(code[1])
            if register:
                return f'__x86.get_pc_thunk.{register}'
        return name


def fingerprint_diff(left, right, left_fn, right_fn, *, code_only=False):
    left_fp, right_fp = left.fp(*left_fn), right.fp(*right_fn)
    left_keys, right_keys = set(left_fp), set(right_fp)
    left_expanded, left_inlined = semfp.expand(left, left_fp, right_keys, semfp.DEPTH)
    right_expanded, right_inlined = semfp.expand(right, right_fp, left_keys, semfp.DEPTH)
    left_only = left_keys - right_expanded - left_inlined
    right_only = right_keys - left_expanded - right_inlined
    if code_only:
        left_only = {k for k in left_only if not k.startswith('data:')}
        right_only = {k for k in right_only if not k.startswith('data:')}
    # An unnamed call cannot establish agreement. Keep it even if inlining
    # expansion found an empty or fully shared fingerprint.
    left_only.update(k for k in left_keys if k.startswith('call:addr:'))
    right_only.update(k for k in right_keys if k.startswith('call:addr:'))
    counts = {}
    if not left_inlined and not right_inlined:
        counts = {
            k: [left_fp[k], right_fp[k]] for k in sorted(left_keys & right_keys)
            if left_fp[k] != right_fp[k] and not k.startswith('call:')
            and not (code_only and k.startswith('data:'))
        }
    return dict(left_only=sorted(left_only), right_only=sorted(right_only), counts=counts)


def agrees(diff):
    return not any(diff.values())


def indexed_rows(path, normalize):
    rows = defaultdict(list)
    for row in json.loads(path.read_text()):
        if row['retail'] and row['status'] in ('named_diff', 'exact'):
            rows[row['obj'], normalize(row['name'])].append(row)
    return rows


def retail_function(binary, row):
    address = int(row['retail'], 16)
    matches = [fn for fn in binary.names[row['name']] if fn[0] == address]
    if len(matches) == 1 and binary.code(*matches[0]):
        return matches[0]
    return None


def shared_client_objects(source):
    def files(project, makefile):
        return {
            (source / project / path).resolve()
            for path in plan.parse(source, project, makefile)['sources']
        }

    client = files('game/client', 'client_linux32_bms.mak')
    server = files('game/server', 'server_linux32_srv_bms.mak')
    shared = source / 'game/shared'
    return {
        path.with_suffix('.o').name for path in client & server if shared in path.parents
    }


def client_name_normalizer(shared):
    aliases = defaultdict(set)
    pattern = re.compile(r'^[ \t]*#[ \t]*define[ \t]+(C\w+)[ \t]+(C_\w+)[ \t]*(?://.*)?$', re.M)
    for path in shared.rglob('*'):
        if path.suffix in ('.h', '.cpp'):
            for server, client in pattern.findall(path.read_text(errors='replace')):
                aliases[f'{len(client)}{client}'].add(f'{len(server)}{server}')
    replacements = {name: next(iter(values)) for name, values in aliases.items() if len(values) == 1}
    spellings = re.compile('|'.join(sorted(replacements, key=len, reverse=True)))

    def normalize(name):
        if replacements and name.startswith('_Z'):
            # The length prefix is part of the Itanium class spelling.
            name = spellings.sub(lambda match: replacements[match.group()], name)
        return fm.norm(name)

    return normalize


def check(module, game, retail, results, maps, shared_objects, normalize):
    twin, directory = PAIRS[module]
    map_paths = [str(maps / f'{module}.lnx.map.r3g'), *report.extra_maps(module)]
    stripped = Binary(str(retail / directory / f'{module}.so'), map_paths)
    symbolled = Binary(str(retail / directory / f'{twin}.so'))
    ours = Binary(str(game / directory / f'{module}.so'))
    ours_twin = Binary(str(game / directory / f'{twin}.so'))
    rows = indexed_rows(results / f'{module}.json', normalize)
    twin_rows = indexed_rows(results / f'{twin}.json', normalize)
    details = []
    for key, copies in rows.items():
        for row in copies:
            if row['status'] != 'named_diff':
                continue
            if module == 'client' and row['obj'] not in shared_objects:
                continue
            detail = dict(name=row['name'], obj=row['obj'], retail=row['retail'])
            details.append(detail)
            counterparts = twin_rows[key]
            if not counterparts:
                detail['status'] = 'no twin'
                continue
            if len(copies) != 1 or len(counterparts) != 1:
                detail['status'] = 'ambiguous name and object'
                continue
            other = counterparts[0]
            detail['twin'] = other['retail']
            if row['name'] != other['name']:
                detail['twin_name'] = other['name']
            fr = retail_function(stripped, row)
            ft = retail_function(symbolled, other)
            fo = ours.lookup(row['name'])
            fu = ours_twin.lookup(other['name'])
            if not all((fr, ft, fo, fu)):
                detail['status'] = 'missing or ambiguous linked function'
                continue
            if other['status'] != 'exact':
                strong = fingerprint_diff(ours_twin, symbolled, fu, ft)
                if not agrees(strong):
                    detail.update(status='twin fails strong check', strong=strong)
                    continue
            retail_diff = fingerprint_diff(stripped, symbolled, fr, ft, code_only=True)
            ours_diff = fingerprint_diff(ours, ours_twin, fo, fu)
            if not agrees(retail_diff):
                detail.update(status='retail fingerprints differ', retail_diff=retail_diff, ours_diff=ours_diff)
            elif agrees(ours_diff):
                detail['status'] = 'agree'
            else:
                detail.update(status='review', ours_diff=ours_diff)
    return dict(counts=Counter(row['status'] for row in details), functions=details)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for argument in ('game', 'retail', 'results', 'maps'):
        parser.add_argument(argument, type=Path)
    parser.add_argument('--src', type=Path, default=Path(__file__).resolve().parents[4],
                        help='source checkout with generated Linux BMS makefiles')
    args = parser.parse_args()
    source = args.src.resolve()
    shared_objects = shared_client_objects(source)
    client_names = client_name_normalizer(source / 'game/shared')
    print(json.dumps({
        module: check(module, args.game, args.retail, args.results, args.maps,
                      shared_objects, client_names if module == 'client' else fm.norm)
        for module in PAIRS
    }, indent=2))


if __name__ == '__main__':
    main()
