#!/usr/bin/env python3
"""Recover an .fxc combo header for a retail shader: STATIC/DYNAMIC lines from the repo's fxctmp9 .inc
(names, ranges and order, which come from the retail shader DLL) and SKIP lines that keep exactly the
combos retail's VCS holds.

    skeleton.py VCS_NAME [--max-literals N]
"""
import argparse
import itertools
import re
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import numpy as np

import vcs
from verify import retail

INC = Path(__file__).resolve().parents[2] / "materialsystem/stdshaders/fxctmp9"


def read_inc(name):
    """([(define, min, max)] dynamic, [...] static), each in combo-index order."""
    for path in INC.glob("*.inc"):
        text = path.read_text(encoding="latin-1")
        if not re.search(rf"class {re.escape(name)}_Static_Index\b", text, re.I):
            continue
        out = []
        for part in ("Dynamic", "Static"):
            body = re.search(rf"class \w+_{part}_Index\b(.*?)\n}};", text, re.S | re.I).group(1)
            ranges = dict((m.group(1), (int(m.group(2)), int(m.group(3)))) for m in re.finditer(
                r"void Set(\w+)\( int i \)\s*\{\s*Assert\( i >= (\d+) && i <= (\d+) \);", body))
            index = re.search(r"int GetIndex\(\)(.*?)\n\t}", body, re.S).group(1)
            terms = sorted((int(m.group(1)), m.group(2)) for m in re.finditer(r"\(\s*(\d+)\s*\*\s*m_n(\w+)\s*\)", index))
            out.append([(n, *ranges[n]) for _, n in terms])
        return path, out[0], out[1]
    raise KeyError(f"no .inc for {name}")


def literal_text(var, values, lo, hi):
    values = sorted(values)
    if hi - lo == 1 and lo == 0:
        return f"${var}" if values == [1] else f"!${var}"
    others = [v for v in range(lo, hi + 1) if v not in values]
    if len(values) == 1:
        return f"( ${var} == {values[0]} )"
    if len(others) == 1:
        return f"( ${var} != {others[0]} )"
    runs = []
    for v in values:
        if runs and runs[-1][1] == v - 1:
            runs[-1][1] = v
        else:
            runs.append([v, v])
    parts = []
    for a, b in runs:
        if a == b:
            parts.append(f"( ${var} == {a} )")
        elif a == lo:
            parts.append(f"( ${var} <= {b} )")
        elif b == hi:
            parts.append(f"( ${var} >= {a} )")
        else:
            parts.append(f"( ( ${var} >= {a} ) && ( ${var} <= {b} ) )")
    return parts[0] if len(parts) == 1 else "( " + " || ".join(parts) + " )"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("name")
    parser.add_argument("--max-literals", type=int, default=4)
    args = parser.parse_args()
    inc, dynamic, static = read_inc(args.name)
    defines = dynamic + static
    spans = [hi - lo + 1 for _, lo, hi in defines]
    total = int(np.prod(spans, dtype=np.int64))
    data, dynamic_count, keys, where = retail(args.name)
    if total != vcs.header(data)[1] or int(np.prod([hi - lo + 1 for _, lo, hi in dynamic])) != dynamic_count:
        sys.exit(f"{inc.name} layout does not match retail ({total} combos)")
    present = np.zeros(total, dtype=bool)
    for key, target in keys:
        block = vcs.static_combo(data, target, *where[target], dynamic_count)
        present[np.array(sorted(block), dtype=np.int64) + key * dynamic_count] = True
    # Axis k of the reversed-shape view is define len-1-k (the first define varies fastest).
    grid_present = present.reshape(spans[::-1])
    axis = {i: len(defines) - 1 - i for i in range(len(defines))}
    covered = np.zeros_like(grid_present)
    absent_total = int((~present).sum())
    terms = []

    def view(grid, term):
        index = [slice(None)] * len(defines)
        for i, value in term:
            index[axis[i]] = value - defines[i][1]
        return grid[tuple(index)]

    for size in range(1, args.max_literals + 1):
        if int(covered.sum()) == absent_total:
            break
        for chosen in itertools.combinations(range(len(defines)), size):
            for values in itertools.product(*[range(defines[i][1], defines[i][2] + 1) for i in chosen]):
                term = tuple(zip(chosen, values))
                if view(grid_present, term).any():
                    continue
                cells = view(covered, term)
                if cells.all():
                    continue
                cells[...] = True
                terms.append(term)
    if int(covered.sum()) != absent_total:
        sys.exit(f"skips need more than {args.max_literals} literals: {absent_total - int(covered.sum())} combos uncovered")
    # Merge terms that differ only in the value of one define.
    merged = [tuple((i, frozenset([v])) for i, v in term) for term in terms]
    changed = True
    while changed:
        changed = False
        groups = {}
        for term in merged:
            for k in range(len(term)):
                rest = term[:k] + term[k + 1:]
                groups.setdefault((rest, term[k][0]), []).append(term)
        for (rest, var), members in groups.items():
            if len(members) < 2 or any(t not in merged for t in members):
                continue
            values = frozenset().union(*[dict(t)[var] for t in members])
            new = tuple(sorted(rest + ((var, values),)))
            for t in members:
                merged.remove(t)
            if values == frozenset(range(defines[var][1], defines[var][2] + 1)):
                new = rest
            merged.append(new)
            changed = True
            break
    print(f"// {args.name}: {int(present.sum())} of {total} combos, from {inc.name}")
    for name, lo, hi in static:
        print(f'// STATIC: "{name}" "{lo}..{hi}"')
    for name, lo, hi in dynamic:
        print(f'// DYNAMIC: "{name}" "{lo}..{hi}"')
    for term in sorted(merged, key=lambda t: (len(t), t)):
        print("// SKIP: " + " && ".join(literal_text(defines[i][0], v, defines[i][1], defines[i][2]) for i, v in term))


if __name__ == "__main__":
    main()
