#!/usr/bin/env python3
"""Read retail Black Mesa VCS v5/v6 shader archives straight from the game VPKs."""
import bz2
import lzma
from pathlib import Path
import struct
import sys


sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from vpkdir import archive_path, entries

GAME = Path("/Volumes/Expansion/SteamLibrary/steamapps/common/Black Mesa")


def read_shader_archives(depot):
    # SearchPaths in the retail gameinfo puts BMS before HL2, then the platform archives.
    directories = [directory for name in ("bms", "hl2", "platform")
                   for directory in sorted((depot / name).glob("*_dir.vpk"))]
    for directory in directories:
        for name, index, preload, position, size in entries(directory):
            if not name.lower().startswith("shaders/fxc/") or not name.lower().endswith(".vcs"):
                continue
            archive = archive_path(str(directory), index)
            with open(archive, "rb") as stream:
                stream.seek(position)
                contents = stream.read(size)
            if len(contents) != size:
                raise ValueError(f"{name}: short VPK read")
            yield Path(name).stem.lower(), directory.name, preload + contents


def decompress(kind, data):
    if kind == 0:
        return bz2.decompress(data)
    if kind == 0x80000000:
        return data
    if kind != 0x40000000:
        raise ValueError(f"unknown compression 0x{kind:x}")
    signature, plain_size, packed_size, properties, dictionary = struct.unpack_from("<4sIIBI", data)
    if signature != b"LZMA" or packed_size != len(data) - 17:
        raise ValueError("invalid Valve LZMA block")
    pb, remainder = divmod(properties, 45)
    lp, lc = divmod(remainder, 9)
    decoder = lzma.LZMADecompressor(format=lzma.FORMAT_RAW, filters=[
        {"id": lzma.FILTER_LZMA1, "dict_size": dictionary, "lc": lc, "lp": lp, "pb": pb}
    ])
    output = decoder.decompress(data[17:], max_length=plain_size)
    if len(output) != plain_size:
        raise ValueError("short Valve LZMA block")
    return output


def layout(data):
    """(dynamic count, centroid mask, [(static key, start, end)], [(alias key, target key)])."""
    version, _, dynamic_count, _, centroid, record_count, _ = struct.unpack_from("<7I", data)
    if version not in (5, 6) or not dynamic_count or not record_count:
        raise ValueError(f"unsupported VCS header, version {version}")
    records = [struct.unpack_from("<II", data, 28 + 8 * i) for i in range(record_count)]
    alias_offset = 28 + 8 * record_count
    aliases = []
    if version == 6:
        count, = struct.unpack_from("<I", data, alias_offset)
        aliases = [struct.unpack_from("<II", data, alias_offset + 4 + 8 * i) for i in range(count)]
        alias_offset += 4 + 8 * count
    spans = []
    for (key, start), (_, end) in zip(records, records[1:]):
        if not alias_offset <= start < end <= len(data):
            raise ValueError("invalid static combo offset")
        spans.append((key, start, end))
    return dynamic_count, centroid, spans, aliases


def static_combo(data, key, start, end, dynamic_count):
    """{dynamic combo: bytecode} for one static combo record."""
    combos = {}
    while start + 4 <= end:
        size, = struct.unpack_from("<I", data, start)
        start += 4
        if size == 0xFFFFFFFF:
            return combos
        kind, size = size & 0xC0000000, size & 0x3FFFFFFF
        if size > end - start:
            raise ValueError("compressed block extends beyond static combo")
        block = decompress(kind, data[start:start + size])
        start += size
        cursor = 0
        view = memoryview(block)
        while cursor < len(block):
            index, length = struct.unpack_from("<II", block, cursor)
            cursor += 8
            if length < 8 or length % 4 or cursor + length > len(block):
                raise ValueError("invalid D3D bytecode length")
            bytecode = bytes(view[cursor:cursor + length])
            if bytecode[-4:] != b"\xff\xff\x00\x00":
                raise ValueError("missing D3D shader end token")
            # The engine accepts both relative and absolute combo IDs.
            index = index - key * dynamic_count if index >= key * dynamic_count else index
            if index >= dynamic_count or index in combos:
                raise ValueError(f"invalid or duplicate dynamic combo {index}")
            combos[index] = bytecode
            cursor += length
    raise ValueError("missing static combo end marker")


def iter_static(data):
    """Yield (static key, {dynamic combo: bytecode}) one record at a time, aliases resolved last."""
    dynamic_count, _, spans, aliases = layout(data)
    for key, start, end in spans:
        yield key, static_combo(data, key, start, end, dynamic_count)
    where = {key: (start, end) for key, start, end in spans}
    for key, target in aliases:
        yield key, static_combo(data, target, *where[target], dynamic_count)


def decode(data):
    dynamic_count, centroid, _, _ = layout(data)
    return dynamic_count, centroid, dict(iter_static(data))


def header(data):
    """(version, total combos, dynamic combos, flags, centroid mask, static records, crc)."""
    return struct.unpack_from("<7I", data)


def load(name, depot=GAME, cache=None):
    """One retail VCS by name; cached under `cache` (a directory) when given."""
    name = name.lower()
    if cache is not None:
        path = Path(cache) / f"{name}.vcs"
        if path.exists():
            return path.read_bytes()
    for directory in [d for sub in ("bms", "hl2", "platform") for d in sorted((depot / sub).glob("*_dir.vpk"))]:
        for entry, index, preload, position, size in entries(directory):
            if entry.lower() != f"shaders/fxc/{name}.vcs":
                continue
            with open(archive_path(str(directory), index), "rb") as stream:
                stream.seek(position)
                data = preload + stream.read(size)
            if cache is not None:
                Path(cache).mkdir(parents=True, exist_ok=True)
                (Path(cache) / f"{name}.vcs").write_bytes(data)
            return data
    raise KeyError(name)
