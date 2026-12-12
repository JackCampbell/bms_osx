"""Relink StudioRender from the int12 cache and a few current Win32 objects."""
import argparse
from collections import Counter
import csv
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from types import SimpleNamespace

import pefile
import raw_pe

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "win"))
import build

ROOT = Path(build.REPO)
CACHE = Path("/Volumes/Expansion/mac-ports/blackmesa-work/windows/int12-out/FD/Release")
STUDIO = ("r_studiodraw.cpp", "studiorendercontext.cpp")
INPUT = ("inputsystem.cpp", "inputsystem_win32.cpp", "key_translation.cpp", "steamcontroller.cpp")


def prepare(scratch, projects, libraries, *, studio_math=True):
    src = scratch / "src"
    src.mkdir()
    for directory in ("public", "common", "thirdparty", "dx9sdk"):
        (src / directory).symlink_to(ROOT / directory)
    for project, files in projects.items():
        dest = src / project
        out = (dest / "studio" if project == "mathlib" and studio_math else dest) / "Release"
        out.mkdir(parents=True)
        for pattern in ("*.h", "*.inl", *files):
            for header in (ROOT / project).glob(pattern):
                shutil.copyfile(header, dest / header.name)
        for source in build.M.module(project)["sources"]:
            name = Path(source["path"])
            if name.name in files or name.name == "debug_dll_check.cpp":
                continue
            obj = name.with_suffix(".obj").name
            shutil.copyfile(CACHE / project / obj, out / obj)
    for library in libraries:
        out = src / library / "Release"
        out.mkdir(parents=True)
        shutil.copyfile(CACHE / library / (library + ".lib"), out / (library + ".lib"))

    prefix = scratch / "prefix"
    subprocess.run(["cp", "-cR", str(Path(build.T) / "prefix"), str(prefix)], check=True)
    if '"Graphics"="null"' not in (prefix / "user.reg").read_text().splitlines():
        raise ValueError("The private prefix needs the null graphics driver")
    link = prefix / "drive_c/Jenkins/workspace/bms_win32/src"
    link.parent.mkdir(parents=True, exist_ok=True)
    link.symlink_to(src)
    build.PREFIX, build.JENKINS_LINK, build.REPO = map(str, (prefix, link, src))
    return src


def serial_run(project, tool, args, log, invoke=build.run_in):
    if tool == "cl":
        if any(a.lower().startswith("/mp") for a in args) or sum(a.lower().endswith((".c", ".cpp")) for a in args) != 1:
            raise ValueError("Expected one C or C++ source and no parallel compiler option")
        args = ["/cgthreads1", *args]
    elif tool == "link":
        args = ["/CGTHREADS:1", *args]
    rc, elapsed = invoke(project, tool, args, log)
    if rc:
        raise RuntimeError(f"{tool} failed ({rc}). See {log}")
    return rc, elapsed


class Probe(build.Builder):
    def sdk_bitmap(self, module):
        # This DLL extracts no encoder members. Keep the cached bitmap archive.
        return module["_lib"]

    def build(self, name, dep=False):
        if dep:
            if name == "mathlib_studio":
                directory, library = "mathlib/studio", "mathlib"
            else:
                module = build.M.module(name)
                directory, library = module["project_dir"], module["output"]
            if not (Path(build.REPO) / directory / "Release" / (library + ".lib")).is_file():
                raise FileNotFoundError(f"Refusing to rebuild missing dependency {name}")
        return super().build(name, dep)


def link(project, files):
    args = SimpleNamespace(files=",".join(files), link=True, no_link=False, no_compile=False,
                           reuse_deps=True, no_deps=False, clean=False, zi=False, jobs=1, chunk=1)
    Probe(args).build(project)


def moved_imports(left, right, start, sites, original, rebuilt):
    """Count changed x86 address operands that still name the same import."""
    remaining = {start + i for i, (a, b) in enumerate(zip(left, right)) if a != b}
    counts = Counter()
    slots = set()
    for rva in sites:
        offset = rva - start
        if offset < 0 or offset + 4 > min(len(left), len(right)):
            continue
        old, new = (int.from_bytes(data[offset:offset + 4], "little") for data in (left, right))
        if old != new and old in original and original[old] == rebuilt.get(new):
            counts[original[old][0]] += 1
            slots.add(old)
            remaining.difference_update(range(rva, rva + 4))
    return counts, len(slots), len(remaining) + abs(len(left) - len(right))


def report_imports(retail, path):
    def load(image):
        with pefile.PE(str(image), fast_load=True) as pe:
            pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY[name] for name in
                                      ("IMAGE_DIRECTORY_ENTRY_IMPORT", "IMAGE_DIRECTORY_ENTRY_BASERELOC")])
            code = next(section for section in pe.sections if section.Name.rstrip(b"\0") == b".text")
            sites = {r.rva for block in pe.DIRECTORY_ENTRY_BASERELOC for r in block.entries
                     if r.type == pefile.RELOCATION_TYPE["IMAGE_REL_BASED_HIGHLOW"]}
            imports = {entry.address: (lib.dll, entry.name or entry.ordinal)
                       for lib in pe.DIRECTORY_ENTRY_IMPORT for entry in lib.imports}
            return code.VirtualAddress, code.get_data(), sites, imports

    start, left, a, original = load(retail)
    other, right, b, rebuilt = load(path)
    if start != other:
        print("Cannot compare import operands at different .text RVAs")
        return
    counts, slots, remaining = moved_imports(left, right, start, a & b, original, rebuilt)
    print("Moved import references", dict(counts), "slots", slots, "other .text differences", remaining)


def compare(project, path):
    with raw_pe.TARGETS.open() as stream:
        row = next(r for r in csv.DictReader(stream, delimiter="\t") if r["project"] == project)
    retail = Path(build.DEPOT) / row["filename"]
    result = raw_pe.compare(row, retail, path)
    with (HERE.parent / "reports/windows-raw.tsv").open() as stream:
        record = next(r for r in csv.DictReader(stream, delimiter="\t") if r["filename"] == row["filename"])
    if result["retail_sha256"] != record["retail_sha256"]:
        raise ValueError(f"Retail digest differs from the build 26713286 ledger for {project}")
    print(path, result)
    ref, actual = (raw_pe.describe(p.read_bytes())[1] for p in (retail, path))
    for key in (".data", ".rsrc" if project in {"utils_vbspinfo", "utils_bspzip"} else ".reloc"):
        print(key, raw_pe.difference(ref[key], actual[key]))
    if project == "inputsystem":
        report_imports(retail, path)
    if project == "studiorender":
        with pefile.PE(str(retail), fast_load=True) as a, pefile.PE(str(path), fast_load=True) as b:
            for start, end in ((0x6cf20, 0x6d970), (0x6d970, 0x6e240), (0x715b0, 0x73090)):
                length = end - start
                left, right = a.get_data(start, length), b.get_data(start, length)
                if len(left) != length or len(right) != length:
                    raise ValueError(f"Incomplete span at RVA {start:#x}")
                print(f"Retail RVA {start:#x} to {end:#x} (exclusive)", raw_pe.difference(left, right))
    return result["status"] == "exact"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--control", action="store_true", help="also link the two 670bb0f32 source files")
    parser.add_argument("--inputsystem", action="store_true", help="also probe the four InputSystem sources")
    opts = parser.parse_args()
    scratch = Path(tempfile.mkdtemp(prefix="studio-win32-")).resolve()
    print("Private output", scratch, flush=True)
    projects = {"interfaces": ("interfaces.cpp",), "mathlib": ("mathlib_base.cpp",), "tier1": ("convar.cpp",),
                "studiorender": (*STUDIO, "r_studiolight.cpp")}
    if opts.inputsystem:
        projects["inputsystem"] = INPUT
    src = prepare(scratch, projects, ("bitmap", "tier0", "tier2", "tier3", "vstdlib"))
    build.run_in = serial_run
    for library in ("interfaces", "mathlib", "tier1"):
        link("mathlib_studio" if library == "mathlib" else library, projects[library])
    studio = src / "studiorender"
    out = studio / "Release"
    if opts.control:
        for name in STUDIO:
            (studio / name).write_bytes(subprocess.check_output(
                ["git", "show", f"670bb0f32:studiorender/{name}"], cwd=ROOT))
        link("studiorender", projects["studiorender"])
        for ext in ("dll", "map"):
            (out / f"studiorender.{ext}").rename(scratch / f"control.{ext}")
        compare("studiorender", scratch / "control.dll")
        for name in STUDIO:
            shutil.copyfile(ROOT / "studiorender" / name, studio / name)
    link("studiorender", STUDIO if opts.control else projects["studiorender"])
    exact = compare("studiorender", out / "studiorender.dll")
    if opts.inputsystem:
        link("inputsystem", INPUT)
        exact &= compare("inputsystem", src / "inputsystem/Release/inputsystem.dll")
    return int(not exact)


if __name__ == "__main__":
    sys.exit(main())
