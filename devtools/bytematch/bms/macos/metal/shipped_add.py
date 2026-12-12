#!/usr/bin/env python3
"""Add recorded shaders and pipeline recipes to the shipped inputs (shipped/corpus.tar.xz, shipped/recipes.tsv).

usage: shipped_add.py <source root> <work dir> [--shaders <dump dir> ...] [--recipes <mtlpipelines.bin> ...]

`shipped.py import` rebuilds both inputs from recordings alone; this keeps everything already in them (with
the shader labels of the index) and adds:
  --shaders  <hash>_<vs|ps>.glsl files from -mtl_dump_new_shaders (or -mtl_dump_shaders) dump directories,
             labelled from the .metal file next to each;
  --recipes  pipeline lists a game wrote (bms/mtlpipelines.bin), in the MSL hashes of this tree's rewriter;
             a recipe naming a shader the corpus does not have is left out (counted).
  --map-recipes MAP[,MAP...]=LIST
             a list recorded on those maps: added as --recipes, and to shipped/maprecipes.tsv under each map
             (tometal pre-builds a map's recipes first while its loading screen shows).
Run --shaders first and rebuild (waf), then record the recipes on the new libraries (a game keeps only the
recipes of shaders in its shipped libraries) and run --recipes. Then run msaa_variants.py (the 2x, 4x and 8x copies
of the new backbuffer recipes) and rebuild.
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


def add_recipes(root, work, lists, maps=None):
    """lists: recipe list files; maps: {list index: [map names]} for --map-recipes (also written to maprecipes.tsv)."""
    maps = maps or {}
    path = shipped.SHIPPED / "recipes.tsv"
    text = path.read_text()
    size, recs = shipped.read_recipes_tsv(path)
    have = {(vs, ps, rest) for vs, ps, rest in recs}
    mapping = shipped.translate(shipped.rewriter_cli(root, work), *shipped.extract_corpus(work), None)
    by_msl = {}
    for g, (m, _) in mapping.items():
        by_msl.setdefault(m, int(g, 16) if isinstance(g, str) else g)
    added, dropped, lines = 0, 0, []
    mpath = shipped.SHIPPED / "maprecipes.tsv"
    mtext = mpath.read_text() if mpath.exists() else ""
    mhave = set()
    for line in mtext.splitlines():
        if line and not line.startswith("#"):
            name, vs, ps, rest = line.split()
            mhave.add((name, int(vs, 16), int(ps, 16), bytes.fromhex(rest)))
    mlines = []
    for i, lst in enumerate(lists):
        rsize, rrecs = shipped.read_recipes_bin(Path(lst))
        if rsize != size:
            sys.exit(f"{lst}: {rsize}-byte records, recipes.tsv has {size}")
        for r in rrecs:
            vs, ps = struct.unpack_from("<QQ", r)
            if vs not in by_msl or ps not in by_msl:
                dropped += 1
                continue
            key = (by_msl[vs], by_msl[ps], r[16:])
            for name in maps.get(i, []):
                if (name,) + key not in mhave:
                    mhave.add((name,) + key)
                    mlines.append(f"{name} {key[0]:016x} {key[1]:016x} {key[2].hex()}")
            if key in have:
                continue
            have.add(key)
            lines.append(f"{key[0]:016x} {key[1]:016x} {key[2].hex()}")
            added += 1
    path.write_text(text.rstrip("\n") + "\n" + "".join(l + "\n" for l in lines))
    print(f"recipes.tsv: {len(have)} recipes ({added} added, {dropped} name shaders the corpus lacks)")
    if maps:
        mpath.write_text(mtext.rstrip("\n") + "\n" + "".join(l + "\n" for l in mlines))
        print(f"maprecipes.tsv: {len(mhave)} map recipes ({len(mlines)} added) for {len({m[0] for m in mhave})} maps")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("root", type=Path)
    ap.add_argument("work", type=Path)
    ap.add_argument("--shaders", nargs="*", default=[])
    ap.add_argument("--recipes", nargs="*", default=[])
    ap.add_argument("--map-recipes", nargs="*", default=[], metavar="MAP[,MAP...]=LIST",
                    help="a recipe list recorded on those maps: added as --recipes, and as their per-map lists")
    a = ap.parse_args()
    if a.shaders:
        add_shaders(a.shaders)
    lists, maps = list(a.recipes), {}
    for item in a.map_recipes:
        names, lst = item.split("=", 1)
        maps[len(lists)] = [n for n in names.split(",") if n]
        lists.append(lst)
    if lists:
        add_recipes(a.root.resolve(), a.work.resolve(), lists, maps)


if __name__ == "__main__":
    main()
