#!/usr/bin/env python3
"""Bring the shared activity list in line with retail's ActivityList_RegisterSharedActivities.

usage: activities.py [--so PATH]
Reads the ACT_ names in registration order from retail (hoisted string loads are put back in
their registration slot), diffs them with game/shared/ai_activity.h and applies the same
inserts/replacements to the enum, activitylist.cpp (REGISTER_SHARED_ACTIVITY) and
ai_activity.cpp (ADD_ACTIVITY_TO_SR).
"""
import argparse
import difflib
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
sys.path.insert(0, HERE)
import rdis  # noqa: E402

FILES = [
    ('game/shared/ai_activity.h', re.compile(r'^(\s*)(ACT_[A-Za-z0-9_]+)(\s*(?:=\s*-?\d+\s*)?,.*)$'), '\t{},'),
    ('game/shared/activitylist.cpp', re.compile(r'^(\s*REGISTER_SHARED_ACTIVITY\s*\(\s*)(ACT_[A-Za-z0-9_]+)(\s*\).*)$'),
     '\tREGISTER_SHARED_ACTIVITY( {} );'),
    ('game/server/ai_activity.cpp', re.compile(r'^(\s*ADD_ACTIVITY_TO_SR\s*\(\s*)(ACT_[A-Za-z0-9_]+)(\s*\).*)$'),
     '\tADD_ACTIVITY_TO_SR( {} );'),
]


def retail_order(so):
    """ACT_ names in registration order; names loaded into other registers than eax are hoisted."""
    import subprocess
    out = subprocess.run([sys.executable, os.path.join(HERE, 'rdis.py'), '--so', so,
                          '^_Z37ActivityList_RegisterSharedActivitiesv$'], capture_output=True, text=True).stdout
    names, hoisted = [], []
    for line in out.splitlines():
        m = re.search(r"lea\s+(\w+), .*; '(ACT_[A-Za-z0-9_]+)'", line)
        if m:
            (names if m.group(1) == 'eax' else hoisted).append(m.group(2))
    return names, hoisted


def entries(path, rx):
    out = []
    for i, line in enumerate(open(os.path.join(ROOT, path)).read().split('\n')):
        m = rx.match(line)
        if m and m.group(2) not in ('ACT_INVALID',):
            out.append((m.group(2), i))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--so', default=rdis.SO)
    a = ap.parse_args()
    names, hoisted = retail_order(a.so)
    ours = [n for n, _ in entries(*FILES[0][:2]) if n not in ('ACTIVITY_LIST_MAX', 'LAST_SHARED_ACTIVITY')]
    # put hoisted names back where our list has them
    for h in hoisted:
        if h in ours and h not in names:
            names.insert(names.index(ours[ours.index(h) - 1]) + 1, h)
    target = names
    if len(set(target)) != len(target):
        sys.exit('duplicate names in retail order')
    sm = difflib.SequenceMatcher(a=ours, b=target, autojunk=False)
    ops = [op for op in sm.get_opcodes() if op[0] != 'equal']
    for tag, i1, i2, j1, j2 in ops:
        print(f'{tag:8} ours[{i1}:{i2}] {ours[i1:i2][:3]} -> retail[{j1}:{j2}] {target[j1:j2][:3]}{" ..." if j2 - j1 > 3 else ""}')
    for path, rx, fmt in FILES:
        text = open(os.path.join(ROOT, path)).read().split('\n')
        idx = {n: i for n, i in entries(path, rx)}
        edits = []   # (line index, delete count, new lines)
        for tag, i1, i2, j1, j2 in ops:
            new = target[j1:j2]
            if tag == 'insert':
                at = idx[ours[i1 - 1]] + 1
                edits.append((at, 0, [fmt.format(n) for n in new]))
            elif tag == 'replace' and i2 - i1 == j2 - j1:
                for k in range(i2 - i1):
                    li = idx[ours[i1 + k]]
                    m = rx.match(text[li])
                    edits.append((li, 1, [m.group(1) + new[k] + m.group(3)]))
            elif tag == 'delete':
                for k in range(i1, i2):
                    edits.append((idx[ours[k]], 1, []))
            else:
                sys.exit(f'unhandled {tag} {i1}:{i2} -> {j1}:{j2}')
        for at, dl, new in sorted(edits, key=lambda e: -e[0]):
            text[at:at + dl] = new
        open(os.path.join(ROOT, path), 'w').write('\n'.join(text))
        print(f'{path}: {len(edits)} edits')


if __name__ == '__main__':
    main()
