#!/usr/bin/env python3
"""One-shot port of game/server/NextBot/NextBotGroundLocomotion.cpp to the BMS CGroundBotAILocomotion.

Writes game/server/bms/GroundBotAILocomotion.cpp; retail-specific bodies are kept in
port_groundloco_bms.cpp.txt and spliced in by function signature.
"""
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.normpath(os.path.join(HERE, '..', '..', '..', '..'))
SRC = os.path.join(TREE, 'game/server/NextBot/NextBotGroundLocomotion.cpp')
DST = os.path.join(TREE, 'game/server/bms/GroundBotAILocomotion.cpp')
BMS = os.path.join(HERE, 'port_groundloco_bms.cpp.txt')

HEADER = '''//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Ground movement of the BotAI bots (derived from NextBotGroundLocomotion)
//
//=============================================================================//

#include "cbase.h"

#include "func_break.h"
#include "func_breakablesurf.h"
#include "activitylist.h"
#include "BasePropDoor.h"

#include "nav.h"
#include "BotAI.h"
#include "GroundBotAILocomotion.h"
#include "NextBotUtil.h"
#include "functorutils.h"
#include "SharedFunctorUtils.h"

#include "tier0/vprof.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern bool IsFlimsy( CBaseEntity *entity );

ConVar NextBotGravity( "nb_gravity", "1000", FCVAR_CHEAT );
ConVar NextBotAcceleration( "nb_acceleration", "500", FCVAR_CHEAT );
ConVar NextBotFrictionForward( "nb_friction_forward", "0", FCVAR_CHEAT );
ConVar NextBotFrictionSideways( "nb_friction_sideways", "3", FCVAR_CHEAT );
ConVar NextBotYawRate( "nb_yaw_rate", "250", FCVAR_CHEAT );
ConVar NextBotLeanForwardAccel( "nb_lean_forward_accel", "100", FCVAR_CHEAT );
ConVar NextBotLeanMaxAngle( "nb_lean_max_angle", "30", FCVAR_CHEAT );
ConVar NextBotLeanRate( "nb_lean_rate", "3", FCVAR_CHEAT );
ConVar NextBotAvoid( "nb_avoid", "2", 0, "0=no avoidance, 1=avoid nearest, 2=avoid all" );
ConVar NextBotAvoidInterval( "nb_avoid_interval", "0.5", 0, "Interval to update nearest for avoidance" );

'''


def func_span(s, sig):
    """Span of the definition starting with sig, including its preceding //---- banner."""
    i = s.index(sig)
    j = s.rfind('//----', 0, i)
    if j < 0 or s.count('\n}\n', j, i):
        j = i
    k = s.index('\n}\n', i) + 3
    return j, k


def main():
    s = open(SRC).read()
    s = HEADER + s[s.index('#pragma warning( disable : 4355 )'):]
    s = s.replace('NextBotGroundLocomotion', 'CGroundBotAILocomotion')
    s = s.replace('ResolveZombieCollisions', 'ResolveBotAICollisions')
    s = s.replace('CGroundBotAILocomotion::CGroundBotAILocomotion( INextBot *bot ) : ILocomotion( bot )',
                  'CGroundBotAILocomotion::CGroundBotAILocomotion( const SBotAIGroundLocomotionParams &params ) : CBotAILocomotion( params ),\n'
                  '\tm_flRunSpeed( params.m_flRunSpeed ),\n\tm_flWalkSpeed( params.m_flWalkSpeed )')

    a = s.index('class GroundLocomotionCollisionTraceFilter')
    b = s.index('};', a) + 3
    s = s[:a] + s[b:]
    s = s.replace('GroundLocomotionCollisionTraceFilter', 'CGroundLocomotionCollisionTraceFilter')

    a = s.index('#ifdef SKIPME')
    b = s.index('#endif', a)
    b = s.index('\n', b) + 1
    s = s[:a] + s[b:]

    s = s.replace('static_cast< NextBotCombatCharacter * >( GetBot()->GetEntity() )', 'static_cast< CBotAI * >( GetBot()->GetEntity() )')
    s = s.replace('GetGravity()', 'NextBotGravity.GetFloat()')
    s = s.replace('GetFrictionForward()', 'NextBotFrictionForward.GetFloat()')
    s = s.replace('GetFrictionSideways()', 'NextBotFrictionSideways.GetFloat()')
    s = s.replace('GetMaxAcceleration()', 'GetGroundAcceleration()')
    s = s.replace('GetMaxDeceleration()', 'GetGroundAcceleration()')
    s = s.replace('GetMaxYawRate()', 'GetYawRate()')
    s = s.replace('if ( !body->StartActivity( ACT_JUMP ) )', 'if ( body && !body->StartActivity( ACT_JUMP ) )')

    for sig in ('const Vector & CGroundBotAILocomotion::GetAcceleration( void ) const',):
        if sig in s:
            a, b = func_span(s, sig)
            s = s[:a] + s[b:]

    # retail bodies: replace by signature, or append when new
    bms = open(BMS).read()
    for m in re.finditer(r'^(?:[^\n/{}#][^\n]*?)\bCGroundBotAILocomotion::(\w+)\([^\n]*\n\{.*?\n\}\n', bms, re.S | re.M):
        body = m.group(0)
        sig = body.split('\n', 1)[0]
        key = sig[:sig.index('(') + 1]
        if key in s:
            a = s.index(key)
            a = s.rfind('\n', 0, a) + 1
            b = s.index('\n}\n', a) + 3
            s = s[:a] + body + s[b:]
        else:
            s = s.rstrip('\n') + '\n\n\n//----------------------------------------------------------------------------------------------------------\n' + body
    open(DST, 'w').write(s)


if __name__ == '__main__':
    main()
