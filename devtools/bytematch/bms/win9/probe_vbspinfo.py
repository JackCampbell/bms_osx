"""Compare scoped builds of the Win32 BSP tools with depot build 26713286."""
import argparse
from collections import Counter
from pathlib import Path
import shutil
from struct import unpack_from
import sys
import tempfile
from typing import NamedTuple

import pefile

import probe_studiorender as probe


class Layout(NamedTuple):
    first_name: int
    first_map: int
    map_operands: int
    lighting_uses: int
    file_state: int
    # Conversion, fixup, compression, BSP header and file handle.
    file_uses: tuple[int, ...]


LAYOUT = {
    "vbspinfo": Layout(0x31464, 0x41008, 294, 2, 0x545798, (0, 0, 0, 90, 0)),
    "bsppack": Layout(0x39434, 0x49008, 329, 3, 0x54d718, (2, 3, 4, 364, 120)),
    "bspzip": Layout(0x3c484, 0x4d008, 299, 2, 0x551718, (0, 0, 0, 96, 21)),
}


def map_targets(image, base, project="vbspinfo"):
    """Read the 60 BSP records and three interleaved reader pointers in build 26713286."""
    maps, names, pointers = {}, {}, {}
    layout = LAYOUT[project]
    offset = layout.first_map
    names_end = layout.first_name + 0x3f0
    end = offset + 60 * 24 + 3 * 4
    while offset < end:
        addr = unpack_from("<I", image, offset + 8)[0] - base
        if not layout.first_name <= addr < names_end:
            pointers[offset] = unpack_from("<I", image, offset)[0] - base
            offset += 4
            continue
        name = image[addr:image.index(b"\0", addr, names_end)].decode("ascii")
        if not name or name in names or image[offset:offset + 8] + image[offset + 12:offset + 24] != bytes(20):
            raise ValueError(f"Unexpected BSP record at {offset:#x}")
        names[name] = addr
        for field in range(0, 24, 4):
            maps[offset + field] = (name, field)
        offset += 24
    if len(names) != 60 or len(pointers) != 3 or offset != end:
        raise ValueError("Incomplete BSP records")
    return names, maps, pointers


def check_maps(path, project="vbspinfo"):
    with pefile.PE(str(path), fast_load=True) as pe:
        image = pe.get_memory_mapped_image()
        base = pe.OPTIONAL_HEADER.ImageBase
        sections = {s.Name.rstrip(b"\0"): s for s in pe.sections}
    names, maps, pointers = map_targets(image, base, project)
    layout = LAYOUT[project]

    # The executables have no base relocation directory. Scan the code for
    # absolute addresses and the data descriptors for aligned pointer fields.
    def references(section, targets, step=1):
        start = section.VirtualAddress
        end = start + min(section.Misc_VirtualSize, section.SizeOfRawData)
        return {i: targets[addr] for i in range(start, end - 3, step)
                if (addr := unpack_from("<I", image, i)[0] - base) in targets}

    code = references(sections[b".text"], maps)
    literals = references(sections[b".text"], {v: k for k, v in names.items()})
    data = references(sections[b".data"], maps, 4)
    if Counter(literals.values()) != Counter(names.keys()) or len(code) != layout.map_operands or len(data) != 6:
        raise ValueError("Unexpected BSP reference counts")
    reader = references(sections[b".text"], pointers)
    if Counter(reader.values()) != Counter({addr: layout.lighting_uses for addr in pointers.values()}):
        raise ValueError("Unexpected BSP reader pointer operands")
    fields = {layout.file_state + 4 * i: i for i in range(len(layout.file_uses))}
    state = references(sections[b".text"], fields)
    uses = Counter(state.values())
    if tuple(uses[i] for i in fields.values()) != layout.file_uses:
        raise ValueError("Unexpected BSP file state operands")
    return names, maps, pointers, code, literals, data, reader, state


def main():
    import build9

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tool", nargs="?", choices=LAYOUT, default="vbspinfo")
    tool = parser.parse_args().tool
    scratch = Path(tempfile.mkdtemp(prefix=f"{tool}-win32-")).resolve()
    print("Private output", scratch, flush=True)
    projects = {"interfaces": ("interfaces.cpp",), "tier1": ("convar.cpp", "KeyValues.cpp"), "mathlib": ("mathlib_base.cpp",)}
    src = probe.prepare(scratch, projects, ("tier0", "tier2", "vstdlib"), studio_math=False)
    utils = src / "utils"
    out = utils / tool / "Release"
    out.mkdir(parents=True)
    shutil.copyfile(probe.ROOT / f"utils/{tool}/{tool}.cpp", utils / tool / f"{tool}.cpp")
    (utils / "common").symlink_to(probe.ROOT / "utils/common")
    (utils / "lzma/Release").mkdir(parents=True)
    (utils / "lzma/C").symlink_to(probe.ROOT / "utils/lzma/C")
    lzma = probe.CACHE.parents[1] / "FC/Release/utils_lzma"
    sources = ()
    if tool == "vbspinfo":
        shutil.copyfile(lzma / "lzma.lib", utils / "lzma/Release/lzma.lib")
    else:
        # The int12 archive predates the x86 GetOptimum change. Only the
        # packers pull in the encoder. Reuse the other four members.
        for obj in ("debug_lib_check.obj", "lzma.obj", "LzFind.obj", "LzmaDec.obj"):
            shutil.copyfile(lzma / obj, utils / "lzma/Release" / obj)
        projects["lzma"] = ("LzmaEnc.c",)
        cache = probe.CACHE.parents[2] / "int10-out/FD/Release" / f"utils_{tool}"
        sources = ("bsplib.cpp", f"{tool}.cpp", "cmdlib.cpp", "filesystem_init.cpp",
                   "filesystem_helpers.cpp", "filesystem_tools.cpp", "zip_utils.cpp")
        for entry in probe.build.M.module(tool)["sources"]:
            source = Path(entry["path"])
            if source.name not in sources:
                obj = source.with_suffix(".obj").name
                shutil.copyfile(cache / obj, out / obj)

    build9.REPO = str(src)

    def run(project, tool, args, log):
        if tool == "link":
            args = args + build9.tool_launcher_flags(project, args, log)
        return probe.serial_run(project, tool, args, log)

    probe.build.run_in = run
    for project, files in projects.items():
        probe.link(project, files)
    probe.link(tool, sources)
    path = out / ("bsppack.dll" if tool == "bsppack" else f"{tool}.exe")
    exact = probe.compare(f"utils_{tool}", path)
    retail = Path(probe.build.DEPOT) / "bin" / path.name
    actual = check_maps(path, tool)
    if check_maps(retail, tool) != actual:
        raise ValueError("BSP names, reader pointers or map references differ")
    print(f"Verified 60 BSP map and name addresses, {len(actual[3])} map operands, 60 name operands,"
          f" six embedded pointers, {len(actual[6])} lighting operands and {len(actual[7])} file state operands")
    return int(not exact)


if __name__ == "__main__":
    sys.exit(main())
