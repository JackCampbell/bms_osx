"""List the files in a VPK directory file (v1/v2): path, archive index, size."""
import struct, sys
def entries(path):
    with open(path, 'rb') as f:
        sig, ver, tree = struct.unpack('<III', f.read(12))
        assert sig == 0x55aa1234, path
        if ver == 2: f.read(16)
        def cstr():
            b = bytearray()
            while (c := f.read(1)) != b'\0': b += c
            return b.decode('latin1')
        while (ext := cstr()):
            while (d := cstr()):
                while (n := cstr()):
                    crc, pre, arc, off, ln, term = struct.unpack('<IHHIIH', f.read(18))
                    f.read(pre)
                    p = (d.strip() + '/' if d.strip() else '') + n + '.' + ext
                    yield p, arc, ln + pre
for vpk in sys.argv[1:]:
    for p, arc, ln in entries(vpk):
        print(f"{p}\t{arc}\t{ln}")
