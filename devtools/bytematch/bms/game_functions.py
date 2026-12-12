#!/usr/bin/env python3
"""Score game projects from winmatch.py and fnmatch_named.py JSON, one file per project.

Pass --windows DIR (measure9.py output) and/or --linux DIR (report.py's res directory).
Use default target and literal checks. Each directory should contain one build per project.
"""
import argparse
from collections import Counter
import json
from pathlib import Path, PureWindowsPath
import subprocess

from linux.plan import GAME_MODULES

HERE = Path(__file__).resolve().parent
CORE = {"engine", "client", "server"}
WIN_NAMES = {"server_bms": "server", "client_bms": "client", "launcher_main": "bms"}


def windows_projects():
    plan = subprocess.check_output(
        ["bash", "win9/build_raw.sh", "--game-only", "--plan"], cwd=HERE, text=True)
    # These are build dependencies with no corresponding game image.
    return [p for p in plan.split() if p not in {"tier1", "interfaces", "particles"}]


def windows_objects(project):
    # winmatch includes static archive members. Retain only translation units
    # built by the DLL/executable itself, as Linux report.py does for modules.
    if project == "blackmesaui":
        from win9.blackmesaui import sources
        paths = sources()
    else:
        from win2 import build2
        vpc = build2.M.module(build2.resolve_module_name(project))
        sources = vpc["sources"] + build2.EXTRA_SOURCES.get(project, [])
        paths = [s["path"] for s in sources if s["lang"] in ("c", "c++", "asm")
                 and s["path"] not in build2.SKIP_SOURCES]
    return {PureWindowsPath(p).stem.lower() + ".obj" for p in paths}


def score(rows, objects=None):
    counts = Counter()
    for row in rows:
        if objects is not None and row["tu"].lower() not in objects:
            counts["excluded"] += 1
            continue
        counts["total"] += 1
        counts["all_bytes"] += row["size"]
        if row["status"] == "unnamed":
            continue
        counts["named"] += 1
        counts["named_bytes"] += row["size"]
        # "found" can mean a pattern at an unrelated address. A wrong
        # target or literal also fails even if every masked byte agrees.
        if row["status"] == "exact":
            counts["exact"] += 1
            counts["exact_bytes"] += row["size"]
    return counts


def measure(platform, directory):
    windows = platform == "windows"
    for project in windows_projects() if windows else GAME_MODULES:
        module = WIN_NAMES.get(project, project) if windows else project
        # measure2 uses the VPC stem, including its capitalization.
        stem = "GameUI2" if windows and project == "gameui2" else project
        path = directory / (stem + ".json")
        if not path.is_file():
            yield module, None
            continue
        data = json.loads(path.read_text())
        if windows:
            if Path(data["retail"]).stem.lower() != module.lower():
                raise ValueError(f"Unexpected retail module in {path}")
            counts = score(data["functions"], windows_objects(project))
        else:
            counts = score(data)
        if not counts["total"]:
            raise ValueError(f"No project functions in {path}")
        yield module, counts


def percent(n, d):
    return f"{100 * n / d:.2f}" if d else "-"


def report(platform, directory):
    def emit(label, c):
        print(platform, label, c["exact"], c["named"], percent(c["exact"], c["named"]),
              c["total"] - c["named"], percent(c["exact"], c["total"]),
              c["exact_bytes"], c["named_bytes"],
              percent(c["exact_bytes"], c["named_bytes"]), c["all_bytes"], c["excluded"], sep="\t")

    core, runtime = Counter(), Counter()
    for module, counts in measure(platform, directory):
        if counts is None:
            print(platform, module, *(["-"] * 10), sep="\t")
            continue
        emit(module, counts)
        runtime.update(counts)
        if module in CORE:
            core.update(counts)
    if not runtime["named"]:
        raise ValueError(f"No named game functions in {directory}")
    emit("core", core)
    emit("runtime", runtime)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--windows", type=Path)
    parser.add_argument("--linux", type=Path)
    args = parser.parse_args()
    if not (args.windows or args.linux):
        parser.error("supply --windows or --linux")
    print("platform", "module", "exact", "named", "function_pct", "unnamed", "verified_pct_of_observed",
          "exact_bytes", "named_bytes", "named_byte_pct", "all_bytes", "excluded_rows", sep="\t")
    for platform, directory in vars(args).items():
        if directory:
            report(platform, directory)


if __name__ == "__main__":
    main()
