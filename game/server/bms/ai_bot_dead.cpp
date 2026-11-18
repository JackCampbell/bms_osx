//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bot behavior: dead.
//
//=============================================================================//

#include "cbase.h"
#include "ai_bot_dead.h"
#include "NextBotDebug.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
ActionResult< CBotAI > CBotDead::OnStart( CBotAI *me, Action< CBotAI > *priorAction )
{
	if ( me->IsDebugging( NEXTBOT_DEBUG_ALL ) )
	{
		NDebugOverlay::Cross3D( m_damageInfo.GetDamagePosition(), 2.0f, 255, 0, 0, true, 10.0f );
		NDebugOverlay::HorzArrow( m_damageInfo.GetDamagePosition(), m_damageInfo.GetDamagePosition() + 211109360.0f * m_damageInfo.GetDamageForce(), 2.0f, 255, 255, 0, 255, true, 10.0f );
	}

	if ( me->m_lifeState == LIFE_ALIVE )
	{
		me->Event_Killed( m_damageInfo );
	}

	me->RemoveAllGestures();
	me->BecomeRagdoll( m_damageInfo, m_damageInfo.GetDamageForce() );

	return Continue();
}

//-----------------------------------------------------------------------------
CBotDead::CBotDead()
{
}

//-----------------------------------------------------------------------------
CBotDead::CBotDead( const CTakeDamageInfo &info )
{
	m_damageInfo = info;
}

//-----------------------------------------------------------------------------
const char *CBotDead::GetName( void ) const
{
	return "Dead";
}
