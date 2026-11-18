"""Paths and module table for the Black Mesa engine/library manifest lane."""
import os

BUILD = os.environ.get('BMS_BUILD', '26713286')
LNX_ROOT = f'/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/{BUILD}'

# Pristine 2018 leak, copied so VPC can write its generated makefiles next to the .vpc files.
LEAK = os.environ.get('BMS_LEAK', '/Volumes/Expansion/mac-ports/blackmesa-work/manifest-engine/leak/src')
LEAK_PRISTINE = '/Users/yashsingh/p/sco/source-engine-2018-hl2_src'
# Linux i386 headers (glibc, libstdc++ 4.8) exported from the scout SDK image.
SYSROOT = os.environ.get('BMS_SYSROOT', '/Volumes/Expansion/mac-ports/blackmesa-work/manifest-engine/sysroot')
SCRATCH = os.environ.get('BMS_SCRATCH', '/Volumes/Storage/sco/bms-survey/manifest-engine-scratch')
SYMBOLS_OUT = f'/Volumes/Storage/sco/bms-survey/symbols/out/{BUILD}'

HERE = os.path.dirname(os.path.abspath(__file__))
LANE = os.path.dirname(HERE)
OUT = LANE

RETAIL_ROOT = '/workspace/src/'

# module -> project makefile (relative to LEAK, {v} is '' or '_srv'), _srv binary, stripped twin
MODULES = {
    'engine': ('engine/engine_linux32{v}.mak', 'bin/engine_srv.so', 'bin/engine.so'),
    'dedicated': ('dedicated/dedicated_linux32{v}.mak', 'bin/dedicated_srv.so', 'bin/dedicated.so'),
    'datacache': ('datacache/datacache_linux32{v}.mak', 'bin/datacache_srv.so', 'bin/datacache.so'),
    'materialsystem': ('materialsystem/materialsystem_linux32{v}.mak', 'bin/materialsystem_srv.so',
                       'bin/materialsystem.so'),
    'studiorender': ('studiorender/studiorender_linux32{v}.mak', 'bin/studiorender_srv.so', 'bin/studiorender.so'),
    'soundemittersystem': ('soundemittersystem/soundemittersystem_linux32{v}.mak', 'bin/soundemittersystem_srv.so',
                           'bin/soundemittersystem.so'),
    'scenefilecache': ('scenefilecache/scenefilecache_linux32{v}.mak', 'bin/scenefilecache_srv.so',
                       'bin/scenefilecache.so'),
    'replay': ('replay/replay_linux32{v}.mak', 'bin/replay_srv.so', 'bin/replay.so'),
    'vstdlib': ('vstdlib/vstdlib_linux32{v}.mak', 'bin/libvstdlib_srv.so', 'bin/libvstdlib.so'),
    'tier0': ('tier0/tier0_linux32{v}.mak', 'bin/libtier0_srv.so', 'bin/libtier0.so'),
    'shaderapiempty': ('materialsystem/shaderapiempty/shaderapiempty_linux32{v}.mak', 'bin/shaderapiempty_srv.so',
                       'bin/shaderapiempty.so'),
}
ORDER = list(MODULES)

# static library archive stem -> project makefile
LIBS = {
    'tier1': 'tier1/tier1_linux32{v}.mak',
    'tier2': 'tier2/tier2_linux32{v}.mak',
    'tier3': 'tier3/tier3_linux32{v}.mak',
    'mathlib': 'mathlib/mathlib_linux32{v}.mak',
    'appframework': 'appframework/appframework_linux32{v}.mak',
    'bitmap': 'bitmap/bitmap_linux32{v}.mak',
    'vtf': 'vtf/vtf_linux32{v}.mak',
    'dmxloader': 'dmxloader/dmxloader_linux32{v}.mak',
    'choreoobjects': 'choreoobjects/choreoobjects_linux32{v}.mak',
    'bzip2': 'utils/bzip2/bzip2_linux32{v}.mak',
    'replay_common': 'replay/common/replay_common_linux32{v}.mak',
    'matsys_controls': 'vgui2/matsys_controls/matsys_controls_linux32{v}.mak',
    'vgui_controls': 'vgui2/vgui_controls/vgui_controls_linux32{v}.mak',
    'shaderlib': 'materialsystem/shaderlib/shaderlib_linux32{v}.mak',
    'particles': 'particles/particles_linux32{v}.mak',
    'vpklib': 'vpklib/vpklib_linux32{v}.mak',
    'libjpeg': 'utils/jpeglib/jpeglib_linux32{v}.mak',
    'lzma': 'utils/lzma/lzma_linux32{v}.mak',
}

# Archives with no leak project; their code is third-party (out of match scope).
EXTERNAL_LIBS = {
    'libz': 'zlib 1.2.5 (crosstool-NG 4.5.1 prebuilt)',
    'libcrypto': 'OpenSSL 1.0.1j (prebuilt)',
    'libcryptopp': 'Crypto++ 5.6.x (prebuilt)',
    'libedit': 'libedit 2012-2015 (prebuilt)',
    'libpng': 'libpng 1.5.2 (prebuilt)',
    'libcurl': 'libcurl 7.39.0 (prebuilt)',
    'libtelemetryx86.link': 'RAD Telemetry stub',
}


def srv_path(mod):
    return f'{LNX_ROOT}/{MODULES[mod][1]}'


def twin_path(mod):
    return f'{LNX_ROOT}/{MODULES[mod][2]}'


def scratch(*p):
    d = os.path.join(SCRATCH, *p[:-1]) if len(p) > 1 else SCRATCH
    os.makedirs(d, exist_ok=True)
    return os.path.join(SCRATCH, *p)
