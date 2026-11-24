//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Aborts its child when it runs for too long.
//
//=============================================================================//

#include "cbase.h"
#include "behaviortreenode_timelimit.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_BEHAVIORTREENODE( CBehaviorTreeNodeTimeLimit );

BEGIN_DATADESC( CBehaviorTreeNodeTimeLimit )
	DEFINE_FIELD( m_flTimeOnInitialization, FIELD_TIME ),
	DEFINE_FIELD( m_flTimeValue, FIELD_FLOAT ),
END_DATADESC()

//-----------------------------------------------------------------------------
CBehaviorTreeNodeTimeLimit::CBehaviorTreeNodeTimeLimit( float flTimeValue ) : m_flTimeValue( flTimeValue )
{
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeTimeLimit::Initialize()
{
	m_flTimeOnInitialization = gpGlobals->curtime;
}

//-----------------------------------------------------------------------------
BehaviorResult_e CBehaviorTreeNodeTimeLimit::Update()
{
	if ( m_pChild )
	{
		if ( gpGlobals->curtime - m_flTimeOnInitialization > m_flTimeValue )
		{
			m_pChild->Terminate();
			return BEHAVIOR_FAILURE;
		}

		return m_pChild->Tick();
	}

	return BEHAVIOR_INVALID;
}
