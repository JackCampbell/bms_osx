#!/usr/bin/env python3
"""Write gameui2/GameUI2_linux32.mak (makefiles are git-ignored) from gameui/GameUI_linux32.mak:
same flags and defines, DLLNAME/PROJECTDIR for GameUI2, ../gameui on the include path for the Valve
headers GameUI2 shares, and the source list below (retail TU order from GameUI2.so's .init_array).

usage: gameui2_mak.py
"""
import os, re

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..', '..'))
FILES = [
    'GameConsole.cpp',
    'GameConsoleDialog.cpp',
    'GameUIBasePanel.cpp',
    'GameUIConfirmationPanel.cpp',
    'GameUIMainMenu.cpp',
    'GameUIOptionsPanel.cpp',
    'GameUIRootPanel.cpp',
    'GameUI_Interface.cpp',
    'HybridButton.cpp',
    'MainMenuMusic.cpp',
    'RunGameEngine.cpp',
    'Sys_Utils.cpp',
    'VGuiSystemModuleLoader.cpp',
]


def config_block(block):
    """One `ifeq "$(CFG)" "<cfg>"` ... `endif # (CFG=<cfg>)` section of the GameUI makefile."""
    head = block[:block.index('CPPFILES= \\')]
    head = head.replace('-DDLLNAME=GameUI ', '-DDLLNAME=GameUI2 ')
    head = head.replace('-DPROJECTDIR=/workspace/src/gameui ', '-DPROJECTDIR=/workspace/src/gameui2 ')
    head = head.replace('INCLUDEDIRS += ../common ../public ../public/tier0 ../public/tier1 ../thirdparty/SDL2 ./ ',
                        'INCLUDEDIRS += ../common ../public ../public/tier0 ../public/tier1 ../thirdparty/SDL2 ./ ../gameui ')
    head = head.replace('GameUI.so', 'GameUI2.so')
    base = 'include $(SRCROOT)/devtools/makefile_base_posix.mak\n'
    tail = block[block.index('LIBFILES = \\'):]
    tail = tail[:tail.index(base) + len(base)]
    out = [head, 'CPPFILES= \\\n'] + [f'    {f} \\\n' for f in FILES] + ['\n\n', tail, '\n']
    for f in FILES:
        o = os.path.splitext(os.path.basename(f))[0]
        out.append('ifneq (clean, $(findstring clean, $(MAKECMDGOALS)))\n'
                   f'-include $(OBJ_DIR)/{o}.P\nendif\n\n'
                   f'$(OBJ_DIR)/{o}.o : $(PWD)/{f} $(PWD)/GameUI2_linux32.mak $(SRCROOT)/devtools/makefile_base_posix.mak $(OTHER_DEPENDENCIES)\n'
                   '\t$(PRE_COMPILE_FILE)\n\t$(COMPILE_FILE) $(POST_COMPILE_FILE)\n\n')
    return ''.join(out)


def main():
    src = open(os.path.join(ROOT, 'gameui', 'GameUI_linux32.mak')).read()
    src = src.replace('NAME=gameui\n', 'NAME=gameui2\n')
    out, pos = [], 0
    for m in re.finditer(r'^ifeq "\$\(CFG\)" "(\w+)"\n', src, re.M):
        end = src.index(f'endif # (CFG={m.group(1)})', m.end())
        out += [src[pos:m.end()], config_block(src[m.end():end])]
        pos = end
    out.append(src[pos:])
    open(os.path.join(ROOT, 'gameui2', 'GameUI2_linux32.mak'), 'w').write(''.join(out))


if __name__ == '__main__':
    main()
