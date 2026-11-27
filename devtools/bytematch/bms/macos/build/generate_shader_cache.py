#!/usr/bin/env python3
"""Merge the retail factory cache and macOS ToGL recordings.

Capture with -gl_trace_shader_links and keep stdout and the glshaders.cfg
written at shutdown. The trace includes pairs that the in-memory cache may
have discarded before shutdown. The saved cache supplies first-draw state.
Each distinct recorded state gets a row, since one program can have several
Metal pipelines. Pass recordings in discovery order for reproducible output.

The factory cache is older than the shipped shaders (retail rejects its root
key), so some of its rows name static combos that no longer exist. Pass
--shaders hl2/hl2_misc_dir.vpk to drop rows that the .vcs files cannot load.
"""

import argparse
import re
import struct
from pathlib import Path


ROOT = 'GLShaderCache-20261112-01'
FIELDS = ('vs', 'ps', 'vs_static', 'ps_static', 'vs_dynamic', 'ps_dynamic')
TOKEN = re.compile(r'\s+|//[^\n]*|"(?:\\+"|[^"\n])*"|[{}]')
SHADER = re.compile(r'[a-zA-Z0-9_]+')
DRAW = re.compile(r'[0-9a-fA-F]+(?: [0-9a-fA-F]+){33}(?:(?: [0-9a-fA-F]+){16})?')


def tokens(path):
    text = path.read_text()
    offset = 0
    while offset < len(text):
        match = TOKEN.match(text, offset)
        if match is None:
            raise ValueError(f'{path}: invalid KeyValues token at offset {offset}')
        offset = match.end()
        value = match.group()
        if not value.isspace() and not value.startswith('//'):
            yield value.strip('"')


def read_cache(path, expected_root):
    values = tokens(path)
    if next(values, '') != expected_root or next(values, '') != '{':
        raise ValueError(f'{path}: expected a {expected_root} cache')
    for entry in values:
        if entry == '}':
            if next(values, None) is None:
                return
            break
        if not entry.isdecimal() or next(values, '') != '{':
            break
        fields = {}
        for field in values:
            if field == '}':
                break
            if field not in (*FIELDS, 'draw') or field in fields:
                raise ValueError(f'{path}: invalid field {field!r} in entry {entry}')
            fields[field] = next(values, '')
        if not all(field in fields for field in FIELDS):
            raise ValueError(f'{path}: missing shader fields in entry {entry}')
        draw = fields.get('draw', '')
        if draw and not DRAW.fullmatch(draw):
            raise ValueError(f'{path}: invalid draw state in entry {entry}')
        yield tuple(fields[field] for field in FIELDS), draw
    raise ValueError(f'{path}: invalid or incomplete cache')


def read_links(path):
    traced = False
    with path.open(errors='replace') as source:
        for line in source:
            _, marker, record = line.partition('GL_LINK_STATUS ')
            if not marker:
                continue
            traced = True
            _, _, status, vs, vs_static, vs_dynamic, ps, ps_static, ps_dynamic = record.split()
            # ToGL also links built-in shaders that have no loadable VCS label.
            if status == '1' and SHADER.fullmatch(vs) and SHADER.fullmatch(ps):
                yield (vs, ps, vs_static, ps_static, vs_dynamic, ps_dynamic), ''
    if not traced:
        raise ValueError(f'{path}: no GL_LINK_STATUS records')


def vpk_files(path):
    """Yield each file name in a VPK directory with the location of its data."""
    with path.open('rb') as source:
        signature, version, tree_size = struct.unpack('<III', source.read(12))
        if signature != 0x55aa1234 or version not in (1, 2):
            raise ValueError(f'{path}: not a VPK directory')
        header_size = 12 if version == 1 else 28
        source.seek(header_size)
        tree = source.read(tree_size)
    offset = 0

    def text():
        nonlocal offset
        end = tree.index(b'\0', offset)
        value = tree[offset:end].decode('latin-1')
        offset = end + 1
        return value

    while extension := text():
        while directory := text():
            while name := text():
                _, preload, archive, start, length, _ = struct.unpack_from('<IHHIIH', tree, offset)
                offset += 18
                head = tree[offset:offset + preload]
                offset += preload
                if archive == 0x7fff:
                    data, start = path, start + header_size + tree_size
                else:
                    data = path.with_name(path.name.replace('_dir.vpk', f'_{archive:03}.vpk'))
                yield f'{directory}/{name}.{extension}'.lower(), (head, data, start, length)


class ShaderFiles:
    """The static combos present in the shipped version 5 and 6 .vcs files."""

    def __init__(self, directories):
        self.files = {}
        for directory in directories:
            for name, entry in vpk_files(directory):
                self.files.setdefault(name, entry)
        self.cache = {}

    def read(self, entry):
        head, path, start, length = entry
        if not length:
            return head
        with path.open('rb') as source:
            source.seek(start)
            return head + source.read(length)

    def statics(self, name):
        """Return (dynamic combo count, static combo IDs), or None if unknown."""
        if name not in self.cache:
            self.cache[name] = None
            for directory in ('vsh', 'psh', 'fxc'):
                entry = self.files.get(f'shaders/{directory}/{name}.vcs')
                if entry:
                    data = self.read(entry)
                    version, _, dynamic, _, _, count, _ = struct.unpack_from('<7i', data)
                    if version in (5, 6):
                        # The last record only marks the end of the file.
                        ids = {struct.unpack_from('<I', data, 28 + 8 * i)[0] for i in range(count - 1)}
                        if version == 6:
                            offset = 28 + 8 * count
                            aliases, = struct.unpack_from('<I', data, offset)
                            for i in range(aliases):
                                alias, source = struct.unpack_from('<II', data, offset + 4 + 8 * i)
                                if source in ids:
                                    ids.add(alias)
                        self.cache[name] = dynamic, ids
                    break
        return self.cache[name]

    def can_load(self, pair):
        vs, ps, vs_static, ps_static = pair[:4]
        for name, static in ((vs, vs_static), (ps, ps_static)):
            known = self.statics(name.lower())
            if known and static // known[0] not in known[1]:
                return False
        return True


def merge(entries, indices, pairs, shaders=None):
    for pair, draw in pairs:
        vs, ps, *combos = pair
        # The retail cache also contains built-in shaders with placeholder labels.
        if vs.startswith('undefined<>:') or ps.startswith('undefined<>:'):
            continue
        if not SHADER.fullmatch(vs) or not SHADER.fullmatch(ps):
            raise ValueError(f'invalid shader name in {pair}')
        combo_ids = tuple(map(int, combos))
        if not all(0 <= combo <= 2**31 - 1 for combo in combo_ids):
            raise ValueError(f'invalid shader combo in {pair}')
        if shaders and not shaders.can_load((vs, ps, *combo_ids)):
            continue
        key = (vs.lower(), ps.lower(), *combo_ids)
        states = indices.setdefault(key, {})
        draw = draw.lower()
        if draw in states or (not draw and states):
            continue
        entry = ((vs, ps, *combo_ids), draw)
        # Different draw states for a single program warm different Metal pipelines.
        if '' in states:
            index = states.pop('')
            entries[index] = entry
        else:
            index = len(entries)
            entries.append(entry)
        states[draw] = index


def write_cache(path, entries):
    with path.open('w', encoding='ascii', newline='\n') as output:
        output.write(f'// Generated by generate_shader_cache.py.\n"{ROOT}"\n{{\n')
        for index, (pair, draw) in enumerate(entries, start=1):
            output.write(f'\t"{index}"\n\t{{\n')
            for field, value in zip(FIELDS, pair):
                output.write(f'\t\t"{field}" "{value}"\n')
            if draw:
                output.write(f'\t\t"draw" "{draw}"\n')
            output.write('\t}\n')
        output.write('}\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--factory', type=Path, required=True, help='retail Linux glbaseshaders.cfg')
    parser.add_argument('--seed', type=Path, help='prior macOS factory cache, kept first in warm-up order')
    parser.add_argument('--trace', type=Path, action='append', default=[], help='ToGL stdout log')
    parser.add_argument('--capture', type=Path, action='append', default=[], help='recorded glshaders.cfg')
    parser.add_argument('--shaders', type=Path, action='append', default=[],
                        help='shipped *_dir.vpk holding shaders; drop rows naming missing static combos')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    entries = []
    indices = {}
    try:
        shaders = ShaderFiles(args.shaders) if args.shaders else None
        if args.seed:
            merge(entries, indices, read_cache(args.seed, ROOT), shaders)
        for trace in args.trace:
            merge(entries, indices, read_links(trace), shaders)
        for capture in args.capture:
            merge(entries, indices, read_cache(capture, ROOT), shaders)
        merge(entries, indices, read_cache(args.factory, 'GLShaderCache-20250608-01'), shaders)
        write_cache(args.output, entries)
    except (OSError, ValueError, struct.error) as error:
        parser.exit(1, f'{error}\n')
    print(f'{len(indices)} pairs, {len(entries)} entries, '
          f'{sum(bool(draw) for _, draw in entries)} with draw state')


if __name__ == '__main__':
    main()
