#!/usr/bin/env python3
"""Rebuild Valve's lib/public/ftol3.obj (MASM 12.00.21210) from retail unitlib.dll bytes.

Every Black Mesa Jenkins PE links lib/public/ftol3.obj explicitly (source_win32_base.vpc), which
places its 0x3cd-byte .text$mn block and 0x82-byte .rdata table into the image and pulls in
__except1 from libcmt.lib. This script extracts those exact bytes from retail unitlib.dll and
emits a clean i386 COFF object with the 24 relocations, 15 public symbols, EXTERN __except1, and
forged @comp.id = 0x00df52da (Masm1200/21210) so the Rich header matches retail as well.
"""
import argparse, os, struct, pefile

DEFAULT_RETAIL = "/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362894/26713286/bin/unitlib.dll"

# Public entry points in .text$mn (offset -> name)
PUBLICS = [
    (0x000, "__ftoui3"),
    (0x00f, "__ftoul3"),
    (0x01e, "__ftol3"),
    (0x02b, "__ftol3_NaN"),
    (0x043, "__ftol3_work"),
    (0x0c9, "__ftol3_common"),
    (0x18b, "__ftol3_arg_error"),
    (0x19d, "__ftol3_except"),
    (0x1e1, "__dtoui3"),
    (0x1f0, "__dtoul3"),
    (0x1ff, "__dtol3"),
    (0x20c, "__dtol3_NaN"),
    (0x229, "__dtol3_work"),
    (0x30e, "__ultod3"),
    (0x39f, "__ltod3"),
]

# Static symbols in .rdata (name -> offset within 0x82-byte .rdata block)
RDATA_SYMS = [
    ("_Int32ToUInt32", 0x00),
    ("_MantissaMask",  0x10),
    ("_IntegerBit",    0x18),
    ("_SignBit64",     0x20),
    ("_MinFP64",       0x28),
    ("_MinInt64",      0x30),
    ("_MaxInt64",      0x38),
    ("_MaxUInt64",     0x40),
    ("_MaxFP32",       0x48),
    ("_MinFP32",       0x50),
    ("_MinSubInexact", 0x58),
    ("_FpExcptTable",  0x60),
    ("_i1075",         0x70),
    ("_i1087",         0x74),
    ("_x0800",         0x78),
    ("_x17FF",         0x7c),
    ("_CWMask",        0x80),
]

# Relocations in .text$mn: (offset, reloc_type, target_sym_name, addend)
# 0x06 = IMAGE_REL_I386_DIR32, 0x14 = IMAGE_REL_I386_REL32
RELOCS = [
    (0x009, 0x06, "_MaxInt64",      0),
    (0x018, 0x06, "_MaxUInt64",     0),
    (0x027, 0x06, "_MaxInt64",      0),
    (0x04c, 0x06, "_MinSubInexact", 0),
    (0x06e, 0x06, "_MinInt64",      0),
    (0x093, 0x06, "_MinFP32",       0),
    (0x0db, 0x06, "_MantissaMask",  0),
    (0x0e3, 0x06, "_IntegerBit",    0),
    (0x0eb, 0x06, "_i1075",         0),
    (0x1af, 0x06, "_FpExcptTable",  0xffffffff),
    (0x1b7, 0x06, "_CWMask",        0),
    (0x1d7, 0x14, "__except1",      0),
    (0x1ea, 0x06, "_MaxInt64",      0),
    (0x1f9, 0x06, "_MaxUInt64",     0),
    (0x208, 0x06, "_MaxInt64",      0),
    (0x244, 0x06, "_MaxFP32",       0),
    (0x281, 0x06, "_MinFP32",       0),
    (0x2bf, 0x06, "_MaxInt64",      0),
    (0x2fb, 0x06, "_MinInt64",      0),
    (0x31e, 0x06, "_Int32ToUInt32", 0),
    (0x32b, 0x06, "_x0800",         0),
    (0x333, 0x06, "_x17FF",         0),
    (0x33b, 0x06, "_i1087",         0),
    (0x3b9, 0x06, "_SignBit64",     0),
]

TEXT_OFF = 0x20
TEXT_LEN = 0x3cd
RDATA_OFF = 0x180
RDATA_LEN = 0x82
COMP_ID_MASM_21210 = 0x00df52da


def build_coff(retail_unitlib, out_path):
    pe = pefile.PE(retail_unitlib, fast_load=True)
    tsec = next(s for s in pe.sections if s.Name.startswith(b".text"))
    rsec = next(s for s in pe.sections if s.Name.startswith(b".rdata"))
    base = pe.OPTIONAL_HEADER.ImageBase
    rdata_va = base + rsec.VirtualAddress + RDATA_OFF

    text = bytearray(tsec.get_data()[TEXT_OFF:TEXT_OFF + TEXT_LEN])
    rdata = bytes(rsec.get_data()[RDATA_OFF:RDATA_OFF + RDATA_LEN])
    assert len(text) == TEXT_LEN and len(rdata) == RDATA_LEN

    # Verify expected instruction opcodes and replace relocated VA fields with COFF addends
    sym_rdata = dict(RDATA_SYMS)
    for off, rty, sym, addend in RELOCS:
        if rty == 0x06:
            actual_va = struct.unpack_from("<I", text, off)[0]
            expected_va = (rdata_va + sym_rdata[sym] + addend) & 0xffffffff
            assert actual_va == expected_va, (
                f"reloc mismatch at +{off:#x} ({sym}): got {actual_va:#x}, expected {expected_va:#x}"
            )
            struct.pack_into("<I", text, off, addend & 0xffffffff)
        elif rty == 0x14:
            # CALL rel32 to __except1
            assert text[off - 1] == 0xe8, f"expected call at +{off-1:#x}"
            struct.pack_into("<I", text, off, addend & 0xffffffff)

    # Build string table + symbol table
    strtab = bytearray(4)  # first 4 bytes = total size
    def enc_name(s):
        b = s.encode("ascii")
        if len(b) <= 8:
            return b.ljust(8, b"\0")
        o = len(strtab)
        strtab.extend(b + b"\0")
        return struct.pack("<II", 0, o)

    syms = []
    sym_idx = {}
    def add_sym(name, val, secno, typ, cls, aux=b""):
        idx = len(syms)
        sym_idx[name] = idx
        naux = len(aux) // 18
        syms.append(enc_name(name) + struct.pack("<IhHBB", val & 0xffffffff, secno, typ, cls, naux))
        for k in range(naux):
            syms.append(aux[k * 18:(k + 1) * 18])
        return idx

    add_sym("@comp.id", COMP_ID_MASM_21210, -1, 0, 3)
    add_sym("@feat.00", 0x11, -1, 0, 3)
    add_sym(".text$mn", 0, 1, 0, 3, struct.pack("<IHHIII", TEXT_LEN, len(RELOCS), 0, 0, 0, 0)[:18])
    add_sym(".data",    0, 2, 0, 3, struct.pack("<IHHIII", 0, 0, 0, 0, 0, 0)[:18])
    add_sym(".rdata",   0, 3, 0, 3, struct.pack("<IHHIII", RDATA_LEN, 0, 0, 0, 0, 0)[:18])
    add_sym("__except1", 0, 0, 0, 2)
    for nm, off in RDATA_SYMS:
        add_sym(nm, off, 3, 0, 3)
    for off, nm in PUBLICS:
        add_sym(nm, off, 1, 0x20, 2)

    struct.pack_into("<I", strtab, 0, len(strtab))

    reloc_bytes = b"".join(
        struct.pack("<IIH", off, sym_idx[sym], rty) for off, rty, sym, _ in RELOCS
    )

    # Layout: 20-byte header + 3 * 40-byte section headers + .text$mn + relocs + .rdata + symtab + strtab
    nsec = 3
    hdr_end = 20 + nsec * 40
    text_ptr = hdr_end
    reloc_ptr = text_ptr + TEXT_LEN
    rdata_ptr = reloc_ptr + len(reloc_bytes)
    sym_ptr = rdata_ptr + RDATA_LEN

    def sec_hdr(name, rsz, ptr, rptr, nrel, chars):
        return name.encode("ascii").ljust(8, b"\0") + struct.pack(
            "<IIIIIIHHI", 0, 0, rsz, ptr, rptr, 0, nrel, 0, chars
        )

    coff = bytearray()
    coff += struct.pack("<HHIIIHH", 0x14c, nsec, 0, sym_ptr, len(syms), 0, 0)
    coff += sec_hdr(".text$mn", TEXT_LEN, text_ptr, reloc_ptr, len(RELOCS), 0x60500020)
    coff += sec_hdr(".data",    0,        0,        0,         0,           0xc0500040)
    coff += sec_hdr(".rdata",   RDATA_LEN, rdata_ptr, 0,       0,           0x40500040)
    coff += text
    coff += reloc_bytes
    coff += rdata
    coff += b"".join(syms)
    coff += strtab

    os.makedirs(os.path.dirname(os.path.abspath(out_path)), exist_ok=True)
    with open(out_path, "wb") as f:
        f.write(coff)
    print(f"wrote {out_path} ({len(coff)} bytes, @comp.id={COMP_ID_MASM_21210:#010x})")


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--retail", default=DEFAULT_RETAIL)
    ap.add_argument("-o", "--out", default="devtools/bytematch/bms/win2/Release/ftol3.obj")
    a = ap.parse_args()
    build_coff(a.retail, a.out)


if __name__ == "__main__":
    main()
