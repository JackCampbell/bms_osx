#!/usr/bin/env python3
"""Extract retail VCS v5/v6 bytecode and index the shader cache's real pairs."""
import argparse
import bz2
import json
import lzma
from pathlib import Path
import re
import struct
import sys
import zlib

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "smoke"))
from vpkdir import archive_path, entries

WORK = Path("/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-render")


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


def decode(data):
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
    streams = {}
    for (key, start), (_, end) in zip(records, records[1:]):
        if not alias_offset <= start < end <= len(data):
            raise ValueError("invalid static combo offset")
        combos = {}
        while start + 4 <= end:
            size, = struct.unpack_from("<I", data, start)
            start += 4
            if size == 0xFFFFFFFF:
                break
            kind, size = size & 0xC0000000, size & 0x3FFFFFFF
            if size > end - start:
                raise ValueError("compressed block extends beyond static combo")
            block = decompress(kind, data[start:start + size])
            start += size
            cursor = 0
            while cursor < len(block):
                index, length = struct.unpack_from("<II", block, cursor)
                cursor += 8
                if length < 8 or length % 4 or cursor + length > len(block):
                    raise ValueError("invalid D3D bytecode length")
                bytecode = block[cursor:cursor + length]
                if bytecode[-4:] != b"\xff\xff\x00\x00":
                    raise ValueError("missing D3D shader end token")
                # The engine accepts both relative and absolute combo IDs.
                index = index - key * dynamic_count if index >= key * dynamic_count else index
                if index >= dynamic_count or index in combos:
                    raise ValueError(f"invalid or duplicate dynamic combo {index}")
                combos[index] = bytecode
                cursor += length
        else:
            raise ValueError("missing static combo end marker")
        streams[key] = combos
    for key, target in aliases:
        streams[key] = streams[target]
    return dynamic_count, centroid, streams


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("depot", type=Path, help="Retail content directory with bms/ and hl2/")
    parser.add_argument("name", help="New output directory name inside the render build root")
    parser.add_argument("--match", default=".")
    args = parser.parse_args()
    if not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_-]*", args.name):
        parser.error("name must be one directory name")
    out = WORK / args.name
    out.mkdir()
    indices = {}
    failures = {}
    selected = {}
    shadowed = []
    for name, archive, data in read_shader_archives(args.depot):
        if not re.search(args.match, name):
            continue
        if name in selected:
            shadowed.append((name, selected[name], archive, f"{zlib.crc32(data):08x}"))
            continue
        selected[name] = archive
        try:
            dynamic_count, centroid, combos = decode(data)
            unique = {}
            lookup = {}
            with (out / f"{name}.bin").open("wb") as stream:
                stream.write(struct.pack("<I", centroid))
                for static, dynamic in sorted(combos.items()):
                    for offset, code in sorted(dynamic.items()):
                        if code not in unique:
                            unique[code] = len(unique)
                            stream.write(struct.pack("<III", static, offset, len(code)))
                            stream.write(code)
                        lookup[static * dynamic_count + offset] = unique[code]
            indices[name] = lookup
            print(name, len(lookup), len(unique), f"{zlib.crc32(data):08x}", flush=True)
        except (ValueError, KeyError, lzma.LZMAError, OSError, struct.error) as error:
            failures[name] = str(error)
            print(f"{name}: {error}", file=sys.stderr)
    cache = (args.depot / "bms/glbaseshaders.cfg").read_text()
    with (out / "pairs.tsv").open("w") as pairs, (out / "unresolved-pairs.tsv").open("w") as missing:
        for block in re.findall(r"\{([^{}]+)\}", cache):
            values = dict(re.findall(r'"([^"]+)"\s+"([^"]+)"', block))
            key = [values.get(side, "").lower() for side in ("vs", "ps")]
            if not all(key):
                continue
            indices_for_pair = [int(values[f"{side}_static"]) + int(values[f"{side}_dynamic"])
                                for side in ("vs", "ps")]
            vertices = indices.get(key[0], {})
            pixels = indices.get(key[1], {})
            vs, ps = indices_for_pair
            if vs in vertices and ps in pixels:
                print(key[0], vertices[vs], key[1], pixels[ps], file=pairs)
            else:
                print(key[0], vs, key[1], ps, file=missing)
    (out / "shadowed.json").write_text(json.dumps(shadowed, indent=2) + "\n")
    (out / "errors.json").write_text(json.dumps(failures, indent=2) + "\n")
    return int(bool(failures))


if __name__ == "__main__":
    sys.exit(main())
