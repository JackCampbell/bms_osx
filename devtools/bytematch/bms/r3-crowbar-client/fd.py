#!/usr/bin/env python3
"""Side-by-side instruction diff: object vs retail.

usage:
  fd.py <obj.o> <symbol-regex> [max_lines]          # server_srv.so (full .symtab)
  fd.py --client <obj.o> <symbol-regex> [max_lines] # client.so + .r3g map
  fd.py --server <obj.o> <symbol-regex> [max_lines] # stripped server.so + map
"""
import os, re, sys, itertools
import capstone

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "linux"))
from fnmatch_named import load_retail, load_map, obj_functions, retail_bytes, target_misses, literal_misses

DEPOT = "/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286"
MAPS = "/Volumes/Storage/sco/bms-survey/symbols/out/26713286"
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def dis(code):
    return [(i.address, i.size, f"{i.mnemonic} {i.op_str}") for i in cs.disasm(code, 0)]


def load(kind):
    if kind == "client":
        so = f"{DEPOT}/bms/bin/client.so"
        mp = f"{MAPS}/client.lnx.retail.map.r3g"
        R = load_retail(so)
        load_map(mp, R["names"], R["conf"])
        return R
    if kind == "server":
        so = f"{DEPOT}/bms/bin/server.so"
        mp = f"{MAPS}/server.lnx.retail.map"
        R = load_retail(so)
        load_map(mp, R["names"], R["conf"])
        return R
    return load_retail(f"{DEPOT}/bms/bin/server_srv.so")


def main():
    args = sys.argv[1:]
    kind = "srv"
    if args and args[0] in ("--client", "--server"):
        kind = args[0][2:]
        args = args[1:]
    obj, pat = args[0], re.compile(args[1])
    lim = int(args[2]) if len(args) > 2 else 80
    R = load(kind)
    for fn in obj_functions(obj, refs=True):
        if not pat.search(fn["name"]):
            continue
        hits = R["names"].get(fn["name"], [])
        if not hits:
            print(f"no retail name for {fn['name']} size={fn['size']}")
            return
        for addr, size in hits:
            code, mask = fn["code"], fn["mask"]
            rb = retail_bytes(R, addr, size)
            a, b = dis(code), dis(rb)
            same = size == fn["size"]
            ndiff = sum(1 for k in range(len(code)) if mask[k] and code[k] != rb[k]) if same else None
            print(f"== {fn['name']} ours={fn['size']} retail={size} @{addr:#x}"
                  + (f" unmasked differing bytes={ndiff}" if same else ""))
            if ndiff == 0:
                bad = target_misses(R if "T" in R else load(kind) or R, fn, addr, rb)[0] + literal_misses(R, fn, rb)
                for k, kind_, ours, ret, basis in bad:
                    print(f"! +{k:#x} {kind_}: ours {ours} | retail {ret} ({basis})")
                print("   not exact: targets/literals" if bad else "   exact under the metric")
            for x, y in itertools.islice(itertools.zip_longest(a, b, fillvalue=(0, 0, "")), lim):
                if x[2] == y[2]:
                    tag = "  "
                elif same and x[1] and x[0] == y[0] and x[1] == y[1] and not any(
                        mask[k] and code[k] != rb[k] for k in range(x[0], x[0] + x[1])):
                    tag = "~ "
                else:
                    tag = "* "
                print(f"{tag}{x[2]:48.48} | {y[2]}")
        return
    print("no matching symbol")


if __name__ == "__main__":
    main()
