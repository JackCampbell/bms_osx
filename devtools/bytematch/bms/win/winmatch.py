#!/usr/bin/env python3
"""Per-function matcher for Black Mesa's Windows PE modules (MSVC 2013, i386).

usage: winmatch.py [--json OUT] [--map M ...] [--tu] [--list exact|miss|all] RETAIL.dll OURS...

OURS is either one linked PE with its PDB next to it (named from the PDB: procedure sizes from the
module streams, decorated names from the publics, owning object per function), or COFF .obj/.lib
files (each /Gy COMDAT is a function, named by its symbol). Only functions from objects compiled
from this tree count (not the static CRT, import stubs or Valve/Microsoft prebuilts).

Retail functions are named by the symbol survey's map(s) (default:
symbols/out/26713286/<module>.win.map, with confidence): Itanium names of the Linux counterpart,
MSVC names of object matches, plain C/export names. Both sides become one canonical demangled key
(llvm-undname / llvm-cxxfilt, then class/struct tags, calling conventions, return types, `(void)`,
`__int64`, template constructor names, anonymous namespaces normalised; deleting destructors kept
apart). Our functions pair with retail ones by key, else by qualified name without parameters when
that's unique on both sides.

Relocation-aware comparison: every 4-byte field covered by a base relocation (PE) or a relocation
record (COFF), and every rel8/rel32 call or jump leaving the function, is a field; the remaining
bytes must be identical and the field positions the same. Then:

  exact   - masked-identical at the named retail address, same size (retail may pad with int3)
  strict  - exact, and no field points at a different target where both sides can name it
            (imports by DLL!name, functions by key; unnamed retail targets aren't counted)
  found   - masked-identical somewhere in retail .text, named or not (name-independent; also
            reported for functions with no retail name)

Misses with a named partner: same_ops (same mnemonic sequence: operand/offset drift), near
(difflib >= 0.9 on mnemonics), different, size (only the size differs by padding rules).
"""
import argparse, bisect, collections, difflib, json, os, re, struct, subprocess, sys

import capstone, pefile

LLVM = os.environ.get("LLVM_BIN", "/opt/homebrew/opt/llvm/bin")
MAPS = os.environ.get("BMS_WIN_MAPS", "/Volumes/Storage/sco/bms-survey/symbols/out/26713286")

_cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
_cs.detail = True

# ---------------------------------------------------------------- names

_OPS = [("operator<<=", "operator@lsheq"), ("operator>>=", "operator@rsheq"), ("operator<<", "operator@lsh"),
        ("operator>>", "operator@rsh"), ("operator<=", "operator@le"), ("operator>=", "operator@ge"),
        ("operator->*", "operator@arrowstar"), ("operator->", "operator@arrow"), ("operator<", "operator@lt"),
        ("operator>", "operator@gt"), ("operator()", "operator@call")]


def _top_split_params(s):
    """'A::f<x>(int) const' -> ('A::f<x>', '(int)', ' const'). Params '' if none."""
    depth, end = 0, None
    tail = ""
    m = re.search(r"\)((?:\s*(?:const|volatile|&|&&))*)\s*$", s)
    if not m:
        return s, "", ""
    end = m.start()
    tail = m.group(1)
    depth = 0
    for i in range(end, -1, -1):
        c = s[i]
        if c == ")":
            depth += 1
        elif c == "(":
            depth -= 1
            if depth == 0:
                return s[:i], s[i:end + 1], tail
    return s, "", ""


def _strip_return(name):
    """Drop a leading return type: the last top-level space-separated token is the name."""
    if name.startswith("`"):
        return name
    depth, cut = 0, -1
    for i, c in enumerate(name):
        if c in "<(":
            depth += 1
        elif c in ">)":
            depth -= 1
        elif c == " " and depth == 0:
            cut = i
    if cut < 0:
        return name
    # 'Foo::operator new' / 'operator int' : keep the operator's words
    k = name.rfind("operator ")
    if k >= 0 and k < cut + 1 and name[cut + 1:].strip() and (k == 0 or name[k - 1] in " :"):
        j = name.rfind(" ", 0, k)
        while j >= 0:
            d = 0
            for c in name[:j]:
                d += c in "<(" and 1 or (c in ">)" and -1 or 0)
            if d == 0:
                break
            j = name.rfind(" ", 0, j)
        return name[j + 1:]
    return name[cut + 1:]


def canon(dem):
    """Canonical key of a demangled C++ name from either demangler."""
    s = dem.strip()
    s = s.replace("`anonymous namespace'", "{anon}").replace("(anonymous namespace)", "{anon}")
    for a, b in _OPS:
        s = s.replace(a, b)
    s = re.sub(r"\b(class|struct|union|enum)\s+", "", s)
    s = re.sub(r"\b__(cdecl|thiscall|stdcall|fastcall|ptr32|ptr64|restrict)\b\s*", "", s)
    s = re.sub(r"\bunsigned __int64\b", "unsigned long long", s)
    s = re.sub(r"\b__int64\b", "long long", s)
    s = re.sub(r"\bfalse\b", "0", s)
    s = re.sub(r"\btrue\b", "1", s)
    s = re.sub(r"\s+", " ", s)
    s = re.sub(r"\s*([^\w\s@{}])\s*", r"\1", s)
    name, params, tail = _top_split_params(s)
    name = _strip_return(name)
    if params == "(void)":
        params = "()"
    # template constructor/destructor names: X<a>::X<a> -> X<a>::X
    m = re.match(r"^(.*?)([A-Za-z_]\w*)(<.*>)::(~?)\2\3$", name)
    if m:
        name = "%s%s%s::%s%s" % (m.group(1), m.group(2), m.group(3), m.group(4), m.group(2))
    return name + params + tail.replace(" ", "")


def plain_key(raw):
    s = re.sub(r"@\d+$", "", raw)
    s = s.lstrip("@")
    return "c:" + (s[1:] if s.startswith("_") else s)


class Namer:
    """Batch-demangle names to canonical keys."""

    def __init__(self):
        self.cache = {}

    def keys(self, names):
        todo_ms = [n for n in set(names) if n not in self.cache and n.startswith("?")]
        todo_it = [n for n in set(names) if n not in self.cache and n.startswith("_Z")]
        if todo_ms:
            out = self._run([os.path.join(LLVM, "llvm-undname"), "--no-calling-convention", "--no-return-type",
                             "--no-access-specifier", "--no-member-type", "--no-variable-type"], todo_ms, pairs=True)
            for n in todo_ms:
                d = out.get(n)
                if d is None or d.startswith("error") or d == n:
                    self.cache[n] = "ms:" + n
                    continue
                if "`scalar deleting dtor'" in d:
                    d = d.replace("`scalar deleting dtor'(unsigned int)", "~" + _last_class(d) + "()")
                    self.cache[n] = canon(d) + "#D0"
                elif "`vector deleting dtor'" in d:
                    self.cache[n] = canon(d.replace("`vector deleting dtor'(unsigned int)", "~" + _last_class(d) + "()")) + "#vdel"
                else:
                    self.cache[n] = canon(d)
        if todo_it:
            lines = self._run([os.path.join(LLVM, "llvm-cxxfilt")], todo_it)
            for n, d in zip(todo_it, lines):
                if d == n:
                    self.cache[n] = "it:" + n
                    continue
                d = re.sub(r" \[clone [^\]]*\]", "", d)
                k = canon(d)
                if re.search(r"D0Ev$", n):
                    k += "#D0"
                self.cache[n] = k
        for n in names:
            if n not in self.cache:
                self.cache[n] = plain_key(n) if not n.startswith("_GLOBAL__") else n
        return [self.cache[n] for n in names]

    def key(self, name):
        return self.keys([name])[0]

    def _run(self, cmd, names, pairs=False):
        p = subprocess.run(cmd, input="\n".join(names) + "\n", capture_output=True, text=True)
        lines = p.stdout.split("\n")
        if not pairs:
            return lines[:len(names)]
        # llvm-undname echoes each input line, then its demangling, then a blank line
        out, i = {}, 0
        while i < len(lines):
            if lines[i] in ("",):
                i += 1
                continue
            if i + 1 < len(lines):
                out[lines[i]] = lines[i + 1]
            i += 3
        return out


def _last_class(d):
    m = re.search(r"([A-Za-z_]\w*)(?:<.*>)?::`(?:scalar|vector) deleting dtor'", d)
    return m.group(1) if m else "?"


def bare(key):
    """Qualified name without parameters, for statics our PDB names without signature."""
    if key.startswith(("c:", "ms:", "it:", "_GLOBAL")):
        return key
    n, p, t = _top_split_params(key)
    return n + ("#D0" if key.endswith("#D0") else "")


# ---------------------------------------------------------------- PE images

class Image:
    def __init__(self, path):
        self.path = path
        self.pe = pefile.PE(path, fast_load=True)
        self.pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_BASERELOC"],
                                                    pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.image_end = self.base + self.pe.OPTIONAL_HEADER.SizeOfImage
        self.secs = [(s.VirtualAddress, s.Misc_VirtualSize, s.get_data(), s.Name.rstrip(b"\0").decode()) for s in self.pe.sections]
        t = next(s for s in self.pe.sections if s.Name.startswith(b".text"))
        self.text_va = self.base + t.VirtualAddress
        self.text = t.get_data()[:t.Misc_VirtualSize]
        self.relocs = set()
        for blk in getattr(self.pe, "DIRECTORY_ENTRY_BASERELOC", []):
            for e in blk.entries:
                if e.type == 3:
                    self.relocs.add(self.base + e.rva)
        self.imports = {}
        for d in getattr(self.pe, "DIRECTORY_ENTRY_IMPORT", []):
            dll = d.dll.decode().lower()
            for imp in d.imports:
                self.imports[imp.address] = imp.name.decode() if imp.name else "%s#%d" % (dll, imp.ordinal)

    def read(self, va, n):
        if self.text_va <= va and va + n <= self.text_va + len(self.text):
            o = va - self.text_va
            return self.text[o:o + n]
        rva = va - self.base
        for sva, ssz, data, _ in self.secs:
            if sva <= rva < sva + ssz:
                return data[rva - sva:rva - sva + n]
        return b""

    def u32(self, va):
        b = self.read(va, 4)
        return struct.unpack("<I", b)[0] if len(b) == 4 else None

    def in_text(self, va):
        return self.text_va <= va < self.text_va + len(self.text)


def pe_fields(img, start, size):
    """(normalised bytes, [(off, len, kind, target_va)]) for a function in a PE image."""
    data = bytearray(img.read(start, size))
    fields = []
    covered = set()
    for off in range(len(data) - 3):
        if start + off in img.relocs:
            fields.append((off, 4, "abs", img.u32(start + off)))
            covered.update(range(off, off + 4))
    off = 0
    end = start + len(data)
    jtab = len(data)
    while off < jtab:
        insn = next(_cs.disasm(bytes(data[off:off + 16]), start + off, 1), None)
        if insn is None:
            off += 1
            continue
        if (insn.group(capstone.CS_GRP_JUMP) or insn.group(capstone.CS_GRP_CALL)) and insn.operands and \
                insn.operands[0].type == capstone.x86.X86_OP_IMM:
            tgt = insn.operands[0].imm & 0xffffffff
            if not (start <= tgt < end) or insn.group(capstone.CS_GRP_CALL):
                n = 4 if insn.size >= 5 else 1
                fo = off + insn.size - n
                if fo not in covered:
                    fields.append((fo, n, "rel", tgt))
                    covered.update(range(fo, fo + n))
        # MSVC puts switch targets and a byte index table after the code.
        # The relocations already describe every absolute target. Decoding the
        # table as x86 can invent branches and mask non-relocated index bytes.
        if (img.relocs and insn.id == capstone.x86.X86_INS_JMP and insn.disp_size == 4
                and insn.address + insn.disp_offset in img.relocs):
            table = insn.disp & 0xffffffff
            if (insn.address < table <= end - 4 and table in img.relocs
                    and start <= img.u32(table) < table):
                jtab = min(jtab, table - start)
        if not img.relocs:
            # Reloc-less EXEs (/FIXED / /DYNAMICBASE:NO) have no .reloc table; mask 32-bit in-image VAs.
            if insn.disp_size == 4 and insn.disp_offset:
                fo = off + insn.disp_offset
                if fo + 4 <= len(data) and fo not in covered:
                    va = struct.unpack_from("<I", data, fo)[0]
                    if img.base + 0x1000 <= va < img.image_end:
                        fields.append((fo, 4, "abs", va))
                        covered.update(range(fo, fo + 4))
                        # Inline switch jump table placed at the tail of this function in .text:
                        if insn.group(capstone.CS_GRP_JUMP) and start + off < va < end:
                            jtab = min(jtab, va - start)
            if insn.imm_size == 4 and insn.imm_offset:
                fo = off + insn.imm_offset
                if fo + 4 <= len(data) and fo not in covered:
                    va = struct.unpack_from("<I", data, fo)[0]
                    if img.base + 0x1000 <= va < img.image_end:
                        fields.append((fo, 4, "abs", va))
                        covered.update(range(fo, fo + 4))
        off += insn.size
    if not img.relocs and jtab < len(data):
        for fo in range(jtab, len(data) - 3, 4):
            if fo not in covered:
                va = struct.unpack_from("<I", data, fo)[0]
                if start <= va < end:
                    fields.append((fo, 4, "abs", va))
                    covered.update(range(fo, fo + 4))
    for fo, n, _, _ in fields:
        data[fo:fo + n] = b"\0" * n
    fields.sort()
    return bytes(data), fields


def mnemonics(img_or_bytes, start=0, size=None):
    b = img_or_bytes if isinstance(img_or_bytes, (bytes, bytearray)) else img_or_bytes.read(start, size)
    return [i.mnemonic for i in _cs.disasm(bytes(b), 0)]


# ---------------------------------------------------------------- retail side

class Retail:
    def __init__(self, path, maps, namer, min_conf=0.0):
        self.img = Image(path)
        self.names = collections.defaultdict(list)   # va -> [(raw, conf)]
        self.size = {}
        for mp in maps:
            for line in open(mp, errors="replace"):
                if line.startswith("#") or not line.strip():
                    continue
                f = line.rstrip("\n").split("\t") if "\t" in line else line.split()
                if len(f) < 3 or not f[0].startswith("0x"):
                    continue
                va, nm, sz = int(f[0], 16), f[1], int(f[2])
                conf = float(f[3]) if len(f) > 3 and re.match(r"^[\d.]+$", f[3] or "") else 1.0
                if conf < min_conf or not sz:
                    continue
                if (nm, conf) not in self.names[va]:
                    self.names[va].append((nm, conf))
                self.size[va] = max(self.size.get(va, 0), sz)
        raw = sorted(set(n for v in self.names.values() for n, _ in v))
        keys = dict(zip(raw, namer.keys(raw)))
        self.by_key = collections.defaultdict(set)
        self.by_bare = collections.defaultdict(set)
        self.key_at = collections.defaultdict(set)
        self.conf_at = {}
        for va, lst in self.names.items():
            for nm, c in lst:
                k = keys[nm]
                self.by_key[k].add(va)
                self.by_bare[bare(k)].add(va)
                self.key_at[va].add(k)
                self.conf_at[va] = max(self.conf_at.get(va, 0), c)
        self.all_starts = dict(self.size)
        self.crt = set()
        for mp in maps:
            js = re.sub(r"\.win(\.retail)?\.map.*$", ".win.json", mp)
            if js != mp and os.path.exists(js):
                for e in json.load(open(js)):
                    va = int(e["address"], 16)
                    self.all_starts.setdefault(va, e.get("size") or 0)
                    if e.get("method") == "objmatch-crt":
                        self.crt.add(va)
        self.by_size = collections.defaultdict(list)
        for va, sz in self.all_starts.items():
            self.by_size[sz].append(va)
        self.starts = sorted(self.size)
        self._fields = {}
        imps = sorted(set(self.img.imports.values()))
        ik = dict(zip(imps, namer.keys(imps)))
        self.imp_key = dict((va, "imp:" + ik[n]) for va, n in self.img.imports.items())

    def fields(self, va, size):
        k = (va, size)
        if k not in self._fields:
            self._fields[k] = pe_fields(self.img, va, size)
        return self._fields[k]

    def target_names(self, va):
        if va in self.imp_key:
            return {self.imp_key[va]}
        if va in self.key_at and self.conf_at.get(va, 0) >= 0.9:
            return self.key_at[va]
        return None


# ---------------------------------------------------------------- our side

def _own_module(path):
    """Objects compiled from this tree: absolute Jenkins paths, or archive members recorded relative
    to their library's project (Release\\x.obj). Not the static CRT (f:\\binaries\\...), import
    modules, the export file or linker-generated modules."""
    p = path.lower().replace("/", "\\")
    if p.startswith(("f:\\", "import:", "* ")) or p.endswith((".dll", ".exp")):
        return False
    if re.split(r"\\", p)[-1].startswith(("ati_", "nvtc_")):   # SDK bitmap.lib members
        return False
    return "bms_win32\\src\\" in p or not re.match(r"^[a-z]:\\", p)


def pdb_functions(pe_path, namer):
    pdb = os.path.splitext(pe_path)[0] + ".pdb"
    out = subprocess.run([os.path.join(LLVM, "llvm-pdbutil"), "dump", "--publics", "--symbols", pdb],
                         capture_output=True, text=True, errors="replace").stdout
    img = Image(pe_path)
    secva = [img.base + s.VirtualAddress for s in img.pe.sections]
    procs, pubs = {}, collections.defaultdict(list)
    mod, pending = None, None
    for line in out.split("\n"):
        m = re.match(r"^\s*Mod (\d+) \| `(.*)`:", line)
        if m:
            mod = m.group(2)
            continue
        m = re.search(r"\| S_(GPROC32|LPROC32|PUB32) \[size = \d+\] `(.*)`$", line)
        if m:
            pending = (m.group(1), m.group(2))
            continue
        if pending:
            m = re.search(r"addr = (\d+):(\d+)(?:, code size = (\d+))?", line)
            if m and 1 <= int(m.group(1)) <= len(secva):
                va = secva[int(m.group(1)) - 1] + int(m.group(2))
                if pending[0] == "PUB32":
                    if "function" in line or img.in_text(va):
                        pubs[va].append(pending[1])
                elif va not in procs:
                    procs[va] = dict(va=va, size=int(m.group(3) or 0), uname=pending[1], obj=mod,
                                     local=pending[0] == "LPROC32")
            pending = None
    funcs, crt = [], []
    for va, p in procs.items():
        if not p["size"]:
            continue
        if not _own_module(p["obj"] or ""):
            if (p["obj"] or "").lower().startswith("f:\\"):
                crt.append(p)
            continue
        dec = pubs.get(va, [])
        p["names"] = dec
        funcs.append(p)
    allnames = [n for f in funcs for n in f["names"]]
    keys = dict(zip(allnames, namer.keys(allnames)))
    for f in funcs:
        f["keys"] = [keys[n] for n in f["names"]]
        f["name"] = f["names"][0] if f["names"] else f["uname"]
        f["tu"] = re.split(r"[\\/]", f["obj"])[-1]
    # target naming for our image: every public + proc name at its address
    tnames = collections.defaultdict(set)
    for va, lst in pubs.items():
        for n, k in zip(lst, namer.keys(lst)):
            tnames[va].add(k)
    imps = sorted(set(img.imports.values()))
    ik = dict(zip(imps, namer.keys(imps)))
    for va, n in img.imports.items():
        tnames[va] = {"imp:" + ik[n]}
    img.crt_funcs = crt
    return img, sorted(funcs, key=lambda f: f["va"]), tnames


def _coff_members(path):
    d = open(path, "rb").read()
    if not d.startswith(b"!<arch>\n"):
        yield os.path.basename(path), d
        return
    off, longnames = 8, b""
    while off + 60 <= len(d):
        hdr = d[off:off + 60]
        name = hdr[:16].decode(errors="replace").strip()
        size = int(hdr[48:58].decode().strip())
        body = d[off + 60:off + 60 + size]
        if name == "//":
            longnames = body
        elif name.startswith("/") and name[1:].isdigit():
            i = int(name[1:])
            yield longnames[i:longnames.index(b"\0", i)].decode(errors="replace"), body
        elif name not in ("/", ""):
            yield name.rstrip("/"), body
        off += 60 + size + (size & 1)


def coff_functions(path, namer):
    """Functions of a COFF object or archive: one per code section with a symbol at offset 0."""
    out = []
    for member, d in _coff_members(path):
        if len(d) < 20:
            continue
        machine, nsec, _, symptr, nsym, opt, _ = struct.unpack_from("<HHIIIHH", d, 0)
        if machine != 0x14C or nsec == 0xFFFF:
            continue
        strtab = symptr + nsym * 18

        def name_of(raw):
            if raw[:4] == b"\0\0\0\0":
                o = struct.unpack_from("<I", raw, 4)[0]
                return d[strtab + o:d.index(b"\0", strtab + o)].decode(errors="replace")
            return raw.rstrip(b"\0").decode(errors="replace")
        secs = []
        for i in range(nsec):
            o = 20 + opt + i * 40
            size, ptr, rptr, _, nrel, _, chr_ = struct.unpack_from("<IIIIHHI", d, o + 16)
            relocs = [struct.unpack_from("<IIH", d, rptr + r * 10) for r in range(nrel)]
            secs.append(dict(size=size, data=d[ptr:ptr + size] if ptr else b"", relocs=relocs, chr=chr_))
        syms, fsym, i = {}, {}, 0
        while i < nsym:
            o = symptr + i * 18
            val, secno, typ, cls, naux = struct.unpack_from("<IhHBB", d, o + 8)
            nm = name_of(d[o:o + 8])
            syms[i] = nm
            if secno > 0 and val == 0 and (typ >> 4) == 2 and cls in (2, 3):
                fsym.setdefault(secno, nm)
            i += 1 + naux
        for idx, s in enumerate(secs, 1):
            if not (s["chr"] & 0x20) or not s["size"] or idx not in fsym:
                continue
            fields = []
            data = bytearray(s["data"])
            for va, si, ty in s["relocs"]:
                n = 4 if ty in (6, 7, 0x14, 0xB, 0xA) else 2
                kind = "rel" if ty == 0x14 else "abs"
                fields.append((va, n, kind, syms.get(si, "?")))
                data[va:va + n] = b"\0" * n
            fields.sort()
            out.append(dict(name=fsym[idx], tu=member.replace("\\", "/").split("/")[-1], size=s["size"],
                            va=0, local=False, norm=(bytes(data), fields), raw=s["data"]))
    keys = namer.keys([f["name"] for f in out])
    for f, k in zip(out, keys):
        f["keys"] = [k]
        f["uname"] = f["name"]
    return out


def _target_key(namer, sym):
    if sym.startswith("__imp_"):
        return "imp:" + namer.key(sym[6:])
    return namer.key(sym)


# ---------------------------------------------------------------- matching

def compare(ours, theirs):
    (ob, of), (rb, rf) = ours, theirs
    if ob != rb[:len(ob)]:
        return False
    return [(o, n) for o, n, _, _ in of] == [(o, n) for o, n, _, _ in rf if o < len(ob)]


def classify(img, f, rimg, rva, rsize):
    a = mnemonics(img, f["va"], f["size"]) if not isinstance(img, bytes) else mnemonics(img)
    b = mnemonics(rimg, rva, rsize)
    if a == b:
        return "same_ops"
    r = difflib.SequenceMatcher(None, a, b, autojunk=False).ratio()
    return "near" if r >= 0.9 else "different"


def padded(R, rva, ours_size, rsize):
    """Retail's function at RVA ends where ours does. The map's sizes are estimates (often one byte
    short or long), so accept when the next retail byte is padding, a known function start, or the
    map size isn't larger than ours: a masked-identical prefix ending in our last instruction is the
    whole function, since nothing in it can reach further."""
    if rsize <= ours_size:
        return True
    nxt = R.img.read(rva + ours_size, 1)
    return not nxt or nxt[0] in (0xCC, 0x90) or (rva + ours_size) in R.size


def run(retail_path, ours_path, maps, args):
    namer = Namer()
    R = Retail(retail_path, maps, namer, args.min_confidence)
    coff = [p for p in ours_path if p.lower().endswith((".obj", ".lib"))]
    if coff:
        img, tnames, funcs = None, None, []
        seen = set()
        for p in coff:
            for f in coff_functions(p, namer):
                if f["name"] not in seen:   # COMDAT copies of inline functions: the first object's
                    seen.add(f["name"])
                    funcs.append(f)
    else:
        img, funcs, tnames = pdb_functions(ours_path[0], namer)
    rtext = R.img.text
    if img is not None:
        # the static CRT is the same libcmt build: retail functions identical to ours are CRT too
        for c in getattr(img, "crt_funcs", []):
            for va in found(pe_fields(img, c["va"], c["size"]), R, rtext, limit=4):
                R.crt.add(va)
    res = []
    for f in funcs:
        mine = f["norm"] if img is None else pe_fields(img, f["va"], f["size"])
        cands = set()
        for k in f["keys"]:
            cands |= R.by_key.get(k, set())
        how = "key" if cands else None
        if not cands:
            bk = bare(f["keys"][0]) if f["keys"] else canon(f["uname"])
            if f["local"] or not f["keys"]:
                bk = canon(f["uname"])
            hits = R.by_bare.get(bk, set())
            if len(hits) == 1:
                cands, how = hits, "bare"
        r = dict(name=f["name"], uname=f.get("uname"), tu=f["tu"], size=f["size"], va=f["va"], status="unnamed")
        best = None
        for rva in sorted(cands):
            rsz = R.size[rva]
            rf = R.fields(rva, max(rsz, f["size"]))
            if compare(mine, rf) and padded(R, rva, f["size"], rsz):
                best = rva
                break
        if best is not None:
            r.update(status="exact", retail=best, pair=how)
            # target check
            rf = R.fields(best, max(R.size[best], f["size"]))
            bad = []
            for (o, n, kind, t1), (_, _, _, t2) in zip(mine[1], [x for x in rf[1] if x[0] < f["size"]]):
                a = tnames.get(t1) if img is not None else {_target_key(namer, t1)}
                b = R.target_names(t2)
                if a and b and not (a & b):
                    bad.append("+%#x %s != %s" % (o, sorted(a)[0], sorted(b)[0]))
            if bad:
                r["status"] = "wrong_target"
                r["targets"] = bad[:4]
        elif cands:
            rva = min(cands, key=lambda v: abs(R.size[v] - f["size"]))
            r.update(status=classify(img if img is not None else f["raw"], f, R.img, rva, R.size[rva]),
                     retail=rva, retail_size=R.size[rva], pair=how)
            rf = R.fields(rva, max(R.size[rva], f["size"]))
            if compare(mine, rf):
                r["status"] = "size"
        # name-independent search
        if not args.no_search:
            if r["status"] in ("exact", "wrong_target"):
                r["found"] = True
            else:
                hits = found(mine, R, rtext)
                r["found"] = bool(hits)
                if hits:
                    r["found_at"] = hits[0]
                    r["found_unique"] = len(hits) == 1
                    if hits[0] in R.key_at:
                        r["found_name"] = sorted(n for n, _ in R.names[hits[0]])[0]
        res.append(r)
    return R, img, res


def found(mine, R, rtext, limit=2):
    """Retail addresses (up to LIMIT) where our masked function occurs."""
    b, fl = mine
    if len(b) < 1:
        return []
    mask = bytearray(b"\1" * len(b))
    for o, n, _, _ in fl:
        mask[o:o + n] = b"\0" * n
    best, cur, bs = (0, 0), 0, 0
    for i, m in enumerate(mask):
        if m:
            if cur == 0:
                bs = i
            cur += 1
            if cur > best[1]:
                best = (bs, cur)
        else:
            cur = 0
    a0, alen = best
    alen = min(alen, 32)
    anchor = b[a0:a0 + alen]
    hits = []
    if alen < 4:
        # too little fixed code for a text search: try every retail function start of a close size
        for sz in range(len(b), len(b) + 16):
            for va in R.by_size.get(sz, ()):
                if compare(mine, R.fields(va, len(b))) and padded(R, va, len(b), sz):
                    hits.append(va)
                    if len(hits) >= limit:
                        return hits
        return hits
    pos = rtext.find(anchor)
    tries = 0
    while pos >= 0 and tries < 4000:
        st = pos - a0
        if st >= 0:
            va = R.img.text_va + st
            if compare(mine, pe_fields(R.img, va, len(b))):
                hits.append(va)
                if len(hits) >= limit:
                    return hits
        pos = rtext.find(anchor, pos + 1)
        tries += 1
    return hits


def summarize(res):
    c = collections.Counter()
    for r in res:
        n = r["size"]
        c["funcs"] += 1
        c["bytes"] += n
        if r["status"] != "unnamed":
            c["named"] += 1
            c["named_bytes"] += n
        if r["status"] in ("exact", "wrong_target"):
            c["exact"] += 1
            c["exact_bytes"] += n
        if r["status"] == "exact":
            c["strict"] += 1
            c["strict_bytes"] += n
        if r.get("found"):
            c["found"] += 1
            c["found_bytes"] += n
        c["st_" + r["status"]] += 1
    return c


def fmt(c):
    p = lambda a, b: 100.0 * a / max(1, b)
    return ("%d funcs (%d B): named %d (%.1f%% B) | exact %d (%.1f%% B) | strict %d (%.1f%% B) | found %d (%.1f%% B)" % (
        c["funcs"], c["bytes"], c["named"], p(c["named_bytes"], c["bytes"]), c["exact"], p(c["exact_bytes"], c["bytes"]),
        c["strict"], p(c["strict_bytes"], c["bytes"]), c["found"], p(c["found_bytes"], c["bytes"])))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("retail")
    ap.add_argument("ours", nargs="+", help="linked PE (PDB next to it), or .obj/.lib files")
    ap.add_argument("--map", action="append", default=[])
    ap.add_argument("--min-confidence", type=float, default=0.0)
    ap.add_argument("--retail-from", type=lambda x: int(x, 16), default=0,
                    help="count retail coverage only from this address (skip prebuilt code linked first)")
    ap.add_argument("--json")
    ap.add_argument("--tu", action="store_true", help="per-object breakdown")
    ap.add_argument("--list", choices=["exact", "miss", "all"])
    ap.add_argument("--no-search", action="store_true")
    ap.add_argument("--labels", action="store_true",
                    help="list retail map labels our byte-identical functions contradict (min 16 bytes, found once)")
    a = ap.parse_args()
    stem = os.path.join(MAPS, os.path.splitext(os.path.basename(a.retail))[0] + ".win.map")
    default_map = next((stem + s for s in (".w2e", ".w2d", ".w2c", ".w2b", ".w2", "") if os.path.exists(stem + s)), None)
    maps = a.map or ([default_map] if default_map else [])
    maps = [m if os.path.exists(m) else os.path.join(MAPS, m) for m in maps]
    R, img, res = run(a.retail, a.ours, maps, a)
    tot = summarize(res)
    hit = set(r.get("retail") for r in res if r["status"] in ("exact", "wrong_target")) | \
        set(r["found_at"] for r in res if r.get("found_at"))
    own = dict((va, sz) for va, sz in R.all_starts.items() if va not in R.crt and sz and va >= a.retail_from)
    tot["retail_own_funcs"], tot["retail_own_bytes"] = len(own), sum(own.values())
    tot["retail_covered_funcs"] = sum(1 for va in own if va in hit)
    tot["retail_covered_bytes"] = sum(sz for va, sz in own.items() if va in hit)
    print("%s vs %s" % (" ".join(os.path.basename(p) for p in a.ours[:3]), a.retail))
    print("  retail non-CRT functions covered: %d/%d, %.1f%% of %d bytes" % (
        tot["retail_covered_funcs"], len(own), 100.0 * tot["retail_covered_bytes"] / max(1, tot["retail_own_bytes"]),
        tot["retail_own_bytes"]))
    print("  " + fmt(tot))
    print("  status: " + ", ".join("%s %d" % (k[3:], v) for k, v in sorted(tot.items()) if k.startswith("st_")))
    if a.tu:
        by = collections.defaultdict(list)
        for r in res:
            by[r["tu"]].append(r)
        for tu in sorted(by):
            c = summarize(by[tu])
            full = "  FULL" if c["strict"] == c["funcs"] else ""
            print("  %-34s %4d fns  strict %4d (%5.1f%% B)  found %4d%s" % (
                tu[:34], c["funcs"], c["strict"], 100.0 * c["strict_bytes"] / max(1, c["bytes"]), c["found"], full))
    if a.list:
        for r in res:
            ok = r["status"] == "exact"
            if a.list == "all" or (a.list == "exact") == ok:
                print("  %-12s %6d %-24s %s%s" % (r["status"], r["size"], r["tu"][:24], r["name"][:120],
                                                  ("  " + "; ".join(r["targets"])) if r.get("targets") else ""))
    if a.labels:
        namer = Namer()
        print("  label suspects (address: map label -> ours):")
        for r in res:
            at = r.get("found_at")
            if not at or not r.get("found_unique") or r["size"] < 16 or at not in R.key_at:
                continue
            ours = r["name"]
            mine = set(namer.keys([ours])) | {canon(r["uname"])} if r.get("uname") else set(namer.keys([ours]))
            if not ({bare(k) for k in mine} & {bare(k) for k in R.key_at[at]}):
                print("    %#x %-60s -> %s" % (at, sorted(n for n, _ in R.names[at])[0][:60], ours[:100]))
    if a.json:
        with open(a.json, "w") as f:
            json.dump(dict(retail=a.retail, ours=a.ours, maps=maps, summary=tot, functions=res), f, indent=0)


if __name__ == "__main__":
    main()
