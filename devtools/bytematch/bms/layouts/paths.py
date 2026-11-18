"""Inputs and output locations for the Black Mesa layout lane (overridable through the environment)."""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
VTABLES = os.path.join(ROOT, 'devtools', 'bytematch', 'vtables')

DEPOT = os.environ.get('BMS_LINUX_DEPOT', '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286')
SYMBOL_MAPS = os.environ.get('BMS_SYMBOL_MAPS', '/Volumes/Storage/sco/bms-survey/symbols/out/26713286')
SCRATCH = os.environ.get('BMS_LAYOUTS_SCRATCH', '/Volumes/Storage/sco/bms-survey/layouts-scratch')
RETAIL = os.path.join(SCRATCH, 'retail')
# datamap field offsets from the datatables lane (<module>.json with 'datamaps')
DATATABLES = os.environ.get('BMS_DATATABLES', '/Volumes/Storage/sco/bms-survey/datatables-scratch')
SOURCE = os.path.join(SCRATCH, 'source')

TREES = {
    'leak': os.environ.get('BMS_TREE_LEAK', '/Users/yashsingh/p/sco/source-engine-2018-hl2_src'),
    'sdkmp': os.environ.get('BMS_TREE_SDKMP', '/Volumes/Expansion/mac-ports/blackmesa-work/layouts/trees/sdk_0d8dceea_mp'),
    'ours': ROOT,
}

# Linux depot modules that are first-party (Valve or Crowbar code). Steam client
# redistributables, DXVK and OpenVR are left out (see bms-survey/thirdparty-static.md).
MODULES = [
    'bin/BlackMesaUI', 'bin/bsppack', 'bin/bugreporter_filequeue', 'bin/bugreporter_public', 'bin/datacache',
    'bin/datacache_srv', 'bin/dedicated', 'bin/dedicated_srv', 'bin/engine', 'bin/engine_srv', 'bin/filesystem_stdio',
    'bin/GameUI', 'bin/GameUI2', 'bin/inputsystem', 'bin/launcher', 'bin/libtier0', 'bin/libtier0_srv', 'bin/libtogl',
    'bin/libvstdlib', 'bin/libvstdlib_srv', 'bin/materialsystem', 'bin/materialsystem_srv', 'bin/replay',
    'bin/replay_srv', 'bin/scenefilecache', 'bin/scenefilecache_srv', 'bin/ServerBrowser', 'bin/serverplugin_empty',
    'bin/shaderapidx9', 'bin/shaderapiempty', 'bin/shaderapiempty_srv', 'bin/soundemittersystem',
    'bin/soundemittersystem_srv', 'bin/sourcevr', 'bin/stdshader_dbg', 'bin/stdshader_dx9', 'bin/studiorender',
    'bin/studiorender_srv', 'bin/vaudio_vorbis', 'bin/vgui2', 'bin/vguimatsurface', 'bin/video_services',
    'bin/vphysics', 'bin/vphysics_srv', 'bin/vtex_dll', 'bms/bin/client', 'bms/bin/server', 'bms/bin/server_srv',
]

# stripped module -> symbol-lane map stem (<stem>.lnx.map)
MAP_STEM = {'libtier0': 'tier0', 'libvstdlib': 'vstdlib'}
# symbol-lane naming methods accepted for vtable slots: anchored in the _srv twin, Black Mesa's own
# vtables, symbols or unique strings, plus code-equality matches on bodies of 64+ bytes. Call-graph,
# locality and token similarity name look-alike bodies after unrelated functions, and hl2ref-vtable
# assumes HL2's slot order, which is what this lane measures.
MAP_METHODS = ['srv-twin', 'srv-twin-order', 'symbol', 'vtable', 'vtable-derived', 'unique-string',
               'hl2ref-unique-string', 'srv-pool:64']


def module_name(rel):
    return os.path.basename(rel)


def map_for(mod):
    p = os.path.join(SYMBOL_MAPS, f'{MAP_STEM.get(mod, mod)}.lnx.map')
    return p if os.path.exists(p) else None
