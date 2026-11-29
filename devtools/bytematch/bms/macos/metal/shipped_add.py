#!/usr/bin/env python3
"""Add recorded shaders and pipeline recipes to the shipped inputs (shipped/corpus.tar.xz, shipped/recipes.tsv).

usage: shipped_add.py <source root> <work dir> [--shaders <dump dir> ...] [--recipes <mtlpipelines.bin> ...]

`shipped.py import` rebuilds both inputs from recordings alone; this keeps everything already in them (with
the shader labels of the index) and adds:
  --shaders  <hash>_<vs|ps>.glsl files from -mtl_dump_new_shaders (or -mtl_dump_shaders) dump directories,
             labelled from the .metal file next to each;
  --recipes  pipeline lists a game wrote (bms/mtlpipelines.bin), in the MSL hashes of this tree's rewriter;
             a recipe naming a shader the corpus does not have is left out (counted).
Run --shaders first and rebuild (waf), then record the recipes on the new libraries (a game keeps only the
recipes of shaders in its shipped libraries) and run --recipes.
"""
import argparse
import io
import struct
import sys
import tarfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import shipped  # noqa: E402


def add_shaders(dirs):
    archive = shipped.SHIPPED / "corpus.tar.xz"
    files, index = {}, {}
    with tarfile.open(archive, "r:xz") as tar:
        for m in tar.getmembers():
            data = tar.extractfile(m).read()
            if m.name == "index.tsv":
                for line in data.decode().splitlines():
                    h, st, *label = line.split("\t")
                    index[f"{h}_{st}"] = label[0] if label else ""
            else:
                files[m.name[:-5]] = data
    before = len(files)
    for d in dirs:
        for g in sorted(Path(d).glob("*_??.glsl")):
            text = g.read_bytes()
            key = f"{shipped.fnv1a64(text):016x}_{g.stem.split('_')[1]}"
            if key in files:
                continue
            files[key] = text
            metal = g.with_suffix(".metal")
            index[key] = metal.read_text(errors="replace").split("\n", 1)[0].lstrip("/ ").strip() if metal.exists() else ""
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode="w:xz", preset=9) as tar:
        def add(name, data):
            info = tarfile.TarInfo(name)
            info.size, info.mtime, info.mode = len(data), 0, 0o644
            tar.addfile(info, io.BytesIO(data))
        add("index.tsv", "".join(f"{k.split('_')[0]}\t{k.split('_')[1]}\t{index.get(k, '')}\n" for k in sorted(files)).encode())
        for k in sorted(files):
            add(k + ".glsl", files[k])
    archive.write_bytes(buf.getvalue())
    print(f"corpus.tar.xz: {len(files)} shaders ({len(files) - before} added), {len(buf.getvalue())} bytes")


def add_recipes(root, work, lists):
    path = shipped.SHIPPED / "recipes.tsv"
    text = path.read_text()
    size, recs = shipped.read_recipes_tsv(path)
    have = {(vs, ps, rest) for vs, ps, rest in recs}
    mapping = shipped.translate(shipped.rewriter_cli(root, work), *shipped.extract_corpus(work), None)
    by_msl = {}
    for g, (m, _) in mapping.items():
        by_msl.setdefault(m, int(g, 16) if isinstance(g, str) else g)
    added, dropped, lines = 0, 0, []
    for lst in lists:
        rsize, rrecs = shipped.read_recipes_bin(Path(lst))
        if rsize != size:
            sys.exit(f"{lst}: {rsize}-byte records, recipes.tsv has {size}")
        for r in rrecs:
            vs, ps = struct.unpack_from("<QQ", r)
            if vs not in by_msl or ps not in by_msl:
                dropped += 1
                continue
            key = (by_msl[vs], by_msl[ps], r[16:])
            if key in have:
                continue
            have.add(key)
            lines.append(f"{key[0]:016x} {key[1]:016x} {key[2].hex()}")
            added += 1
    path.write_text(text.rstrip("\n") + "\n" + "".join(l + "\n" for l in lines))
    print(f"recipes.tsv: {len(have)} recipes ({added} added, {dropped} name shaders the corpus lacks)")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("root", type=Path)
    ap.add_argument("work", type=Path)
    ap.add_argument("--shaders", nargs="*", default=[])
    ap.add_argument("--recipes", nargs="*", default=[])
    a = ap.parse_args()
    if a.shaders:
        add_shaders(a.shaders)
    if a.recipes:
        add_recipes(a.root.resolve(), a.work.resolve(), a.recipes)


if __name__ == "__main__":
    main()
