#!/usr/bin/env python3
"""tometal's shipped shader libraries, built from inputs in git (and checked before staging).

The inputs (shipped/ next to this file):
  corpus.tar.xz   GLSL that ToGL's D3D9 translator produced for every shader recorded (-mtl_dump_shaders),
                  <glsl hash>_<vs|ps>.glsl, plus index.tsv: <glsl hash> <vs|ps> <shader name and label>.
                  GLSL does not depend on the MSL rewriter, so it stays valid when tometal/glsltomsl.cpp changes.

build:  shipped.py build <source root> <bin dir> <work dir> [--min-macos 11.0]
  1. compiles the rewriter for the host (tometal/glsltomsl.cpp with metal/glsltomsl_cli.cpp),
  2. translates the corpus into MSL, exactly what tometal produces at runtime, named by its hash,
  3. builds bin/tometal_shaders.<x>.metallib with build_metallib.py (compiled functions cached in the work dir),
  4. writes bin/tometal_shipped.json: the rewriter's and corpus's SHA-256, each library's SHA-256, counts.
  So the libraries always match the rewriter they were built with: a rewriter change rebuilds them.

check:  shipped.py check <source root> <dir with the libraries> [--work <dir>]
  Refuses (exit 1, reasons on stderr) unless:
  - tometal_shipped.json is there and every library matches its SHA-256 (no stale copies),
  - it was built with the rewriter in this tree (SHA-256 of tometal/glsltomsl.cpp and glsltomsl.h),
  - translating the corpus with this tree's rewriter gives exactly the libraries' functions (with --work, or
    when the manifest's work dir still exists).
  build/stage.py and metal/stage_metal.sh run it before they copy the libraries.

import:  shipped.py import <corpus dir> [...] [--libs <dir>]
  Rebuilds shipped/corpus.tar.xz from recorded corpora (directories with <hash>_<vs|ps>.glsl and .metal from
  -mtl_dump_shaders). With --libs, reports the libraries' functions the corpus does not reproduce.
"""
import argparse
import hashlib
import io
import json
import os
import re
import subprocess
import sys
import tarfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
SHIPPED = HERE / "shipped"
REWRITER = ("tometal/glsltomsl.cpp", "tometal/glsltomsl.h")


def fnv1a64(data: bytes) -> int:
    h = 1469598103934665603
    for b in data:
        h = ((h ^ b) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return h


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def rewriter_sha(root: Path) -> str:
    h = hashlib.sha256()
    for rel in REWRITER:
        h.update(rel.encode() + b"\0" + (root / rel).read_bytes() + b"\0")
    return h.hexdigest()


def library_functions(lib_dir: Path):
    names = set()
    for lib in sorted(lib_dir.glob("tometal_shaders.*.metallib")):
        names.update(int(m.group(1), 16) for m in re.finditer(rb"togl_([0-9a-f]{16})", lib.read_bytes()))
    return names


def rewriter_cli(root: Path, work: Path) -> Path:
    """The host build of tometal/glsltomsl.cpp, rebuilt when its sources change."""
    cli = work / "glsltomsl_cli"
    srcs = [HERE / "glsltomsl_cli.cpp", root / REWRITER[0]]
    stamp = work / "glsltomsl_cli.sha"
    want = rewriter_sha(root) + sha256(srcs[0])
    if not cli.exists() or not stamp.exists() or stamp.read_text() != want:
        work.mkdir(parents=True, exist_ok=True)
        subprocess.run(["xcrun", "clang++", "-std=c++17", "-O2", "-w", "-o", str(cli), *map(str, srcs)], check=True)
        stamp.write_text(want)
    return cli


def extract_corpus(work: Path):
    """corpus.tar.xz into <work>/glsl (again when the archive changed); returns the index rows."""
    archive = SHIPPED / "corpus.tar.xz"
    glsl = work / "glsl"
    stamp = work / "glsl.sha"
    digest = sha256(archive)
    if not stamp.exists() or stamp.read_text() != digest:
        if glsl.exists():
            for f in glsl.iterdir():
                f.unlink()
        glsl.mkdir(parents=True, exist_ok=True)
        with tarfile.open(archive, "r:xz") as tar:
            for m in tar.getmembers():
                if m.isfile() and "/" not in m.name and ".." not in m.name:
                    (glsl / m.name).write_bytes(tar.extractfile(m).read())
        stamp.write_text(digest)
    rows = []
    for line in (glsl / "index.tsv").read_text().splitlines():
        h, stage, label = (line.split("\t") + [""])[:3]
        rows.append((h, stage, label))
    return glsl, rows


def translate(cli: Path, glsl: Path, rows, out_dir):
    """Runs the rewriter over the corpus: {glsl hash: (msl hash, stage)}. out_dir None: no files written."""
    if out_dir is not None:
        out_dir.mkdir(parents=True, exist_ok=True)
        for f in out_dir.glob("*.metal"):
            f.unlink()
    listing = "".join(f"{glsl / (h + '_' + st + '.glsl')} {st} {label}\n" for h, st, label in rows)
    r = subprocess.run([str(cli), str(out_dir) if out_dir is not None else "-"], input=listing,
                       capture_output=True, text=True)
    mapping, failed = {}, []
    for line in r.stdout.splitlines():
        parts = line.split()
        if parts[0] == "FAIL":
            failed.append(line)
        else:
            mapping[int(parts[0], 16)] = (int(parts[1], 16), parts[2])
    if failed:
        raise SystemExit("rewriter failed on the corpus:\n" + "\n".join(failed[:20]))
    return mapping


def cmd_build(a):
    root, bin_dir, work = a.root.resolve(), a.bin.resolve(), a.work.resolve()
    cli = rewriter_cli(root, work)
    glsl, rows = extract_corpus(work)
    msl = work / "msl"
    # Same corpus, rewriter and target, libraries still the files the manifest names: keep the libraries;
    # translating the corpus for the MSL hashes is enough (no files, no compile, no link).
    reuse = False
    old_manifest = bin_dir / "tometal_shipped.json"
    if old_manifest.exists():
        om = json.loads(old_manifest.read_text())
        old_libs = sorted(bin_dir.glob("tometal_shaders.*.metallib"))
        reuse = (om.get("corpus_sha256") == sha256(SHIPPED / "corpus.tar.xz") and om.get("rewriter_sha256") == rewriter_sha(root)
                 and om.get("min_macos") == a.min_macos and old_libs
                 and {k for k in om["files"] if k.startswith("tometal_shaders.")} == {p.name for p in old_libs}
                 and all(om["files"].get(p.name) == sha256(p) for p in old_libs))
    if reuse:
        print(f"{bin_dir}: corpus, rewriter and target unchanged: the shader libraries are kept")
        mapping = translate(cli, glsl, rows, None)
    else:
        mapping = translate(cli, glsl, rows, msl)
        subprocess.run([sys.executable, str(HERE / "build_metallib.py"), str(msl), str(bin_dir), "--cache", str(work / "air"),
                        "--min-macos", a.min_macos], check=True)
    libs = sorted(bin_dir.glob("tometal_shaders.*.metallib"))
    functions = library_functions(bin_dir)
    want = {m for m, _ in mapping.values()}
    if functions != want:
        raise SystemExit(f"libraries hold {len(functions)} functions, the corpus translates to {len(want)} "
                         f"({len(want - functions)} not built, {len(functions - want)} extra)")
    manifest = {
        "about": "tometal shipped shaders, built by devtools/bytematch/bms/macos/metal/shipped.py from git",
        "rewriter_sha256": rewriter_sha(root),
        "corpus_sha256": sha256(SHIPPED / "corpus.tar.xz"),
        "min_macos": a.min_macos,
        "shaders": len(rows), "functions": len(functions),
        "work_dir": str(work),
        "files": {str(p.relative_to(bin_dir)): sha256(p) for p in libs},
    }
    (bin_dir / "tometal_shipped.json").write_text(json.dumps(manifest, indent=1) + "\n")
    print(f"{bin_dir}: {len(functions)} functions in {len(libs)} libraries, "
          f"rewriter {manifest['rewriter_sha256'][:12]}")


def check(root: Path, lib_dir: Path, work=None):
    """Problems that make the libraries unfit to ship from this tree (empty list: fine)."""
    problems = []
    manifest_path = lib_dir / "tometal_shipped.json"
    libs = sorted(lib_dir.glob("tometal_shaders.*.metallib"))
    if not manifest_path.exists():
        return [f"{manifest_path.name} is missing: these libraries were not built by shipped.py from git "
                "(copied from a lane folder?); rebuild with waf"]
    m = json.loads(manifest_path.read_text())
    for p in libs:
        name = str(p.relative_to(lib_dir))
        if m["files"].get(name) != sha256(p):
            problems.append(f"{name} is not the file its manifest names (a stale or foreign copy)")
    for name in m["files"]:
        if not (lib_dir / name).exists():
            problems.append(f"{name} is missing")
    if m["rewriter_sha256"] != rewriter_sha(root):
        problems.append("built with another MSL rewriter than this tree's tometal/glsltomsl.cpp: rebuild (waf)")
    functions = library_functions(lib_dir)
    work = work or (Path(m["work_dir"]) if m.get("work_dir") and Path(m["work_dir"]).exists() else None)
    if work is not None and not problems:
        mapping = translate(rewriter_cli(root, work), *extract_corpus(work), None)
        want = {h for h, _ in mapping.values()}
        if want != functions:
            problems.append(f"this tree's rewriter translates the corpus to {len(want)} shaders, the libraries hold "
                            f"{len(functions)} ({len(want - functions)} missing, {len(functions - want)} not in the corpus)")
    return problems


def cmd_check(a):
    problems = check(a.root.resolve(), a.dir.resolve(), a.work)
    for p in problems:
        print(f"shipped.py check: {p}", file=sys.stderr)
    if not problems:
        print(f"{a.dir}: shipped shader libraries match this tree")
    return 1 if problems else 0


def cmd_import(a):
    files, labels = {}, {}
    for corpus in a.corpora:
        for g in sorted(corpus.glob("*_??.glsl")):
            stage = g.stem.split("_")[1]
            text = g.read_bytes()
            key = f"{fnv1a64(text):016x}_{stage}"
            files.setdefault(key, text)
            metal = g.with_suffix(".metal")
            if metal.exists() and key not in labels:
                labels[key] = metal.read_text(errors="replace").split("\n", 1)[0].lstrip("/ ").strip()
    index = "".join(f"{k.split('_')[0]}\t{k.split('_')[1]}\t{labels.get(k, '')}\n" for k in sorted(files))
    SHIPPED.mkdir(exist_ok=True)
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode="w:xz", preset=9) as tar:
        def add(name, data):
            info = tarfile.TarInfo(name)
            info.size, info.mtime, info.mode = len(data), 0, 0o644
            tar.addfile(info, io.BytesIO(data))
        add("index.tsv", index.encode())
        for k in sorted(files):
            add(k + ".glsl", files[k])
    (SHIPPED / "corpus.tar.xz").write_bytes(buf.getvalue())
    print(f"corpus.tar.xz: {len(files)} shaders, {len(buf.getvalue())} bytes")
    if a.libs:
        work = a.work.resolve()
        mapping = translate(rewriter_cli(a.root.resolve(), work), *extract_corpus(work), None)
        by_msl = {}
        for g, (m, _) in mapping.items():
            by_msl.setdefault(m, g)
        functions = library_functions(a.libs)
        have = set(by_msl)
        print(f"libraries in {a.libs}: {len(functions)} functions; the corpus reproduces {len(functions & have)}, "
              f"{len(functions - have)} not, and adds {len(have - functions)}")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    b = sub.add_parser("build")
    b.add_argument("root", type=Path)
    b.add_argument("bin", type=Path)
    b.add_argument("work", type=Path)
    b.add_argument("--min-macos", default="11.0")
    c = sub.add_parser("check")
    c.add_argument("root", type=Path)
    c.add_argument("dir", type=Path)
    c.add_argument("--work", type=Path)
    i = sub.add_parser("import")
    i.add_argument("corpora", type=Path, nargs="+")
    i.add_argument("--root", type=Path, default=HERE.parents[4])
    i.add_argument("--work", type=Path, required=True, help="scratch directory for the rewriter and the GLSL")
    i.add_argument("--libs", type=Path)
    a = ap.parse_args()
    sys.exit({"build": cmd_build, "check": cmd_check, "import": cmd_import}[a.cmd](a) or 0)


if __name__ == "__main__":
    main()
