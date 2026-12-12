#!/usr/bin/env python3
"""Build VPC projects for Black Mesa's Windows retail build (26713286) under native wine.

MSVC 2013 Update 5 + SDK 7.1A (HL2's toolchain, read-only), Valve's plain Release config as
manifest.py evaluates it, run from C:\\jenkins\\workspace\\bms_win32\\src (a link to this tree in
Black Mesa's private wine prefix) so /FC paths and PDB paths are retail's. Outputs go to
<project>/Release/ (git-ignored): objects, <name>.lib, or <name>.dll/.pdb/.lib/.map.

usage: build.py [-j 4] [--files a.cpp,b.cpp] [--no-link] [--clean] MODULE...

Static libraries a DLL names in $Lib are built first (same run) when they're in LIB_PROJECTS.
The tier0 and vstdlib import libraries come from our own links except for the older tier0
import library used by Win32 Speex.
"""
import argparse, fcntl, functools, hashlib, json, os, re, shutil, subprocess, sys, tempfile, time
from pathlib import Path

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import manifest as M

REPO = M.REPO
T = os.path.expanduser(os.environ.get("BMS_WIN_TOOLCHAIN", "~/.cache/source-bytematch/toolchain/win32"))
VS = os.path.join(T, "vs2013u5")
WINE_BIN = os.path.join(T, "wine-stable-11.0_1/Wine Stable.app/Contents/Resources/wine/bin")
PREFIX = os.environ.get("BMS_WINEPREFIX", "/Volumes/Expansion/mac-ports/blackmesa-work/windows/prefix")
JENKINS = "C:\\Jenkins\\workspace\\bms_win32\\src"
JENKINS_LINK = os.path.join(PREFIX, "drive_c/Jenkins/workspace/bms_win32/src")
PDB_DIRECTORIES = {
    "AdminServer": "Release", "video_services": "Release_video_services", "vaudio_speex": "Retail",
    "filesystem_stdio": "Release_Stdio", "vtex_dll": "Release_dll",
    "server": "Release_bms", "client": "Release_bms",
    **{"stdshader_" + version: "Release_" + version for version in ("dbg", "dx6", "dx7", "dx8", "dx9")},
}
MATHLIB_VARIANTS = {
    "mathlib_legacy": "BMS_WIN_LEGACY_TOOLS",
    "mathlib_fixed_function": "BMS_WIN_FIXED_FUNCTION",
    "mathlib_studio": "BMS_WIN_STUDIO_MATH",
}
OLDER_TOOLS = {"elementviewer", "glview", "height2normal", "height2ssbump", "mksheet",
               "motionmapper", "normal2ssbump", "pfm2tgas", "mysql_wrapper"}

BITMAP_TOOLS = {"height2normal", "height2ssbump", "materialsystem", "normal2ssbump", "mksheet", "pfm2tgas",
                "vtf2tga", "vtex_dll", "studiorender"}
SORTED_REFERENCES = BITMAP_TOOLS | OLDER_TOOLS | {
    "AdminServer", "bsppack", "bspzip", "commedit", "pet", "studiomdl", "vmt",
    "captioncompiler", "dmxconvert", "inputsystem", "soundsystem", "sourcevr", "unicode", "vbspinfo",
}

# Defines every Jenkins module has that the VPCs only set for $SOURCESDK: retail has no RAD
# Telemetry (no g_Telemetry export from tier0, no imports of it).
EXTRA_DEFINES = ["RAD_TELEMETRY_DISABLED"]
# Per project: Valve's tree had the Xbox 360 XDK's win32 headers (bitmap/ImageByteSwap.cpp); we don't.
PROJECT_DEFINES = {
    "bitmap": ["NO_X360_XDK"],
    "vbspinfo": ["BMS_WIN_VBSPINFO"],
    "bsppack": ["BMS_WIN_BSP_PACK"],
    "bspzip": ["BMS_WIN_BSP_PACK"],
}
# Per project: compiler flag replacements where retail VPCs differ from the leak.
PROJECT_CL_REPLACE = {}
# Per file: extra cl switches (measurement aids only).
FILE_CL = {}
# The Release-only links below omit the empty debug marker translation unit.
# Adding it changes the C++ object counts in both Rich and VC_FEATURE.
NO_DEBUG_MARKER = {
    "inputsystem", "materialsystem", "mdllib", "mysql_wrapper", "shadercompile_dll",
    "soundsystem", "sourcevr", "stdshader_dx9", "studiorender", "texturecompile_dll",
    "commedit", "pet", "vmt", "unicode", "vtex_dll", "vvis_dll",
}
# Windows-only fixes to other lanes' files, waiting in their request patches: applied for the
# duration of a build.py run and reverted afterwards.
OVERLAYS = []
COMPAT_INCLUDE = os.path.join(HERE, "compat-include")  # appended to INCLUDE (system headers we lack)
# Libraries the VPCs name that the retail build doesn't link (Telemetry is disabled).
SKIP_LIBS = {"thirdparty/telemetry/lib/telemetry32.link"}
CRYPTLIB = "lib/public/2013/release/cryptlib.lib"
# Valve prebuilt libraries that have a VPC project in this tree: built from source instead.
PREBUILT_PROJECTS = {"lib/common/havana_constraints.lib": "havana_constraints", "lib/common/hk_base.lib": "hk_base",
                     "lib/common/hk_math.lib": "hk_math", "lib/common/ivp_compactbuilder.lib": "ivp_compactbuilder",
                     "lib/common/ivp_physics.lib": "ivp_physics", "lib/public/nvtristrip.lib": "nvtristriplib",
                     "lib/common/mxtoolkitwin32.lib": "mxtoolkitwin32", "lib/public/dme_controls.lib": "dme_controls",
                     "lib/public/sfmobjects.lib": "sfmobjects", "lib/public/fgdlib.lib": "fgdlib",
                     "lib/public/toolutils.lib": "tools/toolutils/toolutils.vpc"}
# Import libraries of third-party DLLs, made from the retail DLL's export table.
DEPOT = os.path.abspath(os.path.expanduser(os.environ.get("BMS_GAME_DIR") or
                                           "/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362894/26713286"))
THIRDPARTY_IMPLIBS = {"steam_api": "bin/steam_api.dll", "lib/public/SDL2.lib": "bin/SDL2.dll",
                      "openvr_api.lib": "bin/openvr_api.dll"}


@functools.lru_cache(maxsize=None)
def crt_ftol3(directory):
    """Use the unmodified x86 CRT member, including its actual MASM build ID."""
    archive = os.path.join(VS, "VC", "lib", "libcmt.lib")
    ar = shutil.which("llvm-ar") or "/opt/homebrew/opt/llvm/bin/llvm-ar"
    members = subprocess.check_output([ar, "t", archive], text=True).splitlines()
    member, = [m for m in members if m.replace("\\", "/").split("/")[-1].lower() == "ftol3.obj"]
    data = subprocess.check_output([ar, "p", archive, member])
    if not data.startswith(b"\x4c\x01"):
        raise ValueError(f"Expected an i386 COFF object in {archive} ({member})")
    # Never reuse ftol3.obj from an earlier retail-derived build.
    path = Path(directory, "crt_ftol3.obj")
    (REPO / path).parent.mkdir(parents=True, exist_ok=True)
    (REPO / path).write_bytes(data)
    return str(path)


NOISE = (b"Wine cannot find the FreeType", b"use TrueType fonts please install", b"or equal to 2.0.5",
         b"http://www.freetype.org")


# The survey unpacked both vendor libraries from SDK 2013 MP bitmap.lib.
STANDIN_DIR = "devtools/bytematch/bms/win/Release"   # git-ignored (Release/)
BITMAP_OBJS = os.environ.get("BMS_BITMAP_OBJS", "/Volumes/Expansion/mac-ports/blackmesa-work/windows/bitmaplib")
STANDINS = {"lib/public/ATI_Compress_MT_VC10.lib": "ati", "lib/public/nvtc.lib": "nvtc"}


def winpath(rel):
    return JENKINS + ("\\" + rel.replace("/", "\\") if rel else "")


def pdb_altpath(module):
    output = module["output"]
    directory = PDB_DIRECTORIES.get(output, "Release")
    project = module["project_dir"]
    if output == "vaudio_vorbis":
        project = "engine/voice_codecs/vorbis"
    elif output == "AdminServer":
        project = "tracker/AdminServer"
    path = f"{project}/{directory}/{output}.pdb".replace("/", "\\")
    root = JENKINS
    if output in OLDER_TOOLS or output in {"stdshader_dx6", "stdshader_dx7", "stdshader_dx8"}:
        root = r"D:\blackmesa\src"
    elif output == "video_services":
        root = r"S:\blackmesa\src"
    elif output == "vaudio_speex":
        root = r"c:\buildslave\rel_hl2_win32\build\src"
    return "/PDBALTPATH:" + root + "\\" + path


def env():
    e = dict(os.environ)
    e.update(WINEPREFIX=PREFIX, WINEDEBUG="-all", MVK_CONFIG_LOG_LEVEL="0",
             WINEDLLOVERRIDES="msvcr120,msvcp120=n;msxml6=n,b;mscoree,mshtml=;winemenubuilder.exe=d")
    vs = "Z:" + VS.replace("/", "\\")
    # Link invokes the SDK resource compiler for /MANIFEST:EMBED.
    e["WINEPATH"] = vs + r"\sdk71a\Bin"
    e["INCLUDE"] = "%s\\VC\\include;%s\\sdk71a\\Include;%s" % (vs, vs, "Z:" + COMPAT_INCLUDE.replace("/", "\\"))
    e["LIB"] = "%s\\VC\\lib;%s\\sdk71a\\Lib" % (vs, vs)
    for k in ("CL", "_CL_", "LINK", "_LINK_"):
        e.pop(k, None)
    e["PATH"] = WINE_BIN + ":" + e.get("PATH", "")
    return e


def tool(name):
    return "Z:" + os.path.join(VS, {"cl": "VC/bin/cl.exe", "link": "VC/bin/link.exe", "lib": "VC/bin/lib.exe",
                                    "ml": "VC/bin/ml.exe", "rc": "sdk71a/Bin/RC.Exe",
                                    "mc": "sdk71a/Bin/MC.Exe"}[name]).replace("/", "\\")


def q(a):
    return '"%s"' % a if (" " in a or "\t" in a) and not a.startswith('"') else a


def jpeg_compiler(projdir, toolname, args, tool_env):
    """Use the VC10 SP1 x86 compiler only for the engine's JPEG archive."""
    if toolname != "cl" or projdir != "utils/jpeglib":
        return tool(toolname), args
    default = Path(T, "jpeg-vc10-sp1")
    root = os.environ.get("BMS_JPEG_VC10", str(default) if default.is_dir() else "")
    if not root:
        return tool(toolname), args

    vc = Path(root).expanduser().resolve()
    for name in ("bin/cl.exe", "bin/c1.dll", "bin/c2.dll", "include/stdio.h"):
        if not (vc / name).is_file():
            raise FileNotFoundError(vc / name)
    # /Zo, /Gw and /Zc:inline postdate VC10. Keep debug records in the
    # objects so the two compilers never share a compiler PDB.
    unsupported = {"/zo", "/gw", "/zc:inline", "/cgthreads1"}
    flags = [a for a in args if a.lower() not in unsupported and not a.lower().startswith("/fd")]
    flags = ["/Z7" if a.lower() == "/zi" else a for a in flags]
    path = "Z:" + str(vc).replace("/", "\\")
    tool_env["INCLUDE"] = path + r"\include;" + tool_env["INCLUDE"].split(";", 1)[1]
    tool_env["WINEDLLOVERRIDES"] += ";msvcr100,msvcp100=n"
    return path + r"\bin\cl.exe", flags


def run_in(projdir, toolname, args, log):
    """Run TOOL with ARGS (a response file) from C:\\jenkins\\...\\PROJDIR, output appended to LOG."""
    tool_env = env()
    executable, args = jpeg_compiler(projdir, toolname, args, tool_env)
    fd, rsp = tempfile.mkstemp(suffix=".rsp", prefix="winr1-", dir=os.path.join(REPO, projdir, "Release"))
    with os.fdopen(fd, "w") as f:
        f.write("\n".join(q(a) for a in args) + "\n")
    rel_rsp = os.path.relpath(rsp, REPO)
    bat = rsp[:-4] + ".bat"
    # mc, rc and ml don't read response files; their command lines are short
    argline = "@" + winpath(rel_rsp) if toolname in ("cl", "link", "lib") else " ".join(q(a) for a in args)
    with open(bat, "w") as f:
        f.write("@echo off\r\ncd /d %s\r\n\"%s\" %s\r\nexit /b %%ERRORLEVEL%%\r\n" % (
            winpath(projdir), executable, argline))
    t0 = time.time()
    with open(log, "ab") as lf:
        if executable != tool(toolname):
            lf.write(("\nJPEG compiler " + executable + "\n").encode())
        lf.write(("\n### %s %s\n" % (toolname, " ".join(args))).encode())
        # Only search the SDK after this tree's own public headers.
        if toolname == "cl" and projdir in ("sfmobjects", "utils/hlfaceposer"):
            sdk = os.environ.get("BMS_SDK2013_PUBLIC", "/Volumes/Storage/sco/source-sdk-2013/src/public")
            tool_env["INCLUDE"] += ";Z:" + sdk.replace("/", "\\")
        if toolname == "cl" and projdir == "vaudio_vorbis":
            xiph = os.environ.get("BMS_XIPH_INCLUDE",
                                  "/Volumes/Expansion/mac-ports/blackmesa-work/bms-r5-ui-modules/xiph/install/include")
            tool_env["INCLUDE"] += ";Z:" + xiph.replace("/", "\\")
        # mspdbsrv inherits the handle and outlives the tool, so reading a pipe to EOF would hang.
        with tempfile.TemporaryFile() as tf:
            rc = subprocess.call([os.path.join(WINE_BIN, "wine"), "cmd", "/c", winpath(os.path.relpath(bat, REPO))],
                                 env=tool_env, stdout=tf, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL)
            tf.seek(0)
            lf.write(b"".join(l for l in tf.read().splitlines(True) if not l.startswith(NOISE)))
    os.unlink(rsp)
    os.unlink(bat)
    return rc, time.time() - t0


def wineserver_kill():
    subprocess.call([os.path.join(WINE_BIN, "wineserver"), "-k"], env=env(),
                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def relto(projdir, rel):
    return os.path.relpath(os.path.join(REPO, rel), os.path.join(REPO, projdir)).replace("/", "\\")


def bitmap_library(directory, kind, prebuilt):
    # A new filename prevents incremental builds from picking up the old stub.
    filename = "sdk_s3tc.lib" if kind == "nvtc" else os.path.basename(prebuilt)
    out = os.path.join(directory, filename)
    dest = os.path.join(REPO, directory)
    if os.path.isfile(os.path.join(dest, filename)):
        return out
    os.makedirs(dest, exist_ok=True)
    prefix = {"ati": "VS2010\\", "nvtc": ".\\S3TC___Win32_Release\\"}[kind]
    objects = []
    for member in sorted(os.listdir(BITMAP_OBJS)):
        if member.startswith(prefix) and member.endswith(".obj"):
            name = kind + "_" + member.rsplit("\\", 1)[-1]
            shutil.copyfile(os.path.join(BITMAP_OBJS, member), os.path.join(dest, name))
            objects.append("Release\\" + name)
    if not objects:
        raise FileNotFoundError(f"No {kind} objects from SDK bitmap.lib in {BITMAP_OBJS}")
    log = os.path.join(dest, "_build.log")
    rc, _ = run_in(os.path.dirname(directory), "lib", ["/nologo", "/OUT:Release\\" + filename] + objects, log)
    if rc:
        raise RuntimeError(f"Cannot archive {filename}, see {log}")
    return out


def speex_module():
    # The HL2 buildslave built this DLL with $RETAIL, including COMDAT folding.
    project = "engine/voice_codecs/speex"
    module = M.Module("vaudio_speex", project + "/vaudio_speex.vpc", M.VPC.WIN32_RETAIL).manifest()
    # Speex only needs the legacy string helpers from tier1. The newer
    # archive pulls in CUtlBuffer's static conversion tables via strtools.
    # The SDK tier0 import library also predates the game's current exports.
    module["libs"] = [lib for lib in module["libs"]
                      if lib.get("project") != "tier1" and lib.get("implib") != "tier0"]
    module["defines"].append("BMS_WIN_SPEEX")
    return module


def speex_tier0(sdk):
    """Read the unmodified October 2014 MP import library from the local SDK."""
    archive = os.environ.get("BMS_SPEEX_TIER0_LIB")
    if archive:
        data = Path(archive).read_bytes()
    else:
        revision = "55ed12f8d1eb6887d348be03aee5573d44177ffb:mp/src/lib/public/tier0.lib"
        result = subprocess.run(["git", "-C", str(sdk), "cat-file", "blob", revision],
                                env={**os.environ, "GIT_NO_LAZY_FETCH": "1"}, capture_output=True)
        if result.returncode:
            raise FileNotFoundError(f"Set BMS_SPEEX_TIER0_LIB to the SDK archive at {revision}")
        data = result.stdout
    if hashlib.sha256(data).hexdigest() != "75099891cbffd5b5da13d32b0c4c3f094b3ab2785d3fecf1baf7d437996f8469":
        raise ValueError("Unexpected Speex tier0 import library")
    return data


def speex_runtime(module, compile_sources):
    """Keep the SDK runtime objects private to the Win32 Speex link."""
    project = module["project_dir"]
    out = Path(REPO, project, "Release")
    sdk = Path(os.environ.get("BMS_SDK2013_PUBLIC", "/Volumes/Storage/sco/source-sdk-2013/src/public")).parent
    (out / "tier0.lib").write_bytes(speex_tier0(sdk))
    module["file_libs"].insert(0, {"path": project + "/Release/tier0.lib"})
    for source in module["sources"]:
        if source["path"] in ("tier1/interface.cpp", "public/tier0/memoverride.cpp"):
            dest = out / Path(source["path"]).name
            if compile_sources:
                shutil.copyfile(sdk / source["path"], dest)
            source["path"] = str(dest.relative_to(REPO))

    if compile_sources:
        strings = M.Module("tier1", "tier1/tier1.vpc", M.VPC.WIN32_RETAIL).manifest()
        log = out / "_build.log"
        flags = ["/nologo", "/c", *strings["cl"], "/FoRelease\\"]
        flags += ["/D" + d for d in strings["defines"] + EXTRA_DEFINES]
        flags += ["/IZ:" + str(sdk / inc).replace("/", "\\") for inc in strings["includes"]]
        flags.append("Z:" + str(sdk / "tier1/strtools.cpp").replace("/", "\\"))
        rc, _ = run_in(project, "cl", flags, log)
        if rc:
            raise RuntimeError(f"Cannot compile SDK strtools.cpp, see {log}")
        rc, _ = run_in(project, "lib", ["/nologo", r"/OUT:Release\tier1.lib", r"Release\strtools.obj"], log)
        if rc:
            raise RuntimeError(f"Cannot archive SDK strtools.obj, see {log}")
    module["file_libs"].append({"path": project + "/Release/tier1.lib"})


def game_import_lib(dll, directory, *, sort_names=False):
    """Read x86 exports without loading the game's DLL or writing to its directory."""
    import pefile
    source = Path(DEPOT, dll)
    stem = source.stem
    out = Path(REPO, directory, stem + ".lib")
    relative = os.path.join(directory, out.name)
    # Retained survey builds can run from their cached import libraries alone.
    if out.is_file() and not os.environ.get("BMS_GAME_DIR"):
        return relative
    if not source.is_file():
        raise FileNotFoundError(f"Missing {source}. Set BMS_GAME_DIR to the Windows Black Mesa folder.")
    with pefile.PE(str(source), fast_load=True) as pe:
        if pe.FILE_HEADER.Machine != pefile.MACHINE_TYPE["IMAGE_FILE_MACHINE_I386"]:
            raise ValueError(f"Expected a 32-bit x86 DLL at {source}")
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
        exports = getattr(pe, "DIRECTORY_ENTRY_EXPORT", None)
        names = [e.name.decode("ascii") for e in exports.symbols if e.name] if exports else []
    if not names:
        raise ValueError(f"No named exports in {source}")
    if sort_names:
        names.sort()
    definition = out.with_suffix(".def")
    contents = f"LIBRARY {source.name}\nEXPORTS\n" + "".join(f"    {name}\n" for name in names)
    if out.is_file() and definition.is_file() and definition.read_text() == contents:
        return relative
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent) as scratch:
        stage = Path(scratch)
        (stage / definition.name).write_text(contents)
        prefix = f"Release\\{stage.name}\\"
        rc, _ = run_in(os.path.dirname(directory), "lib",
                       ["/nologo", "/MACHINE:X86", f"/DEF:{prefix}{definition.name}", f"/OUT:{prefix}{out.name}"],
                       str(out.parent / "_build.log"))
        if rc or not (stage / out.name).is_file():
            raise RuntimeError(f"Could not build {out.name} from {source} (rc={rc})")
        (stage / out.name).replace(out)
        (stage / definition.name).replace(definition)
    print(f"  import library {relative} ({len(names)} exports from {source.name})")
    return relative


class Builder:
    def __init__(self, a):
        self.a = a
        self.built = {}

    def crypto_libraries(self):
        return [CRYPTLIB]

    def standin(self, prebuilt):
        return bitmap_library(STANDIN_DIR, STANDINS[prebuilt], prebuilt)

    def sdk_bitmap(self, module):
        """MSBuild's librarian includes the two encoders in bitmap.lib."""
        if "_sdk_lib" not in module:
            project = module["project_dir"]
            out = self.outdir(module)
            log = os.path.join(REPO, out, "_build.log")
            inputs = [module["_lib"]] + [self.standin(lib["prebuilt"]) for lib in module["libs"]
                                         if lib.get("prebuilt") in STANDINS]
            args = ["/nologo", r"/OUT:Release\bitmap_sdk.lib"] + [relto(project, p) for p in inputs]
            rc, _ = run_in(project, "lib", args, log)
            if rc:
                raise RuntimeError(f"Cannot archive bitmap with the SDK encoders. See {log}")
            module["_sdk_lib"] = os.path.join(out, "bitmap_sdk.lib")
        return module["_sdk_lib"]

    def thirdparty_implib(self, key):
        return game_import_lib(THIRDPARTY_IMPLIBS[key], STANDIN_DIR, sort_names=True)

    def outdir(self, m):
        return os.path.join(m["project_dir"], "Release")

    def compile(self, name, m):
        proj, out = m["project_dir"], self.outdir(m)
        os.makedirs(os.path.join(REPO, out), exist_ok=True)
        log = os.path.join(REPO, out, "_build.log")
        want = set(self.a.files.split(",")) if self.a.files else None
        groups, order, failed = {}, [], []
        for s in m["sources"]:
            if s.get("missing"):
                print("  missing source %s" % s["path"])
                continue
            if want and os.path.basename(s["path"]) not in want and s["path"] not in want:
                continue
            if s["lang"] in ("c++", "c"):
                rep = PROJECT_CL_REPLACE.get(name, {})
                cl = [rep.get(x, x) for x in s.get("cl", m["cl"])] + FILE_CL.get(s["path"], [])
                if not self.a.zi:
                    cl = ["/Z7" if x == "/Zi" else x for x in cl]
                defs = s.get("defines", m["defines"]) + EXTRA_DEFINES + PROJECT_DEFINES.get(name, [])
                incs = s.get("includes", m["includes"])
                pch = s.get("pch")
                key = (tuple(cl), tuple(defs), tuple(incs), pch, s.get("pch_header"), s.get("pch_file"))
                if key not in groups:
                    groups[key] = []
                    order.append(key)
                groups[key].append(s["path"])
            elif s["lang"] == "asm":
                rc, dt = run_in(proj, "ml", ["/nologo", "/safeseh", "/c", "/Cp", "/Zi",
                                             "/Fo" + "Release\\" + os.path.splitext(os.path.basename(s["path"]))[0] + ".obj",
                                             relto(proj, s["path"])], log)
                print("  ml %s rc=%d %.0fs" % (s["path"], rc, dt))
                if rc:
                    failed.append(s["path"])
            elif s["lang"] == "mc":
                # ..\DevTools\bin\mc.exe -um $(InputFilename) -z $(InputName)Events
                base = os.path.splitext(os.path.basename(s["path"]))[0]
                rc, dt = run_in(proj, "mc", ["-um", relto(proj, s["path"]), "-z", base + "Events"], log)
                print("  mc %s rc=%d" % (s["path"], rc))
                if rc:
                    failed.append(s["path"])
            elif s["lang"] == "rc":
                rc, dt = run_in(proj, "rc", ["/nologo", "/d", "NDEBUG", "/l", "0x409",
                                             "/i", relto(proj, "devtools/bytematch/bms/win/rc-include"),
                                             "/fo", "Release\\" + os.path.splitext(os.path.basename(s["path"]))[0] + ".res",
                                             relto(proj, s["path"])], log)
                print("  rc %s rc=%d" % (s["path"], rc))
                if rc:
                    failed.append(s["path"])
        # precompiled-header creators first
        order.sort(key=lambda k: 0 if k[3] == "create" else 1)
        for key in order:
            cl, defs, incs, pch, pch_hdr, pch_file = key
            all_files = groups[key]
            chunk_sz = len(all_files) if pch == "create" else max(1, self.a.chunk)
            for i in range(0, len(all_files), chunk_sz):
                files = all_files[i:i + chunk_sz]
                args = ["/nologo", "/c"] + list(cl)
                if len(files) > 1 and self.a.jobs > 1:
                    args.append("/MP%d" % min(self.a.jobs, len(files)))
                    if "/Zi" in cl and "/FS" not in cl:
                        args.append("/FS")
                args += ["/D" + d for d in defs if d]
                args += ["/I" + (relto(proj, inc) or ".") for inc in incs]
                if pch:
                    hdr = pch_hdr or m.get("pch_header") or "stdafx.h"
                    pf = (pch_file or m.get("pch_file") or "$(IntDir)/%s.pch" % name).replace("$(IntDir)/", "Release\\").replace("$(IntDir)", "Release").replace("/", "\\")
                    args += ["/Yc" + hdr if pch == "create" else "/Yu" + hdr, "/Fp" + pf]
                    os.makedirs(os.path.dirname(os.path.normpath(os.path.join(REPO, proj, pf.replace("\\", "/")))), exist_ok=True)
                args += ["/FoRelease\\", "/errorReport:none"]
                if self.a.zi:
                    args.append("/FdRelease\\vc120.pdb")
                args += [relto(proj, f) for f in files]
                rc, dt = run_in(proj, "cl", args, log)
                tag = " [pch %s]" % pch if pch else ""
                prog = " (%d/%d)" % (min(i + len(files), len(all_files)), len(all_files)) if len(all_files) > chunk_sz else ""
                print("  cl %d file(s)%s%s rc=%d %.0fs" % (len(files), tag, prog, rc, dt), flush=True)
                if rc:
                    failed += files
        return failed

    def build(self, name, dep=False):
        if name in self.built:
            return self.built[name]
        if name == "vaudio_speex":
            m = speex_module()
        elif name in MATHLIB_VARIANTS:
            m = M.module("mathlib")
            m["project_dir"] = "mathlib/" + name[len("mathlib_"):]
            m["defines"].append(MATHLIB_VARIANTS[name])
            os.makedirs(os.path.join(REPO, m["project_dir"]), exist_ok=True)
        else:
            m = M.module(name)
        self.built[name] = m
        if m["output"] in NO_DEBUG_MARKER:
            m["sources"] = [s for s in m["sources"] if s["path"] != "common/debug_dll_check.cpp"]
        for i, l in enumerate(m["libs"]):
            if l.get("project") == "mathlib":
                if m["output"] in OLDER_TOOLS:
                    l["project"] = "mathlib_legacy"
                elif m["output"] == "studiorender":
                    l["project"] = "mathlib_studio"
            if l.get("prebuilt") in PREBUILT_PROJECTS:
                m["libs"][i] = {"project": PREBUILT_PROJECTS[l["prebuilt"]], "path": l["prebuilt"]}
            elif (l.get("prebuilt") or l.get("implib") or l.get("external")) in THIRDPARTY_IMPLIBS:
                m["libs"][i] = {"thirdparty": l.get("prebuilt") or l.get("implib") or l.get("external")}
        proj, out = m["project_dir"], self.outdir(m)
        if self.a.reuse_deps and dep:
            out_lib = os.path.join(out, m["output"] + ".lib")
            if os.path.exists(os.path.join(REPO, out_lib)):
                m["_lib" if m["type"] == "lib" else "_implib"] = out_lib
                return m
        deps = []
        if m["type"] != "lib" and not self.a.no_deps:
            for l in m["libs"]:
                if l.get("project"):
                    deps.append(self.build(l["project"], True))
                elif l.get("implib"):
                    deps.append(self.build(l["implib"], True))
        print("== %s (%s, %s, %d sources)" % (name, m["type"], proj, len(m["sources"])))
        if self.a.clean and os.path.isdir(os.path.join(REPO, out)):
            shutil.rmtree(os.path.join(REPO, out))
        os.makedirs(os.path.join(REPO, out), exist_ok=True)
        if name == "vaudio_speex":
            speex_runtime(m, not self.a.no_compile)
        failed = [] if (self.a.no_compile or (dep and self.a.deps_existing)) else self.compile(name, m)
        if failed:
            print("  FAILED: %s" % " ".join(failed))
        if self.a.files and not self.a.link:
            return m
        log = os.path.join(REPO, out, "_build.log")
        objs = []
        seen = set()
        for s in m["sources"]:
            if s["lang"] in ("c++", "c", "asm") and not s.get("missing"):
                o = os.path.splitext(os.path.basename(s["path"]))[0] + ".obj"
                if o.lower() in seen:
                    print("  warning: object name clash %s" % o)
                seen.add(o.lower())
                if os.path.exists(os.path.join(REPO, out, o)):
                    objs.append("Release\\" + o)
                else:
                    print("  missing object %s" % o)
        m["_objs"] = [os.path.join(out, o.split("\\", 1)[1]) for o in objs]
        if m["type"] == "lib":
            rc, dt = run_in(proj, "lib", ["/nologo", "/OUT:Release\\%s.lib" % m["output"]] + objs, log)
            print("  lib %s.lib rc=%d" % (m["output"], rc))
            m["_lib"] = os.path.join(out, m["output"] + ".lib")
            return m
        if self.a.no_link:
            return m
        libs = []
        for l, d in zip([l for l in m["libs"] if l.get("project") or l.get("implib")], deps):
            p = d.get("_lib") or d.get("_implib")
            if m["output"] in BITMAP_TOOLS and d["output"] == "bitmap":
                p = self.sdk_bitmap(d)
            if p:
                libs.append(relto(proj, p))
        # Retail MSBuild links lzma.lib (with _LZMA_PROB32) before tier1.lib (without _LZMA_PROB32).
        lz = [x for x in libs if os.path.basename(x.replace("\\", "/")).lower() == "lzma.lib"]
        if lz:
            libs = lz + [x for x in libs if x not in lz]
        # These projects resolve interface globals before the tier1 members.
        if m["output"] in {"splitskybox", "mdllib", "vtex_dll"}:
            archives = {lib.rsplit("\\", 1)[-1].lower(): lib for lib in libs}
            if "interfaces.lib" in archives and "tier1.lib" in archives:
                libs.remove(archives["interfaces.lib"])
                libs.insert(libs.index(archives["tier1.lib"]), archives["interfaces.lib"])
        # MSBuild appends the sorted project references after the explicit
        # linker inputs. Keep the original ordering for other project versions.
        project_refs = []
        if m["output"] in SORTED_REFERENCES:
            project_refs = sorted(libs, key=lambda path: path.rsplit("\\", 1)[-1].lower())
            libs = []
        prebuilt = [l["prebuilt"] for l in m["libs"] if l.get("prebuilt")]
        for d in deps:   # a static library's own $Lib prebuilts and $File .libs go to whoever links it
            if d["type"] == "lib":
                for lib in d["libs"]:
                    pb = lib.get("prebuilt")
                    if m["output"] in BITMAP_TOOLS and d["output"] == "bitmap" and pb in STANDINS:
                        continue
                    if pb and pb not in prebuilt:
                        prebuilt.append(pb)
                for f in d.get("file_libs", ()):
                    p = f["path"]
                    if os.path.exists(os.path.join(REPO, p)):
                        libs.append(relto(proj, p))
        for pb in prebuilt:
            if pb in SKIP_LIBS:
                continue
            if pb == CRYPTLIB:
                libs.extend(relto(proj, path) for path in self.crypto_libraries())
                continue
            libs.append(relto(proj, self.standin(pb) if pb in STANDINS else pb))
        libs += [relto(proj, self.thirdparty_implib(l["thirdparty"])) for l in m["libs"] if l.get("thirdparty")]
        for f in m["file_libs"]:
            p = f["path"]
            if not os.path.exists(os.path.join(REPO, p)) and p.lower().startswith("dx9sdk/lib/") and os.path.exists(os.path.join(REPO, "dx9sdk/lib/x86", os.path.basename(p))):
                p = "dx9sdk/lib/x86/" + os.path.basename(p)
            libs.append(relto(proj, p))
        res = ["Release\\" + os.path.splitext(os.path.basename(s["path"]))[0] + ".res"
               for s in m["sources"] if s["lang"] == "rc" and not s.get("missing")]
        res = [r for r in res if os.path.exists(os.path.join(REPO, proj, r.replace("\\", "/")))]
        ext = ".exe" if m["type"] == "exe" else ".dll"
        outname = m["output"] + ext
        args = ["/NOLOGO"] + m["link"] + ["/OUT:Release\\" + outname, "/PDB:Release\\%s.pdb" % m["output"],
                                          "/IMPLIB:Release\\%s.lib" % m["output"], "/MAP:Release\\%s.map" % m["output"],
                                          "/ERRORREPORT:NONE"]
        if m["output"] in PDB_DIRECTORIES or m["output"] in OLDER_TOOLS:
            args.append(pdb_altpath(m))
        if m["type"] == "dll":
            args.append("/DLL")
        if m.get("def_file"):
            args.append("/DEF:" + relto(proj, m["def_file"]))
        for obj in m["link_objects"]:
            if obj == "lib/public/ftol3.obj":
                if getattr(self.a, "no_ftol3", False):
                    continue
                obj = crt_ftol3(STANDIN_DIR)
            args.append(relto(proj, obj))
        syslibs = list(m["system_libs"])
        for d in deps:
            if d["type"] == "lib":
                for sl in d.get("system_libs", ()):
                    if sl not in syslibs:
                        syslibs.append(sl)
        if m["output"] == "dmxconvert":
            # The UUID functions in tier1 are the first users of the RPC library.
            rpc = next(lib for lib in syslibs if lib.lower() == "rpcrt4.lib")
            syslibs.remove(rpc)
            tier1 = next(i for i, lib in enumerate(project_refs) if lib.lower().endswith(r"\tier1.lib"))
            project_refs.insert(tier1 + 1, rpc)
        # MSBuild places MASM outputs before the C and C++ objects.
        assembly = {Path(s["path"]).stem.lower() for s in m["sources"] if s["lang"] == "asm"}
        objs.sort(key=lambda obj: Path(obj.replace("\\", "/")).stem.lower() not in assembly)
        if m["output"] == "inputsystem":
            # The Steam import library follows the Windows libraries here.
            args += objs + res + syslibs + libs + project_refs
        else:
            args += objs + res + libs + syslibs + project_refs
        rc, dt = run_in(proj, "link", args, log)
        wineserver_kill()  # link /DEBUG leaves mspdbsrv running
        print("  link %s rc=%d %.0fs" % (outname, rc, dt))
        m["_implib"] = os.path.join(out, m["output"] + ".lib")
        m["_bin"] = os.path.join(out, outname)
        return m


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("modules", nargs="+")
    ap.add_argument("-j", "--jobs", type=int, default=2)
    ap.add_argument("--files", help="comma-separated sources to compile (basename or tree path); skips lib/link")
    ap.add_argument("--link", action="store_true", help="with --files: still archive/link")
    ap.add_argument("--no-link", action="store_true")
    ap.add_argument("--no-compile", action="store_true", help="archive/link existing objects only")
    ap.add_argument("--no-deps", action="store_true", help="don't build $Lib projects first")
    ap.add_argument("--deps-existing", action="store_true", help="archive/link $Lib projects from their existing objects")
    ap.add_argument("--reuse-deps", action="store_true", help="reuse existing $Lib/.lib outputs without archiving/linking deps")
    ap.add_argument("--clean", action="store_true")
    ap.add_argument("--chunk", type=int, default=25, help="max files per cl invocation")
    ap.add_argument("--zi", action="store_true", help="use /Zi + mspdbsrv instead of /Z7 (15x slower under wine)")
    a = ap.parse_args()
    a.jobs = min(a.jobs, 2)
    if os.path.realpath(JENKINS_LINK) != os.path.realpath(REPO):
        sys.exit("%s must link to %s (ln -sfn %s %s)" % (JENKINS_LINK, REPO, REPO, JENKINS_LINK))
    # One build per prefix at a time: the wineserver -k after links (mspdbsrv) would kill another run's tools.
    lock = open(os.path.join(PREFIX, ".bms-win-build.lock"), "w")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError:
        print("waiting for another build.py in this prefix ...", flush=True)
        fcntl.flock(lock, fcntl.LOCK_EX)
    applied = []
    try:
        for p in OVERLAYS:
            git = ["git", "-C", REPO, "apply"]
            if subprocess.call(git + ["--check", p], stderr=subprocess.DEVNULL) == 0:
                subprocess.check_call(git + [p])
                applied.append(p)
            elif subprocess.call(git + ["--check", "-R", p], stderr=subprocess.DEVNULL) != 0:
                sys.exit("overlay %s doesn't apply (owner changed the file?)" % p)
        b = Builder(a)
        for n in a.modules:
            b.build(n)
    finally:
        wineserver_kill()
        for p in reversed(applied):
            subprocess.check_call(["git", "-C", REPO, "apply", "-R", p])


if __name__ == "__main__":
    main()
