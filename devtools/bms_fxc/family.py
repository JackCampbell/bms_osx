#!/usr/bin/env python3
"""Shader families (tometal/DESIGN.md): one program for every combo of a shader, compiled once.

A family source (materialsystem/stdshaders/*_family.fxc) starts with
    // FAMILY: "<vcs name>" "<the shader's .fxc>" "<first combo register>"
    // FAMILY_BOOL: <combo>|!<combo>|<combo>!=<v>|<combo>==<v> ...   (optional)
    // FAMILY_BOOL_BASE: <n>                    (optional: the FAMILY_BOOL registers from b<n>, past the shader's own)
    // FAMILY_INT: <combo> ...                  (optional)
    // FAMILY_ONLY: <combo>=<value> ...         (optional)
    // FAMILY_SPECIALIZE: <combo> ...           (optional)
and uses the shader's combo names as values. Each combo with more than one value is an element of the float
array g_FamilyCombo (common_family_fxc.h) from that register on, in the order shaderapi numbers combos (dynamic
first, then static); a combo with one value is that literal. FB_<combo> is bool register b<i> for the i-th
FAMILY_BOOL combo, true when the combo is not 0 (FB_NOT_<combo> for !<combo>, true when it is 0; FB_<combo>_NOT_<v> and
FB_<combo>_IS_<v> for <combo>!=<v> and <combo>==<v>): ps_3_0 allows texture reads with implicit gradients at computed
coordinates only under static (bool) flow control. FI_<combo> is int register i<n> holding the combo for each
FAMILY_INT combo, for a loop count (rep / loop take one); the vertex shader's start at i1 (ToGL's light count is i0).
A FAMILY_ONLY combo is that literal in the program: the program serves only the
combos with that value, the others keep their own programs, or another program of the same source given as
FAMILY.fxc@<combo>=<value>[,...] (more FAMILY_ONLY values: a shader whose combo changes a sampler's type is one program per
value; tometal takes the first program a combo is a member of). The program is compiled with the retail compiler
(fxcclient) and goes through tometal's usual D3D9 -> GLSL -> MSL path at runtime; tometal fills g_FamilyCombo
from the static and dynamic combo index of the shader shaderapi asks for. FAMILY_SPECIALIZE combos are also function
constants: tometal builds the program's general pipelines ahead for each set of their values that a kept combo has (the
table's variants) and a draw takes the one its combo's values select.

auto:<vcs name> in place of a family source converts the shader's recovered source (recovered.tsv) by itself, when that
is straightforward: no texture read, and every #if on a combo inside a function body (it becomes a [branch] if) or a
file-scope `static const` that becomes a #define; its combo registers start past every register the program uses.

    family.py build OUT.h FAMILY.fxc[@<combo>=<value>,...]|auto:<vcs name> ...   compile the families and write tometal's table (tometal/mtlfamilies.h)
    family.py asm FAMILY.fxc|auto:<vcs name>                print the compiled program
"""
import argparse
import re
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import combos
import fxcclient

REPO = Path(__file__).resolve().parents[2]
TEXTURE_READ = re.compile(r"\btex(1D|2D|3D|CUBE)\w*\s*\(")
# ToGL translates vertex constants c0..c227 and keeps c226 and c227 for the clip planes (DXABSTRACT_VS_PARAM_SLOTS).
CONSTANT_LIMIT = {"vs": 226, "ps_3_0": 224, "ps": 32}
# Pipelines built ahead for each variant of a FAMILY_SPECIALIZE program: keep it a handful.
MAX_VARIANTS = 16


class NotStraightforward(Exception):
    pass


def recovered_source(vcs_name):
    for line in (Path(__file__).resolve().parent / "recovered.tsv").read_text().splitlines():
        fields = line.split("\t")
        if len(fields) >= 2 and fields[0] == vcs_name:
            return REPO / fields[1]
    raise SystemExit(f"{vcs_name}: not in recovered.tsv")


def code_part(line):
    return re.sub(r"//.*", "", line)


def auto_text(fam):
    """The shader's source with its combos as draw-time values (FAMILY_AUTO), or NotStraightforward."""
    lines = fam.cfg.path.read_text(encoding="latin-1").splitlines()
    if any(TEXTURE_READ.search(code_part(line)) for line in lines):
        raise NotStraightforward("it reads a texture")
    values = {name for name, lo, hi, slot in fam.vars if slot >= 0}
    uses = lambda text: any(re.search(rf"\b{v}\b", text) for v in values)
    out, stack, braces, block, struct = ['#include "common_family_fxc.h"'], [], [], False, False
    for line in lines:
        code = code_part(line)
        if block or "/*" in code:
            block = "*/" not in code.split("/*")[-1] if "/*" in code else "*/" not in code
            out.append(line)
            continue
        m = re.match(r"^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)$", code)
        if m:
            kind, expr = m.group(1), m.group(2).strip()
            branch = kind in ("if", "elif") and uses(expr)
            if branch and ( not braces or braces[0] != "function" or "defined" in expr ):
                raise NotStraightforward(f"#{kind} {expr} outside a function body")
            if kind in ("if", "ifdef", "ifndef"):
                stack.append(branch)
                out.append(f"[branch] if ( {expr} ) {{" if branch else line)
            elif kind == "elif":
                if branch != stack[-1]:
                    raise NotStraightforward(f"#elif {expr} mixes combos and other macros")
                out.append(f"}} else [branch] if ( {expr} ) {{" if branch else line)
            elif kind == "else":
                out.append("} else {" if stack[-1] else line)
            else:
                out.append("}" if stack.pop() else line)
            continue
        m = re.match(r"^\s*static\s+const\s+\w+\s+(\w+)\s*=\s*(.*);\s*$", code)
        if not braces and m and uses(m.group(2)):
            out.append(f"#define {m.group(1)} ( {m.group(2)} )")
            continue
        if ( not braces or braces[0] != "function" ) and not code.lstrip().startswith("#") and uses(code):
            raise NotStraightforward(f"a combo outside a function body: {line.strip()}")
        struct = struct or re.search(r"\bstruct\b", code) is not None
        for c in re.findall(r"[{}]", code):
            if c == "{":
                braces.append("struct" if struct else "function")
                struct = False
            elif braces:
                braces.pop()
        out.append(line)
    return "\n".join(out) + "\n"


def inline_includes(text, directory):
    out = []
    for line in text.splitlines(keepends=True):
        m = re.search(r'#include\s+"(.*)"', line, re.I)
        if m and (directory / m.group(1)).exists():
            out += combos.read_input(directory / m.group(1))
            continue
        out.append(line)
    return "".join(out)


def used_registers(listing, combo):
    """Past the last float constant register a program uses: its constant table's (but g_FamilyCombo, at c<combo>),
    and every one its instructions and defs name (the table leaves some out)."""
    end = 0
    for m in re.finditer(r"^//\s+(\w+)\s+c(\d+)\s+(\d+)\s*$", listing, re.M):
        if m.group(1) != "g_FamilyCombo":
            end = max(end, int(m.group(2)) + int(m.group(3)))
    for line in listing.splitlines():
        if not line.lstrip().startswith("//"):
            end = max([end] + [int(n) + 1 for n in re.findall(r"\bc(\d+)\b", line) if int(n) < combo])
    return end


class Family:
    def ident(self):
        return self.name + self.ident_suffix

    def __init__(self, path):
        path, _, variant = path.partition("@")
        self.ident_suffix = ""
        if path.startswith("auto:"):
            self.path, self.name, self.register, lines = None, path[5:], None, [""]
            self.cfg = combos.Config(recovered_source(self.name), self.name)
        else:
            self.path = Path(path).resolve()
            lines = self.path.read_text(encoding="latin-1").splitlines()
            m = re.match(r'^//\s*FAMILY:\s*"(\w+)"\s+"([^"]+)"\s+"c(\d+)"', lines[0])
            if not m:
                raise SystemExit(f"{path}: no FAMILY line")
            self.name, self.register = m.group(1), int(m.group(3))
            self.cfg = combos.Config(self.path.parent / m.group(2), self.name)
        self.only = {}
        for item in filter(None, variant.split(",")):
            name, _, value = item.partition("=")
            self.only[name] = int(value)
            self.ident_suffix += f"_{name}{value}"
        for line in lines[1:]:
            m = re.match(r"^//\s*FAMILY_ONLY:\s*(.*)$", line)
            if m:
                for item in m.group(1).split():
                    name, _, value = item.partition("=")
                    self.only[name] = int(value)
        # (name, lo, hi, slot): slot -1 is a literal combo (lo, or its FAMILY_ONLY value)
        self.vars = []
        slots = 0
        for name, lo, hi in self.cfg.defines:
            if name in self.only:
                if not lo <= self.only[name] <= hi:
                    raise SystemExit(f"{path}: FAMILY_ONLY {name} is out of its range")
                self.vars.append((name, lo, hi, -1))
            elif lo == hi:
                self.vars.append((name, lo, hi, -1))
            else:
                self.vars.append((name, lo, hi, slots))
                slots += 1
        self.regs = max(1, (slots + 3) // 4)
        self.bools = []
        for line in lines[1:]:
            m = re.match(r"^//\s*FAMILY_BOOL:\s*(.*)$", line)
            if m:
                self.bools += m.group(1).split()
        names = [v[0] for v in self.vars]
        for name in self.only:
            if name not in names:
                raise SystemExit(f"{path}: FAMILY_ONLY {name} is not a combo")
        # FAMILY_BOOL items: NAME (true when the combo is not 0), !NAME (it is 0), NAME!=<v>, NAME==<v>; one value per combo.
        self.bool_tests = []	# (combo, value, equal)
        tested = {}
        for item in self.bools:
            m = re.match(r"^(!?)(\w+?)(?:(==|!=)(\d+))?$", item)
            if not m or m.group(2) not in names:
                raise SystemExit(f"{path}: FAMILY_BOOL {item} is not a combo")
            value = int(m.group(4)) if m.group(3) else 0
            equal = m.group(1) == "!" or m.group(3) == "=="
            if tested.setdefault(m.group(2), value) != value:
                raise SystemExit(f"{path}: FAMILY_BOOL {item}: one value per combo")
            self.bool_tests.append((m.group(2), value, equal))
        self.bool_base = 0
        for line in lines[1:]:
            m = re.match(r"^//\s*FAMILY_BOOL_BASE:\s*(\d+)\s*$", line)
            if m:
                self.bool_base = int(m.group(1))
        if self.bool_base + len(self.bools) > 16:
            raise SystemExit(f"{path}: more than 16 FAMILY_BOOL combos")
        self.ints = []
        for line in lines[1:]:
            m = re.match(r"^//\s*FAMILY_INT:\s*(.*)$", line)
            if m:
                self.ints += m.group(1).split()
        for name in self.ints:
            if name not in names:
                raise SystemExit(f"{path}: FAMILY_INT {name} is not a combo")
        self.int_base = 1 if self.cfg.profile.startswith("vs") else 0
        if self.int_base + len(self.ints) > 16:
            raise SystemExit(f"{path}: too many FAMILY_INT combos")
        self.spec = []
        for line in lines[1:]:
            m = re.match(r"^//\s*FAMILY_SPECIALIZE:\s*(.*)$", line)
            if m:
                self.spec += m.group(1).split()
        for name in self.spec:
            if next((v[3] for v in self.vars if v[0] == name), -1) < 0:
                raise SystemExit(f"{path}: FAMILY_SPECIALIZE {name} is not a combo with more than one value")
        self.variants = self.spec_variants() if self.spec else []
        if len(self.variants) > MAX_VARIANTS:
            raise SystemExit(f"{path}: FAMILY_SPECIALIZE gives {len(self.variants)} variants, more than {MAX_VARIANTS}")

    def spec_variants(self):
        """The values of the FAMILY_SPECIALIZE combos that the program's kept combos have, sorted."""
        found = set()
        for index in self.cfg.kept():
            for combo in index.tolist():
                values = self.cfg.values(combo)
                if all(values[name] == value for name, value in self.only.items()):
                    found.add(tuple(values[name] for name in self.spec))
        return sorted(found)

    def macros(self):
        out = [("FAMILY_COMBO_REG", f"c{self.register}"), ("FAMILY_COMBO_REGS", self.regs),
               ("FAMILY_BOOLS", len(self.bools)), ("CENTROIDMASK", self.cfg.centroid)]
        for name, lo, hi, slot in self.vars:
            value = str(self.only.get(name, lo)) if slot < 0 else f"(g_FamilyCombo[{slot // 4}].{'xyzw'[slot % 4]})"
            out.append((name, value))
        for i, (name, value, equal) in enumerate(self.bool_tests):
            macro = f"FB_{name}_{'IS' if equal else 'NOT'}_{value}" if value else f"FB_NOT_{name}" if equal else f"FB_{name}"
            out.append((macro, f"(g_FamilyBool{self.bool_base + i})"))
        for i, name in enumerate(self.ints):
            out.append((f"FI_{name}", f"(g_FamilyInt{self.int_base + i})"))
        out += [("main", "main"), ("SHADER_MODEL_" + self.cfg.profile.upper(), 1)]
        return out

    def compile(self, server):
        limit = CONSTANT_LIMIT.get(self.cfg.profile, CONSTANT_LIMIT[self.cfg.profile[:2]])
        if self.path:
            if self.register + self.regs > limit:
                raise SystemExit(f"{self.path.name}: combo registers c{self.register}.. pass c{limit - 1}")
            return self._compile(server, self.path.parent, self.path.name)
        # auto: the converted source with its includes in, in the compiler's work directory; its combo registers past
        # every register a first compile (with them at the top of the profile's) shows the program using.
        directory = fxcclient.WORK / "family"
        directory.mkdir(exist_ok=True)
        (directory / f"{self.name}.fxc").write_text(inline_includes(auto_text(self), self.cfg.path.parent), encoding="latin-1")
        self.register = limit - self.regs
        listing = server.disassemble(self._compile(server, directory, f"{self.name}.fxc"))
        self.register = used_registers(listing, self.register)
        if self.register + self.regs > limit:
            raise NotStraightforward("no constant registers left for its combos")
        return self._compile(server, directory, f"{self.name}.fxc")

    def _compile(self, server, directory, source):
        hr, code, errors = server.compile(directory, source, self.cfg.profile, self.macros())
        if hr:
            if not self.path:
                raise NotStraightforward(f"compile failed ({hr:#x}): {errors.strip().splitlines()[-1] if errors.strip() else ''}")
            raise SystemExit(f"{source}: compile failed ({hr:#x})\n{errors}")
        return code


def table(families, codes):
    lines = ["// Generated by devtools/bms_fxc/family.py from materialsystem/stdshaders/*_family.fxc and auto: families: do not edit.",
             "// tometal/DESIGN.md (shader families).", ""]
    for fam, code in zip(families, codes):
        words = [int.from_bytes(code[i:i + 4], "little") for i in range(0, len(code), 4)]
        lines.append(f"static const uint32 s_family_{fam.ident()}_code[] = {{")
        for i in range(0, len(words), 8):
            lines.append("\t" + ", ".join(f"0x{w:08x}" for w in words[i:i + 8]) + ",")
        lines.append("};")
        lines.append(f"static const MtlFamilyCombo s_family_{fam.ident()}_combos[] = {{")
        for name, lo, hi, slot in fam.vars:
            tests = [(fam.bool_base + i, value, equal) for i, (n, value, equal) in enumerate(fam.bool_tests) if n == name]
            value = tests[0][1] if tests else 0
            ne = next((i for i, v, equal in tests if not equal), -1)
            eq = next((i for i, v, equal in tests if equal), -1)
            n = fam.int_base + fam.ints.index(name) if name in fam.ints else -1
            spec = fam.spec.index(name) if name in fam.spec else -1
            lines.append(f'\t{{ "{name}", {lo}, {hi}, {slot}, {value}, {ne}, {eq}, {n}, {fam.only.get(name, lo)}, {spec} }},')
        lines.append("};")
        if fam.variants:
            lines.append(f"static const uint8 s_family_{fam.ident()}_variants[] = {{")
            for v in fam.variants:
                lines.append("\t" + ", ".join(str(x) for x in v) + ",")
            lines.append("};")
        lines.append("")
    lines.append("static const MtlFamilyInfo s_mtlFamilies[] = {")
    for fam in families:
        lines.append(f'\t{{ "{fam.name}", {"true" if fam.cfg.profile.startswith("vs") else "false"}, '
                     f"s_family_{fam.ident()}_code, ARRAYSIZE( s_family_{fam.ident()}_code ), {fam.register}, {fam.regs}, "
                     f"s_family_{fam.ident()}_combos, ARRAYSIZE( s_family_{fam.ident()}_combos ), " +
                     (f"s_family_{fam.ident()}_variants, {len(fam.variants)}, {len(fam.spec)} }}," if fam.variants else "nullptr, 0, 0 },"))
    lines.append("};")
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="cmd", required=True)
    b = sub.add_parser("build")
    b.add_argument("out", type=Path)
    b.add_argument("sources", nargs="+")
    a = sub.add_parser("asm")
    a.add_argument("source")
    args = parser.parse_args()
    server = fxcclient.Server()
    try:
        if args.cmd == "asm":
            fam = Family(args.source)
            try:
                print(server.disassemble(fam.compile(server)))
            except NotStraightforward as e:
                raise SystemExit(f"{fam.name}: no automatic family: {e}")
            return 0
        families = [Family(s) for s in args.sources]
        codes = []
        for fam in families:
            try:
                codes.append(fam.compile(server))
            except NotStraightforward as e:
                raise SystemExit(f"{fam.name}: no automatic family: {e}")
        args.out.write_text(table(families, codes))
        for fam, code in zip(families, codes):
            listing = server.disassemble(code)
            m = re.search(r"approximately \d+ instruction slots used( \(\d+ texture, \d+ arithmetic\))?", listing)
            print(f"{fam.ident()}: {len(code)} bytes, {m.group(0) if m else '?'}; combos from c{fam.register}, {fam.regs} registers")
    finally:
        server.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
