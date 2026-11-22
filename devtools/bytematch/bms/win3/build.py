#!/usr/bin/env python3
"""bms-win-r3 Windows client.dll builder: private prefix-win3, win3-out, and OVERLAYS support.

Wraps devtools/bytematch/bms/win2/build2.py without modifying win/ or win2/ (zero merge conflicts
with bms-win-r1 and bms-win-r2). Uses WINEPREFIX=/Volumes/Expansion/mac-ports/blackmesa-work/windows/prefix-win3
and writes bulky outputs to /Volumes/Expansion/mac-ports/blackmesa-work/windows/win3-out/.

usage: build.py [-j 2] [--files a.cpp,b.cpp] [--link] [--no-link] [--deps-existing] [--skip-existing] MODULE...
"""
import argparse, fcntl, os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
WIN_DIR = os.path.abspath(os.path.join(HERE, "..", "win"))
WIN2_DIR = os.path.abspath(os.path.join(HERE, "..", "win2"))
sys.path.insert(0, WIN_DIR)
sys.path.insert(0, WIN2_DIR)

# Force win-r3 private wine prefix BEFORE importing build / build2
os.environ["BMS_WINEPREFIX"] = os.environ.get(
    "BMS_WIN3_PREFIX",
    "/Volumes/Expansion/mac-ports/blackmesa-work/windows/prefix-win3",
)

WIN3_OUT = os.environ.get(
    "BMS_WIN3_OUT",
    "/Volumes/Expansion/mac-ports/blackmesa-work/windows/win3-out",
)

import manifest as M
import build as B
import build2 as B2

REPO = M.REPO

# Verified win-r3 request patches applied for the duration of a build.py run and reverted afterwards.
# (All 7/7 Wave-7 overlays landed upstream via 7/7 Linux intakes and retired cleanly; Wave-8 + Wave-9 overlays below.)
OVERLAYS = [
    "devtools/bytematch/bms/requests/win-r3-ccl-hud-wave8.patch",
    "devtools/bytematch/bms/requests/win-r3-ccl-world-a-r2-wave8.patch",
    "devtools/bytematch/bms/requests/win-r3-ccl-world-b-wave8.patch",
    "devtools/bytematch/bms/requests/win-r3-ccl-npc-weapons-wave8.patch",
    "devtools/bytematch/bms/requests/win-r3-client-r2-wave8.patch",
    "devtools/bytematch/bms/requests/win-r3-cb-weapons-r3-wave8.patch",
    "devtools/bytematch/bms/requests/win-r3-ccl-shared-wave8.patch",
    "devtools/bytematch/bms/requests/win-r3-server-r2-wave8.patch",
    "devtools/bytematch/bms/requests/win-r3-ccl-hud-wave9.patch",
    "devtools/bytematch/bms/requests/win-r3-ccl-world-a-r2-wave9.patch",
    "devtools/bytematch/bms/requests/win-r3-ccl-world-b-wave9.patch",
    "devtools/bytematch/bms/requests/win-r3-ccl-npc-weapons-wave9.patch",
    "devtools/bytematch/bms/requests/win-r3-client-r2-wave9.patch",
    "devtools/bytematch/bms/requests/win-r3-cb-weapons-r3-wave9.patch",
    "devtools/bytematch/bms/requests/win-r3-ccl-shared-wave9.patch",
    "devtools/bytematch/bms/requests/win-r3-server-r2-wave9.patch",
]


def ensure_release_link(proj_dir):
    """Ensure <REPO>/<proj_dir>/Release symlinks into WIN3_OUT/Release/<slug>."""
    rel_dir = os.path.join(REPO, proj_dir, "Release")
    slug = proj_dir.replace("/", "_")
    target = os.path.join(WIN3_OUT, "Release", slug)
    os.makedirs(target, exist_ok=True)
    if os.path.islink(rel_dir):
        if os.path.realpath(rel_dir) != os.path.realpath(target):
            os.unlink(rel_dir)
            os.symlink(target, rel_dir)
    elif not os.path.exists(rel_dir):
        os.symlink(target, rel_dir)


# Redirect _tmp_*.pdb onto fast internal SSD during link (10x faster than /Volumes/Expansion).
SSD_PDB_DIR = "/tmp/bms-win-r3-pdb"
_orig_run_in = B.run_in
def _win3_run_in(projdir, toolname, args, log):
    if toolname == "link":
        os.makedirs(SSD_PDB_DIR, exist_ok=True)
        new_args = []
        moved = None
        has_0205 = any("init_0205.obj" in a.lower() for a in args)
        for a in args:
            if has_0205 and "vgui_rootpanel_hl2.obj" in a.lower():
                continue
            if a.upper().startswith("/PDB:") and "_tmp_" in a:
                bn = os.path.basename(a[5:].replace("\\", "/"))
                ssd_p = os.path.join(SSD_PDB_DIR, bn)
                if os.path.exists(ssd_p):
                    os.unlink(ssd_p)
                new_args.append("/PDB:Z:" + ssd_p.replace("/", "\\"))
                moved = (ssd_p, os.path.normpath(os.path.join(REPO, projdir, a[5:].replace("\\", "/"))))
            else:
                new_args.append(a)
        rc, dt = _orig_run_in(projdir, toolname, new_args, log)
        if moved and os.path.exists(moved[0]):
            shutil.move(moved[0], moved[1])
        return rc, dt
    return _orig_run_in(projdir, toolname, args, log)
B.run_in = _win3_run_in


class Builder3(B2.Builder2):
    def build(self, name, dep=False):
        key = B2.resolve_module_name(name)
        m = M.module(key)
        ensure_release_link(m["project_dir"])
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
    ap.add_argument("--no-overlays", action="store_true", help="skip applying OVERLAYS")
    a = ap.parse_args()
    a.jobs = min(a.jobs, 2)  # Host load cap: at most /MP2
    if os.path.realpath(B.JENKINS_LINK) != os.path.realpath(REPO):
        sys.exit("%s must link to %s (ln -sfn %s %s)" % (B.JENKINS_LINK, REPO, REPO, B.JENKINS_LINK))
    ensure_release_link(os.path.dirname(B2.STANDIN2_DIR))
    lock = open(os.path.join(B.PREFIX, ".bms-win-build.lock"), "w")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError:
        print("waiting for another build.py in prefix-win3 ...", flush=True)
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
        b = Builder3(a)
        for n in a.modules:
            b.build(n)
    finally:
        B.wineserver_kill()
        for p in reversed(applied):
            subprocess.check_call(["git", "-C", REPO, "apply", "-R", p])


if __name__ == "__main__":
    main()
