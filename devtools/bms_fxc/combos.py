"""Shader combo configuration, read from .fxc headers the way fxc_prep.pl and shadercompile do."""
import re
from pathlib import Path

PROFILES = [("ps30", "ps_3_0"), ("ps20b", "ps_2_b"), ("ps20", "ps_2_0"), ("ps14", "ps_1_4"), ("ps11", "ps_1_1"),
            ("vs30", "vs_3_0"), ("vs20", "vs_2_0"), ("vs14", "vs_1_4"), ("vs11", "vs_1_1")]


def profile(vcs_name):
    for tag, model in PROFILES:
        if re.search(tag, vcs_name, re.I):
            return model
    raise ValueError(vcs_name)


def read_input(path):
    lines = []
    for line in Path(path).read_text(encoding="latin-1").splitlines(keepends=True):
        m = re.search(r'#include\s+"(.*)"', line, re.I)
        if m:
            included = Path(path).parent / m.group(1)
            if included.exists():
                lines += read_input(included)
            continue
        lines.append(line)
    return lines


class Expr:
    """shadercompile's CComplexExpression: '!' binds to one operand, comparisons > && > ||."""
    PRIORITY = {"&&": 1, "||": 2, ">=": 0, "<=": 0, "==": 0, "!=": 0, ">": 0, "<": 0}

    def __init__(self, text):
        self.text = text
        self.pos = 0
        self.aborted = False
        self.tree = self.top()
        # A parse error truncates the text there, so the whole expression becomes false.
        if self.aborted or self.pos != len(text):
            self.tree = ("const", 0)

    def abort(self):
        self.aborted = True
        self.pos = len(self.text)
        return ("const", 0)

    def ws(self):
        while self.pos < len(self.text) and self.text[self.pos].isspace():
            self.pos += 1

    def top(self):
        first = self.internal()
        stack = []
        while True:
            self.ws()
            if self.pos >= len(self.text) or self.text[self.pos] == ")":
                break
            for op in ("&&", "||", ">=", "<=", "==", "!=", ">", "<"):
                if self.text.startswith(op, self.pos):
                    self.pos += len(op)
                    break
            else:
                return self.abort()
            node = [op, None, self.internal()]
            last = first
            while stack:
                last = stack[-1]
                if self.PRIORITY[op] > self.PRIORITY[stack[-1][0]]:
                    stack.pop()
                else:
                    break
            if stack:
                node[1] = stack[-1][2]
                stack[-1][2] = node
            else:
                node[1] = last
            stack.append(node)
        return stack[0] if stack else first

    def internal(self):
        self.ws()
        t = self.text
        if self.pos >= len(t):
            return self.abort()
        if t[self.pos].isdigit():
            m = re.match(r"\d+", t[self.pos:])
            self.pos += m.end()
            return ("const", int(m.group()))
        if t.startswith("defined", self.pos):
            # shadercompile folds this at parse time, while every known variable still holds 1.
            self.pos += 7
            inner = self.internal()
            return ("defined", inner)
        if t[self.pos] == "(":
            self.pos += 1
            inner = self.top()
            if self.pos < len(t) and t[self.pos] == ")":
                self.pos += 1
                return inner
            return self.abort()
        if t[self.pos] == "$":
            m = re.match(r"[A-Za-z0-9_]*", t[self.pos + 1:])
            self.pos += 1 + m.end()
            return ("var", m.group())
        if t[self.pos] == "!":
            self.pos += 1
            return ("not", self.internal())
        return self.abort()

    def eval(self, values, node=None):
        node = self.tree if node is None else node
        kind = node[0]
        if kind == "const":
            return node[1]
        if kind == "var":
            return values.get(node[1], 0)
        if kind == "not":
            return int(not self.eval(values, node[1]))
        if kind == "defined":
            inner = node[1]
            if inner[0] == "var":
                return int(inner[1] in values)
            return self.eval({k: 1 for k in values}, inner)
        a = self.eval(values, node[1])
        if kind == "&&":
            return int(bool(a) and bool(self.eval(values, node[2])))
        if kind == "||":
            return int(bool(a) or bool(self.eval(values, node[2])))
        b = self.eval(values, node[2])
        return int({"==": a == b, "!=": a != b, ">": a > b, ">=": a >= b, "<": a < b, "<=": a <= b}[kind])


def eval_array(expr, values, node=None):
    """Vectorised Expr.eval: values maps define names to numpy int arrays."""
    import numpy as np
    node = expr.tree if node is None else node
    kind = node[0]
    if kind == "const":
        return np.int64(node[1])
    if kind == "var":
        return values.get(node[1], np.int64(0))
    if kind == "defined":
        inner = node[1]
        if inner[0] == "var":
            return np.int64(inner[1] in values)
        return np.int64(expr.eval({k: 1 for k in values}, inner))
    if kind == "not":
        inner = eval_array(expr, values, node[1])
        return (inner == 0).astype(np.int64)
    a = eval_array(expr, values, node[1])
    b = eval_array(expr, values, node[2])
    ops = {"&&": lambda: (a != 0) & (b != 0), "||": lambda: (a != 0) | (b != 0), "==": lambda: a == b,
           "!=": lambda: a != b, ">": lambda: a > b, ">=": lambda: a >= b, "<": lambda: a < b, "<=": lambda: a <= b}
    return np.asarray(ops[kind]()).astype(np.int64)


class Config:
    def __init__(self, fxc_path, vcs_name):
        self.path = Path(fxc_path)
        self.name = vcs_name
        self.profile = profile(vcs_name)
        self.dynamic, self.static, skips, centroid = [], [], [], 0
        # fxc_prep.pl edits the lines in place (Perl foreach aliasing) before it collects SKIP and CENTROID.
        lines = []
        for line in read_input(self.path):
            if re.search(r"\[XBOX\]", line):
                line = ""
            for stage in ("ps", "vs"):
                m = re.search(rf"_{stage}(\d+\w?)$", vcs_name, re.I)
                if m and re.search(rf"\[{stage}\d+\w?\]", line, re.I) and not re.search(rf"\[{stage}{m.group(1)}\]", line, re.I):
                    line = ""
            line = re.sub(r"\[[^\[\]]*\]", "", line, count=1)
            lines.append(line)
            m = re.match(r'^\s*//\s*(STATIC|DYNAMIC)\s*:\s*"(.*)"\s+"(\d+)\.\.(\d+)"', line)
            if m:
                (self.static if m.group(1) == "STATIC" else self.dynamic).append(
                    (m.group(2), int(m.group(3)), int(m.group(4))))
        for line in lines:
            m = re.match(r"^\s*//\s*SKIP\s*:\s*(.*)$", line)
            if m:
                skips.append(m.group(1))
            m = re.match(r"^\s*//\s*CENTROID\s*:\s*TEXCOORD(\d+)\s*$", line)
            if m:
                centroid |= 1 << int(m.group(1))
        self.skip_text = "".join(f"({s})||" for s in skips) + "0"
        self.skip = Expr(self.skip_text)
        self.centroid = centroid
        self.defines = self.dynamic + self.static
        self.num_dynamic = 1
        for _, lo, hi in self.dynamic:
            self.num_dynamic *= hi - lo + 1
        self.total = self.num_dynamic
        for _, lo, hi in self.static:
            self.total *= hi - lo + 1

    def values(self, combo):
        out = {}
        for name, lo, hi in self.defines:
            span = hi - lo + 1
            out[name] = combo % span + lo
            combo //= span
        return out

    def kept(self, chunk=1 << 24):
        """Yield numpy arrays of the combo indices the skip expression keeps, in order."""
        import numpy as np
        for first in range(0, self.total, chunk):
            index = np.arange(first, min(first + chunk, self.total), dtype=np.int64)
            rest = index.copy()
            values = {}
            for name, lo, hi in self.defines:
                span = hi - lo + 1
                values[name] = rest % span + lo
                rest //= span
            skip = np.broadcast_to(eval_array(self.skip, values), index.shape)
            yield index[skip == 0]

    def skipped(self, combo):
        return bool(self.skip.eval(self.values(combo)))

    def macros(self, combo):
        """The /D list shadercompile hands D3DX, in command-line order."""
        out = [("TOTALSHADERCOMBOS", self.total), ("CENTROIDMASK", self.centroid),
               ("NUMDYNAMICCOMBOS", self.num_dynamic), ("FLAGS", "0x0"), ("SHADERCOMBO", combo)]
        out += list(self.values(combo).items())
        out += [("main", "main"), ("SHADER_MODEL_" + self.profile.upper(), 1)]
        return out
