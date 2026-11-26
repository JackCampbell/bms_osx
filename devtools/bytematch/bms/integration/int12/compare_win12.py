#!/usr/bin/env python3
"""Compare integration 12's Windows measurements with integration 11's, module by module (adapted from int11/compare_win11.py).

usage: compare_win12.py [--md] [int12-out] [int11-out]
Each module is read from the same stream as integration 11 (FA server, FB client, FC core, FD others).
Per-function pairing and loss rules are win9/compare_win.py's.
"""
import json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.normpath(os.path.join(HERE, '..', '..', 'win9')))
import compare_win as C  # noqa: E402

W = '/Volumes/Expansion/mac-ports/blackmesa-work/windows/'
STREAMS = {
    'FC': 'engine gameui vgui2 vguimatsurface serverbrowser launcher launcher_main unitlib shaderapiempty '
          'soundemittersystem stdshader_dbg scenefilecache replay dedicated',
    'FA': 'server_bms',
    'FB': 'client_bms',
    'FD': 'stdshader_dx9 vphysics materialsystem studiorender shaderapidx9 tier0 vstdlib datacache inputsystem '
          'filesystem_stdio vvis_launcher vtex_launcher captioncompiler AdminServer elementviewer',
}

args = [a for a in sys.argv[1:] if a != '--md']
md = '--md' in sys.argv
new = args[0] if args else W + 'int12-out'
old = args[1] if len(args) > 1 else W + 'int11-out'
pct = lambda a, b: 100.0 * a / max(1, b)
if md:
    print('| module | int12 found / total (% B) | int11 found / total (% B) | exact int11 → int12 | strict int11 → int12 '
          '| exact gained / lost | found gained / lost |')
    print('|---|---|---|---|---|---|---|')
details = []
for stream, mods in STREAMS.items():
    for m in mods.split():
        op, np_ = os.path.join(old, stream, 'measure', m + '.json'), os.path.join(new, stream, 'measure', m + '.json')
        text, le, lf, ge, gf = C.cmp(op, np_, m)
        so, sn = json.load(open(op))['summary'], json.load(open(np_))['summary']
        changed = any((le, lf, ge, gf)) or so.get('found_bytes') != sn.get('found_bytes') or so['funcs'] != sn['funcs']
        if md:
            print('| `%s` | %d / %d (%.4f%%) | %d / %d (%.4f%%) | %d → %d | %d → %d | +%d / -%d | +%d / -%d |' % (
                m, sn['found'], sn['funcs'], pct(sn['found_bytes'], sn['bytes']), so['found'], so['funcs'],
                pct(so['found_bytes'], so['bytes']), so.get('exact', 0), sn.get('exact', 0), so.get('strict', 0),
                sn.get('strict', 0), ge, le, gf, lf))
        else:
            print('%-20s found %d->%d/%d->%d (%.4f%%->%.4f%%) exact %d->%d strict %d->%d  exact +%d/-%d found +%d/-%d' % (
                m, so['found'], sn['found'], so['funcs'], sn['funcs'], pct(so['found_bytes'], so['bytes']),
                pct(sn['found_bytes'], sn['bytes']), so.get('exact', 0), sn.get('exact', 0), so.get('strict', 0),
                sn.get('strict', 0), ge, le, gf, lf))
        if changed and (le or lf):
            details.append(text)
if details:
    print()
    print('\n'.join(details if not md else ['```'] + details + ['```']))
