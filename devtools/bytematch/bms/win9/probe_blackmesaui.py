"""Build the Win32 Qt project in separate, serial steps and check the linked DLL."""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import shutil
import sys

import pefile

import blackmesaui as ui
import check_rebuild
import probe_runtime as runtime
import probe_studiorender as probe


def prepare(scratch):
    src = probe.prepare(scratch, {}, ())
    project = src / "blackmesaui"
    shutil.copytree(probe.ROOT / project.name, project, ignore=shutil.ignore_patterns("Release"))
    (project / "Release").mkdir()
    ui.generate(project)


def resume(scratch):
    prefix = scratch / "prefix"
    src = scratch / "src"
    link = prefix / "drive_c/Jenkins/workspace/bms_win32/src"
    if (not link.is_symlink() or link.resolve() != src
            or '"Graphics"="null"' not in (prefix / "user.reg").read_text().splitlines()):
        raise ValueError("Expected a private null-graphics prefix pointing at the staged sources")
    probe.build.PREFIX, probe.build.REPO, probe.build.JENKINS_LINK = map(str, (prefix, src, link))


def check_imports(original, rebuilt):
    if len(original) != 521 or Counter(original.values()) != Counter(rebuilt.values()):
        raise ValueError("BlackMesaUI import names or ordinals differ")
    return Counter(value[0] for slot, value in original.items() if rebuilt.get(slot) != value)


def qt_hints(pe):
    return {(lib.dll, imp.name): imp.hint for lib in pe.DIRECTORY_ENTRY_IMPORT
            if lib.dll.startswith(b"Qt5") for imp in lib.imports}


def check(path):
    exact = runtime.compare(path)
    retail = Path(probe.build.DEPOT, "bin", path.name)
    hints = []
    for image in (retail, path):
        with pefile.PE(str(image)) as pe:
            hints.append(qt_hints(pe))
            exports = [(s.name, s.ordinal, s.address) for s in pe.DIRECTORY_ENTRY_EXPORT.symbols]
            if exports != [(b"CreateInterface", 1, 0x1710)]:
                raise ValueError(f"Unexpected BlackMesaUI factory in {image}")
            code, = (s.get_data() for s in pe.sections if s.Name.rstrip(b"\0") == b".text")
            print(image, ".text SHA-256", hashlib.sha256(code).hexdigest())
    moved = check_imports(runtime.imports(retail), runtime.imports(path))
    print("Verified 521 imports. Different slots by DLL", dict(moved))
    if moved:
        raise ValueError("BlackMesaUI import slots differ")
    original, rebuilt = hints
    if len(original) != 470 or original != rebuilt:
        raise ValueError("BlackMesaUI Qt import hints differ")
    print("Verified 470 Qt import hints")
    check_rebuild.check_imports(dict(ours=[path], retail=retail))
    return exact


def main():
    sources = ui.sources()
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("scratch", type=Path, help="an empty directory for prepare, reused for later steps")
    parser.add_argument("step", choices=["prepare", *map(str, range(len(sources))),
                                         *ui.LIBRARIES, "link", "relink", "check"])
    args = parser.parse_args()
    scratch = args.scratch.resolve(strict=True)
    if args.step == "prepare":
        prepare(scratch)
        return 0
    resume(scratch)
    if args.step.isdigit():
        source = sources[int(args.step)]
        print("Compiling", source, flush=True)
        ui.run(probe.build, "cl", ui.compile_flags(source) + [source])
        return 0
    if args.step in ui.LIBRARIES:
        ui.import_library(probe.build, args.step)
        return 0
    if args.step in ("link", "relink"):
        ui.link(probe.build, reuse_libs=args.step == "relink")
    return int(not check(scratch / "src/blackmesaui/Release/BlackMesaUI.dll"))


if __name__ == "__main__":
    sys.exit(main())
