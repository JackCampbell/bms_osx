#!/usr/bin/env python3
"""Retail vtable slots a class adds or overrides relative to its primary base.

usage: vtnew.py CLASS [...]
Prints base chain, factory sizeof, then (per vtable) slot index, byte offset and the
slots whose function differs from the primary base's slot (new slots past the base's end
are marked '+'). Data: layouts lane retail/server_srv.json and .sizes.json.
"""
import json
import sys

RET = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/server_srv'


def main():
    R = json.load(open(RET + '.json'))['classes']
    for cls in sys.argv[1:]:
        c = R[cls]
        chain, b = [], cls
        while R.get(b, {}).get('bases'):
            b = R[b]['bases'][0][0]
            chain.append(b)
        print(f'== {cls}: bases {c["bases"]}')
        print('   chain:', ' <- '.join(chain))
        base = R.get(chain[0]) if chain else None
        for t in c['tables']:
            bt = None
            if base:
                bt = next((x for x in base['tables'] if x['offset_to_top'] == t['offset_to_top']), None)
            bs = bt['slots'] if bt else []
            print(f'   table offset_to_top={t["offset_to_top"]} slots={len(t["slots"])} base={len(bs)}')
            for i, s in enumerate(t['slots']):
                if i >= len(bs):
                    print(f'   + {i:4} {i * 4:#6x} {s}')
                elif s != bs[i]:
                    print(f'     {i:4} {i * 4:#6x} {s}')


if __name__ == '__main__':
    main()
