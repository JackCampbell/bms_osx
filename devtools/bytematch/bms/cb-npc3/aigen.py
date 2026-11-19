#!/usr/bin/env python3
"""Generate the AI_BEGIN_CUSTOM_NPC body (activities, events, conditions, tasks, schedules)
from a gfn.py dump of a retail InitCustomSchedules, with schedule texts read from the binary.

usage: aigen.py <InitCustomSchedules dump.c> [retail .so]
Prints the macro body and, on stderr, the condition/task/schedule enums sorted by value.
"""
import re
import sys
from elftools.elf.elffile import ELFFile

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'


def cstr(elf, addr):
    for s in elf.iter_sections():
        a = s['sh_addr']
        if s['sh_type'] == 'SHT_PROGBITS' and a <= addr < a + s['sh_size']:
            d = s.data()[addr - a:]
            return d[:d.index(b'\0')].decode('latin-1')
    raise KeyError(hex(addr))


def lit(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n').replace('\t', '\\t') + '"'


def main():
    src = open(sys.argv[1]).read()
    elf = ELFFile(open(sys.argv[2] if len(sys.argv) > 2 else RETAIL, 'rb'))
    out = []
    enums = {'COND': [], 'TASK': [], 'SCHED': []}
    for m in re.finditer(r"(ActivityList_RegisterPrivateActivity|EventList_RegisterPrivateEvent)PKc\(&UNK_[0-9a-f]+/\*'(\w+)'", src):
        out.append(('\tDECLARE_ACTIVITY( %s )' if m.group(1).startswith('Activity') else '\tDECLARE_ANIMEVENT( %s )') % m.group(2))
    out.append('')
    pat = re.compile(r"puStack_\w+ = &UNK_([0-9a-f]+)/\*'((?:COND|TASK|SCHED)_\w+)'\*/;\s*uStack_\w+ = (\w+);"
                     r"|puStack_\w+ = &UNK_([0-9a-f]+)/\*'\\n\\tSchedule")
    last = None
    for m in pat.finditer(src):
        if m.group(4):
            text = cstr(elf, int(m.group(4), 16) - 0x10000)   # Ghidra image base is +0x10000
            pre = '\n\tSchedule\n\t\t' + last
            assert text.startswith(pre) and text.endswith('\n'), text[:60]
            body = text[len(pre):-1]
            parts = re.findall(r'[ \t]*(?:Tasks|Interrupts|COND_\w+|TASK_\w+[ \t]+[^ \t]+)|[ \t]+$', body)
            if ''.join(parts) != body:
                parts = [body]
            out.append('\tDEFINE_SCHEDULE')
            out.append('\t(')
            out.append('\t\t%s,' % last)
            out.append('')
            for p in parts:
                if p:
                    out.append('\t\t' + lit(p))
            out.append('\t)')
            out.append('')
            continue
        name, val = m.group(2), int(m.group(3), 0)
        kind = name.split('_')[0]
        enums[kind].append((val, name))
        if kind == 'SCHED':
            last = name
        else:
            out.append('\tDECLARE_%s( %s )' % ('CONDITION' if kind == 'COND' else 'TASK', name))
    print('\n'.join(out))
    for k, v in enums.items():
        sys.stderr.write('// %s\n' % k)
        for val, name in sorted(v):
            sys.stderr.write('\t%s,\t// %#x\n' % (name, val))


if __name__ == '__main__':
    main()
