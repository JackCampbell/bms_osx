#!/usr/bin/env python3
"""Compile int12 render translation units for both Darwin architectures."""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[5]
WORK = Path("/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-render")
REFERENCE = Path("/Volumes/Storage/sco/se-anniversary-arm64")
OBJECTS = WORK.parent / "int12/objs"
PROJECTS = {
    "togl": ("togl", "togl/linuxwin/dx9asmtogl2.cpp"),
    "appframework": ("appframework", "appframework/sdlmgr.cpp"),
    "materialsystem": ("materialsystem", "materialsystem/cmaterialsystem.cpp"),
    "materialsystem_srv": ("materialsystem", "materialsystem/cmaterialsystem.cpp"),
    "shaderapidx9": ("materialsystem_shaderapidx9", "materialsystem/shaderapidx9/shaderapidx8.cpp"),
    "shaderapiempty": ("materialsystem_shaderapiempty", "materialsystem/shaderapidx9/shaderapidx8.cpp"),
    "shaderapiempty_srv": ("materialsystem_shaderapiempty", "materialsystem/shaderapidx9/shaderapidx8.cpp"),
    "shaderlib": ("materialsystem_shaderlib", "materialsystem/shaderlib/BaseShader.cpp"),
    "shaderlib_srv": ("materialsystem_shaderlib", "materialsystem/shaderlib/BaseShader.cpp"),
    "stdshader_dx9": ("materialsystem_stdshaders", "materialsystem/stdshaders/Bloom.cpp"),
    "stdshader_dbg": ("materialsystem_stdshaders", "materialsystem/stdshaders/Bloom.cpp"),
}


def source_set(project, obj_prefix):
    variant = "_srv" if project.endswith("_srv") else ""
    if project.startswith("stdshader"):
        variant = "_" + project
    directory = OBJECTS / (obj_prefix + "_obj_int3-i3" + variant)
    sources = set()
    for path in directory.glob("*.P"):
        with path.open(errors="replace") as dep:
            line = dep.read(4096).replace("\\\n", "")
        match = re.search(r":\s+/workspace/src/(\S+\.(?:cpp|c|mm))(?=\s|$)", line)
        if match:
            sources.add(match[1])
    if project == "appframework":
        sources = {path for path in sources if path.startswith((
            "appframework/sdlmgr.", "appframework/glmdisplaydb",
            "appframework/glmrendererinfo", "appframework/displaysync",
            "appframework/cocoamgr",
        ))}
        for pattern in ("glmdisplaydb_osx.*", "glmrendererinfo_osx.*", "displaysync_osx.*", "cocoamgr.*"):
            sources.update(str(path.relative_to(ROOT)) for path in
                           (ROOT / "appframework").glob(pattern) if path.suffix in {".mm", ".cpp"})
    if project == "appframework":
        sources.add("appframework/glmrendererinfo_osx.mm")
    if project == "togl":
        sources.add("togl/linuxwin/glmgrcocoa.mm")
    if not sources:
        raise RuntimeError(f"No sources found for {project} in {directory}")
    return sorted(sources)


def waf_flags(entry):
    flags = []
    directory = Path(entry["directory"])
    for arg in entry["arguments"][1:]:
        if (arg in {"-MMD", "-c", "-fdiagnostics-color=always", entry["file"],
                    "-DBYTEMATCH_RETAIL=1", "-DDISABLE_STEAM=1"}
                or arg.startswith(("-o", "-DGIT_COMMIT_HASH="))):
            continue
        if arg.startswith("-I") and not Path(arg[2:]).is_absolute():
            relative = (directory / arg[2:]).resolve().relative_to(REFERENCE)
            if relative.parts and relative.parts[0] == directory.name:
                continue
            arg = f"-I{ROOT / relative}"
        if arg not in flags:
            flags.append(arg)
    return flags


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run")
    parser.add_argument("--match", default=".")
    parser.add_argument("--jobs", type=int, choices=range(1, 5), default=4)
    args = parser.parse_args()
    if not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_-]*", args.run):
        parser.error("run must be a single directory name")
    output = WORK / args.run
    output.mkdir(parents=True)
    database = {entry["file"].removeprefix("../"): entry for entry in json.loads(
        (REFERENCE / "build-arm64/compile_commands.json").read_text()
    )}
    clang = subprocess.check_output(["xcrun", "--find", "clang++"], text=True).strip()
    sdk = subprocess.check_output(["xcrun", "--sdk", "macosx", "--show-sdk-path"], text=True).strip()
    commands = []
    for project, (prefix, template) in PROJECTS.items():
        for source in source_set(project, prefix):
            if not re.search(args.match, source):
                continue
            flags = waf_flags(database.get(source) or database[template])
            if project.endswith("_srv"):
                flags += ["-DSWDS", "-DDEDICATED"]
            for arch, minimum in (("arm64", "11.0"), ("x86_64", "10.15")):
                path = output / arch / project / source
                path.parent.mkdir(parents=True, exist_ok=True)
                command = [clang, "-isysroot", sdk, "-arch", arch, f"-mmacosx-version-min={minimum}",
                           *flags, "-w", "-fno-color-diagnostics", "-ferror-limit=30",
                           "-c", str(ROOT / source), "-o", str(path.with_suffix(".o"))]
                commands.append((arch, project, source, command, path.with_suffix(".log")))
    (output / "commands.json").write_text(json.dumps([item[:4] for item in commands], indent=2) + "\n")

    def compile_one(item):
        arch, project, source, command, log = item
        with log.open("w") as stream:
            status = subprocess.run(command, cwd=output, stdout=stream,
                                    stderr=subprocess.STDOUT).returncode
        errors = [line for line in log.read_text(errors="replace").splitlines()
                  if re.search(r": (?:fatal )?error: ", line)]
        return arch, project, source, status, errors

    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        counts = Counter()
        with (output / "results.jsonl").open("w") as stream:
            for arch, project, source, status, errors in pool.map(compile_one, commands):
                print(json.dumps([arch, project, source, status, errors]), file=stream, flush=True)
                counts[arch, project, "failed" if status else "passed"] += 1
        for key, count in sorted(counts.items()):
            print(*key, count)


if __name__ == "__main__":
    main()
