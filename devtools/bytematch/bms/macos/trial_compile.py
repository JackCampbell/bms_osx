#!/usr/bin/env python3
"""Run the int11 game and engine sources through the Anniversary macOS Waf flags."""

import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[4]
WORK = Path("/Volumes/Expansion/mac-ports/blackmesa-work/bms-r5-port-audit")
REFERENCE = Path("/Volumes/Storage/sco/se-anniversary-arm64")
PROJECTS = {
    "client": ("game_client_obj_int3-i3_client_bms", "game/client/c_baseentity.cpp"),
    "server": ("game_server_obj_int3-i3_server_bms", "game/server/baseentity.cpp"),
    "engine": ("engine_obj_int3-i3", "engine/host.cpp"),
    "engine_srv": ("engine_obj_int3-i3_srv", "engine/host.cpp"),
}
BMS_FLAGS = {
    "client": ["-DNEXT_BOT", "-DGLOWS_ENABLE", "-DRAD_TELEMETRY_DISABLED",
               "-DPROTECTED_THINGS_ENABLE"],
    "server": ["-DNEXT_BOT", "-DGLOWS_ENABLE", "-DRAD_TELEMETRY_DISABLED",
               "-DUSE_NAV_MESH", "-DPROTECTED_THINGS_ENABLE",
               "-Dsprintf=use_Q_snprintf_instead_of_sprintf"],
    "engine": ["-DBUMPMAP"],
    "engine_srv": ["-DBUMPMAP", "-DSWDS", "-DDEDICATED"],
}
ENGINE_PCH = {
    "audio_pch.h": "engine/audio/audio_pch.h",
    "client_pch.h": "engine/client_pch.h",
    "render_pch.h": "engine/render_pch.h",
    "server_pch.h": "engine/server_pch.h",
}


def source_set(project):
    obj_dir = WORK / "objs" / PROJECTS[project][0]
    dependencies = sorted(obj_dir.glob("*.P"))
    if not dependencies:
        raise SystemExit(f"Missing int11 dependency files in {obj_dir}")
    for dependency in dependencies:
        with dependency.open(errors="replace") as dep:
            first = dep.read(1024).replace("\\\n", "")
        match = re.search(r":\s+/workspace/src/(\S+\.(?:cpp|c|mm))(?=\s|$)", first)
        if match:
            yield match[1]


def waf_flags(entry, project, bms_include_order=False):
    flags = []
    directory = Path(entry["directory"])
    for arg in entry["arguments"][1:]:
        if (arg in {"-MMD", "-c", "-fdiagnostics-color=always", entry["file"],
                    "-DHL2_EPISODIC", "-DUSES_SAVERESTORE",
                    "-DDISABLE_STEAM=1", "-DBYTEMATCH_RETAIL=1"}
                or arg.startswith(("-o", "-DGIT_COMMIT_HASH="))):
            continue
        if arg.startswith("-I") and not Path(arg[2:]).is_absolute():
            rel = (directory / arg[2:]).resolve().relative_to(REFERENCE)
            if rel.parts[0] == directory.name:
                continue
            if (bms_include_order and project.startswith("engine")
                    and rel == Path("public/engine/audio")):
                continue
            arg = f"-I{ROOT / rel}"
        if arg not in flags:
            flags.append(arg)
    game_side = ROOT / "game" / project
    if project in {"client", "server"}:
        flags += [f"-I{game_side / 'bms'}", f"-I{ROOT / 'game/shared/bms'}"]
    else:
        flags += [f"-I{ROOT / path}" for path in (
            "engine/audio/private", "engine/audio/public", "vgui2/include",
            "vgui2/controls",
        )]
    return flags + BMS_FLAGS[project]


def first_include(source):
    with (ROOT / source).open("rb") as handle:
        prefix = handle.read(4096).decode("latin-1")
    prefix = re.sub(r"//[^\n]*|/\*.*?\*/", "", prefix, flags=re.S).lstrip()
    match = re.match(r'#\s*include\s*"([^"]+)"', prefix)
    return match[1] if match else None


def compile_pch(command, output, header):
    output.parent.mkdir(parents=True, exist_ok=True)
    pch_command = [*command, "-x", "c++-header", str(ROOT / header), "-o", str(output)]
    result = subprocess.run(pch_command, cwd=output.parent, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, errors="replace")
    output.with_suffix(".log").write_text(result.stdout)
    output.with_suffix(".json").write_text(json.dumps(pch_command) + "\n")
    return result.returncode == 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run", help="Name for a new output directory under the lane build root")
    parser.add_argument("--match", default=".", help="Regex to select source paths")
    parser.add_argument("--jobs", type=int, default=3, choices=range(1, 4))
    parser.add_argument("--arch", action="append", choices=("arm64", "x86_64"))
    parser.add_argument("--source-list", type=Path,
                        help="Project-to-path JSON, such as sources.json from an earlier run")
    parser.add_argument("--overlay", type=Path, help="Trial Clang VFS overlay")
    parser.add_argument("--bms-include-order", action="store_true",
                        help="Choose BMS engine/audio/public over the Anniversary audio headers")
    parser.add_argument("--pch", action="store_true",
                        help="Reuse a PCH when a TU starts with a known project prefix header")
    args = parser.parse_args()
    if not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_-]*", args.run):
        parser.error("run must be a single directory name")
    output = WORK / args.run
    output.mkdir()
    sources = (json.loads(args.source_list.read_text()) if args.source_list else
               {project: sorted(set(source_set(project))) for project in PROJECTS})
    if set(sources) != set(PROJECTS):
        parser.error("source list must name each trial project")
    for project, paths in sources.items():
        if len(paths) != len(set(paths)):
            parser.error(f"duplicate source in {project}")
        for source in paths:
            path = Path(source)
            if path.is_absolute() or ".." in path.parts or not (ROOT / path).is_file():
                parser.error(f"expected a relative source path in the checkout: {source}")
    architectures = tuple(dict.fromkeys(args.arch or ("arm64", "x86_64")))
    (output / "sources.json").write_text(json.dumps(sources, indent=2) + "\n")
    database = json.loads((REFERENCE / "build-arm64/compile_commands.json").read_text())
    clang = subprocess.check_output(["xcrun", "--find", "clang++"], text=True).strip()
    sdk = subprocess.check_output(["xcrun", "--sdk", "macosx", "--show-sdk-path"],
                                  text=True).strip()
    (output / "toolchain.txt").write_text(
        subprocess.check_output([clang, "--version"], text=True) + sdk + "\n"
    )
    commands = []
    for project, (_, template) in PROJECTS.items():
        entry = next(item for item in database if item["file"] == f"../{template}")
        flags = waf_flags(entry, project, args.bms_include_order)
        headers = ENGINE_PCH if project.startswith("engine") else {
            "cbase.h": f"game/{project}/cbase.h"
        }
        cached_headers = {}
        overlay = ["-ivfsoverlay", str(args.overlay.resolve())] if args.overlay else []
        for source in sources[project]:
            if not re.search(args.match, source):
                continue
            prefix = first_include(source) if args.pch else None
            for arch in architectures:
                base = [clang, "-isysroot", sdk, "-arch", arch, *flags, *overlay,
                        "-ferror-limit=30", "-w", "-fno-color-diagnostics"]
                pch_flags = []
                if prefix in headers:
                    key = (arch, prefix)
                    if key not in cached_headers:
                        target = output / arch / project / "pch" / f"{prefix}.pch"
                        built = compile_pch(base, target, headers[prefix])
                        cached_headers[key] = target if built else None
                    if cached_headers[key]:
                        pch_flags = ["-include-pch", str(cached_headers[key])]
                command = [*base, *pch_flags, "-fsyntax-only", str(ROOT / source)]
                commands.append((arch, project, source, command))
    (output / "commands.json").write_text(json.dumps(commands, indent=2) + "\n")

    def compile_one(job):
        arch, project, source, command = job
        log = output / arch / project / f"{source}.log"
        log.parent.mkdir(parents=True, exist_ok=True)
        result = subprocess.run(command, cwd=output, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, text=True, errors="replace")
        log.write_text(result.stdout)
        errors = [line for line in result.stdout.splitlines()
                  if re.search(r": (?:fatal )?error: ", line)]
        return arch, project, source, result.returncode, errors

    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        with (output / "results.jsonl").open("w") as results:
            counts = Counter()
            for arch, project, source, status, errors in pool.map(compile_one, commands):
                print(json.dumps([arch, project, source, status, errors]), file=results, flush=True)
                counts[arch, project, "failed" if status else "passed"] += 1
            for key, count in sorted(counts.items()):
                print(*key, count)


if __name__ == "__main__":
    main()
