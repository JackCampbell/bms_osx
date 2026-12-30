//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Blocks its child for a while after it ran.
//
//=============================================================================//

#include "cbase.h"
#include "behaviortreenode_cooldown.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_BEHAVIORTREENODE( CBehaviorTreeNodeCooldown );

BEGIN_DATADESC( CBehaviorTreeNodeCooldown )
	DEFINE_FIELD( m_flLastNodeExecutionTime, FIELD_TIME ),
	DEFINE_FIELD( m_flTimeValue, FIELD_FLOAT ),
	DEFINE_FIELD( m_bBlockNodeExecution, FIELD_BOOLEAN ),
END_DATADESC()

//-----------------------------------------------------------------------------
CBehaviorTreeNodeCooldown::CBehaviorTreeNodeCooldown( float flTimeValue ) : m_flTimeValue( flTimeValue )
{
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeCooldown::Initialize()
{
	m_bBlockNodeExecution = gpGlobals->curtime - m_flLastNodeExecutionTime < m_flTimeValue;
}

//-----------------------------------------------------------------------------
BehaviorResult_e CBehaviorTreeNodeCooldown::Update()
{
	if ( m_bBlockNodeExecution )
		return BEHAVIOR_FAILURE;

	return BaseClass::Update();
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeCooldown::Shutdown( BehaviorResult_e result )
{
	if ( !m_bBlockNodeExecution )
	{
		// The pause starts when the child ends, also after a failure or an interruption.
		m_flLastNodeExecutionTime = gpGlobals->curtime;
	}

	BaseClass::Shutdown( result );
}
