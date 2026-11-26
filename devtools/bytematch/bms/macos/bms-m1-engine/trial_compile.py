#!/usr/bin/env python3
"""Syntax-check this lane's Darwin TUs with Anniversary Waf flags. No VFS overlay."""

import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[5]
WORK = Path("/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-engine")
OBJS = Path("/Volumes/Expansion/mac-ports/blackmesa-work/int12/objs")
REFERENCE = Path("/Volumes/Storage/sco/se-anniversary-arm64")

# obj-dir suffix, Anniversary compile_commands template, extra defines
PROJECTS = {
    "engine": ("engine_obj_int3-i3", "engine/host.cpp", ["-DBUMPMAP"]),
    "engine_srv": ("engine_obj_int3-i3_srv", "engine/host.cpp",
                   ["-DBUMPMAP", "-DSWDS", "-DDEDICATED"]),
    "dedicated": ("dedicated_obj_int3-i3", "engine/host.cpp", ["-DDEDICATED"]),
    "dedicated_srv": ("dedicated_obj_int3-i3_srv", "engine/host.cpp",
                      ["-DDEDICATED", "-DSWDS"]),
    "launcher": ("launcher_obj_int3-i3", "launcher/launcher.cpp", []),
    "appframework": ("appframework_obj_int3-i3", "appframework/AppSystemGroup.cpp", []),
    "vphysics": ("vphysics_obj_int3-i3", "vphysics/convert.cpp", []),
    "vphysics_srv": ("vphysics_obj_int3-i3_srv", "vphysics/convert.cpp", ["-DSWDS"]),
    "studiorender": ("studiorender_obj_int3-i3", "studiorender/studiorender.cpp", []),
    "scenefilecache": ("scenefilecache_obj_int3-i3", "scenefilecache/SceneFileCache.cpp", []),
    "soundemittersystem": ("soundemittersystem_obj_int3-i3",
                           "soundemittersystem/soundemittersystembase.cpp", []),
    "replay": ("replay_obj_int3-i3", "engine/host.cpp", ["-DREPLAY_ENABLED"]),
    "video": ("engine_obj_int3-i3", "video/videoservices.cpp", []),
    "vaudio_vorbis": ("vaudio_vorbis_obj_int3-i3", "engine/host.cpp", []),
}

RENDER_APPFRAMEWORK = {
    "appframework/sdlmgr.cpp",
}
RENDER_APPFRAMEWORK_PREFIXES = (
    "appframework/glmdisplaydb",
    "appframework/glmrendererinfo",
    "appframework/displaysync",
    "appframework/cocoamgr",
)

EXTRA_DARWIN = {
    "engine": [
        "engine/audio/private/snd_dev_mac_audioqueue.cpp",
        "engine/audio/private/voice_record_mac_audioqueue.cpp",
        "engine/audio/private/voice_mixer_controls_openal.cpp",
        "engine/audio/private/snd_dev_sdl.cpp",
    ],
    "video": [
        "video/videoservices.cpp",
        "video/video_quicktime/avfoundation_video.mm",
        "video/video_quicktime/quicktime_video.cpp",
        "video/video_quicktime/quicktime_material.cpp",
        "video/video_quicktime/quicktime_recorder.cpp",
        "video/webm_video.cpp",
        "video/webm_material.cpp",
        "video/webm_recorder.cpp",
    ],
    "vaudio_vorbis": [
        "vaudio_vorbis/VorbisStream.cpp",
    ],
}

ENGINE_PCH = {
    "audio_pch.h": "engine/audio/audio_pch.h",
    "client_pch.h": "engine/client_pch.h",
    "render_pch.h": "engine/render_pch.h",
    "server_pch.h": "engine/server_pch.h",
}


def skip_appframework(source):
    if source in RENDER_APPFRAMEWORK:
        return True
    return any(source.startswith(prefix) for prefix in RENDER_APPFRAMEWORK_PREFIXES)


def source_set(project):
    obj_dir = OBJS / PROJECTS[project][0]
    found = []
    if project not in {"video", "vaudio_vorbis"}:
        for dependency in sorted(obj_dir.glob("*.P")):
            with dependency.open(errors="replace") as dep:
                first = dep.read(1024).replace("\\\n", "")
            match = re.search(r":\s+/workspace/src/(\S+\.(?:cpp|c|mm|cxx))(?=\s|$)", first)
            if match:
                found.append(match[1])
    for extra in EXTRA_DARWIN.get(project, []):
        if extra not in found and (ROOT / extra).is_file():
            found.append(extra)
    if project == "appframework":
        found = [path for path in found if not skip_appframework(path)]
    return found


def waf_flags(entry, project):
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
            if project.startswith("engine") and rel == Path("public/engine/audio"):
                continue
            arg = f"-I{ROOT / rel}"
        if arg not in flags:
            flags.append(arg)
    flags += [f"-I{ROOT / path}" for path in (
        "engine", "engine/audio/private", "engine/audio/public",
        "vgui2/include", "vgui2/controls", "public", "common",
        "public/tier0", "public/tier1", "dedicated", "launcher",
        "video", "vphysics",
    )]
    brew = Path("/opt/homebrew/include")
    if brew.is_dir():
        flags += [f"-I{brew}", f"-I{brew / 'SDL2'}"]
    return flags + PROJECTS[project][2]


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
    parser.add_argument("--jobs", type=int, default=4, choices=range(1, 5))
    parser.add_argument("--arch", action="append", choices=("arm64", "x86_64"))
    parser.add_argument("--projects", default=",".join(PROJECTS),
                        help="Comma-separated project names")
    parser.add_argument("--source-list", type=Path)
    parser.add_argument("--pch", action="store_true")
    args = parser.parse_args()
    if not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_-]*", args.run):
        parser.error("run must be a single directory name")
    selected = [name.strip() for name in args.projects.split(",") if name.strip()]
    unknown = [name for name in selected if name not in PROJECTS]
    if unknown:
        parser.error(f"unknown projects: {unknown}")
    output = WORK / args.run
    output.mkdir()
    sources = (json.loads(args.source_list.read_text()) if args.source_list else
               {project: sorted(set(source_set(project))) for project in selected})
    for project, paths in sources.items():
        if project not in selected:
            parser.error(f"source list has extra project {project}")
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
    for project in selected:
        template = PROJECTS[project][1]
        entry = next(item for item in database if item["file"] == f"../{template}")
        flags = waf_flags(entry, project)
        headers = ENGINE_PCH if project.startswith("engine") else {}
        cached_headers = {}
        for source in sources[project]:
            if not re.search(args.match, source):
                continue
            prefix = first_include(source) if args.pch else None
            language = ["-x", "objective-c++"] if source.endswith(".mm") else []
            for arch in architectures:
                base = [clang, "-isysroot", sdk, "-arch", arch, *flags,
                        "-ferror-limit=30", "-w", "-fno-color-diagnostics", *language]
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
