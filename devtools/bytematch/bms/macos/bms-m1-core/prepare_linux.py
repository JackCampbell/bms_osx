#!/usr/bin/env python3
"""Sync lane changes into the int12 Linux source snapshot and select dependent objects."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[5]
WORK = Path("/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-core")
SRC = WORK / "linux-src"
BASE = "df3b50861239d393a2ed269e41b371fbe1a426ab"
OLD = 1767225600


def git(*args):
    return subprocess.check_output(["git", "-C", str(ROOT), *args], text=True)


def dependencies(path):
    head = path.read_text(errors="replace").replace("\\\n", " ").splitlines()[0]
    return head.split(":", 1)[1].split()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--initialize", action="store_true",
                        help="Age unchanged files in a fresh int12 source snapshot")
    args = parser.parse_args()
    if not (SRC / "tier0/tier0_linux32.mak").is_file() or not (WORK / "objs").is_dir():
        parser.error("makefiles and a clone of int12 objects are required")
    changes = {
        path for path in git("diff", "--name-only", BASE).splitlines()
        if not path.startswith("devtools/")
    }
    if args.initialize:
        for directory, _, files in os.walk(SRC):
            for name in files:
                path = Path(directory, name)
                if not path.is_symlink():
                    os.utime(path, (OLD, OLD))
    for path in sorted(changes):
        dst = SRC / path
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / path, dst)
    touched = {f"/workspace/src/{path}" for path in changes}
    affected = set()
    for module in (WORK / "objs").iterdir():
        stale = set()
        paths = list(module.glob("*.P"))
        for dep in paths:
            if touched.intersection(dependencies(dep)):
                stale.add(f"/workspace/src/{module.name.replace('_obj_', '/obj_', 1)}/{dep.stem}")
                obj = dep.with_suffix(".o")
                gch = module / (dep.stem + ".gch")
                for artifact in (obj, gch):
                    if artifact.exists():
                        artifact.unlink()
                        affected.add(str(artifact.relative_to(WORK / "objs")))
        for dep in paths:
            if any(item in stale for item in dependencies(dep)):
                obj = dep.with_suffix(".o")
                if obj.exists():
                    obj.unlink()
                    affected.add(str(obj.relative_to(WORK / "objs")))
    manifest = WORK / "rebuild-manifest.txt"
    previous = set(manifest.read_text().splitlines()) if manifest.exists() else set()
    manifest.write_text("".join(f"{path}\n" for path in sorted(previous | affected)))
    print(f"Invalidated {len(affected)} outputs for {len(changes)} changed files.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
