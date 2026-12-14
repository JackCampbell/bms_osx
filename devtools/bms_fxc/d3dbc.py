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
