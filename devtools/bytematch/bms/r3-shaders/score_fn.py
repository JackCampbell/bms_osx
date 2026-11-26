#!/usr/bin/env python3
"""Score Draw* functions in one or more stdshader_dx9 objects against retail."""
import difflib
import os
import re
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "linux"))
from fnmatch_named import classify, load_retail, obj_functions, retail_bytes  # noqa: E402

BIN = "/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/stdshader_dx9.so"
MAP = "/Volumes/Storage/sco/bms-survey/symbols/out/26713286/stdshader_dx9.lnx.map.r3g"
PAT = re.compile(r"Draw")
OBJS = sys.argv[1:]


def mnems(code):
    import capstone

    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    return [i.mnemonic for i in cs.disasm(code, 0)]


def main():
    R = load_retail(BIN, [MAP])
    for path in OBJS:
        tagged = False
        for fn in obj_functions(path):
            if not PAT.search(fn["name"]):
                continue
            addrs = R["names"].get(fn["name"], [])
            if not addrs:
                continue
            addr, size = addrs[0]
            rb = retail_bytes(R, addr, size)
            ma, mb = mnems(fn["code"]), mnems(rb)
            sm = difflib.SequenceMatcher(None, ma, mb, autojunk=False)
            ndiff = sum((i2 - i1) + (j2 - j1) for op, i1, i2, j1, j2 in sm.get_opcodes() if op != "equal")
            cls = classify(fn["code"], rb) if fn["size"] == size else "sizediff"
            if not tagged:
                print(os.path.basename(path))
                tagged = True
            print(f"  {fn['size']:5d}/{size:<5d} {ndiff:5d} {cls:10s} {fn['name'][:90]}")


if __name__ == "__main__":
    main()
