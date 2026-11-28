"""Minimal read-only reader for Valve VPK archives (version 1 and 2)."""
import struct
from pathlib import Path


class Archive:
    def __init__(self, directory: Path):
        self.path = Path(directory)
        data = self.path.read_bytes()
        signature, version, tree_size = struct.unpack_from("<III", data, 0)
        if signature != 0x55AA1234 or version not in (1, 2):
            raise ValueError(f"{self.path} is not a VPK directory file")
        offset = 12 if version == 1 else 28
        self.data_start = offset + tree_size
        self.data = data
        self.entries = {}

        def string():
            nonlocal offset
            end = data.index(b"\0", offset)
            value = data[offset:end].decode("utf-8", "replace")
            offset = end + 1
            return value

        while True:
            extension = string()
            if not extension:
                break
            while True:
                folder = string()
                if not folder:
                    break
                while True:
                    stem = string()
                    if not stem:
                        break
                    _crc, preload, index, start, length, _term = struct.unpack_from("<IHHIIH", data, offset)
                    offset += 18
                    head = data[offset:offset + preload]
                    offset += preload
                    name = stem + ("" if extension == " " else "." + extension)
                    if folder != " ":
                        name = folder + "/" + name
                    self.entries[name.lower()] = (head, index, start, length)

    def names(self):
        return self.entries.keys()

    def read(self, name: str) -> bytes:
        head, index, start, length = self.entries[name.lower()]
        if not length:
            return head
        if index == 0x7FFF:
            return head + self.data[self.data_start + start:self.data_start + start + length]
        part = self.path.with_name(self.path.name.replace("_dir.vpk", f"_{index:03d}.vpk"))
        with open(part, "rb") as handle:
            handle.seek(start)
            return head + handle.read(length)
