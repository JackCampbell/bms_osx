#!/usr/bin/env python3
"""Activity enum values of game/shared/ai_activity.h: act.py 180 181 | act.py ACT_VM_IDLE"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
HDR = os.path.join(HERE, '../../../../game/shared/ai_activity.h')


def table():
    txt = open(HDR).read()
    body = txt[txt.index('typedef enum'):]
    body = body[:body.index('} Activity;')]
    body = re.sub(r'//.*', '', body)
    body = re.sub(r'/\*.*?\*/', '', body, flags=re.S)
    body = re.sub(r'#\w+.*', '', body)
    vals, cur = {}, -1
    for item in body[body.index('{') + 1:].split(','):
        item = item.strip()
        if not item:
            continue
        m = re.match(r'(\w+)\s*(?:=\s*(.+))?$', item, re.S)
        if not m:
            continue
        if m.group(2):
            e = m.group(2).strip()
            cur = vals[e] if e in vals else int(e, 0)
        else:
            cur += 1
        vals[m.group(1)] = cur
    return vals


if __name__ == '__main__':
    v = table()
    inv = {}
    for k, x in v.items():
        inv.setdefault(x, k)
    for a in sys.argv[1:]:
        print(a, inv.get(int(a)) if a.lstrip('-').isdigit() else v.get(a))
