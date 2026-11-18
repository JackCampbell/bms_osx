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


def main():
    src = open(os.path.join(ROOT, 'gameui', 'GameUI_linux32.mak')).read()
    head = src[:src.index('CPPFILES= \\')]
    head = head.replace('NAME=gameui', 'NAME=gameui2')
    head = head.replace('-DDLLNAME=GameUI ', '-DDLLNAME=GameUI2 ')
    head = head.replace('-DPROJECTDIR=/workspace/src/gameui ', '-DPROJECTDIR=/workspace/src/gameui2 ')
    head = head.replace('INCLUDEDIRS += ../common ../public ../public/tier0 ../public/tier1 ../thirdparty/SDL2 ./ ',
                        'INCLUDEDIRS += ../common ../public ../public/tier0 ../public/tier1 ../thirdparty/SDL2 ./ ../gameui ')
    head = head.replace('GameUI.so', 'GameUI2.so')
    tail = src[src.index('LIBFILES = \\'):]
    tail = tail[:tail.index('$(OBJ_DIR)/')]
    out = [head, 'CPPFILES= \\\n'] + [f'    {f} \\\n' for f in FILES] + ['\n\n', tail]
    for f in FILES:
        o = os.path.splitext(os.path.basename(f))[0]
        out.append(f'$(OBJ_DIR)/{o}.o : $(PWD)/{f} $(PWD)/GameUI2_linux32.mak $(SRCROOT)/devtools/makefile_base_posix.mak\n'
                   '\t$(PRE_COMPILE_FILE)\n\t$(COMPILE_FILE) $(POST_COMPILE_FILE)\n\n')
    open(os.path.join(ROOT, 'gameui2', 'GameUI2_linux32.mak'), 'w').write(''.join(out))


if __name__ == '__main__':
    main()
