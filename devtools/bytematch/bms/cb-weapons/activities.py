#!/usr/bin/env python3
"""Recover Black Mesa's shared activity enum from retail and patch the tree to it.

usage: activities.py [--apply]

ActivityList_RegisterSharedActivities() in server_srv.so registers every activity in enum order,
mostly inlined: the value is the store to RegisterSharedActivity's static lastActivityIndex and
the name is the string passed to CStringRegistry::GetStringID. The recovered list (name, value)
is diffed against game/shared/ai_activity.h; --apply inserts retail-only names after their retail
predecessor and removes names retail does not have, in ai_activity.h (enum) and activitylist.cpp
(REGISTER_SHARED_ACTIVITY list).
"""
import os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../..'))
PY = os.path.join(TREE, 'devtools/bytematch/.venv-bms/bin/python')
RDIS = os.path.join(TREE, 'devtools/bytematch/bms/server/rdis.py')
HDR = os.path.join(TREE, 'game/shared/ai_activity.h')
LST = os.path.join(TREE, 'game/shared/activitylist.cpp')
SR = os.path.join(TREE, 'game/server/ai_activity.cpp')


def retail():
    dis = subprocess.run([PY, RDIS, '^_Z37ActivityList_RegisterSharedActivitiesv$'],
                         capture_output=True, text=True).stdout.split('\n')
    reg, esp0, esp4, esp4reg, seq = {}, None, None, None, []
    for l in dis:
        m = re.search(r"lea\s+(e\w\w), \[[^\]]*\]\s*; '(ACT_\w+)'", l)
        if m:
            reg[m.group(1)] = m.group(2)
            continue
        m = re.search(r"mov\s+dword ptr \[esp\], (e\w\w)", l)
        if m:
            esp0 = m.group(1)
            continue
        m = re.search(r"mov\s+dword ptr \[esp \+ 4\], (0x[0-9a-f]+|\d+)\s", l)
        if m:
            esp4 = int(m.group(1), 0)
            continue
        m = re.search(r"mov\s+dword ptr \[esp \+ 4\], (e\w\w)", l)
        if m:
            esp4reg = m.group(1)
            continue
        if 'call' in l and 'RegisterSharedActivityPKci' in l:
            seq.append((reg[esp0], esp4))
            continue
        m = re.search(r"mov\s+dword ptr \[ebx \+ 0xacc\], (0x[0-9a-f]+|\d+)", l)
        if m:
            seq.append((reg[esp4reg], int(m.group(1), 0)))
    assert [v for _, v in seq] == list(range(len(seq))), 'registration is not in enum order'
    return [n for n, _ in seq]


def retail_sr():
    """CAI_BaseNPC::InitDefaultActivitySR: ADD_ACTIVITY_TO_SR list (inlined AddActivityToSR stores
    its static lastActID; the first entries are real calls)."""
    dis = subprocess.run([PY, RDIS, '^_ZN11CAI_BaseNPC21InitDefaultActivitySREv$'],
                         capture_output=True, text=True).stdout.split('\n')
    reg, esp0, esp4, out = {}, None, None, []
    for l in dis:
        m = re.search(r"lea\s+(e\w\w), \[[^\]]*\]\s*; '(ACT_\w+)'", l)
        if m:
            reg[m.group(1)] = m.group(2)
            continue
        m = re.search(r"mov\s+dword ptr \[esp\], (e\w\w)", l)
        if m:
            esp0 = m.group(1)
            continue
        m = re.search(r"mov\s+dword ptr \[esp \+ 4\], (e\w\w)", l)
        if m:
            esp4 = m.group(1)
            continue
        if 'call' in l and 'AddActivityToSREPKci' in l:
            out.append(reg[esp0])
            continue
        if re.search(r"mov\s+dword ptr \[ebx \+ 0xdeb4\], ", l):
            out.append(reg[esp4])
    return out


def ours_sr():
    return re.findall(r'^\s*ADD_ACTIVITY_TO_SR\(\s*(ACT_\w+)\s*\)\s*;', open(SR).read(), re.M)


def ours():
    src = open(HDR).read()
    body = src[src.index('typedef enum'):src.index('} Activity;')]
    return [m.group(1) for m in re.finditer(r'^\s*(ACT_\w+)\s*(?:=\s*[-\w]+)?\s*,', body, re.M)
            if m.group(1) not in ('ACT_INVALID',)]


def patch(path, rnames, extra, linepat, fmt):
    lines = open(path).read().split('\n')
    idx = {}
    for i, l in enumerate(lines):
        m = re.match(linepat, l)
        if m:
            idx[m.group(1)] = i
    have = set(idx)
    res = []
    anchors = {}
    for i, n in enumerate(rnames):
        if n not in have:
            j = i - 1
            while rnames[j] not in have:
                j -= 1
            anchors.setdefault(rnames[j], []).append(n)
    for i, l in enumerate(lines):
        name = next((k for k, v in idx.items() if v == i), None)
        if name in extra:
            continue
        res.append(l)
        for n in anchors.get(name, []):
            res.append(fmt % n)
    open(path, 'w').write('\n'.join(res))


def main():
    r, o = retail(), ours()
    extra = [n for n in o if n not in set(r)]
    missing = [n for n in r if n not in set(o)]
    print(f'retail {len(r)}, ours {len(o)}; retail-only {len(missing)}, ours-only {extra}')
    rs, os_ = retail_sr(), ours_sr()
    sr_extra = [n for n in os_ if n not in set(rs)]
    print(f'activity SR: retail {len(rs)}, ours {len(os_)}; ours-only {sr_extra}')
    if '--apply' in sys.argv:
        if o != r:
            patch(HDR, r, set(extra), r'^\s*(ACT_\w+)\s*(?:=\s*[-\w]+)?\s*,', '\t%s,')
            patch(LST, r, set(extra), r'^\s*REGISTER_SHARED_ACTIVITY\s*\(\s*(ACT_\w+)\s*\)\s*;', '\tREGISTER_SHARED_ACTIVITY( %s );')
        if os_ != rs:
            patch(SR, rs, set(sr_extra), r'^\s*ADD_ACTIVITY_TO_SR\(\s*(ACT_\w+)\s*\)\s*;', '\tADD_ACTIVITY_TO_SR( %s );')
        print('after:', 'enum equal' if ours() == r else 'MISMATCH', '/',
              'SR equal' if ours_sr() == rs else 'SR MISMATCH')


if __name__ == '__main__':
    main()
