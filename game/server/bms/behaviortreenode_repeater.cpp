//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Runs its child a fixed number of times.
//
//=============================================================================//

#include "cbase.h"
#include "behaviortreenode_repeater.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_BEHAVIORTREENODE( CBehaviorTreeNodeRepeater );

BEGIN_DATADESC( CBehaviorTreeNodeRepeater )
	DEFINE_FIELD( m_iTimesRepeated, FIELD_INTEGER ),
	DEFINE_FIELD( m_iRepeatValue, FIELD_FLOAT ),
END_DATADESC()

//-----------------------------------------------------------------------------
CBehaviorTreeNodeRepeater::CBehaviorTreeNodeRepeater( int iRepeatValue ) : m_iRepeatValue( iRepeatValue )
{
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeRepeater::Initialize()
{
	m_iTimesRepeated = 0;
}

//-----------------------------------------------------------------------------
BehaviorResult_e CBehaviorTreeNodeRepeater::Update()
{
	if ( m_pChild )
	{
		if ( m_iTimesRepeated == m_iRepeatValue )
			return BEHAVIOR_SUCCESS;

		BehaviorResult_e result = m_pChild->Tick();
		if ( result == BEHAVIOR_SUCCESS )
		{
			// One round per think at most. A failure of the child ends the repeater with failure.
			m_iTimesRepeated++;
			return BEHAVIOR_RUNNING;
		}

		return result;
	}

	return BEHAVIOR_INVALID;
}
