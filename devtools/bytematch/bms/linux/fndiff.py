#!/usr/bin/env python3
"""Side-by-side disassembly of one function: compiled object vs retail (by symbol name).

usage: fndiff.py <retail.so> <obj.o> <symbol-regex> [max_lines]
"""
import sys, re, itertools
import capstone
from fnmatch_named import load_retail, obj_functions, retail_bytes, target_misses, literal_misses

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def dis(code):
    return [(i.address, i.size, f"{i.mnemonic} {i.op_str}") for i in cs.disasm(code, 0)]


def main():
    R = load_retail(sys.argv[1])
    pat = re.compile(sys.argv[3])
    lim = int(sys.argv[4]) if len(sys.argv) > 4 else 80
    for fn in obj_functions(sys.argv[2], refs=True):
        if not pat.search(fn['name']):
            continue
        code, mask = fn['code'], fn['mask']
        for addr, size in R['names'].get(fn['name'], []):
            rb = retail_bytes(R, addr, size)
            a, b = dis(code), dis(rb)
            same = size == fn['size']
            ndiff = sum(1 for k in range(len(code)) if mask[k] and code[k] != rb[k]) if same else None
            print(f"== {fn['name']} ours={fn['size']} retail={size} @{addr:#x}"
                  + (f" unmasked differing bytes={ndiff}" if same else ''))
            if ndiff == 0:
                if 'T' not in R:
                    R = load_retail(sys.argv[1], targets=True)
                bad = target_misses(R, fn, addr, rb)[0] + literal_misses(R, fn, rb)
                for k, kind, ours, ret, basis in bad:
                    print(f"! +{k:#x} {kind}: ours {ours} | retail {ret} ({basis})")
                print('   not exact: the metric checks targets and literals' if bad else
                      '   exact under the metric')
            # '*' marks a real difference; '~' an instruction that differs only in relocated fields
            for x, y in itertools.islice(itertools.zip_longest(a, b, fillvalue=(0, 0, '')), lim):
                if x[2] == y[2]:
                    tag = '  '
                elif same and x[1] and x[0] == y[0] and x[1] == y[1] and not any(
                        mask[k] and code[k] != rb[k] for k in range(x[0], x[0] + x[1])):
                    tag = '~ '
                else:
                    tag = '* '
                print(f"{tag}{x[2]:48.48} | {y[2]}")
        break


if __name__ == '__main__':
    main()
