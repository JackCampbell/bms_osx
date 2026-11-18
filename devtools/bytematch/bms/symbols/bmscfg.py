"""Black Mesa symbol-port configuration: target builds, reference images, module list."""
import os

BMS_DEPOT = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots'
BUILD = os.environ.get('BMS_BUILD', '26713286')
LNX_ROOT = f'{BMS_DEPOT}/362892/{BUILD}'
WIN_ROOT = f'{BMS_DEPOT}/362894/{BUILD}'

HL2 = '/Volumes/Expansion/mac-ports/hl2-anniversary-depot/depots'
MAC_ROOT = f'{HL2}/223/19307283'

HERE = os.path.dirname(os.path.abspath(__file__))
# Maps, caches and compiled references live outside the repo; caches and compiled references on
# /Volumes/Expansion (the shared /Volumes/Storage disk runs low), maps in the survey's out/ layout.
DATA = os.environ.get('BMS_SYMBOLS_DATA', '/Volumes/Storage/sco/bms-survey/symbols')
WORK = os.environ.get('BMS_SYMBOLS_WORK', '/Volumes/Expansion/mac-ports/blackmesa-work/symbols')
OUT = os.environ.get('BMS_SYMBOLS_OUT', os.path.join(DATA, 'out', BUILD))
CACHE = os.environ.get('BMS_SYMBOLS_CACHE', os.path.join(WORK, 'cache'))
VENV_PY = os.environ.get('BMS_SYMBOLS_PY', os.path.join(DATA, 'venv', 'bin', 'python'))

# module -> (linux path, windows path, mac reference path)  (paths relative to the depot roots)
MODULES = {
    'tier0': ('bin/libtier0.so', 'bin/tier0.dll', 'bin/libtier0.dylib'),
    'vstdlib': ('bin/libvstdlib.so', 'bin/vstdlib.dll', 'bin/libvstdlib.dylib'),
    'scenefilecache': ('bin/scenefilecache.so', 'bin/scenefilecache.dll', 'bin/scenefilecache.dylib'),
    'soundemittersystem': ('bin/soundemittersystem.so', 'bin/soundemittersystem.dll', 'bin/soundemittersystem.dylib'),
    'datacache': ('bin/datacache.so', 'bin/datacache.dll', 'bin/datacache.dylib'),
    'inputsystem': ('bin/inputsystem.so', 'bin/inputsystem.dll', 'bin/inputsystem.dylib'),
    'studiorender': ('bin/studiorender.so', 'bin/studiorender.dll', 'bin/studiorender.dylib'),
    'filesystem_stdio': ('bin/filesystem_stdio.so', 'bin/filesystem_stdio.dll', 'bin/filesystem_stdio.dylib'),
    'materialsystem': ('bin/materialsystem.so', 'bin/materialsystem.dll', 'bin/materialsystem.dylib'),
    'engine': ('bin/engine.so', 'bin/engine.dll', 'bin/engine.dylib'),
    'server': ('bms/bin/server.so', 'bms/bin/server.dll', 'hl2/bin/server.dylib'),
    'client': ('bms/bin/client.so', 'bms/bin/client.dll', 'hl2/bin/client.dylib'),
    # further modules: _srv twins, then UI/render modules (no name source but HL2 macOS / the _srv pool)
    'vphysics': ('bin/vphysics.so', 'bin/vphysics.dll', 'bin/vphysics.dylib'),
    'replay': ('bin/replay.so', 'bin/replay.dll', 'bin/replay.dylib'),
    'dedicated': ('bin/dedicated.so', 'bin/dedicated.dll', None),
    'shaderapiempty': ('bin/shaderapiempty.so', 'bin/shaderapiempty.dll', 'bin/shaderapiempty.dylib'),
    'vgui2': ('bin/vgui2.so', 'bin/vgui2.dll', 'bin/vgui2.dylib'),
    'vguimatsurface': ('bin/vguimatsurface.so', 'bin/vguimatsurface.dll', 'bin/vguimatsurface.dylib'),
    'GameUI': ('bin/GameUI.so', 'bin/GameUI.dll', 'bin/GameUI.dylib'),
    'ServerBrowser': ('bin/ServerBrowser.so', 'bin/ServerBrowser.dll', 'bin/ServerBrowser.dylib'),
    'shaderapidx9': ('bin/shaderapidx9.so', 'bin/shaderapidx9.dll', 'bin/shaderapidx9.dylib'),
    'stdshader_dx9': ('bin/stdshader_dx9.so', 'bin/stdshader_dx9.dll', 'bin/stdshader_dx9.dylib'),
    'launcher': ('bin/launcher.so', 'bin/launcher.dll', 'bin/launcher.dylib'),
    'GameUI2': ('bin/GameUI2.so', 'bin/GameUI2.dll', None),
    'BlackMesaUI': ('bin/BlackMesaUI.so', 'bin/BlackMesaUI.dll', None),
    'libtogl': ('bin/libtogl.so', None, 'bin/libtogl.dylib'),
    'stdshader_dbg': ('bin/stdshader_dbg.so', 'bin/stdshader_dbg.dll', None),
}
ORDER = list(MODULES)

# Compiled references (cref.py): module -> (project dir, client-config VPC makefile).
CREF = {
    'engine': ('engine', 'engine_linux32.mak'),
    'client': ('game/client', 'client_linux32_hl2mp.mak'),
    'server': ('game/server', 'server_linux32_hl2mp.mak'),
    'replay': ('replay', 'replay_linux32.mak'),
    'vgui2': ('vgui2/src', 'vgui_dll_linux32.mak'),
    'vguimatsurface': ('vguimatsurface', 'vguimatsurface_linux32.mak'),
    'GameUI': ('gameui', 'GameUI_linux32.mak'),
    'ServerBrowser': ('serverbrowser', 'ServerBrowser_linux32.mak'),
    'inputsystem': ('inputsystem', 'inputsystem_linux32.mak'),
    'launcher': ('launcher', 'launcher_linux32.mak'),
    'filesystem_stdio': ('filesystem', 'filesystem_stdio_linux32.mak'),
    'shaderapidx9': ('materialsystem/shaderapidx9', 'shaderapidx9_linux32.mak'),
    'stdshader_dx9': ('materialsystem/stdshaders', 'stdshader_dx9_linux32.mak'),
    'stdshader_dbg': ('materialsystem/stdshaders', 'stdshader_dbg_linux32.mak'),
    'libtogl': ('togl', 'togl_linux32.mak'),
    # Crowbar's UI has no source: every first-party static library it can link, whole.
    'GameUI2': ('@libs', 'vgui_controls.a matsys_controls.a tier1.a tier2.a tier3.a mathlib.a bitmap.a vtf.a '
                         'vpklib.a dmxloader.a'),
}


def lnx(mod):
    return f'{LNX_ROOT}/{MODULES[mod][0]}'


def win(mod):
    return f'{WIN_ROOT}/{MODULES[mod][1]}'


def mac(mod):
    return f'{MAC_ROOT}/{MODULES[mod][2]}' if MODULES[mod][2] else None

# Same-build symbolized ELF used as the heuristic reference instead of the HL2 macOS dylib.
# (Twins whose _srv port is complete need no heuristics; engine_srv is a separate dedicated build.)
ELF_REF = {'engine': 'bin/engine_srv.so'}
