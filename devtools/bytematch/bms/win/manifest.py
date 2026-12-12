#!/usr/bin/env python3
"""Evaluate this tree's VPC scripts the way Crowbar's Jenkins built Black Mesa for Windows.

Valve VPC, Win32, VS2013, plain Release (no $RETAIL: /GS, /DYNAMICBASE:NO, /OPT:NOICF), and
records what MSBuild passed to cl, lib and link: defines, include directories, switches,
precompiled headers, per-file overrides, sources in vcxproj generator order (MSBuild's compile
and link order), libraries. Derived from the HL2 lane's
bytematch-win32-8:devtools/bytematch/toolchain/win32/make-manifest.py without its HL2 retail
overrides.

usage: manifest.py [--json OUT] MODULE...      (MODULE: projects.vgc name or path/to/x.vpc)
"""
import argparse, json, ntpath, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import vpc as VPC

REPO = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
CONDS = ("WIN32", "WINDOWS", "VS2013")

# Modules whose VPC isn't the one projects.vgc names.
VPC_FILES = {"vgui2": "vgui2/src/vgui_dll.vpc"}

# Library projects other projects name in $Lib.
LIB_PROJECTS = ["tier1", "tier2", "tier3", "mathlib", "bitmap", "vtf", "appframework", "dmxloader",
                "matsys_controls", "vgui_controls", "bzip2", "replay_common", "choreoobjects", "particles",
                "vpklib", "shaderlib", "vgui_surfacelib", "lzma", "jpeglib", "togl", "raytrace", "interfaces",
                "vmpi", "datamodel", "dmserializers", "movieobjects", "mdlobjects"]

# The leak's tier1 calls ConnectInterfaces & co., which moved to the interfaces library; the
# 2018 scripts add it only in source_posix_base.vpc ([!$IS_LIB_PROJECT]). Windows DLLs and EXEs
# need it the same way.
EXTRA_LIBS = [{"project": "interfaces", "path": "lib/public/interfaces.lib"}]

DROP_SWITCHES = {"/WX", "/errorReport:prompt", "/ERRORREPORT:PROMPT", "/MP", "/Gm", "/FR", "/Fr",
                 "/Wp64", "/NOLOGO", "/nologo"}

CL_SCALAR = ["optimization", "inlinefunctionexpansion", "enableintrinsicfunctions", "favorsizeorspeed",
             "omitframepointers", "enablefibersafeoptimizations", "wholeprogramoptimization",
             "enablestringpooling", "enableminimalrebuild", "smallertypecheck", "basicruntimechecks",
             "runtimelibrary", "structmemberalignment", "enablefunctionlevellinking",
             "enableenhancedinstructionset", "floatingpointmodel", "enablefloatingpointexceptions",
             "disablelanguageextensions", "defaultcharunsigned", "forceconformanceinforloopscope",
             "enableruntimetypeinfo", "openmpsupport", "callingconvention", "compileas",
             "usefullpaths", "omitdefaultlibrarynames", "debuginformationformat", "warninglevel",
             "treatwarningsaserrors", "treatwchar_tasbuiltintype"]

# MSBuild's ClCompile defaults for properties a VPC leaves empty.
CL_DEFAULTS = {"treatwchar_tasbuiltintype": "/Zc:wchar_t", "forceconformanceinforloopscope": "/Zc:forScope",
               "callingconvention": "/Gd", "floatingpointmodel": "/fp:precise", "runtimelibrary": "/MD"}


def switch(value):
    """'Maximize Speed (/O2)' -> '/O2'."""
    m = re.search(r"\((/[^)]+)\)\s*$", (value or "").strip())
    return m.group(1).strip() if m else None


def yes(v):
    return (v or "").strip().lower() in ("yes", "true")


def no(v):
    return (v or "").strip().lower() in ("no", "false")


def split_list(value, sep):
    if not value:
        return []
    parts = value.split(sep) if sep == ";" else value.split()
    return [p.strip() for p in parts if p.strip() and not p.strip().startswith("%(")]


def dedupe(seq):
    out = []
    for x in seq:
        if x not in out:
            out.append(x)
    return out


class Module:
    def __init__(self, name, vpc_rel, conditions=CONDS):
        self.name, self.vpc_rel = name, vpc_rel
        self.p = VPC.Project(REPO, os.path.join(REPO, vpc_rel), conditions).parse()
        self.projdir = os.path.dirname(os.path.join(REPO, vpc_rel))

    def tree_rel(self, win):
        p = win.replace("\\", "/")
        if "$(" in p:
            return None
        return os.path.relpath(os.path.normpath(os.path.join(self.projdir, p)), REPO).replace(os.sep, "/")

    def get(self, key, f=None):
        b, k = key.split(".", 1)
        return self.p.get(b, k, f)

    def cl_switches(self, f=None):
        sw = []
        for key in CL_SCALAR:
            v = self.get("compiler." + key, f)
            s = switch(v)
            if s:
                sw.append(s)
            elif key in CL_DEFAULTS and not v:
                sw.append(CL_DEFAULTS[key])
        sw.append("/GS-" if no(self.get("compiler.buffersecuritycheck", f)) else "/GS")
        eh = self.get("compiler.enablec++exceptions", f)
        if switch(eh):
            sw.append(switch(eh))
        elif not eh:
            sw.append("/EHsc")
        for w in split_list(self.get("compiler.disablespecificwarnings", f), ";"):
            sw.append("/wd" + w)
        for fi in split_list(self.get("compiler.forceincludes", f), ";"):
            sw.append("/FI" + fi)
        sw += (self.get("compiler.additionaloptions", f) or "").split()
        return dedupe([s for s in sw if s not in DROP_SWITCHES])

    def defines(self, f=None):
        d = split_list(self.get("compiler.preprocessordefinitions", f), ";")
        if "dll" in (self.get("general.configurationtype") or "").lower():
            d.append("_WINDLL")
        if (self.get("general.platformtoolset") or "v120_xp").endswith("_xp"):
            d.append("_USING_V110_SDK71_")
        cs = (self.get("general.characterset") or "").lower()
        if "multi-byte" in cs:
            d.append("_MBCS")
        elif "unicode" in cs:
            d += ["_UNICODE", "UNICODE"]
        return dedupe(d)

    def includes(self, f=None):
        out = []
        raw = self.get("compiler.additionalincludedirectories", f) or ""
        for i in re.split(r"[;,]", raw):
            i = i.strip()
            if not i or i.startswith("%("):
                continue
            r = self.tree_rel(i)
            if r is not None:
                out.append(r)
        return dedupe(out)

    def pch(self, f=None):
        mode = (self.get("compiler.create/useprecompiledheader", f) or "").lower()
        return "create" if "/yc" in mode else "use" if "/yu" in mode else None

    def ctype(self):
        t = (self.get("general.configurationtype") or "").lower()
        return "dll" if "dll" in t else "lib" if "static" in t else "exe" if ("exe" in t or "application" in t) else t

    def link_switches(self):
        sw = []
        for key in ("enableincrementallinking", "generatedebuginfo", "subsystem", "references",
                    "enablecomdatfolding", "targetmachine", "enablelargeaddresses", "fixedbaseaddress",
                    "setchecksum", "linktimecodegeneration", "terminalserver"):
            s = switch(self.get("linker." + key))
            if s:
                sw.append(s)
        sw = [s + ",5.01" if s.upper().startswith("/SUBSYSTEM:") and "," not in s else s for s in sw]
        if no(self.get("linker.generatemanifest")):
            sw.append("/MANIFEST:NO")
        r = self.get("linker.randomizedbaseaddress")
        sw.append("/DYNAMICBASE" if yes(r) else "/DYNAMICBASE:NO" if no(r) else "/DYNAMICBASE")
        sw.append("/NXCOMPAT")
        if no(self.get("linker.imagehassafeexceptionhandlers")):
            sw.append("/SAFESEH:NO")
        base = (self.get("linker.baseaddress") or "").strip()
        if base:
            sw.append("/BASE:" + base)
        entry = (self.get("linker.entrypoint") or "").strip()
        if entry:
            sw.append("/ENTRY:" + entry)
        for lib in split_list(self.get("linker.ignorespecificlibrary"), ";"):
            sw.append("/NODEFAULTLIB:" + lib)
        objs, extra = [], []
        for opt in (self.get("linker.additionaloptions") or "").split():
            if opt.lower().endswith(".obj"):
                objs.append(self.tree_rel(opt))
            elif opt not in DROP_SWITCHES:
                extra.append(opt)
        return dedupe(sw + extra), objs

    def generator_order(self):
        """vcxproj generator order: per folder, files sorted by file name, then subfolders by name."""
        root = {"files": [], "folders": {}}
        for f in self.p.files:
            node = root
            for part in [p for p in f["folder"].split("/") if p]:
                node = node["folders"].setdefault(part, {"files": [], "folders": {}})
            node["files"].append(f)

        def walk(node):
            out = sorted(node["files"], key=lambda f: ntpath.basename(f["path"].replace("/", "\\")).lower())
            for name in sorted(node["folders"], key=str.lower):
                out += walk(node["folders"][name])
            return out
        return walk(root)

    def sources(self):
        out = []
        for f in self.generator_order():
            ext = os.path.splitext(f["path"])[1].lower()
            lang = {".cpp": "c++", ".cxx": "c++", ".cc": "c++", ".c": "c", ".asm": "asm", ".rc": "rc",
                    ".man": "mc"}.get(ext)
            if lang is None or self.p.excluded(f):
                continue
            rel = self.p.rel(f["path"])
            ent = {"path": rel, "lang": lang}
            if not os.path.exists(os.path.join(REPO, rel)):
                hit = VPC.case_lookup(os.path.join(REPO, rel))
                if hit:
                    ent["path"], ent["valve_path"] = os.path.relpath(hit, REPO), rel
                else:
                    ent["missing"] = True
            if lang in ("c++", "c"):
                if self.cl_switches(f) != self.cl_switches():
                    ent["cl"] = self.cl_switches(f)
                if self.defines(f) != self.defines():
                    ent["defines"] = self.defines(f)
                if self.includes(f) != self.includes():
                    ent["includes"] = self.includes(f)
                pch = self.pch(f)
                if pch:
                    ent["pch"] = pch
                    hdr = self.get("compiler.create/usepchthroughfile", f)
                    if hdr and hdr != self.get("compiler.create/usepchthroughfile"):
                        ent["pch_header"] = hdr
                    pf = self.get("compiler.precompiledheaderfile", f)
                    if pf and pf != self.get("compiler.precompiledheaderfile"):
                        ent["pch_file"] = pf
            elif f["settings"].get(("custombuildstep", "commandline")) or f["settings"].get("custombuildstep.commandline"):
                ent["custom"] = f["settings"].get("custombuildstep.commandline") or f["settings"][("custombuildstep", "commandline")]
            out.append(ent)
        return out

    def file_libs(self):
        out = []
        for f in self.generator_order():
            if f["path"].lower().endswith(".lib") and not self.p.excluded(f):
                rel = self.p.rel(f["path"])
                out.append({"path": rel} if os.path.exists(os.path.join(REPO, rel)) else {"path": rel, "missing": True})
        return out

    def libs(self):
        out = []
        for l in self.p.libs:
            if l.get("name"):
                out.append({"external": l["name"]})
                continue
            rel = self.p.rel(l["path"])
            stem = os.path.splitext(os.path.basename(rel))[0]
            hit = next((p for p in LIB_PROJECTS if p.lower() == stem.lower()), None)
            if rel.startswith("lib/") and hit:
                out.append({"project": hit, "path": rel})
            elif rel.startswith("lib/public/") and stem.lower() in ("tier0", "vstdlib", "steam_api"):
                out.append({"implib": stem.lower(), "path": rel})
            else:
                out.append({"prebuilt": rel})
        if self.ctype() != "lib" and any(l.get("project") == "tier1" for l in out):
            out += [l for l in EXTRA_LIBS if l not in out]
        if self.name.lower() == "elementviewer" and not any(l.get("project") == "bitmap" for l in out):
            out.append({"project": "bitmap", "path": "lib/public/bitmap.lib"})
        return out

    def manifest(self):
        lsw, lobjs = self.link_switches()
        m = {
            "vpc": self.vpc_rel,
            "type": self.ctype(),
            "output": self.p.macros.get("OUTBINNAME") or self.p.macros.get("OUTLIBNAME") or self.name,
            "project_dir": os.path.relpath(self.projdir, REPO).replace(os.sep, "/"),
            "defines": self.defines(),
            "includes": self.includes(),
            "cl": self.cl_switches(),
            "pch_header": self.get("compiler.create/usepchthroughfile") or None,
            "pch_file": self.get("compiler.precompiledheaderfile") or None,
            "sources": self.sources(),
            "libs": self.libs(),
            "file_libs": self.file_libs(),
        }
        if m["type"] != "lib":
            m["link"], m["link_objects"], m["system_libs"] = lsw, lobjs, []
            for lib in split_list(self.get("linker.additionaldependencies"), " "):
                if "\\" not in lib and "/" not in lib:
                    m["system_libs"].append(lib)
                else:
                    m["file_libs"].append({"path": self.tree_rel(lib)})
            m["def_file"] = self.tree_rel(self.get("linker.moduledefinitionfile") or "") if self.get("linker.moduledefinitionfile") else None
        else:
            m["system_libs"] = [lib for lib in split_list(self.get("librarian.additionaldependencies"), " ")
                                if "\\" not in lib and "/" not in lib]
        return m


def vgc_projects():
    with open(os.path.join(REPO, "vpc_scripts", "projects.vgc"), encoding="utf-8-sig", errors="replace") as f:
        text = f.read()
    return dict((m.group(1).lower(), m.group(2).replace("\\", "/"))
                for m in re.finditer(r'\$Project\s+"([^"]+)"\s*\{\s*"([^"]+)"', text))


def module(name):
    if name.endswith(".vpc"):
        return Module(os.path.splitext(os.path.basename(name))[0], name).manifest()
    vpc_rel = VPC_FILES.get(name) or vgc_projects().get(name.lower())
    if not vpc_rel:
        raise SystemExit("no VPC for %s" % name)
    return Module(name, vpc_rel).manifest()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("modules", nargs="+")
    ap.add_argument("--json")
    a = ap.parse_args()
    out = dict((n, module(n)) for n in a.modules)
    if a.json:
        with open(a.json, "w") as f:
            json.dump(out, f, indent=1)
            f.write("\n")
    else:
        json.dump(out, sys.stdout, indent=1)
        print()


if __name__ == "__main__":
    main()
