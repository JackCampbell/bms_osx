"""Build the non-VPC BlackMesaUI project with the Qt 5.9.9 headers and Win32 ANGLE DLLs."""
import os
from pathlib import Path
import re
import shutil
import subprocess

import pefile

WORK = Path("/Volumes/Expansion/mac-ports/blackmesa-work")
QT = Path(os.environ.get("BMS_QT_HEADERS", WORK / "ui-r2/qt-5.9.9"))
MOC_DIR = Path(os.environ.get("BMS_QT_MOC_DIR", WORK / "bms-r5-ui-modules/objs/blackmesaui_obj_qt"))
RCC = os.environ.get("BMS_QT_RCC", "/opt/homebrew/opt/qt@5/bin/rcc")
LLVM = Path(os.environ.get("LLVM_BIN", "/opt/homebrew/opt/llvm/bin"))
# qmake links the project objects first, then the resource and moc objects.
# The first definition of a shared inline function can determine its placement.
SOURCES = ("BlackMesaUI", "BlackMesaUIRenderer", "BlackMesaUIInstance",
           "BlackMesaEngineKeyCodes", "BlackMesaUINetworkAccessManager",
           "BlackMesaUIEngineClient", "BlackMesaQuickImageProvider")
MOC_CLASSES = ("BlackMesaUIRenderer", "BlackMesaUIInstance",
               "BlackMesaUINetworkAccessManager", "BlackMesaUIEngineClient")
MODULES = ("Quick", "Svg", "Gui", "Qml", "Network", "Core")
LIBRARIES = ("libEGL", *("Qt5" + m for m in MODULES))


def includes():
    base = QT / "qtbase-opensource-src-5.9.9"
    decl = QT / "qtdeclarative-opensource-src-5.9.9/include"
    svg = QT / "qtsvg-opensource-src-5.9.9/include"
    return [QT / "ui-r2-include", base / "mkspecs/win32-msvc", base / "include",
            base / "include/QtCore", base / "include/QtGui", base / "include/QtNetwork",
            base / "include/QtGui/5.9.9/QtGui", base / "src/3rdparty/angle/include",
            decl, decl / "QtQml", decl / "QtQuick", svg, svg / "QtSvg"]


def import_defs(dll, egl_imports):
    # Qt5Gui exports more than pefile's default 8192 names. Include virtual
    # functions referenced directly by vtables as well as dllimport symbols.
    lines = ["LIBRARY " + dll.name, "EXPORTS"]
    with pefile.PE(str(dll), fast_load=True, max_symbol_exports=65536) as pe:
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
        for sym in pe.DIRECTORY_ENTRY_EXPORT.symbols:
            if not sym.name:
                continue
            name = sym.name.decode()
            if dll.stem == "libEGL":
                # ANGLE exports undecorated names. MSVC expects stdcall
                # suffixes on x86. The game imports these functions by ordinal.
                for imp in sorted(egl_imports):
                    if imp.startswith("_" + name + "@"):
                        lines.append(f"    {imp[1:]} @{sym.ordinal} NONAME")
            else:
                # LIB assigns hints by position in the full sorted export list.
                # Omitting unused names changes the hint even for a correct IAT.
                section = pe.get_section_by_rva(sym.address)
                kind = "" if section.IMAGE_SCN_MEM_EXECUTE else " DATA"
                lines.append("    " + name + kind)
    return "\n".join(lines) + "\n"


def sources():
    return ([name + ".cpp" for name in SOURCES] + [r"Release\qrc_BlackMesaUI.cpp"]
            + [f"Release\\moc_{name}.cpp" for name in MOC_CLASSES])


def generate(src):
    out = src / "Release"
    subprocess.run([RCC, "--format-version", "2", "-name", "BlackMesaUI",
                    src / "win32/blit.qrc", "-o", out / "qrc_BlackMesaUI.cpp"], check=True)
    for name in MOC_CLASSES:
        moc = out / f"moc_{name}.cpp"
        if os.environ.get("BMS_QT_MOC"):
            subprocess.run([os.environ["BMS_QT_MOC"], "-D_WIN32", "-f" + name + ".h",
                            src / (name + ".h"), "-o", moc], check=True)
        else:
            # These project-generated C++ sources contain the same Q_OBJECT
            # declarations on both platforms. Always recompile them with cl.
            shutil.copyfile(MOC_DIR / moc.name, moc)


def compile_flags(source):
    flags = ["/nologo", "/c", "/O2", "/MD", "/GS", "/GR", "/EHsc", "/Z7", "/Gy", "/Gw",
             "/Zc:inline", "/Zc:wchar_t", "/Zc:forScope", "/cgthreads1", "/DWIN32", "/D_WINDOWS",
             "/DNDEBUG", "/DQT_NO_DEBUG", "/DQT_OPENGL_DYNAMIC", "/DUNICODE", "/D_UNICODE",
             "/DNOMINMAX", "/I.", "/FoRelease\\"]
    # Keep inline COMDATs for the two network meta-objects. With /OPT:ICF
    # this keeps the folded empty methods out of the key-code functions.
    if source == r"Release\moc_BlackMesaUINetworkAccessManager.cpp":
        flags.remove("/Zc:inline")
    flags += [f"/DQT_{m.upper()}_LIB" for m in MODULES]
    flags += ["/IZ:" + str(p).replace("/", "\\") for p in includes()]
    return flags


def run(builder, tool, args):
    log = Path(builder.REPO, "blackmesaui/Release/_build.log")
    rc, _ = builder.run_in("blackmesaui", tool, args, str(log))
    if rc:
        raise RuntimeError(f"{tool} failed with {rc}. See {log}")


def import_library(builder, stem):
    out = Path(builder.REPO, "blackmesaui/Release")
    qtbin = Path(builder.DEPOT, "bin/thirdparty/qt-5.9.x-windows-x86-msvc2013-angle/bin")
    egl_imports = set()
    if stem == "libEGL":
        nm = subprocess.check_output([LLVM / "llvm-nm", "-u", out / "BlackMesaUIRenderer.obj"], text=True)
        egl_imports = set(re.findall(r" U (?:__imp_)?(_egl\w+@\d+)", nm))
    (out / (stem + ".def")).write_text(import_defs(qtbin / (stem + ".dll"), egl_imports))
    run(builder, "lib", ["/NOLOGO", "/MACHINE:X86", f"/DEF:Release\\{stem}.def", f"/OUT:Release\\{stem}.lib"])


def link(builder, *, reuse_libs=False):
    if not reuse_libs:
        for stem in LIBRARIES:
            import_library(builder, stem)
    objects = [Path(s.replace("\\", "/")).stem + ".obj" for s in sources()]
    libs = [f"Release\\{stem}.lib" for stem in LIBRARIES]
    # Let the CRT pull in kernel32 after its own imports.
    run(builder, "link", [
        "/NOLOGO", "/DLL", "/DEBUG", "/INCREMENTAL:NO", "/OPT:REF", "/OPT:ICF", "/CGTHREADS:1",
        "/MACHINE:X86", r"/OUT:Release\BlackMesaUI.dll", r"/PDB:Release\BlackMesaUI.pdb",
        "/PDBALTPATH:" + builder.winpath(
            "ui/project/BlackMesaUI-Build-MSVC2013-x86-Release/release/BlackMesaUI.pdb"),
        r"/MAP:Release\BlackMesaUI.map"] + ["Release\\" + o for o in objects] + libs)
    print(f"Linked BlackMesaUI.dll from {len(objects)} objects")


def build(builder):
    src = Path(builder.REPO, "blackmesaui")
    (src / "Release/_build.log").write_text("")
    generate(src)
    for source in sources():
        run(builder, "cl", compile_flags(source) + [source])
    link(builder)
