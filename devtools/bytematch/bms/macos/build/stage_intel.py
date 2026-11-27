#!/usr/bin/env python3
"""Clone a native arm64 game stage and install Intel or universal binaries."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from stage import stage_qt, verify_macho


def binaries(game):
    roots = (game / "bin", game / "bms/bin")
    modules = (path for root in roots for path in root.glob("*.dylib") if path.is_file())
    return {path.relative_to(game) for path in
            (game / "bms_osx", game / "srcds_osx", *modules)}


def stage(arm_game, intel_game, intel_qt, dest, universal):
    if dest.exists() or dest.is_symlink():
        raise ValueError(f"{dest} already exists")
    expected = binaries(arm_game)
    supplied = binaries(intel_game)
    if expected != supplied:
        raise ValueError(f"game modules differ: missing {sorted(expected - supplied)}, "
                         f"extra {sorted(supplied - expected)}")

    with tempfile.TemporaryDirectory(prefix=".stage-", dir=dest.parent) as tmp:
        game = Path(tmp) / "game"
        subprocess.run(["cp", "-c", "-R", arm_game, game], check=True)
        for relative in sorted(expected):
            target = game / relative
            intel = intel_game / relative
            verify_macho(intel, "x86_64")
            if target.is_symlink():
                target.unlink()
            if universal:
                arm = arm_game / relative
                verify_macho(arm, "arm64")
                if relative.name == "libsteam_api.dylib":
                    verify_macho(arm, "x86_64")
                    continue
                subprocess.run(["lipo", "-create", arm, intel, "-output", target], check=True)
                target.chmod(arm.stat().st_mode & 0o777)
                subprocess.run(["codesign", "--force", "--sign", "-", target], check=True,
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            else:
                shutil.copy2(intel, target)
        qt = game / "bin/thirdparty/qt5"
        if universal:
            qt = qt.with_name("qt5-x86_64")
        else:
            shutil.rmtree(qt)
        stage_qt(intel_qt, qt, "x86_64")
        shutil.copy2(Path(__file__).with_name("run.sh"), game / "run.sh")
        game.rename(dest)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("arm_stage", type=Path)
    parser.add_argument("intel_build", type=Path)
    parser.add_argument("intel_qt", type=Path)
    parser.add_argument("dest", type=Path)
    parser.add_argument("--universal", action="store_true")
    args = parser.parse_args()
    try:
        stage(args.arm_stage.resolve(strict=True), args.intel_build.resolve(strict=True) / "game",
              args.intel_qt.resolve(strict=True), args.dest.resolve(), args.universal)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
