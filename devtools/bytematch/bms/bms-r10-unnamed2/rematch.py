#!/usr/bin/env python3
"""Rematch one stripped module against cloned int14 objects plus extra maps.

usage: rematch.py client|server|engine|dedicated|GameUI|GameUI2|BlackMesaUI
"""
import os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
LINUX = os.path.normpath(os.path.join(HERE, '..', 'linux'))
TREE_MAPS = os.path.normpath(os.path.join(HERE, '..', 'maps'))
SURVEY = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286'
RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286'
OBJS = '/Volumes/Expansion/mac-ports/blackmesa-work/bms-r10-unnamed2/objs'
OUTD = '/Volumes/Storage/sco/bms-survey/bms-r10-unnamed2-scratch'
PY = sys.executable

MODS = {
    'client': dict(retail=os.path.join(RETAIL, 'bms/bin/client.so'),
                   obj='game_client_obj_int3-i3_client_bms', map='client'),
    'server': dict(retail=os.path.join(RETAIL, 'bms/bin/server.so'),
                   obj='game_server_obj_int3-i3_server_bms', map='server'),
    'engine': dict(retail=os.path.join(RETAIL, 'bin/engine.so'),
                   obj='engine_obj_int3-i3', map='engine'),
    'dedicated': dict(retail=os.path.join(RETAIL, 'bin/dedicated.so'),
                      obj='dedicated_obj_int3-i3', map='dedicated'),
    'GameUI': dict(retail=os.path.join(RETAIL, 'bin/GameUI.so'),
                   obj='gameui_obj_int3-i3', map='GameUI'),
    'GameUI2': dict(retail=os.path.join(RETAIL, 'bin/GameUI2.so'),
                    obj='gameui2_obj_int3-i3', map='GameUI2'),
    'BlackMesaUI': dict(retail=os.path.join(RETAIL, 'bin/BlackMesaUI.so'),
                        obj='blackmesaui_obj_int3-i3', map='BlackMesaUI'),
}


def survey_map(name):
    for ext in ('.lnx.map.r3g', '.lnx.map.r3f', '.lnx.map.r3e', '.lnx.map.r3d',
                '.lnx.map.r3c', '.lnx.map.r3b', '.lnx.map.r3', '.lnx.map'):
        p = os.path.join(SURVEY, name + ext)
        if os.path.exists(p):
            return p
    return None


def extra_maps(name):
    out = []
    for s in ('.lnx.extra.map', '.lnx.libs.extra.map'):
        p = os.path.join(TREE_MAPS, name + s)
        if os.path.exists(p):
            out.append(p)
    return out


def main():
    mods = sys.argv[1:] or ['client']
    os.makedirs(OUTD, exist_ok=True)
    fn = os.path.join(LINUX, 'fnmatch_named.py')
    for mod in mods:
        spec = MODS[mod]
        sm = survey_map(spec['map'])
        cmd = [PY, fn, '--quiet', '--no-search', '--json', os.path.join(OUTD, mod + '.json')]
        linked = os.path.join(OBJS, spec['obj'], spec['map'] + '.so')
        if os.path.exists(linked):
            cmd += ['--linked', linked]
        else:
            cmd += ['--linked', 'none']
        if sm:
            cmd += ['--retail-map', sm]
        for p in extra_maps(spec['map']):
            cmd += ['--retail-map', p]
        cmd += [spec['retail'], os.path.join(OBJS, spec['obj'])]
        print(' '.join(cmd), file=sys.stderr)
        subprocess.check_call(cmd)


if __name__ == '__main__':
    main()
