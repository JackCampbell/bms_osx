"""Compile jobs for scout g++-4.8 anchor objects: every .cpp of the listed directories, per source tree.

usage: gen_jobs.py <tree-tag> <tree-root> [dir ...] > jobs.txt
Line format: <tag>/<relpath>.o <TAB> <relpath> <TAB> <extra flags>"""
import os, sys

BASE_INC = ('. public public/tier0 public/tier1 public/tier2 public/tier3 common thirdparty thirdparty/SDL2 '
            'public/steam vgui2/include vgui2/controls')
STATIC = '-D_LIB -DTIER1_STATIC_LIB'
DIRS = {
    'tier1': (STATIC, 'tier1 public/mathlib'),
    'mathlib': (STATIC + ' -DMATHLIB_LIB', 'mathlib public/mathlib'),
    'tier2': (STATIC, 'tier2 public/mathlib'),
    'tier3': (STATIC, 'tier3 public/mathlib'),
    'bitmap': (STATIC, 'bitmap public/mathlib'),
    'vtf': (STATIC, 'vtf public/mathlib'),
    'dmxloader': (STATIC, 'dmxloader public/mathlib'),
    'appframework': (STATIC, 'appframework public/mathlib'),
    'choreoobjects': (STATIC, 'choreoobjects game/shared public/mathlib'),
    'particles': (STATIC, 'particles public/mathlib'),
    'vpklib': (STATIC, 'vpklib'),
    'tier0': ('-DTIER0_DLL_EXPORT -DTHREAD_PROFILER=0', 'tier0'),
    'vstdlib': ('-DVSTDLIB_DLL_EXPORT', 'vstdlib public/vstdlib'),
    'scenefilecache': ('', 'scenefilecache game/shared'),
    'soundemittersystem': ('-DSOUNDEMITTERSYSTEM_EXPORTS', 'soundemittersystem game/shared'),
    'datacache': ('-DMDLCACHE_DLL_EXPORT', 'datacache'),
    'inputsystem': ('-DVERSION_SAFE_STEAM_API_INTERFACES', 'inputsystem'),
    'studiorender': ('-DSTUDIORENDER_EXPORTS -DPROTECTED_THINGS_ENABLE', 'studiorender public/mathlib'),
    'filesystem': ('-DFILESYSTEM_STDIO_EXPORTS -DDONT_PROTECT_FILEIO_FUNCTIONS -DPROTECTED_THINGS_ENABLE -DSUPPORT_PACKED_STORE',
                   'filesystem'),
    'materialsystem': ('-DDEFINE_MATERIALSYSTEM_INTERFACE -DMATERIALSYSTEM_EXPORTS -DPROTECTED_THINGS_ENABLE',
                       'materialsystem public/materialsystem'),
    'engine': ('-D__USEA3D -D_ADD_EAX_ -DENGINE_DLL -DUSE_CONVARS -DVOICE_OVER_IP -DBUMPMAP -DUSE_WEBM_FOR_REPLAY',
               'engine engine/audio engine/audio/private engine/audio/public public/engine/audio'),
}
DIRS['engine/audio/private'] = DIRS['engine']
DIRS['engine/audio'] = DIRS['engine']
DIRS['materialsystem/shaderlib'] = (STATIC + ' -DFAST_MATERIALVAR_ACCESS', 'materialsystem public/materialsystem')
DIRS['public'] = ('', '')
DIRS['common'] = ('', '')

SKIP = ('win32', 'win_', '_win', 'osx', 'mac', 'xbox', 'x360', 'ps3', 'android', 'dx10', 'd3d', '_pc.cpp', 'xenon')


def main():
    tag, root = sys.argv[1], sys.argv[2]
    dirs = sys.argv[3:] or list(DIRS)
    for d in dirs:
        defs, incs = DIRS[d]
        p = os.path.join(root, d)
        if not os.path.isdir(p):
            continue
        for f in sorted(os.listdir(p)):
            if not f.endswith(('.cpp', '.c')):
                continue
            lf = f.lower()
            if any(s in lf for s in SKIP) and 'posix' not in lf and 'linux' not in lf:
                continue
            rel = f'{d}/{f}'
            inc = ' '.join(f'-I/workspace/src/{x}' for x in (incs + ' ' + BASE_INC).split())
            print(f'{tag}/{rel}.o\t{rel}\t{defs} {inc}')


if __name__ == '__main__':
    main()
