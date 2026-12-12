"""Compile and link Win32 vbspinfo with the int12 dependency cache."""
from collections import Counter
from pathlib import Path
import shutil
from struct import unpack_from
import sys
import tempfile

import pefile

import probe_studiorender as probe


def map_targets(image, base):
    """Read the 60 BSP records and three interleaved reader pointers in build 26713286."""
    maps, names, pointers = {}, {}, {}
    offset = 0x41008
    while offset < 0x415b4:
        addr = unpack_from("<I", image, offset + 8)[0] - base
        if not 0x31464 <= addr < 0x31854:
            pointers[offset] = unpack_from("<I", image, offset)[0] - base
            offset += 4
            continue
        name = image[addr:image.index(b"\0", addr, 0x31854)].decode("ascii")
        if not name or name in names or image[offset:offset + 8] + image[offset + 12:offset + 24] != bytes(20):
            raise ValueError(f"Unexpected BSP record at {offset:#x}")
        names[name] = addr
        for field in range(0, 24, 4):
            maps[offset + field] = (name, field)
        offset += 24
    if len(names) != 60 or len(pointers) != 3 or offset != 0x415b4:
        raise ValueError("Incomplete BSP records")
    return names, maps, pointers


def check_maps(path):
    with pefile.PE(str(path), fast_load=True) as pe:
        image = pe.get_memory_mapped_image()
        base = pe.OPTIONAL_HEADER.ImageBase
        sections = {s.Name.rstrip(b"\0"): s for s in pe.sections}
    names, maps, pointers = map_targets(image, base)

    # This executable has no base relocation directory. Scan the code for
    # absolute addresses and the data descriptors for aligned pointer fields.
    def references(section, targets, step=1):
        start = section.VirtualAddress
        end = start + min(section.Misc_VirtualSize, section.SizeOfRawData)
        return {i: targets[addr] for i in range(start, end - 3, step)
                if (addr := unpack_from("<I", image, i)[0] - base) in targets}

    code = references(sections[b".text"], maps)
    literals = references(sections[b".text"], {v: k for k, v in names.items()})
    data = references(sections[b".data"], maps, 4)
    if Counter(literals.values()) != Counter(names.keys()) or len(code) != 294 or len(data) != 6:
        raise ValueError("Unexpected BSP reference counts")
    reader = references(sections[b".text"], pointers)
    if Counter(reader.values()) != Counter({addr: 2 for addr in pointers.values()}):
        raise ValueError("Unexpected BSP reader pointer operands")
    return names, maps, pointers, code, literals, data, reader


def main():
    import build9

    scratch = Path(tempfile.mkdtemp(prefix="vbspinfo-win32-")).resolve()
    print("Private output", scratch, flush=True)
    projects = {"interfaces": ("interfaces.cpp",), "tier1": ("convar.cpp", "KeyValues.cpp"), "mathlib": ("mathlib_base.cpp",)}
    src = probe.prepare(scratch, projects, ("tier0", "tier2", "vstdlib"), studio_math=False)
    utils = src / "utils"
    (utils / "vbspinfo/Release").mkdir(parents=True)
    shutil.copyfile(probe.ROOT / "utils/vbspinfo/vbspinfo.cpp", utils / "vbspinfo/vbspinfo.cpp")
    (utils / "common").symlink_to(probe.ROOT / "utils/common")
    (utils / "lzma/Release").mkdir(parents=True)
    (utils / "lzma/C").symlink_to(probe.ROOT / "utils/lzma/C")
    shutil.copyfile(probe.CACHE.parents[1] / "FC/Release/utils_lzma/lzma.lib", utils / "lzma/Release/lzma.lib")

    build9.REPO = str(src)

    def run(project, tool, args, log):
        if tool == "link":
            args = args + build9.tool_launcher_flags(project, args, log)
        return probe.serial_run(project, tool, args, log)

    probe.build.run_in = run
    for project, files in projects.items():
        probe.link(project, files)
    probe.link("vbspinfo", ())
    path = utils / "vbspinfo/Release/vbspinfo.exe"
    exact = probe.compare("utils_vbspinfo", path)
    if check_maps(Path(probe.build.DEPOT) / "bin/vbspinfo.exe") != check_maps(path):
        raise ValueError("BSP names, reader pointers or map references differ")
    print("Verified 60 BSP map and name addresses, 294 map operands, 60 name operands,"
          " six embedded pointers and six accesses to three reader pointers")
    return int(not exact)


if __name__ == "__main__":
    sys.exit(main())
