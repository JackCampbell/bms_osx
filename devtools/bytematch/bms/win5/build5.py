#!/usr/bin/env python3
"""bms-win-r5 Windows builder: private prefix-win5 + win5-out, /MP2 max, real ftol3.obj, OVERLAYS.

Wraps devtools/bytematch/bms/win2/build2.py without modifying win/ or win2/.
All build outputs go to /Volumes/Expansion/mac-ports/blackmesa-work/windows/win5-out/Release/
via git-ignored Release/ symlinks in this worktree.

usage: build5.py [-j 2] [--files a.cpp,b.cpp] [--link] [--no-deps] [--deps-existing]
                 [--skip-existing] [--no-overlays] [--clean] MODULE...
"""
import argparse
import fcntl
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
WIN_DIR = os.path.abspath(os.path.join(HERE, "..", "win"))
WIN2_DIR = os.path.abspath(os.path.join(HERE, "..", "win2"))
sys.path.insert(0, WIN_DIR)
sys.path.insert(0, WIN2_DIR)

# Force win-r5 private Wine prefix BEFORE importing build/build2.
WIN5_PREFIX = "/Volumes/Expansion/mac-ports/blackmesa-work/windows/prefix-win5"
WIN5_OUT = "/Volumes/Expansion/mac-ports/blackmesa-work/windows/win5-out"
os.environ["BMS_WINEPREFIX"] = WIN5_PREFIX

import manifest as M
import build as B
import build2 as B2

REPO = M.REPO
B2.STANDIN2_DIR = "devtools/bytematch/bms/win5/Release"

# Verified per-owner request patches emitted by bms-win-r5.
# Applied for the duration of a build5.py run and cleanly reverted afterwards.
OVERLAYS = [
    "devtools/bytematch/bms/requests/win-r5-cb-ai-exact.patch",
    "devtools/bytematch/bms/requests/win-r5-cb-npc1-exact.patch",
    "devtools/bytematch/bms/requests/win-r5-cb-npc2-exact.patch",
    "devtools/bytematch/bms/requests/win-r5-cb-npc3-exact.patch",
    "devtools/bytematch/bms/requests/win-r5-cb-weapons2-exact.patch",
    "devtools/bytematch/bms/requests/win-r5-cb-weapons3-exact.patch",
    "devtools/bytematch/bms/requests/win-r5-cb-ai-wave2.patch",
    "devtools/bytematch/bms/requests/win-r5-cb-npc1-wave2.patch",
    "devtools/bytematch/bms/requests/win-r5-cb-npc2-wave2.patch",
    "devtools/bytematch/bms/requests/win-r5-cb-npc3-wave2.patch",
    "devtools/bytematch/bms/requests/win-r5-cb-weapons2-wave2.patch",
]


def ensure_release_symlink(proj_dir):
    slug = proj_dir.replace("/", "_")
    target = os.path.join(WIN5_OUT, "Release", slug)
    os.makedirs(target, exist_ok=True)
    link_path = os.path.join(REPO, proj_dir, "Release")
    if os.path.islink(link_path):
        if os.readlink(link_path) != target:
            os.unlink(link_path)
            os.symlink(target, link_path)
    elif os.path.isdir(link_path):
        shutil.rmtree(link_path)
        os.symlink(target, link_path)
    elif os.path.exists(link_path):
        os.unlink(link_path)
        os.symlink(target, link_path)
    else:
        os.symlink(target, link_path)


class Builder5(B2.Builder2):
    def outdir(self, m):
        ensure_release_symlink(m["project_dir"])
        return super().outdir(m)

    def build(self, name, dep=False):
        ensure_release_symlink("devtools/bytematch/bms/win5")
        return super().build(name, dep=dep)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("modules", nargs="+")
    ap.add_argument("-j", "--jobs", type=int, default=2)
    ap.add_argument("--files", help="comma-separated sources to compile; skips lib/link unless --link")
    ap.add_argument("--link", action="store_true")
    ap.add_argument("--no-link", action="store_true")
    ap.add_argument("--no-compile", action="store_true")
    ap.add_argument("--no-deps", action="store_true")
    ap.add_argument("--deps-existing", action="store_true")
    ap.add_argument("--skip-existing", action="store_true", help="skip compiling sources whose .obj already exists")
    ap.add_argument("--chunk", type=int, default=25, help="max files per cl invocation")
    ap.add_argument("--clean", action="store_true")
    ap.add_argument("--no-ftol3", action="store_true", help="skip linking ftol3.obj")
    ap.add_argument("--zi", action="store_true", help="use /Zi + mspdbsrv instead of /Z7")
    ap.add_argument("--force-unresolved", action="store_true", help="pass /FORCE:UNRESOLVED to link")
    ap.add_argument("--no-overlays", action="store_true", help="skip applying OVERLAYS (for local edits)")
    a = ap.parse_args()
    a.jobs = min(a.jobs, 2)  # Host load cap: at most /MP2

    assert os.path.realpath(B.PREFIX) == os.path.realpath(WIN5_PREFIX), (
        "Refusing to run outside prefix-win5: B.PREFIX=%s" % B.PREFIX
    )
    if os.path.realpath(B.JENKINS_LINK) != os.path.realpath(REPO):
        sys.exit("%s must link to %s (ln -sfn %s %s)" % (B.JENKINS_LINK, REPO, REPO, B.JENKINS_LINK))

    os.makedirs(os.path.join(WIN5_OUT, "Release"), exist_ok=True)
    os.makedirs(os.path.join(WIN5_OUT, "measure"), exist_ok=True)

    lock = open(os.path.join(WIN5_PREFIX, ".bms-win-build.lock"), "w")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError:
        print("waiting for another build5.py in prefix-win5 ...", flush=True)
        fcntl.flock(lock, fcntl.LOCK_EX)

    applied = []
    try:
        if not a.no_overlays:
            for p in OVERLAYS:
                git = ["git", "-C", REPO, "apply"]
                if subprocess.call(git + ["--check", p], stderr=subprocess.DEVNULL) == 0:
                    subprocess.check_call(git + [p])
                    applied.append(p)
                elif subprocess.call(git + ["--check", "-R", p], stderr=subprocess.DEVNULL) != 0:
                    sys.exit("overlay %s doesn't apply" % p)
        b = Builder5(a)
        for n in a.modules:
            b.build(n)
    finally:
        B.wineserver_kill()
        for p in reversed(applied):
            subprocess.check_call(["git", "-C", REPO, "apply", "-R", p])


if __name__ == "__main__":
    main()
