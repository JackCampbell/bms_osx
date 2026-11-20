#!/usr/bin/env python3
# gen.py out.cpp VARIANT... ; VARIANT = "reset|cond|assign" keys below. Each goes into a spare int method.
import sys
RESET = {
    'm': 'myParams.Reset();',
    'A': 'myParams.ResetA();',
    'B': 'myParams.ResetB();',
    'C': 'myParams.ResetC();',
    'D': 'myParams.ResetD();',
    'caller': '''{ NIHIParams_t &p = myParams;
		p.distToEnemy = 0.0f; p.zone = 0; p.lastsched = 0; p.hpLostTracker = 0.0f; p.lastHpLostTime = 0.0f;
		p.bLatScheduleWasRelief = false; p.shieldDmgTracker = 0.0f; p.lastShieldDmgTime = 0.0f; p.playerCampingMeter = 0.0f;
		p.bPlayerInHealingPool = false; p.playerHealingTime = 0.0f; p.bPlayerDamaged = false; p.lastPlayerDmgTime = -10.0f;
		p.lastPlayerHP = -1.0f; p.lastPlayerHPTime = 0.0f; p.nextFlinchTime = -10.0f; p.bCanFlinch = true; p.nextAttackTime = 0.0f;
		for ( int i = 0; i < NIHI_WT_COUNT; i++ ) { p.arrAtks[i].fCoolDownMin = -1.0f; p.arrAtks[i].fNextTime = 0; p.arrAtks[i].listTimes.RemoveAll();
		p.arrAtksBlocked[i] = 0; p._debug_AIP[i] = 0; p.arrAtksPRobBuff[i] = 0; } }''',
    'none': '',
}
COND = {
    'gt': 'gpGlobals->curtime > m_flNextAttack',
    'get': 'gpGlobals->curtime > GetNextAttack()',
    'lt': 'GetNextAttack() < gpGlobals->curtime',
}
ASSIGN = {
    'eq': 'm_flNextAttack = gpGlobals->curtime + {c};',
    'set': 'SetNextAttack( gpGlobals->curtime + {c} );',
    'pre': None,  # sum computed before the test
}
METHODS = ['SelectCombatSchedule_Default', 'SelectCombatSchedule_Phase1', 'SelectCombatSchedule_Phase2',
           'SelectCombatSchedule_Phase3', 'SelectCombatSchedule_Phase4', 'SelectSchedule', 'ExecuteHealingFromPylons',
           'SelectCombatSchedule']
out = open(sys.argv[1], 'w')
out.write('#include "cbase.h"\n#include "npc_nihilanth.h"\n#include "tier0/memdbgon.h"\n\n')
for m, v in zip(METHODS, sys.argv[2:]):
    r, c, a = v.split('|')
    out.write(f'// {v}\nint CNPC_Nihilanth::{m}( void )\n{{\n\tswitch ( m_tNHState )\n\t{{\n')
    for st, k, sch in (('NH_STATE_ZAP1', '10.0f', 'SCHED_NIHILANTH_ZAP'), ('NH_STATE_ZAP2', '30.0f', 'SCHED_NIHILANTH_ZAP_P2'),
                       ('NH_STATE_BALLZ1', '3.0f', 'SCHED_NIHILANTH_ENERGY_BALL_ATTACK')):
        out.write(f'\tcase {st}:\n\t\t{RESET[r]}\n')
        if a == 'pre':
            out.write(f'\t\t{{ float flNext = gpGlobals->curtime + {k};\n\t\tif ( {COND[c]} )\n\t\t{{\n\t\t\tm_flNextAttack = flNext;\n\t\t\treturn {sch};\n\t\t}} }}\n\t\tbreak;\n')
        else:
            out.write(f'\t\tif ( {COND[c]} )\n\t\t{{\n\t\t\t{ASSIGN[a].format(c=k)}\n\t\t\treturn {sch};\n\t\t}}\n\t\tbreak;\n')
    out.write('\t}\n\treturn SCHED_IDLE_STAND;\n}\n\n')
