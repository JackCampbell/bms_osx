#!/usr/bin/env python3
"""Add recorded shaders to the shipped corpus (shipped/corpus.tar.xz).

usage: shipped_add.py <dump dir> [...]

`shipped.py import` rebuilds the corpus from recordings alone; this keeps everything already in it (with the
shader labels of the index) and adds the <hash>_<vs|ps>.glsl files of -mtl_dump_new_shaders (or
-mtl_dump_shaders) dump directories, labelled from the .metal file next to each. Rebuild (waf) afterwards.
"""
import argparse
import io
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


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("dirs", nargs="+", type=Path)
    add_shaders(ap.parse_args().dirs)


if __name__ == "__main__":
    main()
