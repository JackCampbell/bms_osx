#!/usr/bin/env python3
"""Retail class layout from the layouts lane's server_srv.json: bases, sizeof, vtable slots.

usage: vt.py [-a] REGEX ...     (-a: print every slot; default prints slots the class itself defines
                                 or that differ from its primary base, with slot numbers)
"""
import json
import re
import sys

RETAIL = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/server_srv.json'


def main():
    args = sys.argv[1:]
    show_all = '-a' in args
    args = [a for a in args if a != '-a']
    d = json.load(open(RETAIL))['classes']
    for pat in args:
        rx = re.compile(pat)
        for name in sorted(n for n in d if rx.fullmatch(n)):
            c = d[name]
            print(f"== {name} size={c.get('size')} bases={c.get('bases')}")
            base = c['bases'][0][0] if c.get('bases') else None
            bslots = []
            if base in d and d[base].get('tables'):
                bslots = d[base]['tables'][0]['slots']
            for t in c.get('tables') or []:
                print(f"  table offset_to_top={t['offset_to_top']} ({len(t['slots'])} slots)")
                for i, s in enumerate(t['slots']):
                    inherited = t['offset_to_top'] == 0 and i < len(bslots) and bslots[i] == s
                    if show_all or not inherited:
                        print(f"   {i:3} {'+' if i >= len(bslots) else ' '} {s}")


if __name__ == '__main__':
    main()
