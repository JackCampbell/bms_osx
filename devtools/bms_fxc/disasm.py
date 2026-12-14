#!/usr/bin/env python3
"""Disassemble retail shader combos with D3DXDisassembleShader.

    disasm.py VCS_NAME [COMBO ...]          default: the first combo of every 'n'th static, see --every
"""
import argparse
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import fxcclient
import vcs
from verify import CACHE, retail


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("name")
    parser.add_argument("combos", nargs="*", type=int)
    parser.add_argument("--list", action="store_true", help="list present combos instead")
    args = parser.parse_args()
    data, dynamic_count, keys, where = retail(args.name)
    server = fxcclient.Server()
    try:
        wanted = set(args.combos)
        for key, target in keys:
            block = vcs.static_combo(data, target, *where[target], dynamic_count)
            for d, code in sorted(block.items()):
                combo = key * dynamic_count + d
                if args.list:
                    print(combo, key, d, len(code))
                elif not wanted or combo in wanted:
                    print(f"// combo {combo} (static {key}, dynamic {d}), {len(code)} bytes")
                    print(server.disassemble(code))
                    if not wanted:
                        return
    finally:
        server.close()


if __name__ == "__main__":
    main()
