"""Read Black Mesa's loose files and Valve VPK/BSP data without extracting the depot."""
import json
import lzma
import math
import re
import struct
import sys
from pathlib import Path

DEPOT = Path("/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362891/26768221/bms")
OUT = Path("/Volumes/Expansion/mac-ports/blackmesa-work/playtest")
MAP_NAME = re.compile(r"[a-z0-9_]+")
TOKEN = re.compile(rb'//[^\n]*|"(?:\\.|[^"\\])*"|[{}]')


class VPK:
    def __init__(self, path):
        self.path = path
        self.entries = {}
        with path.open("rb") as stream:
            magic, version, size = struct.unpack("<III", stream.read(12))
            if magic != 0x55AA1234 or version not in (1, 2):
                raise ValueError(f"Unknown VPK format in {path}")
            if version == 2:
                stream.read(16)
            self.data_offset = stream.tell() + size
            tree = stream.read(size)
        cursor = 0

        def string():
            nonlocal cursor
            end = tree.index(0, cursor)
            value = tree[cursor:end].decode("utf-8")
            cursor = end + 1
            return value

        while extension := string():
            while directory := string():
                while name := string():
                    crc, preload, archive, offset, size, sentinel = struct.unpack_from(
                        "<IHHIIH", tree, cursor
                    )
                    cursor += 18
                    if sentinel != 0xFFFF:
                        raise ValueError(f"Bad VPK entry in {path}")
                    key = f"{name}.{extension}"
                    if directory != " ":
                        key = f"{directory}/{key}"
                    self.entries[key.casefold()] = (
                        tree[cursor:cursor + preload], archive, offset, size
                    )
                    cursor += preload

    def read(self, name, offset=0, size=None):
        preload, archive, start, length = self.entries[name.casefold()]
        total = len(preload) + length
        size = total - offset if size is None else size
        if offset < 0 or size < 0 or offset + size > total:
            raise ValueError(f"Read outside VPK entry {name}")
        prefix = preload[offset:offset + size]
        if len(prefix) == size:
            return prefix
        if archive == 0x7FFF:
            path = self.path
            start += self.data_offset
        else:
            path = self.path.with_name(self.path.name.removesuffix("_dir.vpk") + f"_{archive:03d}.vpk")
        with path.open("rb") as stream:
            stream.seek(start + max(offset - len(preload), 0))
            data = stream.read(size - len(prefix))
        if len(data) + len(prefix) != size:
            raise ValueError(f"Truncated VPK entry {name}")
        return prefix + data


class Content:
    def __init__(self, root):
        self.root = root
        self.packed = {}
        for path in sorted(root.glob("*_dir.vpk")):
            vpk = VPK(path)
            self.packed.update(dict.fromkeys(vpk.entries, vpk))

    def read(self, name, offset=0, size=None):
        loose = self.root / name
        if loose.is_file():
            with loose.open("rb") as stream:
                stream.seek(offset)
                return stream.read() if size is None else stream.read(size)
        return self.packed[name.casefold()].read(name, offset, size)


def entities(content, name):
    path = f"maps/{name}.bsp"
    magic, version, offset, size, lump_version, unpacked = struct.unpack(
        "<4s5I", content.read(path, 0, 24)
    )
    if magic != b"VBSP" or not 19 <= version <= 21:
        raise ValueError(f"Unknown BSP format for {name}")
    data = content.read(path, offset, size)
    if data.startswith(b"LZMA"):
        expected, packed = struct.unpack_from("<II", data, 4)
        # The Source envelope stores five LZMA1 property bytes before the stream.
        data = lzma.decompress(data[12:17] + struct.pack("<Q", expected) + data[17:17 + packed],
                               format=lzma.FORMAT_ALONE)
        if len(data) != expected or (unpacked and unpacked != expected):
            raise ValueError(f"Bad entity lump length for {name}")
    values = None
    for match in TOKEN.finditer(data):
        token = match[0]
        if token == b"{":
            values = []
        elif token == b"}":
            if values is None or len(values) % 2:
                raise ValueError(f"Bad entity in {name}")
            yield dict(zip(values[::2], values[1::2]))
            values = None
        elif token.startswith(b'"') and values is not None:
            values.append(token[1:-1].decode("latin1"))


def vector(value):
    try:
        parts = [float(part) for part in value.split()]
        if len(parts) == 3 and all(math.isfinite(part) for part in parts):
            return parts
    except ValueError:
        pass
    return None


def viewpoints(content, name):
    result = [{"kind": "spawn", "name": "Actual spawn or map camera"}]
    starts, landmarks, extras = [], [], []
    for entity in entities(content, name):
        kind = entity.get("classname", "")
        position = vector(entity.get("origin", ""))
        if position is None:
            continue
        point = {
            "kind": kind,
            "name": entity.get("targetname") or kind,
            "origin": position,
            "angles": vector(entity.get("angles", "")) or [0, 0, 0],
        }
        if kind.startswith("info_player_"):
            starts.append(point)
        elif kind == "info_landmark":
            landmarks.append(point)
        elif kind in ("point_viewcontrol", "info_observer_point", "info_target", "path_track"):
            extras.append(point)
    result.extend(starts[:1])
    result.extend(landmarks)
    for point in extras:
        placed = [p for p in result if "origin" in p]
        if all(math.dist(p["origin"], point["origin"]) > 160 for p in placed):
            result.append(point)
        if sum(p in extras for p in result) == 3:
            break
    return result


def inventory(content):
    listed = [line.strip() for line in content.read("maplist.txt").decode().splitlines()
              if MAP_NAME.fullmatch(line.strip())]
    chapters = []
    for path in sorted(content.root.glob("cfg/chapter*.cfg"), key=lambda p: int(p.stem[7:])):
        commands = re.findall(r"^\s*map\s+([a-z0-9_]+)", path.read_text(), re.M)
        chapters.append({"chapter": int(path.stem[7:]), "maps": [
            {"map": name, "in_depot": f"maps/{name}.bsp" in content.packed
             or (content.root / f"maps/{name}.bsp").is_file()} for name in commands
        ]})
    bsp_names = {Path(p).stem for p in content.packed if re.fullmatch(r"maps/[a-z0-9_]+\.bsp", p)}
    bsp_names.update(p.stem for p in (content.root / "maps").glob("*.bsp"))
    ordered = dict.fromkeys(listed)
    for chapter in chapters:
        ordered.update(dict.fromkeys(m["map"] for m in chapter["maps"] if m["in_depot"]))
    ordered.update(dict.fromkeys(sorted(bsp_names)))
    resolved = []
    for name in ordered:
        map_chapter = [chapter["chapter"] for chapter in chapters
                       if any(m["map"] == name for m in chapter["maps"])]
        resolved.append({"map": name, "maplist": name in listed, "chapters": map_chapter,
                         "views": viewpoints(content, name) if name in bsp_names else []})
    return {"chapters": chapters, "maps": resolved}


if __name__ == "__main__":
    content = Content(DEPOT)
    root = OUT / "retail-26768221"
    root.mkdir(parents=True, exist_ok=True)
    if sys.argv[1:] == ["qml"]:
        for key in sorted(content.packed):
            if key.startswith("ui/") and key.endswith(".qml"):
                target = root / "qml" / key
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(content.read(key))
    else:
        (root / "viewpoints.json").write_text(json.dumps(inventory(content), indent=2) + "\n")
