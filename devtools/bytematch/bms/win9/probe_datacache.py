"""Relink Win32 datacache with fresh objects and cached dependencies."""
import argparse
from collections import Counter
from pathlib import Path
import shutil
import sys
import tempfile
from types import SimpleNamespace

import pefile

import probe_studiorender as probe

sys.path.insert(0, str(probe.HERE.parent / "win2"))
import build2


def map_fields(image, start):
    """Compare the 24-byte record by class, checking the relocated name separately."""
    record = image[start:start + 24]
    if len(record) != 24:
        raise ValueError(f"Truncated datamap at {start:#x}")
    return record[:8] + record[12:]


def check_references(classes, refs, literals, embedded):
    """Check the initializer operands for each class in build 26713286."""
    expected = Counter((name, offset) for name in classes for offset in (0, 0, 4, 12))
    if refs != expected:
        raise ValueError("Unexpected map operands by class and field")
    if literals != Counter(classes):
        raise ValueError("Expected one name operand per class")
    if embedded != Counter((name, 0) for name in (
            "mstudio_modelvertexdata_t", "mstudio_meshvertexdata_t", "mstudioboneweight_t")):
        raise ValueError("Unexpected embedded maps")


def check_maps(retail, rebuilt):
    """Check the map, field and class name at each relocated address in build 26713286."""
    first, count, stride = 0x36070, 69, 24

    def load(path):
        with pefile.PE(str(path), fast_load=True) as pe:
            pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_BASERELOC"]])
            base = pe.OPTIONAL_HEADER.ImageBase
            image = pe.get_memory_mapped_image()
            sites = {r.rva for block in pe.DIRECTORY_ENTRY_BASERELOC for r in block.entries
                     if r.type == pefile.RELOCATION_TYPE["IMAGE_REL_BASED_HIGHLOW"]}
            targets = {i: int.from_bytes(image[i:i + 4], "little") - base for i in sites}
            names = {}
            maps = {}
            fields = {}
            for i in range(first, first + count * stride, stride):
                addr = targets.get(i + 8)
                if addr is None:
                    raise ValueError(f"Missing name relocation at map {i:#x}")
                if not 0x2b6c8 <= addr < 0x2bc54:
                    raise ValueError(f"Unexpected name address at map {i:#x}")
                name = image[addr:image.index(b"\0", addr)].decode("ascii")
                if not name or name in names.values():
                    raise ValueError(f"Missing or repeated map name at {i:#x}")
                names[addr] = name
                fields[name] = map_fields(image, i)
                for offset in range(0, stride, 4):
                    maps[i + offset] = (name, offset)
            return targets, names, maps, fields

    left, names, maps, fields = load(retail)
    right, other_names, other_maps, other_fields = load(rebuilt)
    if left.keys() != right.keys() or names != other_names:
        raise ValueError("Relocation sites or class names differ")
    for name, contents in fields.items():
        if contents != other_fields[name]:
            raise ValueError(f"Different datamap contents for {name}")
    refs, literals, embedded = Counter(), Counter(), Counter()
    for site, addr in left.items():
        target = right[site]
        if addr in maps:
            if maps[addr] != other_maps.get(target):
                raise ValueError(f"Different map or field at {site:#x}")
            if 0x1000 <= site < 0x2a000:
                refs[maps[addr]] += 1
            else:
                embedded[maps[addr]] += 1
        elif 0x1000 <= site < 0x2a000 and addr in names:
            if addr != target:
                raise ValueError(f"Different name at {site:#x}")
            literals[names[addr]] += 1
    check_references(names.values(), refs, literals, embedded)
    refs, literals, embedded = (sum(c.values()) for c in (refs, literals, embedded))
    if (refs, literals, embedded) != (276, 69, 3):
        raise ValueError(f"Unexpected map reference counts {(refs, literals, embedded)}")
    matched = sum(maps[i] == other_maps[i] for i in range(first, first + count * stride, stride))
    print(f"{matched} of {count} writable maps at their retail addresses")
    print(f"Verified {refs} map operands, {literals} name operands and {embedded} embedded map pointers")


def prepare_fresh(scratch, deps):
    """Stage the Release sources and only the dependency archives from a prior probe."""
    module = build2.M.module("datacache")
    files = tuple(Path(s["path"]).name for s in module["sources"]
                  if s["path"] not in build2.SKIP_SOURCES)
    src = probe.prepare(scratch, {"datacache": files}, ())
    if any((src / "datacache/Release").glob("*.obj")):
        raise ValueError("Fresh build requires an empty datacache object directory")
    (src / "utils").mkdir()
    (src / "utils/lzma").symlink_to(probe.ROOT / "utils/lzma")
    for entry in module["libs"]:
        library = entry.get("project") or entry["implib"]
        archive = Path(library) / "Release" / (library + ".lib")
        (src / archive).parent.mkdir(parents=True)
        shutil.copyfile(deps / archive, src / archive)
    return src, files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fresh", type=Path, metavar="SRC",
                        help="rebuild every datacache object using dependency archives from a prior probe's src directory")
    opts = parser.parse_args()
    scratch = Path(tempfile.mkdtemp(prefix="datacache-win32-")).resolve()
    print("Private output", scratch, flush=True)
    probe.build.run_in = probe.serial_run
    if opts.fresh:
        src, files = prepare_fresh(scratch, opts.fresh)
    else:
        files = ("studiobyteswap.cpp",)
        projects = {"interfaces": ("interfaces.cpp",), "tier1": ("convar.cpp",), "datacache": files}
        src = probe.prepare(scratch, projects, ("tier0", "tier2", "tier3", "vstdlib"))
        for library in ("interfaces", "tier1"):
            probe.link(library, projects[library])
    build2.REPO = str(src)
    args = SimpleNamespace(files=",".join(files), link=True, no_link=False, no_compile=False,
                           deps_existing=True, no_deps=False, clean=False, zi=False, jobs=1, chunk=1,
                           no_ftol3=False, skip_existing=False, force_unresolved=False)
    module = build2.Builder2(args).build("datacache")
    if opts.fresh and Counter(Path(obj).stem for obj in module["_objs"]) != Counter(Path(f).stem for f in files):
        raise ValueError("Incomplete datacache object list")
    path = src / "datacache/Release/datacache.dll"
    exact = probe.compare("datacache", path)
    check_maps(Path(probe.build.DEPOT) / "bin/datacache.dll", path)
    return int(not exact)


if __name__ == "__main__":
    sys.exit(main())
