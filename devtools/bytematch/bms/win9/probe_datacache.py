"""Relink Win32 datacache with a fresh studio byte-swap object and cached dependencies."""
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace

import pefile

import probe_studiorender as probe

sys.path.insert(0, str(probe.HERE.parent / "win2"))
import build2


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
            for i in range(first, first + count * stride, stride):
                addr = targets[i + 8]
                if not 0x2b6c8 <= addr < 0x2bc54:
                    raise ValueError(f"Unexpected name address at map {i:#x}")
                name = image[addr:image.index(b"\0", addr)].decode("ascii")
                if not name or name in names.values():
                    raise ValueError(f"Missing or repeated map name at {i:#x}")
                names[addr] = name
                for offset in range(0, stride, 4):
                    maps[i + offset] = (name, offset)
            return targets, names, maps

    left, names, maps = load(retail)
    right, other_names, other_maps = load(rebuilt)
    if left.keys() != right.keys() or names != other_names:
        raise ValueError("Relocation sites or class names differ")
    refs = literals = embedded = 0
    for site, addr in left.items():
        target = right[site]
        if addr in maps:
            if maps[addr] != other_maps.get(target):
                raise ValueError(f"Different map or field at {site:#x}")
            if 0x1000 <= site < 0x2a000:
                refs += 1
            else:
                embedded += 1
        elif 0x1000 <= site < 0x2a000 and addr in names:
            if addr != target:
                raise ValueError(f"Different name at {site:#x}")
            literals += 1
    if (refs, literals, embedded) != (276, 69, 3):
        raise ValueError(f"Unexpected map reference counts {(refs, literals, embedded)}")
    print(f"Verified {refs} map operands, {literals} name operands and {embedded} embedded map pointers")


def main():
    scratch = Path(tempfile.mkdtemp(prefix="datacache-win32-")).resolve()
    print("Private output", scratch, flush=True)
    projects = {"interfaces": ("interfaces.cpp",), "tier1": ("convar.cpp",),
                "datacache": ("studiobyteswap.cpp",)}
    src = probe.prepare(scratch, projects, ("tier0", "tier2", "tier3", "vstdlib"))
    probe.build.run_in = probe.serial_run
    build2.REPO = str(src)
    for library in ("interfaces", "tier1"):
        probe.link(library, projects[library])
    args = SimpleNamespace(files="studiobyteswap.cpp", link=True, no_link=False, no_compile=False,
                           deps_existing=True, no_deps=False, clean=False, zi=False, jobs=1, chunk=1,
                           no_ftol3=False, skip_existing=False, force_unresolved=False)
    build2.Builder2(args).build("datacache")
    path = src / "datacache/Release/datacache.dll"
    exact = probe.compare("datacache", path)
    check_maps(Path(probe.build.DEPOT) / "bin/datacache.dll", path)
    return int(not exact)


if __name__ == "__main__":
    sys.exit(main())
