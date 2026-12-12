#!/usr/bin/env python3
"""Stage the old video module's tier1 and interface sources in a private directory."""
import argparse
from pathlib import Path
import subprocess


BASE = '3bf9df6b2785fa6d951086978a3e66f49427166a'
SDK = '0d8dceea4310fde5706b3ce1c70609d72a38efdf'


def source(repo, rev, path):
    return subprocess.check_output(['git', '-C', repo, 'show', f'{rev}:{path}'])


def replace(data, old, new):
    if data.count(old) != 1:
        raise ValueError(f'expected one occurrence of {old!r}')
    return data.replace(old, new)


def stage(src, sdk, dest):
    def write(path, data):
        target = dest / path
        target.parent.mkdir(parents=True, exist_ok=True)
        if not target.exists() or target.read_bytes() != data:
            target.write_bytes(data)
        print(path)

    # This module predates the ConVar callback vector and the ICvar overload
    # for Vector. Retain the current tree's linkage and null check.
    for name in ['convar', 'convar_serverbounded', 'iconvar']:
        path = f'public/tier1/{name}.h'
        write(path, source(src, BASE, path))
    write('public/icvar.h', replace(source(src, BASE, 'public/icvar.h'),
                                    b'DLL_EXPORT ICvar *cvar;', b'extern ICvar *cvar;'))
    callback = b'g_pCVar->CallGlobalChangeCallbacks( this, pszOldValue, flOldValue );'
    write('tier1/convar.cpp', replace(source(src, BASE, 'tier1/convar.cpp'), callback,
                                      b'if ( g_pCVar )\n\t\t\t' + callback))

    # Use the SDK material interface and register the video service alongside
    # the model cache. The regular Scout modules use the newer version.
    header = source(sdk, SDK, 'mp/src/public/materialsystem/imaterialsystem.h')
    if b'"VMaterialSystem080"' not in header:
        raise ValueError('expected the SDK 080 material interface')
    path = 'public/interfaces/interfaces.h'
    write(path, replace((src / path).read_bytes(), b'"VMaterialSystem081"', b'"VMaterialSystem080"'))
    path = 'interfaces/interfaces.cpp'
    include = b'#include "interfaces/interfaces.h"'
    cache = b'{ MDLCACHE_INTERFACE_VERSION, &mdlcache },'
    data = replace((src / path).read_bytes(), include, include + b'\n#include "video/ivideoservices.h"')
    write(path, replace(data, cache, cache + b'\n\t{ VIDEO_SERVICES_INTERFACE_VERSION, &g_pVideo },'))

    # SDK string routines plus the integer array and color parsers present in
    # this branch. Both translation units used the old valve_minmax_on.h macro.
    path = 'tier1/strtools.cpp'
    strings = source(sdk, SDK, 'mp/src/' + path)
    current = (src / path).read_bytes()
    marker = b'// This function takes a slice'
    parsers = current[current.index(b'void V_StringToIntArray('):current.index(marker)]
    strings = replace(strings, marker, parsers + marker)
    for name, data in [(path, strings), ('tier1/utlbuffer.cpp', (src / 'tier1/utlbuffer.cpp').read_bytes())]:
        include = b'#include "tier0/memdbgon.h"'
        write(name, replace(data, include, include + b'\n#undef min\n#define min(a,b) (((a)<(b))?(a):(b))'))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('src', type=Path)
    parser.add_argument('sdk', type=Path)
    parser.add_argument('dest', type=Path)
    args = parser.parse_args()
    stage(args.src, args.sdk, args.dest)
