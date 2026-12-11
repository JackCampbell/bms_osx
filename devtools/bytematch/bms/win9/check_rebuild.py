"""Check the Win32 recheck results while the build's Release links are in place."""
import argparse
from collections import Counter
import json
import os
from pathlib import Path

import pefile

SDK = """vtf2tga height2normal height2ssbump normal2ssbump mksheet vtex_dll vbsp vrad_dll
vpk vvis_dll bsppack mdllib bspzip unicode studiomdl vbspinfo splitskybox motionmapper
vrad_launcher pfm2tgas dmxconvert glview vaudio_speex shadercompile_dll texturecompile_dll
shadercompile_launcher video_services sourcevr hlmv mysql_wrapper""".split()
NEW_DLLS = ["GameUI2", "blackmesaui", "vaudio_vorbis"]
OTHER = ["dedicated", "gameui", "elementviewer", "filesystem_stdio", "soundsystem", "hlfaceposer", "dmxedit"]


def exports(path):
    with pefile.PE(str(path), fast_load=True, max_symbol_exports=65536) as pe:
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
        symbols = pe.DIRECTORY_ENTRY_EXPORT.symbols
        return {s.name for s in symbols if s.name} | {s.ordinal for s in symbols}


def check_imports(result):
    binary = Path(result["ours"][0])
    depot = Path(result["retail"]).parent
    qt = depot / "thirdparty/qt-5.9.x-windows-x86-msvc2013-angle/bin"
    if b"CreateInterface" not in exports(binary):
        raise ValueError(f"{binary} does not export CreateInterface")
    count = 0
    with pefile.PE(str(binary)) as pe:
        for entry in pe.DIRECTORY_ENTRY_IMPORT:
            name = entry.dll.decode()
            if name.lower() == "kernel32.dll":
                continue
            dll = depot / name
            available = exports(dll if dll.is_file() else qt / name)
            for imp in entry.imports:
                symbol = imp.name or imp.ordinal
                if symbol not in available:
                    raise ValueError(f"{binary.name} imports missing {symbol!r} from {name}")
                count += 1
    print(f"{binary.name} exports CreateInterface and resolves {count} depot imports")


def show(label, s):
    print(f"{label:22} {s['found']:6}/{s['funcs']:<6}  {s['found_bytes']:8}/{s['bytes']:<8} B  "
          f"{100 * s['found_bytes'] / s['bytes']:8.4f}%  strict {s.get('strict', 0)}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--int9", type=Path, help="integration 9 measure directory for comparison")
    args = parser.parse_args()
    out = Path(os.environ["BMS_INT9_OUT"]).resolve()
    current = Counter()
    baseline = Counter()
    for name in NEW_DLLS + OTHER + SDK:
        result = json.loads((out / "measure" / (name + ".json")).read_text())
        binary = Path(result["ours"][0]).resolve(strict=True)
        if not binary.is_relative_to(out / "Release") or not Path(result["retail"]).is_file():
            raise ValueError(f"Check build and depot paths for {name}")
        log = binary.with_name("_build.log").read_text(errors="replace")
        links = [line.lower() for line in log.splitlines() if line.startswith("### link ")]
        # Only the old standalone ftol3.obj came from a game DLL. The builder
        # now extracts crt_ftol3.obj from the installed MSVC runtime library.
        if (not links or any(flag in links[-1] for flag in ("/force", "nvtc_stub"))
                or any(Path(arg.replace("\\", "/")).name == "ftol3.obj" for arg in links[-1].split())):
            raise ValueError(f"Check link command for {name}")
        if name in NEW_DLLS:
            check_imports(result)
        show(name, result["summary"])
        if name in SDK:
            current.update(result["summary"])
            if args.int9:
                prior = json.loads((args.int9 / (name + ".json")).read_text())
                if prior["retail"] != result["retail"]:
                    raise ValueError(f"Different retail binary for {name}")
                baseline.update(prior["summary"])
    if args.int9:
        show("SDK integration 9", baseline)
    show("SDK rebuilt", current)


if __name__ == "__main__":
    main()
