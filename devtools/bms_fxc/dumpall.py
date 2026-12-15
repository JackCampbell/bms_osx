#!/usr/bin/env python3
"""Disassemble every distinct program of the named retail shaders, with the combos that use it.

    dumpall.py NAME... > listing.txt
"""
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import fxcclient
import vcs
from skeleton import read_inc
from verify import retail


def main():
    server = fxcclient.Server()
    try:
        for name in sys.argv[1:]:
            data, dynamic_count, keys, where = retail(name)
            try:
                _, dynamic, static = read_inc(name)
                header = " ".join(f"{n}({lo}..{hi})" for n, lo, hi in dynamic + static)
            except KeyError:
                header = "no .inc"
            print(f"######## {name}  total {vcs.header(data)[1]}  dynamic {dynamic_count}  defines: {header}")
            programs = {}
            for key, target in keys:
                for d, code in sorted(vcs.static_combo(data, target, *where[target], dynamic_count).items()):
                    programs.setdefault(code, []).append(key * dynamic_count + d)
            for code, used in programs.items():
                print(f"// combos {used[:12]}{' ...' if len(used) > 12 else ''}")
                print(server.disassemble(code))
    finally:
        server.close()


if __name__ == "__main__":
    main()
