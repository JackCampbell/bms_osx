#!/usr/bin/env python3
"""Compile the int12 core TU inventory to Mach-O objects on both Darwin architectures."""

import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[5]
BUILD_ROOT = Path("/Volumes/Expansion/mac-ports/blackmesa-work")
OUT = BUILD_ROOT / "bms-m1-core"
INT12 = BUILD_ROOT / "int12"
DONOR = Path("/Volumes/Storage/sco/se-anniversary-arm64")
PROJECTS = {
    "tier0": "tier0/cpu.cpp",
    "tier1": "tier1/bitbuf.cpp",
    "tier2": "tier2/tier2.cpp",
    "tier3": "tier3/tier3.cpp",
    "vstdlib": "vstdlib/cvar.cpp",
    "mathlib": "mathlib/mathlib_base.cpp",
    "interfaces": "tier2/tier2.cpp",
    "bitmap": "bitmap/float_bm.cpp",
    "vtf": "vtf/vtf.cpp",
    "vpklib": "vpklib/packedstore.cpp",
    "filesystem": "filesystem/basefilesystem.cpp",
    "datacache": "datacache/datacache.cpp",
    "gameui": "common/GameUI/ObjectList.cpp",
}
EXTRA_PROJECTS = {"engine": "engine/snd_io.cpp"}
ONLY = {
    "gameui": {"common/GameUI/ObjectList.cpp"},
    "engine": {"engine/snd_io.cpp"},
}
OMIT = {
    "tier0/security_linux.cpp",
    "tier1/processor_detect_linux.cpp",
}


def inventory(module, suffix):
    obj = INT12 / "objs" / f"{module}_obj_int3-i3{suffix}"
    sources = set()
    for dep in obj.glob("*.P"):
        first = dep.read_text(errors="replace").replace("\\\n", " ").split(":", 1)[1].lstrip()
        match = re.match(r"/workspace/src/(\S+\.(?:cpp|cc|c|mm))(?=\s|$)", first)
        if match and match[1] not in OMIT:
            source = match[1]
            if module not in ONLY or source in ONLY[module]:
                sources.add(source)
    if not sources:
        raise ValueError(f"no source dependencies in {obj}")
    return sorted(sources)


def darwin_flags(entry):
    flags = []
    skip = {"-MMD", "-c", entry["file"], "-fdiagnostics-color=always",
            "-DBYTEMATCH_RETAIL=1", "-DDISABLE_STEAM=1", "-DBINK_VIDEO"}
    for token in entry["arguments"][1:]:
        if token in skip or token.startswith(("-o", "-DGIT_COMMIT_HASH=")):
            continue
        if token.startswith("-I"):
            path = Path(token[2:])
            if path.is_absolute():
                continue
            path = (Path(entry["directory"]) / path).resolve()
            if not path.is_relative_to(DONOR) or path.is_relative_to(DONOR / "build-arm64"):
                continue
            token = f"-I{ROOT / path.relative_to(DONOR)}"
        if token not in flags:
            flags.append(token)
    return flags + [
        "-I/opt/homebrew/opt/sdl2/include/SDL2",
        "-I/opt/homebrew/opt/libpng/include",
        "-I/opt/homebrew/opt/jpeg-turbo/include",
    ]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run")
    templates = PROJECTS | EXTRA_PROJECTS
    parser.add_argument("--module", action="append", choices=templates)
    parser.add_argument("--arch", action="append", choices=("arm64", "x86_64"))
    parser.add_argument("--match", default=".")
    parser.add_argument("-j", type=int, default=4, choices=range(1, 5))
    args = parser.parse_args()
    if not re.fullmatch(r"[\w-]+", args.run):
        parser.error("run must be a directory name")
    output = OUT / args.run
    output.mkdir()
    db = json.loads((DONOR / "build-arm64/compile_commands.json").read_text())
    entries = {entry["file"].removeprefix("../"): entry for entry in db}
    sdk = subprocess.check_output(["xcrun", "--show-sdk-path"], text=True).strip()
    clang = subprocess.check_output(["xcrun", "--find", "clang++"], text=True).strip()
    plan = (INT12 / "int3-i3/plan.tsv").read_text().splitlines()
    commands = []
    for module in dict.fromkeys(args.module or PROJECTS):
        flags = darwin_flags(entries[templates[module]])
        configs = [r.split("\t") for r in plan if r.startswith(module + "\t")]
        for _, _, _, config, _, suffix, _ in configs:
            suffix = "" if suffix == "-" else suffix
            roles = ["-DDEDICATED", "-DSWDS"] if config == "srv" else []
            for source in inventory(module, suffix):
                if not re.search(args.match, source):
                    continue
                for arch in dict.fromkeys(args.arch or ("arm64", "x86_64")):
                    deployment = "11.0" if arch == "arm64" else "10.15"
                    target = output / arch / (module + suffix) / (source + ".o")
                    command = [
                        clang, "-arch", arch, "-isysroot", sdk,
                        f"-mmacosx-version-min={deployment}", *flags, *roles,
                        "-w", "-ferror-limit=15", "-fno-color-diagnostics",
                        "-c", str(ROOT / source), "-o", str(target),
                    ]
                    commands.append((arch, module + suffix, source, command))
    (output / "commands.json").write_text(json.dumps(commands, indent=2) + "\n")

    def compile_one(job):
        arch, project, source, command = job
        obj = Path(command[-1])
        obj.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run(command, cwd=output, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, text=True, errors="replace")
        obj.with_suffix(".log").write_text(result.stdout)
        errors = [line for line in result.stdout.splitlines() if "error:" in line]
        return arch, project, source, result.returncode, errors

    with ThreadPoolExecutor(max_workers=args.j) as pool:
        counts = Counter()
        with (output / "results.jsonl").open("w") as results:
            for arch, project, source, status, errors in pool.map(compile_one, commands):
                row = (arch, project, source, status, errors)
                print(json.dumps(row), file=results, flush=True)
                counts[arch, project, "failed" if status else "passed"] += 1
        for key, count in sorted(counts.items()):
            print(*key, count)
    return any(key[-1] == "failed" for key in counts)


if __name__ == "__main__":
    raise SystemExit(main())
