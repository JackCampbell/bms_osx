#!/usr/bin/env python3
"""Rebuild a class's AI_BEGIN_CUSTOM_NPC block (and the id enums) from its retail InitCustomSchedules.

usage: aiblock.py CLASS
Prints: interaction/activity/event variable definitions, the squad slot/task/condition/schedule enums
(values from the ids InitCustomSchedules pushes, so order matches retail), and the declaration block in
retail order. Schedule texts are split into Valve-style lines with literal tabs; the concatenation is
byte-identical to retail's string.
"""
import os, re, subprocess, sys

from elftools.elf.elffile import ELFFile

HERE = os.path.dirname(os.path.abspath(__file__))
RDIS = os.path.join(HERE, '..', 'server', 'rdis.py')
SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
BASES = {'SQUAD_SLOT_': 'LAST_SHARED_SQUADSLOT', 'TASK_': 'LAST_SHARED_TASK', 'COND_': 'LAST_SHARED_CONDITION',
         'SCHED_': 'LAST_SHARED_SCHEDULE'}
BASEVAL = {'SQUAD_SLOT_': 8, 'TASK_': 150, 'COND_': 72, 'SCHED_': 88}


def rodata():
    e = ELFFile(open(SO, 'rb'))
    s = e.get_section_by_name('.rodata')
    return s['sh_addr'], s.data()


def cstr(d, o):
    return d[o:d.index(b'\0', o)].decode()


def kind(name):
    if name.startswith('SQUAD_SLOT_'):
        return 'SQUAD_SLOT_'
    if name.upper().startswith('TASK_'):
        return 'TASK_'
    for k in ('COND_', 'SCHED_'):
        if name.startswith(k):
            return k
    return None


def split_text(t):
    parts = re.split(r'(?=\t(?:Tasks|Interrupts)|\t\t(?:TASK_|TAsk_|COND_|Task_))', t)
    return [p for p in parts if p]


def main():
    cls = sys.argv[1]
    out = subprocess.run([sys.executable, RDIS, '--demangled', f'^{cls}::InitCustomSchedules'],
                         capture_output=True, text=True).stdout.split('\n')
    _, ro = rodata()
    items = []          # (kind, name, value-or-None, text-or-None)
    pending = None
    for i, l in enumerate(out):
        m = re.search(r'mov\s+dword ptr \[ebx \+ 0x[0-9a-f]+\], eax\s+; (?:_ZN\d+\w+?\d+((?:ACT|AE)_\w+)E|((?:ACT|AE)_\w+))$', l)
        if m:
            m = re.match(r'(.*)', m.group(1) or m.group(2))
        if m:
            member = '; _ZN' in l
            items.append([m.group(1)[:3] if m.group(1).startswith('ACT') else 'AE_', m.group(1), 'member' if member else None, None])
            pending = None
            continue
        m = re.search(r'; ((?:ACT|AE)_\w+)@GOT$', l)
        if m and any(re.search(r'mov\s+dword ptr \[e\wx\], eax', x) for x in out[i + 1:i + 3]):
            items.append(['ACT' if m.group(1).startswith('ACT') else 'AE_', m.group(1), 'extern', None])
            pending = None
            continue
        m = re.search(r"; '([A-Za-z_0-9]+)'$", l)
        if m and kind(m.group(1)):
            name = m.group(1)
            k = kind(name)
            val = None
            if k:
                slot = None
                reg = re.search(r'lea\s+(e\wx), ', l).group(1) if re.search(r'lea\s+(e\wx), ', l) else 'eax'
                for l2 in out[i + 1:i + 40]:
                    mm = re.search(r'mov\s+dword ptr \[ebp - (0x[0-9a-f]+)\], ' + reg + r'\s*$', l2)
                    if mm:
                        slot = int(mm.group(1), 16)
                        break
                for l2 in out[i + 1:i + 40]:
                    mm = re.search(r'mov\s+dword ptr \[ebp - (0x[0-9a-f]+)\], (0x[0-9a-f]+|\d+)\s*$', l2)
                    if mm and (slot is None or int(mm.group(1), 16) == slot - 4):
                        val = int(mm.group(2), 0)
                        break
            if k == 'SCHED_' or not k:
                pending = None
            items.append([k or name[:3], name, val, None])
            if k == 'SCHED_':
                pending = items[-1]
            continue
        if pending is not None:
            m = re.search(r"; ('\\n\\tSchedule.*')$", l)
            text = None
            if m:
                text = eval(m.group(1))
            m2 = re.search(r'; \.rodata\+(0x[0-9a-f]+)$', l)
            if m2:
                text = cstr(ro, int(m2.group(1), 16))
            if text:
                pre = '\n\tSchedule\n\t\t' + pending[1]
                assert text.startswith(pre) and text.endswith('\n'), (pending[1], text[:60])
                pending[3] = text[len(pre):-1]
                pending = None
        m = re.search(r'; (g_interaction\w+)$', l)
        if m and any('GetInteractionID' in x for x in out[max(0, i - 4):i]):
            items.append(['INTERACTION', m.group(1), None, None])
    # variables
    print('// ---- variables')
    for k, n, v, t in items:
        if k == 'INTERACTION':
            print(f'int {n};')
    seen = set()
    for k, n, v, t in items:
        if k in ('ACT', 'AE_') and n not in seen and v is None:
            seen.add(n)
            print(f'static int {n};')
    for n in dict.fromkeys(n for k, n, v, t in items if v == 'extern'):
        print(f'extern int {n};')
    members = [n for k, n, v, t in items if k in ('ACT', 'AE_') and v == 'member']
    if members:
        print('// ---- members')
        for n in dict.fromkeys(members):
            print(f'MEMBER {n}')
    # enums in value order
    for k in ('SQUAD_SLOT_', 'TASK_', 'COND_', 'SCHED_'):
        ent = sorted([(v, n) for kk, n, v, t in items if kk == k], key=lambda x: x[0])
        if not ent:
            continue
        print(f'\n// ---- enum {k} (first {ent[0][0]})\nenum\n{{')
        for j, (v, n) in enumerate(ent):
            extra = f' + {v - BASEVAL[k]}' if j == 0 and v is not None and v > BASEVAL[k] else ''
            print(f'\t{n}' + (f' = {BASES[k]}{extra}' if j == 0 else '') + f',\t// {v}')
            if j + 1 < len(ent):
                for g in range(v + 1, ent[j + 1][0]):
                    print(f'\t{n.split("_")[0]}_{cls.upper().replace("CNPC_", "")}_UNUSED_{g},\t// {g} (in the enum, never declared)')
        print('};')
    # block
    print('\n// ---- block')
    macro = {'INTERACTION': 'DECLARE_INTERACTION', 'SQUAD_SLOT_': 'DECLARE_SQUADSLOT', 'TASK_': 'DECLARE_TASK',
             'COND_': 'DECLARE_CONDITION', 'ACT': 'DECLARE_ACTIVITY', 'AE_': 'DECLARE_ANIMEVENT'}
    prev = None
    for k, n, v, t in items:
        if k != prev:
            print()
        prev = k
        if k == 'SCHED_':
            print(f'\tDEFINE_SCHEDULE\n\t(\n\t\t{n},\n')
            for p in split_text(t or ''):
                print(f'\t\t"{p}"')
            print('\t)\n')
            prev = None
        else:
            print(f'\t{macro[k]}( {n} )')


if __name__ == '__main__':
    main()
