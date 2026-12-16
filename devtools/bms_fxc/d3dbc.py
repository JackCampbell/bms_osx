"""Small helpers for D3D9 shader bytecode (CTAB, comment tokens)."""
import struct


def comments(code):
    """Yield (fourcc, payload) for every comment token."""
    pos = 4
    while pos + 4 <= len(code):
        token, = struct.unpack_from("<I", code, pos)
        if token & 0xFFFF == 0xFFFE:
            n = token >> 16
            yield code[pos + 4:pos + 8], code[pos + 8:pos + 4 + 4 * n]
            pos += 4 + 4 * n
        else:
            return


def ctab(code):
    for fourcc, payload in comments(code):
        if fourcc == b"CTAB":
            return payload
    return None


def cstr(buf, off):
    return buf[off:buf.index(b"\0", off)].decode("latin-1")


def creator(code):
    table = ctab(code)
    if table is None:
        return None
    size, creator_off, version, nconst, const_off, flags, target_off = struct.unpack_from("<7I", table)
    return cstr(table, creator_off), cstr(table, target_off), flags


REGSETS = {0: "b", 1: "i", 2: "c", 3: "s"}
CLASSES = {0: "scalar", 1: "vector", 2: "matrix_rows", 3: "matrix_columns", 4: "object", 5: "struct"}


def constants(code):
    """[(name, register, count, class, rows, columns, elements)] from the CTAB."""
    table = ctab(code)
    if table is None:
        return []
    _, _, _, count, offset, _, _ = struct.unpack_from("<7I", table)
    out = []
    for i in range(count):
        name_off, regset, index, regcount, _, type_off, _ = struct.unpack_from("<IHHHHII", table, offset + 20 * i)
        klass, kind, rows, columns, elements, _, _ = struct.unpack_from("<HHHHHHI", table, type_off)
        out.append((cstr(table, name_off), f"{REGSETS[regset]}{index}", regcount, CLASSES.get(klass, klass), rows, columns, elements))
    return out
