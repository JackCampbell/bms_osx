#!/usr/bin/env python3
"""One-off: first npc_xort.cpp from cb-npc3's npc_xortEB.cpp (sibling class), the datatables
lane's generated ConVars/datadesc/send table and retail InitCustomSchedules strings.

usage: xortgen.py XORTEB.cpp ICS.c OUT.cpp
"""
import re
import sys

from elftools.elf.elffile import ELFFile

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
GEN = 'devtools/bytematch/bms/datatables/cpp/server_srv/npc_xort.cpp'
GHIDRA_BASE = 0x10000


def rodata_string(elf, f, addr):
    for sec in elf.iter_sections():
        a = sec['sh_addr']
        if a <= addr < a + sec['sh_size'] and sec['sh_type'] != 'SHT_NOBITS':
            f.seek(sec['sh_offset'] + addr - a)
            b = f.read(16384)
            return b[:b.index(b'\0')].decode()
    raise KeyError(hex(addr))


def c_literal(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n') + '"'


def schedules(ics):
    f = open(RETAIL, 'rb')
    elf = ELFFile(f)
    out = []
    for m in re.finditer(r"UNK_([0-9a-f]+)/\*'\\n\\tSchedule\\n\\t\\t(SCHED_[A-Z0-9_]+)", ics):
        addr, name = int(m.group(1), 16) - GHIDRA_BASE, m.group(2)
        s = rodata_string(elf, f, addr)
        head = '\n\tSchedule\n\t\t' + name
        assert s.startswith(head) and s.endswith('\n'), name
        body = s[len(head):-1]
        parts = re.split(r'(?=\t(?:Tasks|Interrupts))|(?=\t\t(?:TASK_|COND_))', body)
        lines = '\n'.join('\t\t' + c_literal(p) for p in parts if p)
        out.append('\tDEFINE_SCHEDULE\n\t(\n\t\t%s,\n\n%s\n\t)\n' % (name, lines))
    return out


def main():
    eb, ics_path, out_path = sys.argv[1:4]
    src = open(eb).read()
    ics = open(ics_path).read()
    gen = open(GEN).read()

    includes = src[:src.index('ConVar ')]
    convars = ''.join(l + '\n' for l in gen.splitlines() if l.startswith('ConVar '))
    tables = gen[gen.index('BEGIN_DATADESC'):]
    tables = re.sub(r'\t// \+0x[0-9a-f]+', '', tables)
    tables = re.sub(r'(?m)^(BEGIN_DATADESC\( CNPC_Xort \))\t// base.*$', r'\1', tables)
    tables = tables.replace('LINK_ENTITY_TO_CLASS( npc_xort, CNPC_Xort );\t// sizeof 5068', 'LINK_ENTITY_TO_CLASS( npc_xort, CNPC_Xort );')
    tables = tables.replace('END_DATADESC()\nIMPLEMENT', 'END_DATADESC()\n\nIMPLEMENT').replace('END_SEND_TABLE()\nLINK', 'END_SEND_TABLE()\n\nLINK')

    globals_ = '''#define HINT_XORT_FEAR_NODE		1202
#define HINT_XORT_HEAL_NODE		1204

#define XORT_NODE_SEARCH_RADIUS	999999.0f

extern bool IsPlayerHoldingItem( CBaseEntity *pEntity );

// defined in npc_alien_slave.cpp
extern int AE_VORTIGAUNT_CLAW_LEFT;
extern int AE_VORTIGAUNT_CLAW_RIGHT;
extern int AE_VORTIGAUNT_ZAP_POWERUP;
extern int AE_VORTIGAUNT_ZAP_SHOOT;
extern int AE_VORTIGAUNT_ZAP_DONE;
extern int AE_VORTIGAUNT_SWING_SOUND;
extern int AE_VORTIGAUNT_SHOOT_SOUNDSTART;
extern int AE_VORTIGAUNT_START_DISPEL;
extern int AE_VORTIGAUNT_ACCEL_DISPEL;
extern int AE_VORTIGAUNT_DISPEL;
extern int ACT_VORTIGAUNT_DISPEL;

// shared with npc_xortEB.cpp, which declares them extern
int AE_VORTIGAUNT_START_HEAL_GLOW;
int ACT_VORTIGAUNT_CALL_FOR_HELP;
int ACT_VORTIGAUNT_CHATTER;
int ACT_IDLE_TO_SCARED;
int ACT_SCARED_IDLE;
int ACT_SCARED_IDLE_LOOPED;
int ACT_SCARED_TO_IDLE;
int ACT_VORT_DODGE_LEFT;
int ACT_VORT_DODGE_RIGHT;
int ACT_TELEPORT_LAND;

int ACT_IDLE_TO_POSSESSED;
int ACT_POSSESSED_IDLE;
int ACT_POSSESSED_TO_IDLE;

'''
    body = src[src.index('LINK_ENTITY_TO_CLASS( npc_vortigaunt, CNPC_XortEB );') + len('LINK_ENTITY_TO_CLASS( npc_vortigaunt, CNPC_XortEB );'):src.index('AI_BEGIN_CUSTOM_NPC')]
    body = body.replace('CNPC_XortEB', 'CNPC_Xort').replace('XORTEB', 'XORT').replace('sk_xorteb_', 'sk_xort_')

    ai = ['AI_BEGIN_CUSTOM_NPC( npc_xort, CNPC_Xort )\n']
    kinds = [('AE_', 'DECLARE_ANIMEVENT'), ('ACT_', 'DECLARE_ACTIVITY'), ('TASK_', 'DECLARE_TASK'),
             ('COND_', 'DECLARE_CONDITION'), ('SQUAD_SLOT_', 'DECLARE_SQUADSLOT')]
    names = []
    for m in re.finditer(r"'((?:AE|ACT|TASK|COND|SQUAD_SLOT)_[A-Z0-9_]+)'", ics):
        if m.group(1) not in names:
            names.append(m.group(1))
    for prefix, macro in kinds:
        group = [n for n in names if n.startswith(prefix) and not (prefix == 'ACT_' and n.startswith('ACT_') and False)]
        if group:
            ai.append('\n' + ''.join('\t%s( %s )\n' % (macro, n) for n in group))
    ai.append('\n' + '\n'.join(schedules(ics)))
    ai.append('\nAI_END_CUSTOM_NPC()\n')

    header = '''//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen alien slave (vortigaunt) that alien controllers can possess
//
//=============================================================================//
'''
    includes = includes[includes.index('#include "cbase.h"'):]
    includes = includes.replace('#include "ai_baseactor.h"\n', '#include "npc_xort.h"\n')
    open(out_path, 'w').write(header + '\n' + includes + convars + '\n' + globals_ + tables + body + ''.join(ai))


if __name__ == '__main__':
    main()
