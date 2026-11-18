#!/usr/bin/env python3
"""Make deliberately broken copies of a retail module for smoke.sh --override.

    make-broken.py crash <module.so> <symbol> <outdir>
        copy with "movl $0, 0x0" (a null-pointer store) at <symbol>'s entry
    make-broken.py truncate <module.so> <outdir> [bytes]
        copy cut to the first [bytes] (default 65536), so dlopen() fails
    make-broken.py undefsym <module.so> <imported-symbol> <outdir>
        copy whose import of <imported-symbol> is renamed (first character
        becomes 'X'), so dlopen() fails with "undefined symbol"

<symbol> is a mangled or demangled name from .symtab or .dynsym.
"""
import os
import shutil
import subprocess
import sys

from elftools.elf.elffile import ELFFile

NULL_STORE = bytes.fromhex("c70500000000" "00000000")


def demangle(names):
    out = subprocess.run(["c++filt"], input="\n".join(names), capture_output=True, text=True).stdout
    return out.split("\n")


def find_symbol(elf, wanted):
    syms = []
    for name in (".symtab", ".dynsym"):
        sec = elf.get_section_by_name(name)
        if sec:
            syms += [s for s in sec.iter_symbols()
                     if s["st_info"]["type"] == "STT_FUNC" and s["st_value"]]
    plain = demangle([s.name for s in syms])
    for s, d in zip(syms, plain):
        if wanted in (s.name, d):
            return s
    sys.exit("make-broken: symbol %r not found" % wanted)


def vaddr_to_offset(elf, vaddr):
    for seg in elf.iter_segments():
        if seg["p_type"] == "PT_LOAD" and seg["p_vaddr"] <= vaddr < seg["p_vaddr"] + seg["p_filesz"]:
            return vaddr - seg["p_vaddr"] + seg["p_offset"]
    sys.exit("make-broken: address %#x is not in a file-backed segment" % vaddr)


def main(argv):
    if len(argv) >= 5 and argv[1] == "crash":
        src, symbol, outdir = argv[2], argv[3], argv[4]
        os.makedirs(outdir, exist_ok=True)
        dst = os.path.join(outdir, os.path.basename(src))
        shutil.copyfile(src, dst)
        with open(dst, "rb") as f:
            elf = ELFFile(f)
            sym = find_symbol(elf, symbol)
            if sym["st_size"] and sym["st_size"] < len(NULL_STORE):
                sys.exit("make-broken: %s is shorter than the patch" % symbol)
            off = vaddr_to_offset(elf, sym["st_value"])
        with open(dst, "r+b") as f:
            f.seek(off)
            f.write(NULL_STORE)
        print("%s: %s at %#x (file offset %#x) now stores to address 0"
              % (dst, symbol, sym["st_value"], off))
    elif len(argv) >= 5 and argv[1] == "undefsym":
        src, symbol, outdir = argv[2], argv[3], argv[4]
        os.makedirs(outdir, exist_ok=True)
        dst = os.path.join(outdir, os.path.basename(src))
        shutil.copyfile(src, dst)
        with open(dst, "rb") as f:
            elf = ELFFile(f)
            dynsym = elf.get_section_by_name(".dynsym")
            dynstr = elf.get_section_by_name(".dynstr")
            sym = next((s for s in dynsym.iter_symbols()
                        if s.name == symbol and s["st_shndx"] == "SHN_UNDEF"), None)
            if sym is None:
                sys.exit("make-broken: %s does not import %r" % (src, symbol))
            off = dynstr["sh_offset"] + sym["st_name"]
        with open(dst, "r+b") as f:
            f.seek(off)
            f.write(b"X")
        print("%s: import %s renamed to X%s" % (dst, symbol, symbol[1:]))
    elif len(argv) >= 4 and argv[1] == "truncate":
        src, outdir = argv[2], argv[3]
        size = int(argv[4]) if len(argv) > 4 else 65536
        os.makedirs(outdir, exist_ok=True)
        dst = os.path.join(outdir, os.path.basename(src))
        with open(src, "rb") as f, open(dst, "wb") as o:
            o.write(f.read(size))
        print("%s: truncated to %d bytes" % (dst, size))
    else:
        print(__doc__)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
