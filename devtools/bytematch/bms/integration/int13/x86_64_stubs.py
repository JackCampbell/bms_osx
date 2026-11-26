#!/usr/bin/env python3
"""Make link-only x86_64 stand-ins for the Homebrew libraries.

    x86_64_stubs.py <out-dir>

Homebrew publishes no Intel bottles for these packages, so an Apple silicon
host has no x86_64 slices to link against.  For each library the Darwin build
links, this writes a text stub (.tbd) that targets x86_64 and lists the exports
of the arm64 library, beside links to the real headers.  The result proves that
the x86_64 objects compile and that every symbol they take from a dependency
exists in its interface.  The binaries cannot run: no Intel code exists behind
the stubs.  Pass <out-dir>/opt to waf as --bms-brew-opt.
"""
import subprocess
import sys
from pathlib import Path

BREW = Path('/opt/homebrew/opt')
LIBRARIES = {
    'sdl2': ('SDL2',), 'sdl2_mixer': ('SDL2_mixer',), 'freetype': ('freetype',),
    'fontconfig': ('fontconfig',), 'curl': ('curl',), 'libogg': ('ogg',),
    'libvorbis': ('vorbis', 'vorbisfile', 'vorbisenc'), 'libpng': ('png',),
    'openssl@3': ('ssl', 'crypto'),
}
QT = ('QtQuick', 'QtSvg', 'QtQml', 'QtNetwork', 'QtGui', 'QtCore')


def stub(library, destination):
    names = subprocess.check_output(['nm', '-gUj', '-arch', 'arm64', str(library)], text=True).split()
    install = subprocess.check_output(['otool', '-D', str(library)], text=True).split()[-1]
    symbols = ', '.join(f"'{name}'" for name in sorted(set(names)))
    destination.write_text('--- !tapi-tbd\ntbd-version: 4\ntargets: [ x86_64-macos ]\n'
                           f"install-name: '{install}'\nexports:\n  - targets: [ x86_64-macos ]\n"
                           f'    symbols: [ {symbols} ]\n...\n')
    print(f'{destination}: {len(set(names))} symbols from {library.resolve()}')


def link(path, target):
    if path.is_symlink():
        path.unlink()
    path.symlink_to(target)


out = Path(sys.argv[1]).resolve() / 'opt'
for formula, libraries in LIBRARIES.items():
    directory = out / formula / 'lib'
    directory.mkdir(parents=True, exist_ok=True)
    link(out / formula / 'include', BREW / formula / 'include')
    for name in libraries:
        stub(BREW / formula / 'lib' / f'lib{name}.dylib', directory / f'lib{name}.tbd')
qt = out / 'qt@5'
(qt / 'lib').mkdir(parents=True, exist_ok=True)
# moc and rcc run on the host; headers do not depend on the architecture.
link(qt / 'bin', BREW / 'qt@5/bin')
link(qt / 'include', BREW / 'qt@5/include')
for name in QT:
    framework = qt / 'lib' / f'{name}.framework'
    framework.mkdir(exist_ok=True)
    real = BREW / 'qt@5/lib' / f'{name}.framework'
    link(framework / 'Headers', real / 'Headers')
    stub(real / name, framework / f'{name}.tbd')
