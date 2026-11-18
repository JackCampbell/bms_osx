#!/usr/bin/env python3
"""Query the manifest-server lane's server.manifest.json.

usage: mf.py where <regex>      TU of every function whose demangled name matches
       mf.py tu <path-substr>   functions of the matching TU(s) in address order
       mf.py tus [classification]  TU list with classification and match stats
Env: BMS_MANIFEST (default ../manifest-server/server.manifest.json, else the lane worktree).
"""
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
MANIFEST = os.environ.get('BMS_MANIFEST') or next(
    p for p in (os.path.join(HERE, '..', 'manifest-server', 'server.manifest.json'),
                '/Users/yashsingh/.t3/worktrees/source-engine/t3-87eace13-eb7ace07e938fdd1/devtools/bytematch/bms/manifest-server/server.manifest.json')
    if os.path.exists(p))


def load():
    d = json.load(open(MANIFEST))
    ff = d['function_fields']
    for t in d['tus']:
        t['functions'] = [dict(zip(ff, f)) for f in t['functions']]
    return d


def main():
    d = load()
    cmd, arg = sys.argv[1], (sys.argv[2] if len(sys.argv) > 2 else '')
    if cmd == 'where':
        rx = re.compile(arg)
        for t in d['tus']:
            for f in t['functions']:
                if rx.search(f['dem'] or f['name']):
                    print(f"{t['link_index']:4} {t['file']:55} {f['srv']:#x} {f['size']:6} {f['kind']:8} {f['phase']:5} {f['dem']}")
    elif cmd == 'tu':
        for t in d['tus']:
            if arg in t['file']:
                print(f"== {t['link_index']} {t['file']} {t['classification']} {t.get('code_match')} {t.get('why')}")
                for f in t['functions']:
                    print(f"   {f['srv']:#x} {f['size']:6} {f['kind']:8} {f['phase']:5} {f['dem']}")
    elif cmd == 'tus':
        for t in d['tus']:
            if not arg or t['classification'] == arg:
                print(f"{t['link_index']:4} {t['classification']:14} {str(t.get('code_match')):16} {t['n_functions']:5} {t['bytes']:8} {t['file']}")


if __name__ == '__main__':
    main()
