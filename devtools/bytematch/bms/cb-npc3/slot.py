#!/usr/bin/env python3
"""Retail vtable slot names by byte offset.

usage: slot.py CLASS OFFSET [OFFSET ...]     (offsets as in Ghidra output, e.g. 0x1a4 or 1000)
"""
import json
import sys

RET = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/server_srv.json'


def main():
    R = json.load(open(RET))['classes']
    slots = R[sys.argv[1]]['tables'][0]['slots']
    for a in sys.argv[2:]:
        off = int(a, 0)
        print(f'{a:>8} slot {off // 4:4}  {slots[off // 4] if off // 4 < len(slots) else "?"}')


if __name__ == '__main__':
    main()
