#!/usr/bin/env python3
"""Names of shared AI schedule/task/condition values (our headers, plus the npc1 requests applied).

usage: en.py sched|task|cond VALUE [...]      (decimal or 0x hex)
"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
SRC = {
    'sched': ('game/server/ai_default.h', 'SCHED_NONE', 'SCHED_'),
    'task': ('game/server/ai_task.h', 'TASK_INVALID', 'TASK_'),
    'cond': ('game/server/ai_condition.h', 'COND_NONE', 'COND_'),
}


def names(kind):
    path, first, pre = SRC[kind]
    t = open(os.path.join(TREE, path)).read()
    t = t[t.index(first) - 1:]
    t = t[:t.index('}')]
    out, v = {}, -1
    for m in re.finditer(r'^\s*(' + pre + r'\w+)\s*(?:=\s*([^,/\n]+))?', t, re.M):
        if m.group(2):
            try:
                v = int(m.group(2).strip(), 0)
            except ValueError:
                v = out.get(m.group(2).strip(), v + 1)
                out[m.group(1)] = v
                continue
        else:
            v += 1
        out[m.group(1)] = v
    return {val: n for n, val in out.items()}


def main():
    kind = sys.argv[1]
    inv = names(kind)
    for a in sys.argv[2:]:
        v = int(a, 0)
        print(f'{a} = {inv.get(v, "?")}')


if __name__ == '__main__':
    main()
