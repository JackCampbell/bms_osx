"""Build one Win32 runtime DLL with cached archives and compare it with build 26713286."""
import argparse
import csv
from pathlib import Path
import shutil
import sys
import tempfile
from types import SimpleNamespace

import pefile
import probe_studiorender as probe
import raw_pe


def vorbis(scratch):
    sys.path.insert(0, str(probe.HERE.parent / "win2"))
    import build2

    src = probe.prepare(scratch, {}, ("tier0", "tier1", "interfaces", "vstdlib"))
    build2.REPO = str(src)
    codec = src / "vaudio_vorbis"
    codec.mkdir()
    shutil.copyfile(probe.ROOT / "vaudio_vorbis/VorbisStream.cpp", codec / "VorbisStream.cpp")
    # As in build9, the linked Release directory selects the VPC's PDB path.
    out = scratch / "out"
    out.mkdir()
    (codec / "Release").symlink_to(out)
    args = SimpleNamespace(files="VorbisStream.cpp,memoverride.cpp,pointeroverride.asm",
                           link=True, no_link=False, no_compile=False, deps_existing=True,
                           no_deps=False, clean=False, zi=False, jobs=1, chunk=1,
                           no_ftol3=False, skip_existing=False, force_unresolved=False)
    module = build2.Builder2(args).build("vaudio_vorbis")
    if sorted(Path(obj).stem for obj in module["_objs"]) != ["VorbisStream", "memoverride", "pointeroverride"]:
        raise ValueError("Unexpected Vorbis project inputs")
    return src / module["_bin"]


def speex(scratch):
    src = probe.prepare(scratch, {}, ("tier0", "interfaces", "vstdlib"))
    project = Path("engine/voice_codecs/speex")
    codec = src / project
    codec.mkdir(parents=True)
    for name in ("VoiceEncoder_Speex.cpp", "VoiceEncoder_Speex.h", "source", "../frame_encoder", "../../audio"):
        (codec / name).symlink_to((probe.ROOT / project / name).resolve())
    files = tuple(Path(source["path"]).name for source in probe.build.speex_module()["sources"])
    probe.link("vaudio_speex", files)
    return codec / "Release/vaudio_speex.dll"


def video(scratch):
    src = probe.prepare(scratch, {}, ("tier0", "tier1", "tier2", "tier3", "interfaces", "vstdlib"))
    out = src / "video/Release"
    out.mkdir(parents=True)
    for name in ("videoservices.cpp", "videoservices.h", "video_macros.h", "videosubsystem.h"):
        shutil.copyfile(probe.ROOT / "video" / name, out.parent / name)
    cached = probe.CACHE.parents[2] / "int10-out/FD/Release/video"
    for obj in ("pointeroverride.obj", "debug_dll_check.obj"):
        shutil.copyfile(cached / obj, out / obj)
    probe.link("video_services", ("memoverride.cpp", "videoservices.cpp"))
    return out / "video_services.dll"


def record(table, filename):
    # QuickTime and Video Services both use the project directory "video".
    with table.open() as stream:
        row, = (r for r in csv.DictReader(stream, delimiter="\t") if r["filename"] == filename)
    return row


def vorbis_differences(left, right):
    # Boundaries from vaudio_vorbis/retail.win.map, relative to .text at RVA 0x1000.
    if len(left) != len(right) or len(left) < 0xf30:
        raise ValueError("Unexpected Vorbis code size")
    decode = raw_pe.difference(left[0x9f0:0xcc0], right[0x9f0:0xcc0])
    init = raw_pe.difference(left[0xd20:0xf30], right[0xd20:0xf30])
    return decode, init, raw_pe.difference(left, right) - decode - init


def vorbis_references(path):
    """Check locations outside Decode and the five constant operands inside it."""
    with pefile.PE(str(path), fast_load=True) as pe:
        if pe.sections[0].Name.rstrip(b"\0") != b".text" or pe.sections[0].VirtualAddress != 0x1000:
            raise ValueError("Unexpected Vorbis code layout")
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_BASERELOC"]])
        sites = []
        constants = []
        for block in pe.DIRECTORY_ENTRY_BASERELOC:
            for entry in block.entries:
                if entry.type == pefile.RELOCATION_TYPE["IMAGE_REL_BASED_ABSOLUTE"]:
                    continue
                if entry.type != pefile.RELOCATION_TYPE["IMAGE_REL_BASED_HIGHLOW"]:
                    raise ValueError(f"Unexpected relocation at {entry.rva:#x}")
                if 0x19f0 <= entry.rva < 0x1cc0:
                    target = pe.get_dword_at_rva(entry.rva) - pe.OPTIONAL_HEADER.ImageBase
                    constants.append((target, pe.get_dword_at_rva(target)))
                else:
                    sites.append(entry.rva)
        if len(constants) != 5:
            raise ValueError("Expected five PCM conversion constants")
        return sites, constants


def imports(path):
    with pefile.PE(str(path), fast_load=True) as pe:
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        return {entry.address: (lib.dll, entry.name or entry.ordinal)
                for lib in pe.DIRECTORY_ENTRY_IMPORT for entry in lib.imports}


def speex_rva(rva):
    # Both vtables share Release. ICF selected the encoder's copy in retail
    # and the frame wrapper's copy here. The intervening functions move by 16.
    if 0xcdc0 <= rva < 0xd160:
        return rva + 16
    if 0xd160 <= rva < 0xd170:
        return 0xcdc0 + rva - 0xd160
    return rva


def speex_image(path):
    with pefile.PE(str(path), fast_load=True) as pe:
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY[name] for name in
                                  ("IMAGE_DIRECTORY_ENTRY_BASERELOC", "IMAGE_DIRECTORY_ENTRY_EXPORT")])
        if [(s.name, s.address) for s in pe.DIRECTORY_ENTRY_EXPORT.symbols] != [(b"CreateInterface", 0xc720)]:
            raise ValueError("Unexpected Speex export")
        refs = {}
        for block in pe.DIRECTORY_ENTRY_BASERELOC:
            for entry in block.entries:
                if not entry.type:
                    continue
                if entry.type != pefile.RELOCATION_TYPE["IMAGE_REL_BASED_HIGHLOW"]:
                    raise ValueError(f"Unexpected Speex relocation at {entry.rva:#x}")
                refs[entry.rva] = pe.get_dword_at_rva(entry.rva) - pe.OPTIONAL_HEADER.ImageBase
        return pe.get_memory_mapped_image(), refs


def check_speex(retail, path):
    left, refs = speex_image(retail)
    right, other = speex_image(path)
    # Accept an exact code layout too. The raw comparison always runs first.
    move = speex_rva if other.get(0x1c250) == 0xcdc0 else lambda rva: rva
    if len(refs) != 2851 or {move(site): move(target) for site, target in refs.items()} != other:
        raise ValueError("Speex relocation sites or pointer targets differ")
    # E8 operands in the moved functions are relative to the next instruction.
    calls = (0xcdf4, 0xce25, 0xce3c, 0xce4f, 0xce64, 0xce83, 0xceab, 0xceb7,
             0xcee3, 0xcef3, 0xd006, 0xd016, 0xd029, 0xd04e, 0xd058, 0xd065,
             0xd0e5, 0xd0f0, 0xd105, 0xd11a, 0xd128)

    def target(image, pos):
        if image[pos - 1] != 0xe8:
            raise ValueError(f"Expected a direct call at {pos - 1:#x}")
        return pos + 4 + int.from_bytes(image[pos:pos + 4], "little", signed=True)

    for site in calls:
        if move(target(left, site)) != target(right, move(site)):
            raise ValueError(f"Different call target at {site:#x}")
    operands = {site + n for site in (*refs, *calls) for n in range(4)}
    for rva in range(0x1000, 0x1ba00):
        if rva not in operands and left[rva] != right[move(rva)]:
            raise ValueError(f"Unexpected Speex code byte at {rva:#x}")
    print("Verified CreateInterface, all code by function, 21 direct calls and 2851 relocations")


def compare(path):
    filename = "bin/" + path.name
    retail = Path(probe.build.DEPOT) / filename
    result = raw_pe.compare(record(raw_pe.TARGETS, filename), retail, path)
    expected = record(probe.HERE.parent / "reports/windows-raw.tsv", filename)
    if result["retail_sha256"] != expected["retail_sha256"]:
        raise ValueError(f"Unexpected retail digest for {filename}")
    print(path, result)
    original, rebuilt = (raw_pe.describe(p.read_bytes())[1] for p in (retail, path))
    for key in (".data", ".reloc"):
        print(key, raw_pe.difference(original[key], rebuilt[key]))
    if path.name == "vaudio_vorbis.dll":
        decode, init, other = vorbis_differences(original[".text"], rebuilt[".text"])
        print("Decode", decode, "Init and ReadMore", init, "other code", other)
        slots = imports(retail)
        if other or original[".data"] != rebuilt[".data"] or slots != imports(path):
            raise ValueError("Vorbis code outside the decoder, writable data or import slots differ")
        if vorbis_references(retail) != vorbis_references(path):
            raise ValueError("Vorbis relocation sites outside Decode or PCM constants differ")
        print("Verified", len(slots), "import slots, five PCM targets and all other relocation sites")
    elif path.name == "vaudio_speex.dll":
        if len(original[".text"]) != 0x1aa00 or len(rebuilt[".text"]) != len(original[".text"]):
            raise ValueError("Unexpected Speex code size")
        if original[".data"] != rebuilt[".data"] or imports(retail) != imports(path):
            raise ValueError("Speex writable data or import slots differ")
        check_speex(retail, path)
    else:
        original_names, built_names = (set(imports(p).values()) for p in (retail, path))
        print("Missing imports", original_names - built_names, "extra imports", built_names - original_names)
    return result["status"] == "exact"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    builders = {"vaudio_speex": speex, "vaudio_vorbis": vorbis, "video_services": video}
    parser.add_argument("dll", choices=builders)
    name = parser.parse_args().dll
    scratch = Path(tempfile.mkdtemp(prefix=name + "-win32-")).resolve()
    print("Private output", scratch, flush=True)
    probe.build.run_in = probe.serial_run
    path = builders[name](scratch)
    return int(not compare(path))


if __name__ == "__main__":
    sys.exit(main())
