#!/usr/bin/env python3
"""Build tometal's shipped shader libraries from MSL recorded by tometal (-mtl_dump_shaders).

usage: build_metallib.py <corpus-dir> <out-dir> [-j N] [--cache DIR] [--min-macos 11.0]

Writes <out-dir>/tometal_shaders.<x>.metallib, one library per first hex digit x of the shaders' hashes:
linking ten thousand functions into one library takes the metallib linker over 15 GB of memory, a
sixteenth of them about 1 GB. tometal loads every tometal_shaders.*.metallib next to libtometal.

Each recorded file is <hash>_vs.metal or <hash>_ps.metal: a comment line naming the shader and combo, then the
exact MSL tometal generated, whose 64-bit FNV-1a hash is <hash>. The entry point togl_main becomes togl_<hash>,
the name tometal looks up at runtime; everything else in the file is in an anonymous namespace, so the
shaders link into one library. A file whose text no longer matches its hash is skipped: tometal would never
look it up (it compiles such shaders at runtime instead, so a stale corpus costs time, never correctness).
Compiled functions are kept in the cache directory (default <out-dir>/tometal_air) by hash, in a subdirectory per
target, so a rebuild only compiles new shaders and never mixes targets.

The libraries target the game's deployment target (--min-macos, default 11.0: Metal Shading Language 2.3, AIR
air64_v23-apple-macosx11.0.0). Without it xcrun metal targets the build host's macOS, whose libraries an older
macOS cannot load: tometal then logs "shader library ... unusable" and compiles every shader at runtime (correct,
slower).
"""
import argparse, concurrent.futures, os, shutil, subprocess, sys, tempfile
from pathlib import Path

FNV_OFFSET, FNV_PRIME = 1469598103934665603, 1099511628211


def fnv1a64(data: bytes) -> int:
    h = FNV_OFFSET
    for b in data:
        h = ((h ^ b) * FNV_PRIME) & 0xFFFFFFFFFFFFFFFF
    return h


def prepare(src: Path, work: Path, cache: Path, min_macos: str):
    raw = src.read_bytes()
    nl = raw.index(b"\n")
    msl = raw[nl + 1:]
    want = src.name.split("_")[0]
    if f"{fnv1a64(msl):016x}" != want:
        return None, f"hash mismatch: {src.name}"
    air = cache / f"{want}.air"
    if air.exists():
        return air, None
    text = msl.decode()
    stage = "vertex togl_VSOut togl_main(" if src.name.endswith("_vs.metal") else "fragment togl_PSOut togl_main("
    if text.count(stage) != 1:
        return None, f"no single entry point: {src.name}"
    text = text.replace(stage, stage.replace("togl_main", f"togl_{want}"))
    out = work / f"{want}.metal"
    out.write_text(text)
    tmp = work / f"{want}.air"
    r = subprocess.run(["xcrun", "-sdk", "macosx", "metal", "-c", "-fpreserve-invariance", f"-mmacosx-version-min={min_macos}",
                        str(out), "-o", str(tmp)],
                       capture_output=True, text=True)
    out.unlink()
    if r.returncode:
        return None, f"compile failed: {src.name}: {r.stderr.strip()[:400]}"
    os.replace(tmp, air)
    return air, None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("corpus", type=Path)
    ap.add_argument("out", type=Path, help="directory for tometal_shaders.<x>.metallib")
    ap.add_argument("-j", type=int, default=os.environ.get("BMS_METAL_JOBS", "4"))
    ap.add_argument("--cache", type=Path)
    ap.add_argument("--min-macos", default="11.0", help="deployment target of the libraries (the game's)")
    a = ap.parse_args()
    cache = ( a.cache or a.out / "tometal_air" ) / f"macos{a.min_macos}"
    cache.mkdir(parents=True, exist_ok=True)
    a.out.mkdir(parents=True, exist_ok=True)
    files = {}
    for f in sorted(a.corpus.glob("*_??.metal")):
        files.setdefault(f.name.split("_")[0], f)      # one file per hash
    work = Path(tempfile.mkdtemp(prefix="metallib-", dir=cache))
    airs, problems = [], []
    try:
        with concurrent.futures.ThreadPoolExecutor(a.j) as ex:
            for air, err in ex.map(lambda f: prepare(f, work, cache, a.min_macos), files.values()):
                (airs.append(air) if air else problems.append(err))
        for p in problems:
            print(p, file=sys.stderr)
        if not airs:
            sys.exit("no shaders compiled")
        shards = {}
        for air in airs:
            shards.setdefault(air.name[0], []).append(air)
        for old in a.out.glob("tometal_shaders.*.metallib"):
            if old.name.split(".")[1] not in shards:
                old.unlink()

        def link(item):
            digit, members = item
            # A response file: hundreds of paths exceed the argument limit.
            listfile = work / f"airs-{digit}.txt"
            listfile.write_text("\n".join(str(x) for x in sorted(members)) + "\n")
            out = a.out / f"tometal_shaders.{digit}.metallib"
            tmp = work / out.name
            subprocess.run(["xcrun", "-sdk", "macosx", "metallib", "-o", str(tmp), f"@{listfile}"], check=True)
            os.replace(tmp, out)

        # Two links at a time: each takes about a gigabyte.
        with concurrent.futures.ThreadPoolExecutor(min(a.j, 2)) as ex:
            list(ex.map(link, sorted(shards.items())))
        print(f"{a.out}: {len(airs)} functions in {len(shards)} libraries ({len(problems)} skipped) from {len(files)} recorded shaders")
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    main()
