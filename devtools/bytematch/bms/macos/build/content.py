"""Read Black Mesa's loose files and Valve VPK archives without extracting them."""
import struct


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
