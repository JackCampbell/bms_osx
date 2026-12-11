#!/usr/bin/env python3
"""Generate GameUI2's Linux makefile with the existing GameUI VPC settings."""

from pathlib import Path
import sys

PROJECT = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(PROJECT.parent / 'devtools/bytematch/bms/ui'))
import gameui2_mak

# The allocator functions precede GameConsole in .text, and vgui_controls
# supplies the first project initializer in .init_array.
gameui2_mak.FILES[:0] = [
    '../public/tier0/memoverride.cpp',
    '../public/vgui_controls/vgui_controls.cpp',
]
gameui2_mak.main()
makefile = PROJECT / 'GameUI2_linux32.mak'
lines = makefile.read_text().splitlines(keepends=True)
makefile.write_text(''.join(
    line.rstrip() + ' ../gameui\n' if line.startswith('INCLUDEDIRS ') and '../gameui' not in line else line
    for line in lines
))
