#!/usr/bin/env python3
"""Combine an arm64 and an x86_64 game stage (stage.py --arch) into one universal game folder.

usage: stage_universal.py <arm64 game> <x86_64 game> <new universal game>

The result is an APFS clone of the arm64 stage in which every Mach-O file that both stages have, the vendored Qt and
dependencies included, holds both slices. A file only one stage has keeps its single slice: the Metal renderer
(shaderapimetal, libtometal) is arm64 only, and the two dependency sets differ a little (Homebrew's arm64 builds pull
in more optional libraries than the Intel prefix). The check at the end resolves every slice's @rpath and
@loader_path dependencies within that slice's architecture, so a file one slice needs but only the other has fails
the stage (gaps the thin stages already have, in Qt plugins the game never loads, are reported).
"""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from bundle import adhoc_sign, arches, is_macho, iter_macho

ARCHES = ('arm64', 'x86_64')
GAME_RPATHS = ('bin', 'bin/thirdparty/qt5/lib')


def thin(path, arch, scratch):
    """path itself when it has only arch, else that slice extracted into scratch."""
    if arches(path) == [arch]:
        return path
    out = scratch / f'{arch}-{path.name}'
    subprocess.run(['lipo', str(path), '-thin', arch, '-output', str(out)], check=True)
    return out


def merge(arm_game, intel_game, game, scratch):
    """Add intel_game's x86_64 slices to the clone of the arm64 stage at game. Returns (merged, intel-only) paths."""
    merged, intel_only = [], []
    for intel in sorted(iter_macho(intel_game)):
        rel = intel.relative_to(intel_game)
        target = game / rel
        if 'x86_64' not in arches(intel):
            raise ValueError(f'{intel}: no x86_64 slice')
        if not os.path.lexists(target):
            target.parent.mkdir(parents=True, exist_ok=True)
            subprocess.run(['lipo', str(intel), '-thin', 'x86_64', '-output', str(target)]
                           if len(arches(intel)) > 1 else ['cp', '-c', str(intel), str(target)], check=True)
            intel_only.append(rel)
            continue
        if target.is_symlink() or not is_macho(target):
            raise ValueError(f'{rel}: a Mach-O file in the x86_64 stage, something else in the arm64 stage')
        have = arches(target)
        if 'arm64' not in have:
            raise ValueError(f'{arm_game / rel}: no arm64 slice')
        if 'x86_64' in have:      # already universal in both stages (the Steamworks redistributable)
            continue
        out = target.with_name(target.name + '.universal')
        subprocess.run(['lipo', '-create', str(thin(target, 'arm64', scratch)),
                        str(thin(intel, 'x86_64', scratch)), '-output', str(out)], check=True)
        out.chmod(target.stat().st_mode & 0o7777)
        out.replace(target)
        merged.append(rel)
    return merged, intel_only


def dependencies(path, arch):
    text = subprocess.check_output(['otool', '-arch', arch, '-L', str(path)], text=True)
    names = [line.strip().split(' (', 1)[0] for line in text.splitlines()[1:]]
    own = subprocess.check_output(['otool', '-arch', arch, '-D', str(path)], text=True).splitlines()[1:]
    return [name for name in names if name and name not in own]


def unresolved(game):
    """(path, arch, dependency) for each dependency of a slice that the stage has no file for in that architecture."""
    files = {}
    for path in iter_macho(game):
        files.setdefault(path.name, []).append(path)
    missing = []
    for path in sorted(iter_macho(game)):
        for arch in arches(path):
            for dep in dependencies(path, arch):
                if not dep.startswith('@'):
                    continue
                if '.framework/' in dep:
                    framework = dep.split('/', 1)[1]
                    candidates = [game / root / framework for root in GAME_RPATHS]
                else:
                    candidates = files.get(Path(dep).name, [])
                if not any(c.is_file() and arch in arches(c.resolve()) for c in candidates):
                    missing.append((path.relative_to(game), arch, dep))
    return missing


def stage(arm_game, intel_game, dest):
    if dest.exists() or dest.is_symlink():
        raise ValueError(f'{dest} already exists')
    for game, arch in ((arm_game, 'arm64'), (intel_game, 'x86_64')):
        if arches(game / 'bms_osx') != [arch]:
            raise ValueError(f'{game}/bms_osx is not a thin {arch} stage')
    # Qt plugins the game never loads can name frameworks no stage vendors (Qt 3D, QtPdf, QtSql): each thin stage
    # already has those gaps. Only a gap the merge adds fails.
    known = set(unresolved(arm_game)) | set(unresolved(intel_game))
    with tempfile.TemporaryDirectory(prefix='.universal-', dir=dest.parent) as tmp:
        game = Path(tmp) / 'game'
        subprocess.run(['cp', '-c', '-R', str(arm_game), str(game)], check=True)
        scratch = Path(tmp) / 'slices'
        scratch.mkdir()
        merged, intel_only = merge(arm_game, intel_game, game, scratch)
        arm_only = sorted(p.relative_to(game) for p in iter_macho(game) if arches(p) == ['arm64'])
        missing = [m for m in unresolved(game) if m not in known]
        if missing:
            raise ValueError('Dependencies missing for a slice:\n' + '\n'.join(f'{r} ({a}): {d}' for r, a, d in missing))
        for rel in sorted(merged + intel_only, key=lambda p: len(p.parts), reverse=True):
            adhoc_sign(game / rel)
        game.rename(dest)
    print(f'{dest}: {len(merged)} universal Mach-O files; {len(known)} unresolved plugin dependencies, '
          'as in the thin stages')
    for label, paths in (('arm64 only', arm_only), ('x86_64 only', intel_only)):
        print(f'  {label}: {len(paths)}')
        for rel in paths:
            print(f'    {rel}')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('arm_game', type=Path)
    parser.add_argument('intel_game', type=Path)
    parser.add_argument('dest', type=Path)
    args = parser.parse_args()
    try:
        stage(args.arm_game.resolve(strict=True), args.intel_game.resolve(strict=True), args.dest.resolve())
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f'{error}\n')


if __name__ == '__main__':
    sys.dont_write_bytecode = True
    main()
