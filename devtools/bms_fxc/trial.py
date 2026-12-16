#!/usr/bin/env python3
"""Compile one combo of an .fxc and diff its disassembly against retail's.

    trial.py VCS_NAME FXC [COMBO ...]     default: the first retail combo
"""
import argparse
import difflib
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import combos
import fxcclient
import vcs
from verify import retail


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("name")
    parser.add_argument("fxc", type=Path)
    parser.add_argument("combos", nargs="*", type=int)
    parser.add_argument("--context", type=int, default=3)
    args = parser.parse_args()
    cfg = combos.Config(args.fxc, args.name)
    data, dynamic_count, keys, where = retail(args.name)
    wanted = list(args.combos)
    found = {}
    for key, target in keys:
        block = vcs.static_combo(data, target, *where[target], dynamic_count)
        for d, code in sorted(block.items()):
            combo = key * dynamic_count + d
            if (not wanted and not found) or combo in wanted:
                found[combo] = code
        if found and (not wanted or len(found) == len(wanted)):
            break
    server = fxcclient.Server()
    status = 0
    try:
        for combo, code in found.items():
            hr, out, errors = server.compile(args.fxc.resolve().parent, args.fxc.name, cfg.profile, cfg.macros(combo))
            print(f"== combo {combo} {cfg.values(combo)}")
            if hr:
                print(errors)
                status = 1
                continue
            if out == code:
                print("identical")
                continue
            status = 1
            mine, theirs = server.disassemble(out).splitlines(), server.disassemble(code).splitlines()
            print("\n".join(difflib.unified_diff(theirs, mine, "retail", "source", n=args.context, lineterm="")))
            if mine == theirs:
                print(f"same listing, bytes differ ({len(code)} retail, {len(out)} source)")
    finally:
        server.close()
    return status


if __name__ == "__main__":
    sys.exit(main())
