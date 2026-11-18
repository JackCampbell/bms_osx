#!/usr/bin/env python3
"""List the model files a Source BSP references (static props, entity
"model" keys, packed files), optionally mapped to VPK archive indices.

    bspmodels.py <map.bsp>... [--vpk x_dir.vpk]...
"""
import io
import re
import struct
import sys
import zipfile

sys.path.insert(0, __import__("os").path.dirname(__file__))
from vpkdir import entries  # noqa: E402

LUMP_ENTITIES, LUMP_GAME_LUMP, LUMP_PAKFILE = 0, 35, 40


def lumps(data):
    ident, version = struct.unpack_from("<4si", data, 0)
    if ident != b"VBSP":
        raise ValueError("not a VBSP file")
    out = []
    for i in range(64):
        off, length, _ver, _cc = struct.unpack_from("<iiii", data, 8 + 16 * i)
        out.append(data[off:off + length])
    return version, out


def static_prop_models(game_lump, whole):
    n, = struct.unpack_from("<i", game_lump, 0)
    for i in range(n):
        gid, flags, ver, off, length = struct.unpack_from("<4sHHii", game_lump, 4 + 16 * i)
        if gid[::-1] != b"sprp":
            continue
        blob = whole[off:off + length]
        if flags & 1:
            raise ValueError("compressed sprp lump not supported")
        cnt, = struct.unpack_from("<i", blob, 0)
        return [blob[4 + 128 * k:4 + 128 * (k + 1)].split(b"\0")[0].decode("latin1")
                for k in range(cnt)]
    return []


def entity_models(ent_lump):
    text = ent_lump.decode("latin1", "replace")
    found = set()
    for key, val in re.findall(r'"([^"]+)"\s+"([^"]*)"', text):
        if val.lower().endswith((".mdl", ".vmt", ".spr")):
            found.add(val.replace("\\", "/"))
    classes = set(re.findall(r'"classname"\s+"([^"]+)"', text))
    return found, classes


def pak_files(pak):
    if not pak:
        return []
    try:
        return zipfile.ZipFile(io.BytesIO(pak)).namelist()
    except zipfile.BadZipFile:
        return []


def main(argv):
    maps, vpks = [], []
    it = iter(argv[1:])
    for a in it:
        if a == "--vpk":
            vpks.append(next(it))
        else:
            maps.append(a)
    want = set()
    packed = set()
    for m in maps:
        whole = open(m, "rb").read()
        ver, ls = lumps(whole)
        props = static_prop_models(ls[LUMP_GAME_LUMP], whole)
        ents, classes = entity_models(ls[LUMP_ENTITIES])
        pk = pak_files(ls[LUMP_PAKFILE])
        packed |= {p.lower() for p in pk}
        mdls = {p.lower() for p in props} | {e.lower() for e in ents if e.lower().endswith(".mdl")}
        print(f"# {m}: bsp v{ver}, {len(props)} static prop models, {len(ents)} entity model refs, "
              f"{len(classes)} classes, {len(pk)} packed files", file=sys.stderr)
        want |= mdls
    stems = {w[:-4] for w in want if w.endswith(".mdl")}
    for w in sorted(want):
        print(w)
    for v in vpks:
        need = {}
        hits = set()
        for name, idx, pre, off, length in entries(v):
            ln = name.lower()
            stem, _, ext = ln.rpartition(".")
            if ext in ("mdl", "phy", "ani", "vvd") and stem in stems and ln not in packed:
                hits.add(stem)
                if length:
                    need.setdefault(idx, {}).setdefault(ext, 0)
                    need[idx][ext] += 1
        print(f"# {v}: {len(hits)} of {len(stems)} models; archives "
              + ", ".join(f"{i}:{d}" for i, d in sorted(need.items())), file=sys.stderr)


if __name__ == "__main__":
    main(sys.argv)
