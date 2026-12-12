#!/usr/bin/env python3
"""bms-int-9 Windows builder: one wrapper for every Windows lane's builder, private prefix + out dir.

Wraps the lanes' own builders without changing their behaviour:
  default      win2/build2.py's Builder2 (what bms-win-r2, win-r3 and win-r5 used: engine, server, client,
               GameUI, vgui2, ..., launchers, tools)
  --r1         win/build.py's Builder (what bms-win-r1 and bms-win-r4 used: tier0, vstdlib, shaderapidx9,
               materialsystem, studiorender, datacache, vphysics, inputsystem, filesystem_stdio,
               stdshader_dx9 and the 35 SDK tool PEs)
Differences from the lane copies: prefix and output directory come from the environment so several
isolated streams (one git worktree + one wine prefix + one out dir each) can run side by side:
  BMS_INT9_PREFIX  wine prefix (default windows/prefix-int9; its Jenkins/.../src link must point at this tree)
  BMS_INT9_OUT     output dir (default windows/int9-out); bulky <project>/Release dirs are symlinks into
                   $BMS_INT9_OUT/Release/<slug>, as win-r3/win-r5 did
  BMS_INT9_PDB     scratch dir for link-time temporary PDBs (internal disk; win-r3's trick, ~10x faster links)
OVERLAYS = [] (all Windows request patches landed upstream).

usage: build9.py [--r1] [-j 2] [--files a.cpp,b.cpp] [--link] [--no-link] [--no-deps] [--deps-existing]
                 [--skip-existing] [--clean] MODULE...
"""
import argparse, fcntl, os, re, shutil, subprocess, sys
from pathlib import Path

HERE = os.path.dirname(os.path.abspath(__file__))
WIN_DIR = os.path.abspath(os.path.join(HERE, "..", "win"))
WIN2_DIR = os.path.abspath(os.path.join(HERE, "..", "win2"))
sys.path.insert(0, WIN_DIR)
sys.path.insert(0, WIN2_DIR)

PREFIX = os.environ.get("BMS_INT9_PREFIX", "/Volumes/Expansion/mac-ports/blackmesa-work/windows/prefix-int9")
OUT = os.environ.get("BMS_INT9_OUT", "/Volumes/Expansion/mac-ports/blackmesa-work/windows/int9-out")
PDB_DIR = os.environ.get("BMS_INT9_PDB", os.path.join(os.environ.get("TMPDIR", "/tmp"), "bms-int9-pdb"))
os.environ["BMS_WINEPREFIX"] = PREFIX

import manifest as M
import build as B
import build2 as B2

REPO = M.REPO
B.STANDIN_DIR = B2.STANDIN2_DIR = "devtools/bytematch/bms/win9/Release"
OVERLAYS = []


def ensure_release_link(proj_dir):
    """<REPO>/<proj_dir>/Release -> $OUT/Release/<slug> (an existing real dir is replaced)."""
    rel_dir = os.path.join(REPO, proj_dir, "Release")
    target = os.path.join(OUT, "Release", proj_dir.replace("/", "_"))
    os.makedirs(target, exist_ok=True)
    if os.path.islink(rel_dir):
        if os.path.realpath(rel_dir) != os.path.realpath(target):
            os.unlink(rel_dir)
            os.symlink(target, rel_dir)
    elif os.path.isdir(rel_dir):
        shutil.rmtree(rel_dir)
        os.symlink(target, rel_dir)
    elif not os.path.exists(rel_dir):
        os.symlink(target, rel_dir)


def tool_launcher_flags(projdir, args, log):
    output = next((a.rsplit("\\", 1)[-1].lower() for a in args if a.upper().startswith("/OUT:")), "")
    if not output.endswith(".exe"):
        return []
    stem = output[:-4]
    if stem in B.OLDER_TOOLS:
        return ["/MANIFEST:EMBED", "/LARGEADDRESSAWARE:NO"]

    # The SDK's manifest tool rewrites namespace declarations. Compile the
    # manifest as an explicit resource to preserve the retail serialization.
    manifest = Path(HERE, "tool_launchers.manifest").read_text(encoding="utf-8")
    if stem in {"hammer", "bms"}:
        common_controls = (
            '<dependency><dependentAssembly><assemblyIdentity type="win32" '
            'name="Microsoft.Windows.Common-Controls" version="6.0.0.0" processorArchitecture="*" '
            'publicKeyToken="6595b64144ccf1df" language="*"/></dependentAssembly></dependency>')
        manifest = manifest.replace("<trustInfo", common_controls + "<trustInfo")
    declaration, assembly = manifest.split("\n", 1)
    assembly = re.sub(r">\s+<", "><", assembly.strip())
    assembly = re.sub(r"<([\w:]+)([^<>]*?)/>", r"<\1\2></\1>", assembly)

    release = Path(REPO, projdir, "Release")
    (release / "tool_launcher.manifest").write_bytes(
        (declaration + "\r\n" + assembly).encode("utf-8-sig"))
    (release / "tool_launcher.rc").write_text(
        'LANGUAGE 0x09, 0x01\n1 24 "Release\\\\tool_launcher.manifest"\n', encoding="ascii")
    resource = r"Release\tool_launcher.res"
    rc, _ = _orig_run_in(projdir, "rc", ["/fo" + resource, r"Release\tool_launcher.rc"], log)
    if rc:
        raise RuntimeError(f"Resource compilation for {projdir} failed with code {rc}. See {log}")

    flags = ["/MANIFEST:NO", resource]
    flags.append("/LARGEADDRESSAWARE")
    if stem in {"vvis", "vrad", "hammer", "vbsp", "mdl2legacy", "fixenvmapmasks"}:
        flags.append("/STACK:8388608,8388608")
    if stem in {"bms", "shadercompile"}:
        flags.append("/FIXED:NO")
    return flags


# win-r3's link tweak: temporary PDBs on the internal disk; drop vgui_rootpanel_hl2.obj when init_0205.obj is linked.
_orig_run_in = B.run_in
def _run_in(projdir, toolname, args, log):
    if toolname == "link":
        os.makedirs(PDB_DIR, exist_ok=True)
        new_args, moved = [], None
        has_0205 = any("init_0205.obj" in a.lower() for a in args)
        for a in args:
            if has_0205 and "vgui_rootpanel_hl2.obj" in a.lower():
                continue
            if a.upper().startswith("/PDB:") and "_tmp_" in a:
                bn = os.path.basename(a[5:].replace("\\", "/"))
                ssd_p = os.path.join(PDB_DIR, bn)
                if os.path.exists(ssd_p):
                    os.unlink(ssd_p)
                new_args.append("/PDB:Z:" + ssd_p.replace("/", "\\"))
                moved = (ssd_p, os.path.normpath(os.path.join(REPO, projdir, a[5:].replace("\\", "/"))))
            else:
                new_args.append(a)
        new_args.extend(tool_launcher_flags(projdir, new_args, log))
        rc, dt = _orig_run_in(projdir, toolname, new_args, log)
        if moved and os.path.exists(moved[0]):
            shutil.move(moved[0], moved[1])
        return rc, dt
    return _orig_run_in(projdir, toolname, args, log)
B.run_in = _run_in


class Mixin:
    def compile(self, name, m):
        failed = super().compile(name, m)
        # A compile-only probe reports its missing headers and tries the next project.
        if failed and not (self.a.files and not self.a.link):
            raise RuntimeError(f"Compilation failed for {name}. Refusing to link stale objects: {failed}")
        return failed

    def outdir(self, m):
        ensure_release_link(m["project_dir"])
        return B.Builder.outdir(self, m)


class Builder9(Mixin, B2.Builder2):
    def build(self, name, dep=False):
        ensure_release_link("devtools/bytematch/bms/win9")
        return super().build(name, dep=dep)


class Builder9R1(Mixin, B.Builder):
    def crypto_libraries(self):
        # Use the same cached Crypto++ library and channel ABI adapter as
        # Builder2. Older tool builds forced the link with unresolved calls.
        return [B2.ensure_standin2("tp_cryptlib", B.CRYPTLIB),
                B2.ensure_standin2("cryptopp_compat", "cryptopp_compat.lib")]

    def build(self, name, dep=False):
        ensure_release_link("devtools/bytematch/bms/win9")
        module = super().build(name, dep=dep)
        if module["project_dir"] == "utils/vmpi":
            # VMPI still includes its 1.1.3 headers, but the four tool DLLs
            # resolve deflate and inflate from the SDK's 1.2.5 archive.
            for entry in module["file_libs"]:
                if entry["path"].lower() == "utils/vmpi/zlib.lib":
                    entry["path"] = B2.ensure_standin2("libz", "lib/public/libz.lib")
        return module


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("modules", nargs="+")
    ap.add_argument("--r1", action="store_true", help="use win/build.py's Builder (win-r1/win-r4 module set)")
    ap.add_argument("-j", "--jobs", type=int, default=2)
    ap.add_argument("--files", help="comma-separated sources to compile; skips lib/link unless --link")
    ap.add_argument("--link", action="store_true")
    ap.add_argument("--no-link", action="store_true")
    ap.add_argument("--no-compile", action="store_true")
    ap.add_argument("--no-deps", action="store_true")
    ap.add_argument("--deps-existing", action="store_true")
    ap.add_argument("--reuse-deps", action="store_true")
    ap.add_argument("--skip-existing", action="store_true", help="skip compiling sources whose .obj already exists")
    ap.add_argument("--chunk", type=int, default=25, help="max files per cl invocation")
    ap.add_argument("--clean", action="store_true")
    ap.add_argument("--no-ftol3", action="store_true", help="skip linking ftol3.obj")
    ap.add_argument("--zi", action="store_true", help="use /Zi + mspdbsrv instead of /Z7")
    ap.add_argument("--force-unresolved", action="store_true", help="pass /FORCE:UNRESOLVED to link")
    a = ap.parse_args()
    a.jobs = min(a.jobs, 2)  # /MP2 at most
    assert os.path.realpath(B.PREFIX) == os.path.realpath(PREFIX), "prefix mismatch: %s" % B.PREFIX
    if os.path.realpath(B.JENKINS_LINK) != os.path.realpath(REPO):
        sys.exit("%s must link to %s (ln -sfn %s %s)" % (B.JENKINS_LINK, REPO, REPO, B.JENKINS_LINK))
    os.makedirs(os.path.join(OUT, "Release"), exist_ok=True)
    os.makedirs(os.path.join(OUT, "measure"), exist_ok=True)
    lock = open(os.path.join(PREFIX, ".bms-win-build.lock"), "w")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError:
        print("waiting for another build9.py in this prefix ...", flush=True)
        fcntl.flock(lock, fcntl.LOCK_EX)
    try:
        b = (Builder9R1 if a.r1 else Builder9)(a)
        for n in a.modules:
            if n.lower() == "blackmesaui":
                import blackmesaui
                ensure_release_link("blackmesaui")
                blackmesaui.build(B, a.jobs)
            else:
                b.build(n)
    finally:
        B.wineserver_kill()


if __name__ == "__main__":
    main()
