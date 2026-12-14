#!/usr/bin/env python3
"""Functional equivalence of two compiled shader programs.

Two programs are equivalent when their instruction streams are identical after normalisation:
  * every uniform register (c, i, b, s) is replaced by its CTAB name and element offset, and the
    CTAB of both programs must give each shared name the same register;
  * every literal register (def, defi, defb) is replaced by the values its instruction reads, so
    the same literals packed into different registers or tuples compare equal.
Temporaries, swizzles, modifiers and instruction order are compared as they are.

    equiv.py VCS_NAME FXC COMBO      compile one combo and print the normalised diff
"""
import re
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))

COMPS = "xyzw"
# Opcodes whose destination channel n reads channel n of every source (after the source swizzle).
PER_CHANNEL = {"mov", "add", "sub", "mul", "mad", "max", "min", "cmp", "lrp", "frc", "sge", "slt", "abs",
               "mova", "dsx", "dsy", "sgn", "setp_gt", "setp_lt", "setp_ge", "setp_le", "setp_eq", "setp_ne"}
# Opcodes that read only the first n channels of each source.
READS = {"dp2add": (2, 2, 1), "dp3": (3, 3), "dp4": (4, 4), "nrm": (3,), "crs": (3, 3), "m3x3": (3, 3),
         "m3x4": (3, 3), "m4x3": (4, 4), "m4x4": (4, 4), "m3x2": (3, 3)}
# Opcodes with a replicate-swizzle scalar source.
SCALAR = {"rcp", "rsq", "exp", "log", "expp", "logp", "pow", "sincos"}

OPERAND = re.compile(r"(-?)\b([cibs])(\d+)(\[[^\]]+\])?(_abs)?(\.[xyzw]+)?")


def parse(text):
    """(ctab {reg: (name, offset)}, names {name: first reg}, literals {reg: values}, instructions)."""
    ctab, names, literals, body = {}, {}, {}, []
    in_regs = False
    for line in text.splitlines():
        stripped = line.strip()
        if stripped.startswith("// Registers:"):
            in_regs = True
            continue
        if in_regs:
            m = re.match(r"//\s+(\w+)\s+([cibs])(\d+)\s+(\d+)\s*$", stripped)
            if m:
                name, kind, start, size = m.group(1), m.group(2), int(m.group(3)), int(m.group(4))
                names[name] = f"{kind}{start}"
                for k in range(size):
                    ctab[f"{kind}{start + k}"] = (name, k)
                continue
            if stripped and not stripped.startswith("//   Name") and not stripped.startswith("//   ---") and stripped != "//":
                in_regs = False
        if not line.startswith("    "):
            continue
        m = re.match(r"(def[ib]?)\s+([cib]\d+),\s*(.*)", stripped)
        if m:
            literals[m.group(2)] = [v.strip() for v in m.group(3).split(",")]
            continue
        body.append(stripped)
    return ctab, names, literals, body


def _mask(dest):
    m = re.search(r"\.([xyzw]+)", dest)
    return m.group(1) if m else COMPS


def _normalise_line(line, ctab, literals):
    parts = line.split(None, 1)
    op = parts[0]
    base = op.split("_")[0] if op.split("_")[0] in PER_CHANNEL | SCALAR | set(READS) else op
    operands = [o.strip() for o in parts[1].split(",")] if len(parts) > 1 else []
    if op.startswith("dcl") or not operands:
        return line
    dest_mask = _mask(operands[0]) if base not in ("if", "rep", "loop", "break", "texkill", "callnz") else None
    out = []
    for index, operand in enumerate(operands):
        def replace(m):
            neg, kind, num, rel, absm, swz = m.groups()
            reg = f"{kind}{num}"
            swizzle = (swz or ".xyzw")[1:]
            swizzle = (swizzle + swizzle[-1] * 4)[:4]
            if reg in literals and not rel:
                values = literals[reg]
                if index == 0 and dest_mask is not None:
                    return m.group(0)
                if base in PER_CHANNEL and dest_mask is not None:
                    picked = [values[COMPS.index(swizzle[COMPS.index(ch)])] for ch in dest_mask]
                elif base in SCALAR:
                    picked = [values[COMPS.index(swizzle[0])]]
                elif base in READS:
                    reads = READS[base]
                    n = reads[min(index - 1, len(reads) - 1)]
                    picked = [values[COMPS.index(c)] for c in swizzle[:n]]
                else:
                    picked = [values[COMPS.index(c)] for c in swizzle]
                return f"{neg}{{{','.join(picked)}}}{absm or ''}"
            if reg in ctab:
                name, offset = ctab[reg]
                return f"{neg}{name}+{offset}{rel or ''}{absm or ''}{swz or ''}"
            return m.group(0)
        out.append(OPERAND.sub(replace, operand))
    return f"{op} {', '.join(out)}"


def normalise(text):
    """(normalised instruction lines, {CTAB name: register})."""
    ctab, names, literals, body = parse(text)
    return [_normalise_line(line, ctab, literals) for line in body], names


def compare(retail_text, source_text):
    """(equivalent, short reason)."""
    a, names_a = normalise(retail_text)
    b, names_b = normalise(source_text)
    moved = [n for n in names_a.keys() & names_b.keys() if names_a[n] != names_b[n]]
    if moved:
        return False, "registers differ: " + ", ".join(f"{n} {names_a[n]}/{names_b[n]}" for n in sorted(moved))
    if set(names_a) != set(names_b):
        return False, f"uniforms differ: {sorted(set(names_a) ^ set(names_b))}"
    if a != b:
        return False, f"{sum(1 for x, y in zip(a, b) if x != y) + abs(len(a) - len(b))} instructions differ"
    return True, ""


def main():
    import difflib
    import combos
    import fxcclient
    import vcs
    from verify import retail
    name, fxc, want = sys.argv[1], Path(sys.argv[2]), int(sys.argv[3])
    cfg = combos.Config(fxc, name)
    data, dynamic_count, keys, where = retail(name)
    code = None
    for key, target in keys:
        if key == want // dynamic_count:
            code = vcs.static_combo(data, target, *where[target], dynamic_count).get(want % dynamic_count)
    if code is None:
        sys.exit(f"combo {want} is not in retail")
    server = fxcclient.Server()
    try:
        hr, out, errors = server.compile(fxc.resolve().parent, fxc.name, cfg.profile, cfg.macros(want))
        if not out:
            sys.exit(errors)
        a, b = server.disassemble(code), server.disassemble(out)
    finally:
        server.close()
    ok, reason = compare(a, b)
    if ok:
        print("equivalent" + (" (byte-identical)" if out == code else ""))
        return 0
    print(reason)
    diff = difflib.unified_diff(normalise(a)[0], normalise(b)[0], "retail", "source", lineterm="", n=1)
    print("\n".join(diff))
    return 1


if __name__ == "__main__":
    sys.exit(main())
