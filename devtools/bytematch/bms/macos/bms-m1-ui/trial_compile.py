#!/usr/bin/env python3
"""Compile every owned UI TU for Darwin arm64 and x86_64, with no VFS overlay."""

import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[5]
WORK = Path("/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-ui")
REFERENCE = Path("/Volumes/Storage/sco/se-anniversary-arm64")
QT = Path("/opt/homebrew/opt/qt@5")
FREETYPE = Path("/opt/homebrew/opt/freetype")
FONTCONFIG = Path("/opt/homebrew/opt/fontconfig")

# Anniversary compile_commands templates. BYTEMATCH_RETAIL is stripped.
TEMPLATES = {
    "vgui2": "vgui2/src/vgui.cpp",
    "vgui_surfacelib": "vgui2/vgui_surfacelib/FontManager.cpp",
    "vgui_controls": "vgui2/vgui_controls/Panel.cpp",
    "vguimatsurface": "vguimatsurface/MatSystemSurface.cpp",
    "gameui": "gameui/GameUI_Interface.cpp",
    "gameui2": "gameui/GameUI_Interface.cpp",
    "serverbrowser": "serverbrowser/ServerBrowserDialog.cpp",
    "inputsystem": "inputsystem/inputsystem.cpp",
    "stub_steam": "stub_steam/steam_api.cpp",
    "blackmesaui": "vgui2/src/vgui.cpp",
}

SKIP_NAMES = {
    "Surface.cpp", "System.cpp", "Win32Font.cpp", "Win32Font_x360.cpp",
    "inputsystem_win32.cpp", "memorybitmap.cpp", "LogoFile.cpp",
}


def owned_sources():
    sources = {
        "vgui2": sorted(
            str(p.relative_to(ROOT))
            for p in (ROOT / "vgui2/src").glob("*.cpp")
            if p.name not in SKIP_NAMES
        ),
        "vgui_surfacelib": [
            "vgui2/vgui_surfacelib/BitmapFont.cpp",
            "vgui2/vgui_surfacelib/FontAmalgam.cpp",
            "vgui2/vgui_surfacelib/FontManager.cpp",
            "vgui2/vgui_surfacelib/FontEffects.cpp",
            "vgui2/vgui_surfacelib/linuxfont.cpp",
        ],
        "vgui_controls": sorted(
            str(p.relative_to(ROOT))
            for p in (ROOT / "vgui2/vgui_controls").glob("*.cpp")
        ),
        "vguimatsurface": [
            "vguimatsurface/Clip2D.cpp",
            "vguimatsurface/Cursor.cpp",
            "vguimatsurface/FontTextureCache.cpp",
            "vguimatsurface/Input.cpp",
            "vguimatsurface/MatSystemSurface.cpp",
            "vguimatsurface/TextureDictionary.cpp",
        ],
        "gameui": sorted(
            str(p.relative_to(ROOT))
            for p in (ROOT / "gameui").rglob("*.cpp")
            if "xbox" not in p.name.lower()
            and p.name not in {"ChangeGameDialog.cpp", "LogoFile.cpp",
                               "OptionsSubHaptics.cpp"}
        ),
        "gameui2": sorted(
            str(p.relative_to(ROOT))
            for p in (ROOT / "gameui2").glob("*.cpp")
        ),
        "serverbrowser": sorted(
            str(p.relative_to(ROOT))
            for p in (ROOT / "serverbrowser").glob("*.cpp")
        ),
        "inputsystem": [
            "inputsystem/inputsystem.cpp",
            "inputsystem/joystick_sdl.cpp",
            "inputsystem/key_translation.cpp",
            "inputsystem/steamcontroller.cpp",
            "inputsystem/touch_sdl.cpp",
        ],
        "stub_steam": ["stub_steam/steam_api.cpp"],
        "blackmesaui": [
            "blackmesaui/BlackMesaUI.cpp",
            "blackmesaui/BlackMesaUIInstance.cpp",
            "blackmesaui/BlackMesaUIEngineClient.cpp",
            "blackmesaui/BlackMesaUIRenderer.cpp",
            "blackmesaui/BlackMesaQuickImageProvider.cpp",
            "blackmesaui/BlackMesaUINetworkAccessManager.cpp",
            "blackmesaui/BlackMesaEngineKeyCodes.cpp",
            "blackmesaui/cocoa_gl_context.mm",
        ],
    }
    for project, paths in sources.items():
        kept = []
        for source in paths:
            if (ROOT / source).is_file():
                kept.append(source)
        sources[project] = kept
    return sources


def rebase_flags(entry):
    flags = []
    directory = Path(entry["directory"])
    for arg in entry["arguments"][1:]:
        if (arg in {"-MMD", "-c", "-fdiagnostics-color=always", entry["file"],
                    "-DHL2_EPISODIC", "-DUSES_SAVERESTORE",
                    "-DDISABLE_STEAM=1", "-DBYTEMATCH_RETAIL=1"}
                or arg.startswith(("-o", "-DGIT_COMMIT_HASH="))):
            continue
        if arg.startswith("-I") and not Path(arg[2:]).is_absolute():
            rel = (directory / arg[2:]).resolve()
            try:
                rel = rel.relative_to(REFERENCE)
            except ValueError:
                arg = f"-I{ROOT / Path(arg[2:]).name}"
            else:
                if rel.parts and rel.parts[0] == directory.name:
                    continue
                arg = f"-I{ROOT / rel}"
        if arg not in flags:
            flags.append(arg)
    # Homebrew FreeType must precede common/freetype (Linux multiarch ftconfig).
    flags = [
        f"-I{FREETYPE / 'include/freetype2'}",
        f"-I{FONTCONFIG / 'include'}",
        *flags,
        f"-I{ROOT}",
        f"-I{ROOT / 'public'}",
        f"-I{ROOT / 'common'}",
        f"-I{ROOT / 'vgui2/src'}",
        f"-I{ROOT / 'vgui2'}",
    ]
    return flags


def qt_flags():
    frameworks = QT / "lib"
    includes = QT / "include"
    return [
        f"-I{includes}",
        f"-I{includes / 'QtCore'}",
        f"-I{includes / 'QtGui'}",
        f"-I{includes / 'QtQuick'}",
        f"-I{includes / 'QtQml'}",
        f"-I{includes / 'QtNetwork'}",
        f"-I{includes / 'QtSvg'}",
        f"-I{includes / 'QtPlatformHeaders'}",
        f"-F{frameworks}",
        "-DQT_NO_DEBUG",
        "-DQT_CORE_LIB",
        "-DQT_GUI_LIB",
        "-DQT_QUICK_LIB",
        "-DQT_QML_LIB",
        "-std=c++14",
        "-fPIC",
    ]


def extra_for(project):
    extra = [
        f"-I{ROOT / 'vgui2/include'}",
        f"-I{ROOT / 'vgui2/controls'}",
        f"-I{ROOT / 'common/GameUI'}",
        f"-I{ROOT / 'gameui'}",
        f"-I{ROOT / 'gameui2'}",
        f"-I{ROOT / 'blackmesaui'}",
        f"-I{ROOT / 'serverbrowser'}",
        f"-I{ROOT / 'inputsystem'}",
        f"-I{ROOT / 'public/tier0'}",
        f"-I{ROOT / 'public/tier1'}",
        "-DPROTECTED_THINGS_ENABLE",
    ]
    if project == "stub_steam":
        extra += ["-DSTEAM_API_EXPORTS", "-DVERSION_SAFE_STEAM_API_INTERFACES"]
        extra += ["-std=c++14"]
    if project == "blackmesaui":
        extra += qt_flags()
        extra += ["-DSTEAM_API_EXPORTS"]
        extra += [f"-I{WORK / 'moc'}"]
    if project in {"gameui", "gameui2", "serverbrowser", "inputsystem"}:
        extra += ["-DVERSION_SAFE_STEAM_API_INTERFACES"]
    if project == "gameui2":
        extra += ["-DGAMEUI_EXPORTS"]
    if project == "vguimatsurface":
        extra += ["-DVGUIMATSURFACE_DLL_EXPORT", "-DGAMEUI_EXPORTS"]
    return extra


def compile_one(job):
    arch, project, source, command = job
    log = job[-1]
    result = subprocess.run(command, cwd=WORK, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, errors="replace")
    Path(log).parent.mkdir(parents=True, exist_ok=True)
    Path(log).write_text(result.stdout)
    errors = [line for line in result.stdout.splitlines()
              if re.search(r": (?:fatal )?error: ", line)]
    return arch, project, source, result.returncode, errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run", help="Name for a new output directory under the lane build root")
    parser.add_argument("--match", default=".", help="Regex to select source paths")
    parser.add_argument("--jobs", type=int, default=3, choices=range(1, 4))
    parser.add_argument("--arch", action="append", choices=("arm64", "x86_64"))
    parser.add_argument("--project", action="append")
    args = parser.parse_args()
    if not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_-]*", args.run):
        parser.error("run must be a single directory name")
    output = WORK / args.run
    output.mkdir(parents=True)
    sources = owned_sources()
    if args.project:
        sources = {k: v for k, v in sources.items() if k in set(args.project)}
    architectures = tuple(dict.fromkeys(args.arch or ("arm64", "x86_64")))
    moc_dir = WORK / "moc"
    moc_dir.mkdir(parents=True, exist_ok=True)
    if "blackmesaui" in sources:
        moc = QT / "bin/moc"
        headers = [
            "blackmesaui/BlackMesaUIInstance.h",
            "blackmesaui/BlackMesaUIRenderer.h",
            "blackmesaui/BlackMesaUIEngineClient.h",
            "blackmesaui/BlackMesaUINetworkAccessManager.h",
        ]
        for header in headers:
            dest = moc_dir / f"moc_{Path(header).stem}.cpp"
            subprocess.check_call([str(moc), "-o", str(dest), str(ROOT / header)])
        sources["blackmesaui"] = sources["blackmesaui"] + [
            str(moc_dir / f"moc_{Path(h).stem}.cpp") for h in headers
        ]
    (output / "sources.json").write_text(json.dumps(sources, indent=2) + "\n")
    database = json.loads((REFERENCE / "build-arm64/compile_commands.json").read_text())
    clang = subprocess.check_output(["xcrun", "--find", "clang++"], text=True).strip()
    sdk = subprocess.check_output(["xcrun", "--sdk", "macosx", "--show-sdk-path"],
                                  text=True).strip()
    (output / "toolchain.txt").write_text(
        subprocess.check_output([clang, "--version"], text=True) + sdk + "\n"
    )
    by_file = {}
    for item in database:
        rel = item["file"].replace("../", "")
        by_file[rel] = item
    commands = []
    for project, paths in sources.items():
        template = TEMPLATES[project]
        entry = by_file.get(template)
        if not entry:
            raise SystemExit(f"no Anniversary compile command for {template}")
        flags = rebase_flags(entry) + extra_for(project)
        for source in paths:
            if not re.search(args.match, source):
                continue
            for arch in architectures:
                log_name = Path(source).name if Path(source).is_absolute() else source
                log = output / arch / project / f"{log_name}.log"
                command = [clang, "-isysroot", sdk, "-arch", arch, *flags,
                           "-ferror-limit=30", "-w", "-fno-color-diagnostics",
                           "-fsyntax-only",
                           source if Path(source).is_absolute() else str(ROOT / source)]
                commands.append((arch, project, source, command, str(log)))
    (output / "commands.json").write_text(
        json.dumps([[c[0], c[1], c[2], c[3]] for c in commands], indent=2) + "\n"
    )

    def run(job):
        arch, project, source, command, log = job
        result = subprocess.run(command, cwd=str(output), stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, text=True, errors="replace")
        Path(log).parent.mkdir(parents=True, exist_ok=True)
        Path(log).write_text(result.stdout)
        errors = [line for line in result.stdout.splitlines()
                  if re.search(r": (?:fatal )?error: ", line)]
        return arch, project, source, result.returncode, errors

    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        with (output / "results.jsonl").open("w") as results:
            counts = Counter()
            for arch, project, source, status, errors in pool.map(run, commands):
                print(json.dumps([arch, project, source, status, errors[:5]]),
                      file=results, flush=True)
                counts[arch, project, "failed" if status else "passed"] += 1
            for key, count in sorted(counts.items()):
                print(*key, count)


if __name__ == "__main__":
    main()
