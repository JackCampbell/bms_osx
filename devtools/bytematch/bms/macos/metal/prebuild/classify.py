#!/usr/bin/env python3
"""classify.py: why the shipped pipeline lists missed a session's pipelines (lane bms-r12-prebuild).

Usage:
  classify.py --map <glsl2msl.txt> --index <corpus index.tsv> --shipped <tometal_pipelines.bin> \
      [--maps <tometal_maprecipes.bin>] [--user <mtlpipelines.bin>] [--log <terminal log>] [--inc <fxctmp9 dir> ...]

glsl2msl.txt: the rewriter's output over the corpus (glsltomsl_cli -), "<glsl hash> <msl hash> <stage>" per line;
with index.tsv it names every shipped shader: file, static index and dynamic combo (its label).

Each missed recipe (a recipe of the user's list that is not in the shipped lists, or a "pipeline (background)" line of
the log) is compared with the shipped recipes of the same vertex and pixel shader files. The closest one (fewest
differing parts) says what was new:
  dyn      only the dynamic combos of the shaders differ (runtime state: flashlight, lights, fog, skinning ...)
  static   a static combo (a material) no shipped recipe of these files uses
  vertex   the vertex layout
  blend    blend, write mask, alpha test or alpha to coverage
  targets  colour / depth / stencil formats or the sample count
The dynamic-combo bits that differ are decoded with the shaders' combo headers (fxctmp9/*.inc).
"""
import argparse
import collections
import re
import struct
import sys
from pathlib import Path

REC = 192
RECIPE_MAGIC = 0x504C544D


def parse_recipe(b):
    vs, ps = struct.unpack_from("<QQ", b, 0)
    o = 16
    color = struct.unpack_from("<4I", b, o); o += 16
    depth, stencil = struct.unpack_from("<2I", b, o); o += 8
    attr_fmt = struct.unpack_from("<16I", b, o); o += 64
    attr_off = struct.unpack_from("<16H", b, o); o += 32
    attr_buf = b[o:o + 16]; o += 16
    lstride = struct.unpack_from("<8H", b, o); o += 16
    lstep = b[o:o + 8]; o += 8
    wmask = b[o:o + 4]; o += 4
    alpha_test, samples, a2c, blend_en = b[o:o + 4]; o += 4
    blend = b[o:o + 6]; o += 6
    rgb_only = b[o]; o += 2
    assert o == REC, o
    return {
        "vs": vs, "ps": ps,
        "vertex": (attr_fmt, attr_off, bytes(attr_buf), lstride, bytes(lstep)),
        "blend": (bytes(wmask), alpha_test, a2c, blend_en, bytes(blend) if blend_en else b""),
        "targets": (color, depth, stencil, samples, rgb_only),
        "raw": bytes(b),
    }


def read_list(path):
    data = Path(path).read_bytes()
    magic, ver, size = struct.unpack_from("<III", data, 0)
    assert magic == RECIPE_MAGIC and size == REC, (path, hex(magic), size)
    return [parse_recipe(data[o:o + REC]) for o in range(12, len(data) - REC + 1, REC)]


def read_maps(path):
    data = Path(path).read_bytes()
    magic, ver, size, n = struct.unpack_from("<IIII", data, 0)
    o, out = 16, {}
    for _ in range(n):
        ln, = struct.unpack_from("<I", data, o); o += 4
        name = data[o:o + ln].decode(); o += ln
        cnt, = struct.unpack_from("<I", data, o); o += 4
        out[name] = [parse_recipe(data[o + i * REC:o + (i + 1) * REC]) for i in range(cnt)]
        o += cnt * REC
    return out


LABEL = re.compile(r"(\S+) (?:vs|ps)-file (\S+) (?:vs|ps)-index (\d+) (?:vs|ps)-combo (\d+)")


class Combos:
    """Dynamic and static combo layouts from the shader's fxctmp9 header."""

    def __init__(self, inc_dirs):
        self.files = {}
        for d in inc_dirs:
            for p in Path(d).glob("*.inc"):
                self.files.setdefault(p.stem.lower(), p)
        self.cache = {}

    def layout(self, name):
        name = name.lower()
        if name in self.cache:
            return self.cache[name]
        p = self.files.get(name)
        res = None
        if p:
            t = p.read_text(errors="replace")
            dyn = self._formula(t, "Dynamic_Index")
            sta = self._formula(t, "Static_Index")
            rng = {}
            for kind in ("Dynamic", "Static"):
                m = re.search(r"s_%sComboArray_\w+\[\d+\]\s*=\s*\{(.*?)\};" % kind, t, re.S)
                if m:
                    for n, lo, hi in re.findall(r'\{\s*"(\w+)",\s*(\d+),\s*(\d+)\s*\}', m.group(1)):
                        rng[n] = (int(lo), int(hi))
            res = (dyn, sta, rng)
        self.cache[name] = res
        return res

    @staticmethod
    def _formula(t, cls):
        m = re.search(r"class \w+_%s\b.*?int GetIndex\(\).*?return (.*?);" % cls, t, re.S)
        if not m:
            return []
        return [(int(a), n) for a, n in re.findall(r"\(\s*(\d+)\s*\*\s*m_n(\w+)\s*\)", m.group(1))]

    def decode(self, name, index, which):
        """{var: value} of a dynamic combo (which='dyn') or static index ('static')."""
        lay = self.layout(name)
        if not lay:
            return None
        terms = lay[0] if which == "dyn" else lay[1]
        rng = lay[2]
        out = {}
        # mixed radix, largest multiplier first; skipped vars share a multiplier with range 0..0
        for mult, var in sorted(terms, key=lambda x: -x[0]):
            lo, hi = rng.get(var, (0, 0))
            if hi == lo:
                out[var] = lo
                continue
            v = index // mult
            out[var] = v
            index -= v * mult
        return out


def shader_names(map_path, index_path):
    """{msl hash: (stage, file, static index, dynamic combo)}"""
    lab = {}
    for line in Path(index_path).read_text().splitlines():
        h, st, label = (line.split("\t") + [""])[:3]
        lab[int(h, 16)] = (st, label)
    out = {}
    for line in Path(map_path).read_text().splitlines():
        parts = line.split()
        if len(parts) < 3 or parts[0] == "FAIL":
            continue
        g, m = int(parts[0], 16), int(parts[1], 16)
        st, label = lab.get(g, (parts[2], ""))
        mm = LABEL.search(label)
        if mm:
            out[m] = (st, mm.group(2).lower(), int(mm.group(3)), int(mm.group(4)))
        else:
            out[m] = (st, label.split(" ")[0].lower() if label else "?", -1, -1)
    return out


def dyn_bits(combos, a, b):
    """The dynamic-combo variables that differ between shader names a and b (same file)."""
    if a[3] == b[3]:
        return []
    da, db = combos.decode(a[1], a[3], "dyn"), combos.decode(b[1], b[3], "dyn")
    if da is None or db is None:
        return ["?"]
    return [k for k in db if da.get(k) != db.get(k)]


def classify(miss, shipped_by_files, combos, known):
    """Hierarchical: what was new about the missed recipe, compared with the shipped recipes.
    (category, detail list, closest shipped recipe)
      state    the exact shader pair is recorded: the vertex layout, blend or targets differ (detail: which)
      dyn      the material (vs static + ps static) is recorded with other dynamic combos (detail: the variables,
               plus the state parts that also differ from the closest such recipe)
      static   a static combo of vs or ps that no shipped recipe uses (a material nobody recorded)
      pairing  both static combos are recorded, never together
      newpair  no shipped recipe uses these vertex and pixel shader files together"""
    vsf, psf = miss["vsn"][1], miss["psn"][1]
    cands = shipped_by_files.get((vsf, psf), [])
    if not cands:
        return "newpair", [], None

    def state_diff(s):
        return [p for p in ("vertex", "blend", "targets") if s[p] != miss[p]]

    same = [s for s in cands if s["vs"] == miss["vs"] and s["ps"] == miss["ps"]]
    if same:
        best = min(same, key=lambda s: len(state_diff(s)))
        return "state", state_diff(best), best
    mat = [s for s in cands if s["vsn"][2] == miss["vsn"][2] and s["psn"][2] == miss["psn"][2]]
    if mat:
        def key(s):
            dd = bin(s["vsn"][3] ^ miss["vsn"][3]).count("1") + bin(s["psn"][3] ^ miss["psn"][3]).count("1")
            return (len(state_diff(s)), dd)
        best = min(mat, key=key)
        bits = [f"vs:{k}" for k in dyn_bits(combos, best["vsn"], miss["vsn"])] + [f"ps:{k}" for k in dyn_bits(combos, best["psn"], miss["psn"])]
        return "dyn", bits + [f"+{p}" for p in state_diff(best)], best
    if (vsf, miss["vsn"][2]) not in known or (psf, miss["psn"][2]) not in known:
        det = [f"{st}:{n[1]}" for st, n in (("vs", miss["vsn"]), ("ps", miss["psn"])) if (n[1], n[2]) not in known]
        return "static", det, None
    return "pairing", [], None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--map", required=True)
    ap.add_argument("--index", required=True)
    ap.add_argument("--shipped", required=True)
    ap.add_argument("--maps")
    ap.add_argument("--user")
    ap.add_argument("--log")
    ap.add_argument("--inc", nargs="*", default=[])
    ap.add_argument("--samples", type=int, default=8, help="the session's MSAA (shipped 1x copies at other counts are compared too)")
    ap.add_argument("--verbose", action="store_true")
    a = ap.parse_args()

    names = shader_names(a.map, a.index)
    combos = Combos(a.inc)
    shipped = read_list(a.shipped)
    if a.maps:
        for lst in read_maps(a.maps).values():
            shipped.extend(lst)
    raw_set = {r["raw"] for r in shipped}
    by_files = collections.defaultdict(list)
    for r in shipped:
        r["vsn"], r["psn"] = names.get(r["vs"]), names.get(r["ps"])
        if r["vsn"] and r["psn"]:
            by_files[(r["vsn"][1], r["psn"][1])].append(r)
    known = set()
    for rs in by_files.values():
        for r in rs:
            known.add(r["vsn"][1:3])
            known.add(r["psn"][1:3])

    def report(title, misses):
        print(f"\n== {title}: {len(misses)} recipes")
        causes, details, pairs = collections.Counter(), collections.defaultdict(collections.Counter), collections.Counter()
        rows = []
        for m in misses:
            cat, det, s = classify(m, by_files, combos, known)
            causes[cat] += 1
            pairs[(m["vsn"][1], m["psn"][1])] += 1
            details[cat]["+".join(sorted(det)) or "-"] += 1
            for x in det:
                details[cat + " (each)"][x] += 1
            rows.append((m, cat, s, det))
        print("cause:")
        for k, v in causes.most_common():
            print(f"  {v:4}  {k}")
        for cat in sorted(details):
            print(f"  {cat}:")
            for k, v in details[cat].most_common(12):
                print(f"      {v:4}  {k}")
        print("shader pairs:")
        for k, v in pairs.most_common(15):
            print(f"  {v:4}  {k[0]} + {k[1]}")
        if a.verbose:
            for m, cat, s, det in rows:
                print(" ", m["vsn"][1:], m["psn"][1:], cat, det, "| closest", s["vsn"][1:] if s else None, s["psn"][1:] if s else None)
        return rows

    if a.user:
        user = read_list(a.user)
        miss, unknown = [], 0
        for r in user:
            r["vsn"], r["psn"] = names.get(r["vs"]), names.get(r["ps"])
            if r["raw"] in raw_set:
                continue
            if not r["vsn"] or not r["psn"]:
                unknown += 1
                continue
            miss.append(r)
        print(f"user list: {len(user)} recipes, {len(user) - len(miss) - unknown} also in the shipped lists, {unknown} with a shader the corpus lacks")
        report("user list", miss)

    if a.log:
        # "pipeline (background) <vs name> <vs label> + <ps name> <ps label>, N ms": only the shaders are named; compare the
        # shader pair with the shipped recipes' (state unknown: the closest by shaders alone).
        pat = re.compile(r"pipeline \(background\) (\S+ vs-file \S+ vs-index \d+ vs-combo \d+) \+ (\S+ ps-file \S+ ps-index \d+ ps-combo \d+), ([\d.]+) ms")
        miss = collections.Counter()
        ms = []
        for line in Path(a.log).read_text(errors="replace").splitlines():
            m = pat.search(line)
            if not m:
                continue
            v, p = LABEL.search(m.group(1)), LABEL.search(m.group(2))
            miss[((v.group(2).lower(), int(v.group(3)), int(v.group(4))), (p.group(2).lower(), int(p.group(3)), int(p.group(4))))] += 1
            ms.append(float(m.group(3)))
        ms.sort()
        print(f"\n== log: {sum(miss.values())} background builds (median {ms[len(ms)//2]:.1f} ms, max {ms[-1]:.1f}), {len(miss)} shader pairs")
        causes, details = collections.Counter(), collections.defaultdict(collections.Counter)
        shipped_pairs = {(r["vsn"][1:], r["psn"][1:]) for rs in by_files.values() for r in rs}
        for (vk, pk), n in miss.items():
            # a stand-in recipe: the shaders named in the log; the state is unknown (taken as any recorded one's)
            vsn, psn = ("vs",) + vk, ("ps",) + pk
            cands = by_files.get((vk[0], pk[0]), [])
            if (vk, pk) in shipped_pairs:
                causes["state"] += n
                continue
            if not cands:
                causes["newpair"] += n
                continue
            mat = [s for s in cands if s["vsn"][2] == vk[1] and s["psn"][2] == pk[1]]
            if mat:
                best = min(mat, key=lambda s: bin(s["vsn"][3] ^ vk[2]).count("1") + bin(s["psn"][3] ^ pk[2]).count("1"))
                bits = [f"vs:{k}" for k in dyn_bits(combos, best["vsn"], vsn)] + [f"ps:{k}" for k in dyn_bits(combos, best["psn"], psn)]
                causes["dyn"] += n
                details["dyn"]["+".join(sorted(bits))] += n
                for b in bits:
                    details["dyn (each)"][b] += n
                continue
            if (vk[0], vk[1]) not in known or (pk[0], pk[1]) not in known:
                causes["static"] += n
                for st, k in (("vs", vk), ("ps", pk)):
                    if (k[0], k[1]) not in known:
                        details["static"][f"{st}:{k[0]}"] += n
                continue
            causes["pairing"] += n
        print("cause (by shaders; the log does not give the state, so 'state' = a recorded shader pair):")
        for k, v in causes.most_common():
            print(f"  {v:4}  {k}")
        for cat in sorted(details):
            print(f"  {cat}:")
            for k, v in details[cat].most_common(12):
                print(f"      {v:4}  {k}")



if __name__ == "__main__":
    main()
