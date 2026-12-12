#!/usr/bin/env python3
"""Keep Linux line numbers of a Linux-built file whose changes are inserted Mac-only blocks (lane bms-r12-playhitch).

usage: linefix.py <base-rev> <file>...

Each file must differ from <base-rev> only by inserted lines. An inserted block that is a whole `#ifdef OSX` /
`#if defined( OSX ...` group gets `#else` + `#line N` before its `#endif`. N makes the Linux preprocessor number the
next line of the original file as before (the file's own #line directives counted), so every Linux line keeps its
number (debug info, __LINE__) and the Linux objects can stay byte-identical. Blocks with a #line are left alone.
"""
import difflib
import re
import subprocess
import sys

OSX_IF = re.compile(r"\s*#\s*if(def)?\s*(\(\s*)?(defined\s*\(\s*)?OSX\b")


def well_formed(core):
    if not core or not OSX_IF.match(core[0]) or core[-1].strip() != "#endif":
        return False
    depth = 0
    for l in core[1:-1]:
        if re.match(r"\s*#\s*if", l):
            depth += 1
        elif re.match(r"\s*#\s*endif", l):
            depth -= 1
            if depth < 0:
                return False
        elif re.match(r"\s*#\s*el", l) and depth == 0:
            return False
    return depth == 0


base_rev = sys.argv[1]
for path in sys.argv[2:]:
    base = subprocess.run(["git", "show", f"{base_rev}:{path}"], capture_output=True, text=True, check=True).stdout.split("\n")
    new = open(path).read().split("\n")
    logical, n = [], 1
    for l in base:
        logical.append(n)
        m = re.match(r"\s*#\s*line\s+(\d+)", l)
        n = int(m.group(1)) if m else n + 1
    logical.append(n)
    inserts = []		# (base index, new start, new end)
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, base, new, autojunk=False).get_opcodes():
        if tag == "insert":
            inserts.append([i1, j1, j2])
        elif tag != "equal":
            sys.exit(f"{path}: not insertion-only at base line {i1 + 1}: {tag} {base[i1:i2][:3]} -> {new[j1:j2][:3]}")
    fixes = {}		# new index of the block's #endif -> #line number for it
    for i1, j1, j2 in inserts:
        block = new[j1:j2]
        if any(re.match(r"\s*#\s*line\b", l) for l in block):
            continue
        for d in [0, 1, -1, 2, -2, 3, -3, 4, -4]:
            if d > 0 and new[j1:j1 + d] != new[j2:j2 + d]:
                continue
            if d < 0 and new[j1 + d:j1] != new[j2 + d:j2]:
                continue
            b = new[j1 + d:j2 + d]
            lead = 0
            while lead < len(b) and not b[lead].strip():
                lead += 1
            trail = 0
            while trail < len(b) - lead and not b[len(b) - 1 - trail].strip():
                trail += 1
            if well_formed(b[lead:len(b) - trail]):
                endif = j2 + d - 1 - trail
                fixes[endif] = logical[i1 + d] - 1 - trail
                break
        else:
            sys.exit(f"{path}: insertion at base line {i1 + 1} is not a whole OSX group: {block[:3]}")
    out = []
    for k, l in enumerate(new):
        if k in fixes:
            out += ["#else", f"#line {fixes[k]}"]
        out.append(l)
    open(path, "w").write("\n".join(out))
    print(f"{path}: {len(fixes)} groups given a #line")
