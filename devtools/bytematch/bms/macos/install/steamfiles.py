"""Steam's file formats used by the macOS install tools: appinfo.vdf (v29), text VDF (.acf, libraryfolders.vdf),
depot manifests (DepotDownloader's .manifest files), plus the Steam paths and process checks.
"""
import hashlib
import os
import struct
import subprocess
from pathlib import Path

STEAM = Path.home() / 'Library/Application Support/Steam'
APPINFO = STEAM / 'appcache/appinfo.vdf'
APPINFO_MAGIC = 0x07564429  # v29: keys are indices into a string table at the end of the file

# Binary VDF value types
MAP, STRING, INT32, FLOAT32, UINT64, END, INT64 = 0, 1, 2, 3, 7, 8, 10
_FIXED = {INT32: '<i', FLOAT32: '<f', UINT64: '<Q', INT64: '<q'}


class AppInfo:
    """appinfo.vdf as a list of apps; each app keeps its header fields and its key/value tree.

    A tree is a list of [type, key, value] where value is a list (MAP), str (STRING) or a number. Unchanged apps
    are written back from their original bytes.
    """

    def __init__(self, data):
        magic, self.universe, table = struct.unpack_from('<IIq', data, 0)
        if magic != APPINFO_MAGIC:
            raise ValueError('appinfo.vdf version %#x, expected %#x' % (magic, APPINFO_MAGIC))
        count, = struct.unpack_from('<I', data, table)
        self.strings, i = [], table + 4
        for _ in range(count):
            end = data.index(b'\0', i)
            self.strings.append(data[i:end].decode('utf-8', 'surrogateescape'))
            i = end + 1
        if i != len(data):
            raise ValueError('appinfo.vdf: %d bytes after the string table' % (len(data) - i))
        self.apps, i = [], 16
        while True:
            appid, = struct.unpack_from('<I', data, i)
            if appid == 0:
                break
            size, = struct.unpack_from('<I', data, i + 4)
            start, end = i + 8, i + 8 + size
            body = data[start + 60:end]
            if hashlib.sha1(body).digest() != data[start + 40:start + 60]:
                raise ValueError('appinfo.vdf: app %d has a wrong binary SHA-1' % appid)
            tree, j = self._read(data, start + 60)
            if j != end:
                raise ValueError('appinfo.vdf: app %d ends at %d, its size says %d' % (appid, j, end))
            self.apps.append({'appid': appid, 'header': data[start:start + 60], 'raw': body, 'tree': tree})
            i = end
        if i + 4 != table:
            raise ValueError('appinfo.vdf: string table at %d, apps end at %d' % (table, i + 4))

    @classmethod
    def load(cls, path):
        return cls(Path(path).read_bytes())

    def _read(self, data, i):
        items = []
        while True:
            kind = data[i]
            i += 1
            if kind == END:
                return items, i
            key = self.strings[struct.unpack_from('<I', data, i)[0]]
            i += 4
            if kind == MAP:
                value, i = self._read(data, i)
            elif kind == STRING:
                end = data.index(b'\0', i)
                value = data[i:end].decode('utf-8', 'surrogateescape')
                i = end + 1
            elif kind in _FIXED:
                value, = struct.unpack_from(_FIXED[kind], data, i)
                i += struct.calcsize(_FIXED[kind])
            else:
                raise ValueError('appinfo.vdf: value type %d at %d' % (kind, i))
            items.append([kind, key, value])

    def _write(self, items, index):
        out = bytearray()
        for kind, key, value in items:
            if key not in index:
                index[key] = len(self.strings)
                self.strings.append(key)
            out += bytes([kind]) + struct.pack('<I', index[key])
            if kind == MAP:
                out += self._write(value, index)
            elif kind == STRING:
                out += value.encode('utf-8', 'surrogateescape') + b'\0'
            else:
                out += struct.pack(_FIXED[kind], value)
        return bytes(out + bytes([END]))

    def app(self, appid):
        return next((a for a in self.apps if a['appid'] == appid), None)

    def encode_tree(self, tree):
        index = {s: n for n, s in reversed(list(enumerate(self.strings)))}
        return self._write(tree, index)

    def set_tree(self, app, tree):
        """Replace an app's tree: new binary body, size, binary SHA-1 and text SHA-1 (the header keeps the change
        number, token, state and update time)."""
        body = self.encode_tree(tree)
        header = bytearray(app['header'])
        header[16:36] = hashlib.sha1(text_vdf(tree, escape=True).encode('utf-8', 'surrogateescape')).digest()
        header[40:60] = hashlib.sha1(body).digest()
        app.update(header=bytes(header), raw=body, tree=tree)

    def dump(self):
        out = bytearray(struct.pack('<IIq', APPINFO_MAGIC, self.universe, 0))
        for app in self.apps:
            out += struct.pack('<II', app['appid'], 60 + len(app['raw'])) + app['header'] + app['raw']
        out += struct.pack('<I', 0)
        struct.pack_into('<q', out, 8, len(out))
        out += struct.pack('<I', len(self.strings))
        for s in self.strings:
            out += s.encode('utf-8', 'surrogateescape') + b'\0'
        return bytes(out)


def find(tree, *path):
    """The [type, key, value] entry at a key path, or None."""
    entry = None
    for key in path:
        items = tree if entry is None else entry[2]
        if not isinstance(items, list):
            return None
        entry = next((e for e in items if e[1] == key), None)
        if entry is None:
            return None
    return entry


def text_vdf(items, depth=0, escape=False):
    """Valve's text KeyValues layout: tabs, '"key"\\t\\t"value"' lines, braces on their own lines."""
    out = []
    pad = '\t' * depth
    for item in items:
        kind, key, value = item[0], item[1], item[2]
        if escape:
            key = key.replace('\\', '\\\\').replace('"', '\\"')
        if kind == MAP:
            out.append('%s"%s"\n%s{\n%s%s}\n' % (pad, key, pad, text_vdf(value, depth + 1, escape), pad))
        else:
            value = str(value)
            if escape:
                value = value.replace('\\', '\\\\').replace('"', '\\"')
            out.append('%s"%s"\t\t"%s"\n' % (pad, key, value))
    return ''.join(out)


def parse_text_vdf(text):
    """Text VDF (no escapes, as Steam writes .acf and libraryfolders.vdf) to [MAP|STRING, key, value] items."""
    tokens, i = [], 0
    while i < len(text):
        c = text[i]
        if c == '"':
            end = text.index('"', i + 1)
            tokens.append(text[i + 1:end])
            i = end + 1
        elif c in '{}':
            tokens.append(c)
            i += 1
        else:
            i += 1

    def block(pos):
        items = []
        while pos < len(tokens) and tokens[pos] != '}':
            key = tokens[pos]
            if tokens[pos + 1] == '{':
                value, pos = block(pos + 2)
                items.append([MAP, key, value])
                pos += 1
            else:
                items.append([STRING, key, tokens[pos + 1]])
                pos += 2
        return items, pos

    return block(0)[0]


def manifest_files(path):
    """Files of a depot manifest saved by DepotDownloader (Valve's binary format, decrypted names):
    {relative path: (size, sha1 hex)}; directories are left out."""
    data = Path(path).read_bytes()
    magic, length = struct.unpack_from('<II', data, 0)
    if magic != 0x71F617D0:
        raise ValueError('%s: not a depot manifest' % path)
    files = {}
    for field, mapping in _protobuf(data[8:8 + length]):
        if field != 1:
            continue
        entry = dict(_protobuf(mapping))
        if entry.get(3, 0) & 64:  # directory
            continue
        name = entry[1].decode('utf-8', 'surrogateescape').replace('\\', '/')
        files[name] = (entry.get(2, 0), entry.get(5, b'').hex())
    return files


def _protobuf(data):
    i = 0
    while i < len(data):
        key, i = _varint(data, i)
        field, wire = key >> 3, key & 7
        if wire == 0:
            value, i = _varint(data, i)
        elif wire == 2:
            n, i = _varint(data, i)
            value, i = data[i:i + n], i + n
        elif wire in (1, 5):
            n = 8 if wire == 1 else 4
            value, i = data[i:i + n], i + n
        else:
            raise ValueError('protobuf wire type %d' % wire)
        yield field, value


def _varint(data, i):
    value = shift = 0
    while True:
        byte = data[i]
        i += 1
        value |= (byte & 0x7f) << shift
        shift += 7
        if byte < 0x80:
            return value, i


def sha1_file(path):
    h = hashlib.sha1()
    with open(path, 'rb') as stream:
        for block in iter(lambda: stream.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def steam_processes():
    """(pid, executable) of steam_osx and every process it started."""
    rows = {}
    for line in subprocess.run(['ps', '-axo', 'pid=,ppid=,comm='], capture_output=True, text=True).stdout.splitlines():
        parts = line.strip().split(None, 2)
        if len(parts) == 3:
            rows[parts[0]] = (parts[1], parts[2])
    roots = {pid for pid, (_, exe) in rows.items() if os.path.basename(exe) == 'steam_osx'}
    found = []
    for pid, (_, exe) in rows.items():
        p = pid
        while p in rows and p not in roots and p != '1':
            p = rows[p][0]
        if p in roots:
            found.append((pid, exe))
    return found


def steam_running():
    return any(os.path.basename(exe) == 'steam_osx' for _, exe in steam_processes())
